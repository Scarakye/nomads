#include "World/NomadsMap.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/NomadsTimeWeather.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavAreas/NavArea_Null.h"
#include "NomadsEnvProp.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsResourcePile.h"
#include "TextureResource.h"
#include "World/NomadsMapStatusArea.h"
#include "World/NomadsWorldData.h"
#include "nomads_v1.h"

namespace NomadsMapPrivate
{
	/** The ground's boxes reach down to here, so no gap shows below a cliff or a pond. */
	constexpr float Bottom = -600.0f;
	/** Thickness of the top part that carries the ground material. */
	constexpr float TopSlab = 20.0f;
	/** The ground mask: pixels per cell (1 m each). */
	constexpr int32 PixelsPerCell = 4;

	/** Height of the ground box under a cell: a pond's floor lies lower. */
	float FloorHeight(const FNomadsMapCell& Cell)
	{
		return Cell.Tier * NomadsMap::Tier - (Cell.bWater ? NomadsMap::PondDepth : 0.0f);
	}

	FBox CellsToBox(const FIntRect& Cells, float MinZ, float MaxZ)
	{
		const FVector2D Origin = NomadsMap::MapMin();
		return FBox(FVector(Origin + FVector2D(Cells.Min) * NomadsMap::Cell, MinZ), FVector(Origin + FVector2D(Cells.Max) * NomadsMap::Cell, MaxZ));
	}

	template <class T>
	UClass* Pick(const TArray<TSubclassOf<T>>& Classes, int32 Size)
	{
		return Classes.IsEmpty() ? nullptr : Classes[FMath::Clamp(Size, 0, Classes.Num() - 1)].Get();
	}
}

ANomadsMap::ANomadsMap()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);
}

void ANomadsMap::Build(const FNomadsMapLayout& NewLayout, const UNomadsWorldData& Data)
{
	Layout = NewLayout;
	BuildMask(Data);
	BuildGround(Data);
	SpawnThings(Data);
}

void ANomadsMap::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Reason == EEndPlayReason::Destroyed)
	{
		// The patch doesn't take its piles along.
		for (TActorIterator<ANomadsResourcePile> It(GetWorld()); It; ++It)
		{
			if (It->GetOwner() && It->GetOwner() == Stockpile.Get())
			{
				It->Destroy();
			}
		}
		for (const TWeakObjectPtr<AActor>& Thing : Things)
		{
			if (Thing.IsValid())
			{
				Thing->Destroy();
			}
		}
	}
	Super::EndPlay(Reason);
}

AActor* ANomadsMap::GetThing(int32 Index) const
{
	return Things.IsValidIndex(Index) ? Things[Index].Get() : nullptr;
}

float ANomadsMap::GetTopHeight() const
{
	uint8 Highest = 0;
	for (const FNomadsMapCell& Cell : Layout.Cells)
	{
		Highest = FMath::Max(Highest, Cell.Tier);
	}
	return Highest * NomadsMap::Tier;
}

// ---------------------------------------------------------------------------
// Ground
// ---------------------------------------------------------------------------

