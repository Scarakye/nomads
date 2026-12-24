#include "Discovery/NomadsDiscovery.h"

#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/NomadsTimeWeather.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Memory/NomadsMemoryComponent.h"
#include "Misc/App.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NomadsGameMode.h"
#include "NomadsUnit.h"
#include "nomads_v1.h"
#include "World/NomadsJourneySubsystem.h"
#include "RHI.h"
#include "UObject/ConstructorHelpers.h"

namespace NomadsDiscoveryPrivate
{
	const TCHAR* const FogMaterialPath = TEXT("/Game/Nomads/Discovery/M_FogOfWar.M_FogOfWar");

	/** Largest side of the fog picture. Bigger maps get coarser cells instead of a bigger picture. */
	constexpr int32 MaxCells = 1024;

	bool IsPointInside(const TArray<FNomadsFogCircle>& Circles, const FVector2D& Point)
	{
		return Circles.ContainsByPredicate([&Point](const FNomadsFogCircle& Circle)
		{
			return FVector2D::DistSquared(Circle.Centre, Point) <= FMath::Square(static_cast<double>(Circle.Radius));
		});
	}

	bool IsBoxTouched(const TArray<FNomadsFogCircle>& Circles, const FBox2D& Box)
	{
		return Circles.ContainsByPredicate([&Box](const FNomadsFogCircle& Circle)
		{
			return Box.ComputeSquaredDistanceToPoint(Circle.Centre) <= FMath::Square(static_cast<double>(Circle.Radius));
		});
	}
}

ANomadsDiscovery::ANomadsDiscovery()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // after the nomads have moved
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	// Loaded here so that a packaged build includes it. Optional: the asset is made after the first build of this class.
	static ConstructorHelpers::FObjectFinderOptional<UMaterialInterface> Material(NomadsDiscoveryPrivate::FogMaterialPath, LOAD_Quiet | LOAD_NoWarn);
	FogMaterial = Material.Get();
}

void ANomadsDiscovery::BeginPlay()
{
	Super::BeginPlay();

	if (!FogMaterial)
	{
		// Made during this Editor session, after the class was set up.
		FogMaterial = LoadObject<UMaterialInterface>(nullptr, NomadsDiscoveryPrivate::FogMaterialPath, nullptr, LOAD_Quiet | LOAD_NoWarn);
	}
	if (!FogMaterial)
	{
		// Without a picture the player couldn't tell why things can't be clicked, so the fog is off altogether.
		bRevealAll = true;
		UE_LOG(LogNomads, Warning, TEXT("Fog material %s not found: no fog of war. Run Content/Python/NomadsDiscovery/setup_fog.py (Notes/discovery-memory.md)."),
			NomadsDiscoveryPrivate::FogMaterialPath);
		return;
	}
	CreatePicture();
	// The subsystem exists at BeginPlay. Bind before the first map is ready, even while loading.
	if (UNomadsJourneySubsystem* Journey = GetWorld()->GetSubsystem<UNomadsJourneySubsystem>())
	{
		Journey->OnMapReady.AddUniqueDynamic(this, &ANomadsDiscovery::ClearMapPicture);
	}
}

void ANomadsDiscovery::ClearMapPicture(FIntPoint /*Map*/)
{
	// A journey reuses the same world coordinates. Never fade old terrain over the new map.
	Wanted.Init(FVector3f::ZeroVector, Cells.X * Cells.Y);
	Shown.Init(FVector3f::ZeroVector, Cells.X * Cells.Y);
	UploadPicture();
	SecondsToNextLook = 0.0f;
}

void ANomadsDiscovery::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Real time, so the fog and the cheat also react while the game is slowed down or "paused" (time scale near 0).
	const float RealSeconds = static_cast<float>(FApp::GetDeltaTime());
	SecondsToNextLook -= RealSeconds;
	if (SecondsToNextLook <= 0.0f)
	{
		SecondsToNextLook = LookInterval;
		LookAround();
		PaintPicture();
	}
	FadePicture(RealSeconds);
	AttachToCamera();
}

// ---------------------------------------------------------------------------
// Who sees and remembers what
// ---------------------------------------------------------------------------