void ANomadsMap::BuildGround(const UNomadsWorldData& Data)
{
	using namespace NomadsMapPrivate;

	// Neighbouring cells of one height become one box: grow each rectangle north first, then east.
	TArray<bool> Done;
	Done.Init(false, Layout.Cells.Num());
	auto IsFree = [&](int32 X, int32 Y, float Height)
	{
		const FIntPoint P(X, Y);
		return FNomadsMapLayout::IsInside(P) && !Done[Y * NomadsMap::SizeX + X] && FloorHeight(Layout.At(P)) == Height;
	};
	for (int32 Y = 0; Y < NomadsMap::SizeY; ++Y)
	{
		for (int32 X = 0; X < NomadsMap::SizeX; ++X)
		{
			if (Done[Y * NomadsMap::SizeX + X])
			{
				continue;
			}
			const float Height = FloorHeight(Layout.At(FIntPoint(X, Y)));
			FIntRect Area(X, Y, X + 1, Y + 1);
			while (IsFree(Area.Max.X, Y, Height))
			{
				++Area.Max.X;
			}
			auto IsRowFree = [&](int32 Row)
			{
				for (int32 InRow = Area.Min.X; InRow < Area.Max.X; ++InRow)
				{
					if (!IsFree(InRow, Row, Height))
					{
						return false;
					}
				}
				return true;
			};
			while (IsRowFree(Area.Max.Y))
			{
				++Area.Max.Y;
			}
			for (int32 InY = Area.Min.Y; InY < Area.Max.Y; ++InY)
			{
				for (int32 InX = Area.Min.X; InX < Area.Max.X; ++InX)
				{
					Done[InY * NomadsMap::SizeX + InX] = true;
				}
			}
			AddMesh(Data.CubeMesh, CellsToBox(Area, Bottom, Height - TopSlab), 0.0f, Data.CliffMaterial);
			AddMesh(Data.CubeMesh, CellsToBox(Area, Height - TopSlab, Height), 0.0f, GroundMID);
		}
	}

	for (const FNomadsMapRamp& Ramp : Layout.Ramps)
	{
		const float Low = Layout.At(Ramp.Cells.Min).Tier * NomadsMap::Tier;
		AddMesh(Data.RampMesh, CellsToBox(Ramp.Cells, Low, Low + NomadsMap::Tier), NomadsMap::Yaw(Ramp.Up) - Data.RampMeshUpYaw, GroundMID);
	}

	// Walls around the map: the outer ring can be seen, not entered.
	const int32 Ring = NomadsMap::Ring;
	const int32 EndX = NomadsMap::SizeX;
	const int32 EndY = NomadsMap::SizeY;
	const float Top = GetTopHeight() + 600.0f;
	for (const FIntRect& Side : { FIntRect(0, 0, EndX, Ring), FIntRect(0, EndY - Ring, EndX, EndY),
		FIntRect(0, Ring, Ring, EndY - Ring), FIntRect(EndX - Ring, Ring, EndX, EndY - Ring) })
	{
		AddBlocker(CellsToBox(Side, Bottom, Top));
	}
}

void ANomadsMap::AddMesh(UStaticMesh* Mesh, const FBox& Target, float Yaw, UMaterialInterface* Material)
{
	if (!Mesh)
	{
		return;
	}
	const FRotator Turn(0.0f, FMath::GridSnap(FRotator::ClampAxis(Yaw), 90.0f), 0.0f);
	const FBox Own = Mesh->GetBoundingBox();
	const FVector OwnSize = Own.GetSize().ComponentMax(FVector(1.0));
	FVector Size = Target.GetSize();
	if (FMath::RoundToInt32(Turn.Yaw / 90.0) % 2 != 0)
	{
		Swap(Size.X, Size.Y); // lies crosswise
	}
	const FVector Scale = Size / OwnSize;

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Static);
	Part->SetupAttachment(GetRootComponent());
	Part->SetStaticMesh(Mesh);
	if (Material)
	{
		for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
		{
			Part->SetMaterial(Slot, Material);
		}
	}
	Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Part->SetCanEverAffectNavigation(true);
	// Wherever the mesh has its pivot: its middle lands on the target's middle.
	Part->SetRelativeTransform(FTransform(Turn, Target.GetCenter() - Turn.RotateVector(Own.GetCenter() * Scale), Scale));
	Part->RegisterComponent();
	AddInstanceComponent(Part);
}

void ANomadsMap::AddBlocker(const FBox& Target)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetMobility(EComponentMobility::Static);
	Box->SetupAttachment(GetRootComponent());
	Box->InitBoxExtent(Target.GetExtent());
	Box->SetRelativeLocation(Target.GetCenter());
	Box->SetCollisionObjectType(ECC_WorldStatic);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetGenerateOverlapEvents(false);
	Box->bDynamicObstacle = true;
	Box->SetAreaClassOverride(UNavArea_Null::StaticClass());
	Box->SetCanEverAffectNavigation(true);
	Box->RegisterComponent();
	AddInstanceComponent(Box);
}

void ANomadsMap::BuildMask(const UNomadsWorldData& Data)
{
	using namespace NomadsMapPrivate;
	if (!Data.GroundMaterial)
	{
		return; // the meshes keep their own material
	}

	const int32 Width = NomadsMap::SizeX * PixelsPerCell;
	const int32 Height = NomadsMap::SizeY * PixelsPerCell;
	TArray<FIntRect> Ponds; // in pixels, so that the distance to a shore is quick to find
	for (int32 Y = 0; Y < NomadsMap::SizeY; ++Y)
	{
		for (int32 X = 0; X < NomadsMap::SizeX; ++X)
		{
			if (Layout.At(FIntPoint(X, Y)).bWater)
			{
				Ponds.Add(FIntRect(FIntPoint(X, Y) * PixelsPerCell, FIntPoint(X + 1, Y + 1) * PixelsPerCell));
			}
		}
	}
	const float ShorePixels = FMath::Max(Data.ShoreWidth / (NomadsMap::Cell / PixelsPerCell), 0.01f);

	TArray<FColor> Pixels;
	Pixels.SetNumZeroed(Width * Height);
	for (int32 Y = 0; Y < Height; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			// Soft edges: the share of each kind of ground in the 5 x 5 m around this pixel.
			int32 Forest = 0, Dirt = 0;
			for (int32 InY = -2; InY <= 2; ++InY)
			{
				for (int32 InX = -2; InX <= 2; ++InX)
				{
					const FIntPoint P(FMath::Clamp(X + InX, 0, Width - 1) / PixelsPerCell, FMath::Clamp(Y + InY, 0, Height - 1) / PixelsPerCell);
					const ENomadsGroundKind Ground = Layout.At(P).Ground;
					Forest += Ground == ENomadsGroundKind::Forest;
					Dirt += Ground == ENomadsGroundKind::Dirt;
				}
			}
			float Shore = 0.0f;
			for (const FIntRect& Pond : Ponds)
			{
				const float DX = FMath::Max3(Pond.Min.X - (X + 0.5f), (X + 0.5f) - Pond.Max.X, 0.0f);
				const float DY = FMath::Max3(Pond.Min.Y - (Y + 0.5f), (Y + 0.5f) - Pond.Max.Y, 0.0f);
				Shore = FMath::Max(Shore, 1.0f - FMath::Sqrt(DX * DX + DY * DY) / ShorePixels);
			}
			Pixels[Y * Width + X] = FColor(static_cast<uint8>(Forest * 255 / 25), static_cast<uint8>(Dirt * 255 / 25),
				static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Shore, 0.0f, 1.0f) * 255.0f)), 255);
		}
	}

	GroundMask = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8, TEXT("NomadsGroundMask"));
	GroundMask->SRGB = false;
	GroundMask->Filter = TF_Bilinear;
	GroundMask->AddressX = TA_Clamp;
	GroundMask->AddressY = TA_Clamp;
	GroundMask->NeverStream = true;
	FTexture2DMipMap& Mip = GroundMask->GetPlatformData()->Mips[0];
	FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), Pixels.GetData(), Pixels.Num() * sizeof(FColor));
	Mip.BulkData.Unlock();
	GroundMask->UpdateResource();

	GroundMID = UMaterialInstanceDynamic::Create(Data.GroundMaterial, this);
	GroundMID->SetTextureParameterValue(TEXT("GroundMask"), GroundMask);
	GroundMID->SetVectorParameterValue(TEXT("MapMin"), FLinearColor(NomadsMap::MapMin().X, NomadsMap::MapMin().Y, 0.0f, 0.0f));
	GroundMID->SetVectorParameterValue(TEXT("MapSize"), FLinearColor(NomadsMap::MapSize().X, NomadsMap::MapSize().Y, 1.0f, 1.0f));
}

// ---------------------------------------------------------------------------
// Things
// ---------------------------------------------------------------------------