void ANomadsDiscovery::LookAround()
{
	Seen.Reset();
	Remembered.Reset();

	TArray<FNomadsPointOfInterest> Points;
	UNomadsMemoryComponent::FindPointsOfInterest(*GetWorld(), Points);

	TSet<TObjectKey<AActor>> PlacesDone; // several nomads can remember the same place: one circle is enough
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		UNomadsMemoryComponent* Memory = It->FindComponentByClass<UNomadsMemoryComponent>();
		if (It->IsDead())
		{
			if (Memory)
			{
				Memory->ForgetEverything();
			}
			continue;
		}

		const FNomadsFogCircle Vision{ FVector2D(It->GetActorLocation()), GetVisionRadius(*It) };
		Seen.Add(Vision);
		if (!Memory)
		{
			continue;
		}
		Memory->Look(Vision.Centre, Vision.Radius, Points);
		for (const TPair<TObjectKey<AActor>, FNomadsMemory>& Pair : Memory->GetMemoryMap())
		{
			bool bAlreadyDone = false;
			PlacesDone.Add(Pair.Key, &bAlreadyDone);
			if (!bAlreadyDone)
			{
				const float OwnSize = static_cast<float>(Pair.Value.Bounds.GetExtent().Size());
				Remembered.Add({ Pair.Value.Location, FMath::Max(MemoryRadius, OwnSize) });
			}
		}
	}
}

float ANomadsDiscovery::GetVisionRadius(const ANomadsUnit* Nomad) const
{
	if (!TimeWeather.IsValid())
	{
		TActorIterator<ANomadsTimeWeather> It(GetWorld());
		TimeWeather = It ? *It : nullptr;
	}
	const ANomadsTimeWeather* Sky = TimeWeather.Get();
	const bool bInTheDark = Nomad && Sky && Sky->IsDark() && !Sky->IsLit(Nomad->GetActorLocation());
	return bInTheDark ? NightVisionRadius : VisionRadius;
}

bool ANomadsDiscovery::IsSeenNow(FVector Point) const
{
	return NomadsDiscoveryPrivate::IsPointInside(Seen, FVector2D(Point));
}

ANomadsDiscovery* ANomadsDiscovery::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UNomadsDiscoverySubsystem* Subsystem = World ? World->GetSubsystem<UNomadsDiscoverySubsystem>() : nullptr;
	return Subsystem ? Subsystem->GetDiscovery() : nullptr;
}

bool ANomadsDiscovery::CanSeePoint(const UObject* WorldContext, FVector Point)
{
	const ANomadsDiscovery* Fog = Get(WorldContext);
	return !Fog || Fog->bRevealAll || Fog->IsSeenNow(Point)
		|| NomadsDiscoveryPrivate::IsPointInside(Fog->Remembered, FVector2D(Point));
}

bool ANomadsDiscovery::CanSeeActor(const UObject* WorldContext, const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}
	const ANomadsDiscovery* Fog = Get(WorldContext);
	if (!Fog || Fog->bRevealAll)
	{
		return true;
	}
	const FBox2D Box = UNomadsMemoryComponent::GetBoundsFromAbove(*Actor);
	return NomadsDiscoveryPrivate::IsBoxTouched(Fog->Seen, Box) || NomadsDiscoveryPrivate::IsBoxTouched(Fog->Remembered, Box);
}

void ANomadsDiscovery::SetRevealAll(bool bNewRevealAll)
{
	bRevealAll = bNewRevealAll || !FogMID; // no fog picture: hiding things would only confuse
	SecondsToNextLook = 0.0f;
}

// ---------------------------------------------------------------------------
// The picture
// ---------------------------------------------------------------------------