void ANomadsMap::SpawnThings(const UNomadsWorldData& Data)
{
	using namespace NomadsMapPrivate;
	const TActorIterator<ANomadsTimeWeather> Weather(GetWorld());
	int32 LeftOut = 0;
	for (const FNomadsMapThing& Thing : Layout.Things)
	{
		UClass* Class = nullptr;
		switch (Thing.Kind)
		{
		case ENomadsMapThing::Tree:       Class = Pick(Data.TreeClasses, Thing.Size); break;
		case ENomadsMapThing::Plant:      Class = Pick(Data.PlantClasses, Thing.Size); break;
		case ENomadsMapThing::Rock:       Class = Pick(Data.RockClasses, Thing.Size); break;
		case ENomadsMapThing::Water:      Class = Data.WaterClass; break;
		case ENomadsMapThing::Reeds:      Class = Data.ReedsClass; break;
		case ENomadsMapThing::Campfire:   Class = Data.CampfireClass; break;
		case ENomadsMapThing::Stockpile:  Class = Data.StockpileClass; break;
		case ENomadsMapThing::StatusArea: Class = Data.StatusAreaClass; break;
		}
		AActor* Actor = Class ? SpawnThing(Thing, Class) : nullptr;
		Things.Add(Actor); // also when it is empty: the numbers must match the layout
		ThingKeys.Add(TObjectKey<AActor>(Actor));
		LeftOut += Actor ? 0 : 1;

		if (Thing.Kind == ENomadsMapThing::Water)
		{
			// Nobody walks into or over the water, also not when the player steers there.
			const FVector2D Half = (Thing.Yaw == 0.0f ? FVector2D(2.0, 1.5) : FVector2D(1.5, 2.0)) * NomadsMap::Cell;
			AddBlocker(FBox(Thing.Location - FVector(Half, 0.0), Thing.Location + FVector(Half, 400.0)));
		}
		else if (Thing.Kind == ENomadsMapThing::Stockpile)
		{
			Stockpile = Cast<ANomadsResourcePatch>(Actor);
		}
		else if (Thing.Kind == ENomadsMapThing::Campfire && Actor && Weather)
		{
			Weather->RegisterCampfire(Actor); // it only looks for fires at the start of the level
		}
	}
	UE_LOG(LogNomads, Log, TEXT("Map built: %d things%s"), Things.Num() - LeftOut,
		LeftOut > 0 ? *FString::Printf(TEXT(", %d left out (empty slots in DA_NomadsWorld)"), LeftOut) : TEXT(""));
}

AActor* ANomadsMap::SpawnThing(const FNomadsMapThing& Thing, UClass* Class)
{
	const FRotator Turn(0.0f, Thing.Yaw, 0.0f);
	FVector Location = Thing.Location;
	if (Class->IsChildOf<ANomadsResource>())
	{
		// Resources have their pivot in different places: put the middle of the mesh's underside on the spot.
		const UStaticMeshComponent* Base = Cast<UStaticMeshComponent>(Class->GetDefaultObject<AActor>()->GetRootComponent());
		if (const UStaticMesh* Mesh = Base ? Base->GetStaticMesh() : nullptr)
		{
			const FBox Box = Mesh->GetBoundingBox();
			const FVector Underside(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z);
			Location -= Turn.RotateVector(Underside * Base->GetRelativeScale3D());
		}
	}
	else if (Thing.Kind == ENomadsMapThing::Stockpile)
	{
		Location.Z += 2.0; // its disc lies on the ground, not in it
	}
	else if (Thing.Kind == ENomadsMapThing::StatusArea)
	{
		const UBoxComponent* Base = Cast<UBoxComponent>(Class->GetDefaultObject<AActor>()->GetRootComponent());
		Location.Z += Base ? Base->GetUnscaledBoxExtent().Z : 0.0;
	}

	const FTransform Place(Turn, Location);
	AActor* Actor = GetWorld()->SpawnActorDeferred<AActor>(Class, Place, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (ANomadsMapStatusArea* Area = Cast<ANomadsMapStatusArea>(Actor))
	{
		Area->Setup(Thing.Effect, Thing.HalfSize);
	}
	if (Actor)
	{
		Actor->FinishSpawning(Place, false, nullptr, ESpawnActorScaleMethod::MultiplyWithRoot);
	}
	return Actor;
}