void ANomadsDiscovery::CreatePicture()
{
	// The map = everything the NavMesh covers, so a generated map needs no extra setup.
	FBox Map(ForceInit);
	for (TActorIterator<ANavMeshBoundsVolume> It(GetWorld()); It; ++It)
	{
		Map += It->GetComponentsBoundingBox(/*bNonColliding*/ true);
	}
	if (!Map.IsValid)
	{
		Map = FBox(FVector(-6400, -4800, 0), FVector(6400, 4800, 0)); // the Gym
	}
	const FVector2D Size(Map.GetSize());
	UsedCellSize = FMath::Max(FMath::Max(CellSize, 10.0f), static_cast<float>(Size.GetMax()) / NomadsDiscoveryPrivate::MaxCells);
	Cells.X = FMath::Clamp(FMath::CeilToInt32(Size.X / UsedCellSize), 1, NomadsDiscoveryPrivate::MaxCells);
	Cells.Y = FMath::Clamp(FMath::CeilToInt32(Size.Y / UsedCellSize), 1, NomadsDiscoveryPrivate::MaxCells);
	MapMin = FVector2D(Map.Min);
	Wanted.Init(FVector3f::ZeroVector, Cells.X * Cells.Y);
	Shown.Init(FVector3f::ZeroVector, Cells.X * Cells.Y);

	Picture = UTexture2D::CreateTransient(Cells.X, Cells.Y, PF_B8G8R8A8, TEXT("NomadsFogPicture"));
	Picture->SRGB = false;
	Picture->Filter = TF_Bilinear;
	Picture->AddressX = TA_Clamp; // beyond the map: as the nearest edge
	Picture->AddressY = TA_Clamp;
	Picture->NeverStream = true;
	Picture->UpdateResource();
	UploadPicture(); // start black

	FogMID = UMaterialInstanceDynamic::Create(FogMaterial, this);
	FogMID->SetTextureParameterValue(TEXT("FogPicture"), Picture);
	FogMID->SetVectorParameterValue(TEXT("MapMin"), FLinearColor(static_cast<float>(MapMin.X), static_cast<float>(MapMin.Y), 0.0f, 0.0f));
	FogMID->SetVectorParameterValue(TEXT("MapSize"), FLinearColor(Cells.X * UsedCellSize, Cells.Y * UsedCellSize, 1.0f, 1.0f));

	UE_LOG(LogNomads, Log, TEXT("Fog of war: %d x %d cells of %.0f cm"), Cells.X, Cells.Y, UsedCellSize);
}

void ANomadsDiscovery::PaintPicture()
{
	Wanted.Init(bRevealAll ? FVector3f(1, 1, 0) : FVector3f::ZeroVector, Cells.X * Cells.Y);
	if (bRevealAll)
	{
		return;
	}
	for (const FNomadsFogCircle& Circle : Remembered)
	{
		PaintCircle(Circle, true, 0.0f);
	}
	const ANomadsTimeWeather* Sky = TimeWeather.Get();
	const float MoonFade = Sky && Sky->IsDark() ? Sky->GetMoonlightFade() : 0.0f;
	for (const FNomadsFogCircle& Circle : Seen)
	{
		const bool bMoonlit = MoonFade > 0.0f && !Sky->IsLit(FVector(Circle.Centre, 0.0));
		PaintCircle(Circle, false, bMoonlit ? MoonFade : 0.0f);
	}
}

void ANomadsDiscovery::PaintCircle(const FNomadsFogCircle& Circle, bool bMemory, float MoonFade)
{
	if (Wanted.IsEmpty() || Circle.Radius <= 0.0f)
	{
		return;
	}
	// In cells, measured from the middle of cell (0, 0).
	const FVector2D Centre = (Circle.Centre - MapMin) / UsedCellSize - FVector2D(0.5, 0.5);
	const double Radius = Circle.Radius / UsedCellSize;
	// Keep a clear centre even for the much smaller night and memory circles.
	const double Soft = FMath::Min(FMath::Max(static_cast<double>(EdgeSoftness / UsedCellSize), 0.01), Radius * 0.6);

	// All radii below concern drawing only. Keep the true circles for exploration and clicks.
	const double MoonRadius = FMath::Clamp(static_cast<double>(MoonColourRadius / UsedCellSize), 0.0, Radius);
	const double MoonSoft = FMath::Max(0.01, MoonRadius * 0.66);
	const int32 MinX = FMath::Max(FMath::FloorToInt32(Centre.X - Radius), 0);
	const int32 MaxX = FMath::Min(FMath::CeilToInt32(Centre.X + Radius), Cells.X - 1);
	const int32 MinY = FMath::Max(FMath::FloorToInt32(Centre.Y - Radius), 0);
	const int32 MaxY = FMath::Min(FMath::CeilToInt32(Centre.Y + Radius), Cells.Y - 1);
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		for (int32 X = MinX; X <= MaxX; ++X)
		{
			const double Distance = FVector2D::Distance(Centre, FVector2D(X, Y));
			// A smooth slope at both ends avoids a visible ring where the fade begins.
			const float Cover = static_cast<float>(FMath::SmoothStep(0.0, Soft, Radius - Distance));
			// 0.35 is the original mask level for full memory. Its display brightness is separate.
			FVector3f& Cell = Wanted[Y * Cells.X + X];
			Cell.X = FMath::Max(Cell.X, bMemory ? 0.35f * Cover : Cover);
			if (!bMemory)
			{
				Cell.Y = FMath::Max(Cell.Y, (1.0f - MoonFade) * Cover);
				if (MoonFade > 0.0f)
				{
					const float Moon = static_cast<float>(FMath::SmoothStep(0.0, MoonSoft, MoonRadius - Distance));
					Cell.Z = FMath::Max(Cell.Z, MoonFade * Moon);
				}
			}
		}
	}
}

void ANomadsDiscovery::FadePicture(float Seconds)
{
	const float Step = FadeSeconds > 0.0f ? Seconds / FadeSeconds : 1.0f;
	bool bChanged = false;
	for (int32 i = 0; i < Shown.Num(); ++i)
	{
		if (Wanted[i] != Shown[i])
		{
			const FVector3f Difference = Wanted[i] - Shown[i];
			Shown[i] = Difference.GetAbsMax() <= Step ? Wanted[i]
				: Shown[i] + Difference.ComponentMax(FVector3f(-Step)).ComponentMin(FVector3f(Step));
			bChanged = true;
		}
	}
	if (bChanged)
	{
		UploadPicture();
	}
}

void ANomadsDiscovery::UploadPicture()
{
	if (!Picture || !Picture->GetResource()) // no graphics (-nullrhi)
	{
		return;
	}
	// The render thread copies this later, so it gets its own copy and frees it when done.
	constexpr uint32 BytesPerPixel = sizeof(FColor);
	FColor* Pixels = static_cast<FColor*>(FMemory::Malloc(Shown.Num() * BytesPerPixel));
	for (int32 i = 0; i < Shown.Num(); ++i)
	{
		Pixels[i] = FLinearColor(Shown[i].X, Shown[i].Y, Shown[i].Z).ToFColor(false);
	}
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, Cells.X, Cells.Y);
	Picture->UpdateTextureRegions(0, 1, Region, Cells.X * BytesPerPixel, BytesPerPixel, reinterpret_cast<uint8*>(Pixels),
		[](uint8* Data, const FUpdateTextureRegion2D* Regions)
		{
			FMemory::Free(Data);
			delete Regions;
		});
}

void ANomadsDiscovery::AttachToCamera()
{
	if (!FogMID)
	{
		return;
	}
	FogMID->SetScalarParameterValue(TEXT("RememberedBrightness"), RememberedBrightness);
	FogMID->SetScalarParameterValue(TEXT("RememberedGrey"), RememberedGrey); // every tick: can be tuned while playing

	// On the camera, not in the world: the character panel's portraits have their own camera and must stay clear of the fog.
	if (!FogCamera.IsValid())
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		if (UCameraComponent* Camera = Pawn ? Pawn->FindComponentByClass<UCameraComponent>() : nullptr)
		{
			Camera->PostProcessSettings.AddBlendable(FogMID.Get(), 1.0f);
			FogCamera = Camera;
		}
	}
}

// ---------------------------------------------------------------------------
// Spawning
// ---------------------------------------------------------------------------

bool UNomadsDiscoverySubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UNomadsDiscoverySubsystem::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	if (!World.GetAuthGameMode<ANomadsGameMode>())
	{
		return; // a map without nomads would just be black
	}
	TActorIterator<ANomadsDiscovery> Placed(&World);
	if (Placed)
	{
		Discovery = *Placed;
		return;
	}
	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags |= RF_Transient;
	Discovery = World.SpawnActor<ANomadsDiscovery>(Spawn);
}
