#include "Campsite/NomadsCampsite.h"
#include "Campsite/NomadsCampSettings.h"
#include "CollisionQueryParams.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInterface.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Resources/NomadsLooseResource.h"
#include "Resources/NomadsResourcePatch.h"
#include "Resources/NomadsResourcePile.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** Length of the pieces a circle's edge is made of. */
	constexpr float EdgeStep = 100.0f;
	/** Units of one type put down this close together lie in one heap. */
	constexpr float SameHeap = 100.0f;
}

UNomadsCampsite::UNomadsCampsite()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	RibbonMesh = Plane.Object;
}

UNomadsCampsite* UNomadsCampsite::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UNomadsCampsite>() : nullptr;
}

bool UNomadsCampsite::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

// ---- The zone ----

bool UNomadsCampsite::HasZone() const
{
	return !Sites.IsEmpty() || !Painted.IsEmpty();
}

bool UNomadsCampsite::IsInCircle(const FVector& Point, float Radius, const ANomadsSite* Except) const
{
	for (const ANomadsSite* Site : Sites)
	{
		if (IsValid(Site) && Site != Except && FVector::DistSquared2D(Point, Site->GetActorLocation()) <= FMath::Square(Radius))
		{
			return true;
		}
	}
	return false;
}

bool UNomadsCampsite::IsInside(const FVector& Point) const
{
	return !HasZone() || Painted.Contains(Point) || IsInCircle(Point, UNomadsCampSettings::Get(this)->SiteRadius);
}

bool UNomadsCampsite::IsActorInside(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	if (IsInside(Actor->GetActorLocation()))
	{
		return true;
	}

	// Something big, a pond or a long rock: its nearest edge counts too.
	const ANomadsResource* Resource = Cast<ANomadsResource>(Actor);
	if (!Resource)
	{
		return false;
	}
	const float Radius = UNomadsCampSettings::Get(this)->SiteRadius;
	for (const ANomadsSite* Site : Sites)
	{
		if (IsValid(Site) && FVector::DistSquared2D(Resource->GetClosestPointTo(Site->GetActorLocation()), Site->GetActorLocation()) <= FMath::Square(Radius))
		{
			return true;
		}
	}
	if (Painted.IsEmpty())
	{
		return false;
	}
	FVector Origin, Extent;
	Resource->GetActorBounds(true, Origin, Extent);
	const FIntPoint Low = FNomadsPaintedArea::CellAt(Origin - Extent);
	const FIntPoint High = FNomadsPaintedArea::CellAt(Origin + Extent);
	for (int32 X = Low.X; X <= High.X; ++X)
	{
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			const FVector Centre = FNomadsPaintedArea::CellCentre(FIntPoint(X, Y));
			// The box can reach further than the thing itself: the cell has to touch the thing.
			if (Painted.Contains(Centre) && FVector::Dist2D(Resource->GetClosestPointTo(Centre), Centre) <= FNomadsPaintedArea::CellSize)
			{
				return true;
			}
		}
	}
	return false;
}

FVector UNomadsCampsite::GetClosestPointInside(const FVector& From) const
{
	if (IsInside(From))
	{
		return From;
	}
	FVector Best = From;
	float BestDistance = TNumericLimits<float>::Max();
	auto Offer = [&](const FVector& Point)
	{
		const float Distance = FVector::DistSquared2D(From, Point);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = FVector(Point.X, Point.Y, From.Z);
		}
	};
	// Half a metre past the edge, so that whoever gets there counts as inside.
	const float Radius = UNomadsCampSettings::Get(this)->SiteRadius - 50.0f;
	for (const ANomadsSite* Site : Sites)
	{
		if (IsValid(Site))
		{
			Offer(Site->GetActorLocation() + (From - Site->GetActorLocation()).GetSafeNormal2D() * Radius);
		}
	}
	for (const FIntPoint& Cell : Painted.GetCells())
	{
		Offer(FNomadsPaintedArea::CellCentre(Cell));
	}
	return Best;
}

bool UNomadsCampsite::FindRandomPointInside(const FVector& Near, float MaxDistance, FVector& OutPoint) const
{
	OutPoint = Near;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || !HasZone())
	{
		return false;
	}

	FNavLocation Found;
	for (int32 Try = 0; Try < 20; ++Try)
	{
		if (Nav->GetRandomReachablePointInRadius(Near, MaxDistance, Found) && IsInside(Found.Location))
		{
			OutPoint = Found.Location;
			return true;
		}
	}

	// The zone is a small part of that radius: pick inside the zone instead, and check the way there.
	const float Radius = UNomadsCampSettings::Get(this)->SiteRadius;
	const TArray<FIntPoint> Cells = Painted.GetCells().Array();
	for (int32 Try = 0; Try < 30; ++Try)
	{
		FVector Point;
		const bool bUseCell = !Cells.IsEmpty() && (Sites.IsEmpty() || FMath::RandBool());
		if (bUseCell)
		{
			Point = FNomadsPaintedArea::CellCentre(Cells[FMath::RandHelper(Cells.Num())]);
			Point.Z = Near.Z;
		}
		else
		{
			const ANomadsSite* Site = Sites[FMath::RandHelper(Sites.Num())];
			const FVector2D Offset = FMath::RandPointInCircle(Radius);
			Point = Site->GetActorLocation() + FVector(Offset.X, Offset.Y, 0.0f);
		}
		if (FVector::Dist2D(Near, Point) > MaxDistance || !Nav->ProjectPointToNavigation(Point, Found, FVector(100.0f, 100.0f, 500.0f))
			|| !IsInside(Found.Location))
		{
			continue;
		}
		const UNavigationPath* Path = Nav->FindPathToLocationSynchronously(GetWorld(), Near, Found.Location);
		if (Path && Path->IsValid() && !Path->IsPartial())
		{
			OutPoint = Found.Location;
			return true;
		}
	}
	return false;
}

void UNomadsCampsite::PaintZone(const FVector& Point, float Radius, bool bErase)
{
	const bool bChanged = bErase ? Painted.Erase(Point, Radius) : Painted.Paint(Point, Radius);
	if (bChanged)
	{
		ZoneChanged();
	}
}

void UNomadsCampsite::ZoneChanged()
{
	bEdgeOld = true;
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown)
	{
		return;
	}
	OnZoneChanged.Broadcast();
	UpdateRibbon();
}

// ---- The edge ----

void UNomadsCampsite::SetZoneShown(bool bShown)
{
	bZoneShown = bShown;
	UpdateRibbon();
}

static FVector ProjectCampPoint(const UWorld& World, const FVector& Point, bool bZoneEdge)
{
	// The lowest thing hit is the ground: rocks, fires, piles and the map's blocker boxes all stand on it.
	// (A trace by object type hits the blocker boxes too, and they belong to the same actor as the ground.)
	TArray<FHitResult> Hits;
	World.LineTraceMultiByObjectType(Hits, FVector(Point.X, Point.Y, 5000.0f), FVector(Point.X, Point.Y, -2000.0f),
		FCollisionObjectQueryParams(ECC_WorldStatic));
	if (Hits.IsEmpty())
	{
		return Point;
	}
	double Lowest = TNumericLimits<double>::Max();
	double Water = TNumericLimits<double>::Lowest();
	for (const FHitResult& Hit : Hits)
	{
		Lowest = FMath::Min(Lowest, Hit.Location.Z);
		// The edge crosses the pond's surface. A dropped heap of water is still a prop.
		if (bZoneEdge)
		{
			const ANomadsResource* Resource = Cast<ANomadsResource>(Hit.GetActor());
			if (Resource && Resource->GetResourceType() == ENomadsResourceType::Water
				&& !Resource->IsA<ANomadsLooseResource>() && Hit.GetComponent() == Resource->GetRootComponent())
			{
				Water = FMath::Max(Water, Hit.Location.Z);
			}
		}
	}
	return FVector(Point.X, Point.Y, FMath::Max(Lowest, Water) + 8.0);
}

FVector UNomadsCampsite::OnGround(const FVector& Point) const
{
	return ProjectCampPoint(*GetWorld(), Point, false);
}

void UNomadsCampsite::UpdateEdge() const
{
	if (!bEdgeOld)
	{
		return;
	}
	bEdgeOld = false;

	// Flat pieces first. Each runs with the zone on its left, so that neighbours chain end to start.
	TArray<TPair<FVector, FVector>> Pieces;
	const float Radius = UNomadsCampSettings::Get(this)->SiteRadius;
	const int32 Count = FMath::Max(12, FMath::CeilToInt(2.0f * PI * Radius / EdgeStep));
	for (const ANomadsSite* Site : Sites)
	{
		if (!IsValid(Site))
		{
			continue;
		}
		const FVector Centre = Site->GetActorLocation();
		auto At = [&](float Step, float R)
		{
			const float Angle = 2.0f * PI * Step / Count;
			return Centre + FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 0.0f);
		};
		for (int32 I = 0; I < Count; ++I)
		{
			// Not where another circle or painted ground goes on beyond this one.
			const FVector Outside = At(I + 0.5f, Radius + 5.0f);
			if (!Painted.Contains(Outside) && !IsInCircle(At(I + 0.5f, Radius), Radius - 1.0f, Site))
			{
				Pieces.Emplace(At(I, Radius), At(I + 1, Radius));
			}
		}
	}

	const float Cell = FNomadsPaintedArea::CellSize;
	const float Height = Sites.IsEmpty() ? 0.0f : Sites[0]->GetActorLocation().Z;
	for (const FIntPoint& C : Painted.GetCells())
	{
		const FVector Low(C.X * Cell, C.Y * Cell, Height);
		const FVector Corners[4] = { Low, Low + FVector(Cell, 0, 0), Low + FVector(Cell, Cell, 0), Low + FVector(0, Cell, 0) };
		const FIntPoint Neighbours[4] = { FIntPoint(0, -1), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0) };
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FVector A = Corners[Side], B = Corners[(Side + 1) % 4];
			if (!Painted.GetCells().Contains(C + Neighbours[Side]) && !IsInCircle((A + B) * 0.5f, Radius))
			{
				Pieces.Emplace(A, B);
			}
		}
	}

	// Put them in chains (the ribbon's texture runs along them) and lay them on the ground.
	auto Key = [](const FVector& P) { return FIntPoint(FMath::RoundToInt(P.X / 10.0f), FMath::RoundToInt(P.Y / 10.0f)); };
	TMultiMap<FIntPoint, int32> Starts;
	TSet<FIntPoint> Ends;
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		Starts.Add(Key(Pieces[I].Key), I);
		Ends.Add(Key(Pieces[I].Value));
	}
	TBitArray<> Used(false, Pieces.Num());
	Edge.Reset(Pieces.Num() * 2);
	auto Follow = [&](int32 I)
	{
		while (I != INDEX_NONE && !Used[I])
		{
			Used[I] = true;
			Edge.Add(ProjectCampPoint(*GetWorld(), Pieces[I].Key, true));
			Edge.Add(ProjectCampPoint(*GetWorld(), Pieces[I].Value, true));
			TArray<int32> Next;
			Starts.MultiFind(Key(Pieces[I].Value), Next);
			const int32* Free = Next.FindByPredicate([&](int32 N) { return !Used[N]; });
			I = Free ? *Free : INDEX_NONE;
		}
	};
	// Open chains from their beginning, then the closed loops.
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		if (!Ends.Contains(Key(Pieces[I].Key)))
		{
			Follow(I);
		}
	}
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		Follow(I);
	}
}

void UNomadsCampsite::GetZoneEdge(TArray<FVector>& OutLines) const
{
	UpdateEdge();
	OutLines = Edge;
}

void UNomadsCampsite::DrawZoneEdge(AHUD& HUD) const
{
	// With a material the ribbon shows instead.
	if (!bZoneShown || UNomadsCampSettings::Get(this)->ZoneEdgeMaterial)
	{
		return;
	}
	UpdateEdge();

	TArray<FVector> Screen;
	Screen.Reserve(Edge.Num());
	for (const FVector& Point : Edge)
	{
		Screen.Add(HUD.Project(Point, false));
	}
	// A dark line under a light one reads by day and by night. All dark first, so it never covers the light one.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const FLinearColor Color = Pass == 0 ? FLinearColor(0.0f, 0.0f, 0.0f, 0.6f) : FLinearColor(1.0f, 0.75f, 0.3f, 1.0f);
		for (int32 I = 0; I + 1 < Screen.Num(); I += 2)
		{
			// Z <= 0: behind the camera.
			if (Screen[I].Z > 0.0f && Screen[I + 1].Z > 0.0f)
			{
				HUD.DrawLine(Screen[I].X, Screen[I].Y, Screen[I + 1].X, Screen[I + 1].Y, Color, Pass == 0 ? 5.0f : 2.0f);
			}
		}
	}
}

void UNomadsCampsite::UpdateRibbon()
{
	UMaterialInterface* Material = UNomadsCampSettings::Get(this)->ZoneEdgeMaterial;
	const bool bShow = bZoneShown && Material;
	if (!Ribbon && bShow)
	{
		AActor* Holder = GetWorld()->SpawnActor<AActor>();
		if (!Holder)
		{
			return;
		}
		Ribbon = NewObject<UInstancedStaticMeshComponent>(Holder);
		Ribbon->SetStaticMesh(RibbonMesh);
		Ribbon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ribbon->SetCanEverAffectNavigation(false);
		Ribbon->SetCastShadow(false);
		// Per piece: where it starts along the edge and how long it is, in metres.
		Ribbon->NumCustomDataFloats = 2;
		Holder->SetRootComponent(Ribbon);
		Ribbon->RegisterComponent();
	}
	if (!Ribbon)
	{
		return;
	}
	Ribbon->SetVisibility(bShow);
	if (!bShow)
	{
		return;
	}
	Ribbon->SetMaterial(0, Material);
	Ribbon->ClearInstances();
	UpdateEdge();
	float Along = 0.0f;
	for (int32 I = 0; I + 1 < Edge.Num(); I += 2)
	{
		const FVector Way = Edge[I + 1] - Edge[I];
		const float Length = Way.Size();
		const FTransform Transform(Way.Rotation(), (Edge[I] + Edge[I + 1]) * 0.5f, FVector(Length / 100.0f, 0.25f, 1.0f));
		const int32 Index = Ribbon->AddInstance(Transform, true);
		Ribbon->SetCustomDataValue(Index, 0, Along / 100.0f);
		Ribbon->SetCustomDataValue(Index, 1, Length / 100.0f, true);
		Along += Length;
	}
}

// ---- Sites ----

void UNomadsCampsite::AddSite(ANomadsSite* Site)
{
	if (!IsValid(Site) || Sites.Contains(Site))
	{
		return;
	}
	Sites.Add(Site);
	OnSiteAdded.Broadcast(Site);
	ZoneChanged();
}

void UNomadsCampsite::ForgetSite(ANomadsSite* Site)
{
	if (Sites.Remove(Site) > 0)
	{
		ZoneChanged();
	}
}

void UNomadsCampsite::RemoveSite(ANomadsSite* Site)
{
	// Leaving the list first also stops a second call for the same site.
	if (!IsValid(Site) || Sites.Remove(Site) == 0)
	{
		return;
	}

	AActor* Finished = Site->GetFinishedActor();
	if (ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Finished))
	{
		// Every pile becomes a heap where it lay. Read the piles first: Withdraw destroys them.
		TArray<ANomadsResourcePile*> Piles;
		for (TActorIterator<ANomadsResourcePile> It(GetWorld()); It; ++It)
		{
			if (It->GetOwner() == Patch && It->GetAmount() > 0)
			{
				Piles.Add(*It);
			}
		}
		for (const ANomadsResourcePile* Pile : Piles)
		{
			const UStaticMeshComponent* Look = Pile->FindComponentByClass<UStaticMeshComponent>();
			SpawnLoose(Pile->GetResourceType(), Pile->GetAmount(), OnGround(Pile->GetActorLocation()) - FVector(0.0f, 0.0f, 8.0f),
				Look ? Look->GetStaticMesh() : nullptr, Pile->GetMeshScaleFor(Pile->GetAmount()));
		}
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			Patch->Withdraw(Type, Patch->GetStoredAmount(Type));
		}
	}
	if (Finished)
	{
		Finished->Destroy();
	}

	OnSiteRemoved.Broadcast(Site);
	Site->Destroy();
	ZoneChanged();
}

void UNomadsCampsite::NotifySiteFinished(ANomadsSite* Site)
{
	OnSiteFinished.Broadcast(Site);
}

TArray<ANomadsSite*> UNomadsCampsite::GetSites() const
{
	TArray<ANomadsSite*> Result;
	for (ANomadsSite* Site : Sites)
	{
		if (IsValid(Site))
		{
			Result.Add(Site);
		}
	}
	return Result;
}

ANomadsSite* UNomadsCampsite::FindNearestSite(const FVector& From, ENomadsSiteKind Kind, bool bFinished) const
{
	ANomadsSite* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (ANomadsSite* Site : Sites)
	{
		if (IsValid(Site) && Site->GetKind() == Kind && (!bFinished || Site->IsFinished()))
		{
			const float Distance = FVector::DistSquared(From, Site->GetActorLocation());
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Site;
			}
		}
	}
	return Best;
}

// ---- Loose resources ----

ANomadsResource* UNomadsCampsite::SpawnLoose(ENomadsResourceType Type, int32 Count, const FVector& Ground, UStaticMesh* PileLook, const FVector& PileScale)
{
	ANomadsLooseResource* Loose = GetWorld()->SpawnActorDeferred<ANomadsLooseResource>(ANomadsLooseResource::StaticClass(), FTransform(Ground), nullptr,
		nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Loose)
	{
		Loose->Init(Type, Count, UNomadsCampSettings::Get(this)->LooseMeshes.FindRef(Type), PileLook, PileScale);
		Loose->FinishSpawning(FTransform(Ground));
	}
	return Loose;
}

ANomadsResource* UNomadsCampsite::DropLoose(ENomadsResourceType Type, int32 Count, const FVector& Location)
{
	if (Count <= 0)
	{
		return nullptr;
	}
	// Each type has its own spot beside the asker, so that heaps don't lie in each other.
	const float Angle = 0.5f * PI * static_cast<int32>(Type);
	FVector Spot = Location + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * 80.0f;
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation OnNav;
	if (Nav && (Nav->ProjectPointToNavigation(Spot, OnNav, FVector(100.0f, 100.0f, 300.0f))
		|| Nav->ProjectPointToNavigation(Location, OnNav, FVector(200.0f, 200.0f, 300.0f))))
	{
		Spot = OnNav.Location;
	}
	const FVector Ground = OnGround(Spot) - FVector(0.0f, 0.0f, 8.0f);

	for (TActorIterator<ANomadsLooseResource> It(GetWorld()); It; ++It)
	{
		if (!It->IsActorBeingDestroyed() && It->GetResourceType() == Type && FVector::Dist2D(It->GetActorLocation(), Ground) < SameHeap)
		{
			It->AddUnits(Count);
			return *It;
		}
	}
	return SpawnLoose(Type, Count, Ground, nullptr, FVector::OneVector);
}

ANomadsResource* UNomadsCampsite::RestoreLoose(ENomadsResourceType Type, int32 Count, const FVector& Location, UStaticMesh* PileLook, const FVector& PileScale)
{
	return SpawnLoose(Type, Count, Location, PileLook, PileScale);
}

void UNomadsCampsite::ClearMap()
{
	const TArray<ANomadsSite*> Gone = GetSites();
	Sites.Reset();
	Painted.Clear();
	for (ANomadsSite* Site : Gone)
	{
		AActor* Built = Site->GetFinishedActor();
		if (Cast<ANomadsResourcePatch>(Built))
		{
			// A stockpile doesn't take its piles along.
			for (TActorIterator<ANomadsResourcePile> It(GetWorld()); It; ++It)
			{
				if (It->GetOwner() == Built)
				{
					It->Destroy();
				}
			}
		}
		if (Built)
		{
			Built->Destroy();
		}
		Site->Destroy();
	}
	for (TActorIterator<ANomadsLooseResource> It(GetWorld()); It; ++It)
	{
		It->Destroy();
	}
	ZoneChanged();
}

float UNomadsCampsite::GetPickUpSecondsPerUnit(const AActor* Resource) const
{
	return Cast<ANomadsLooseResource>(Resource) ? UNomadsCampSettings::Get(this)->PickUpSecondsPerUnit : 0.0f;
}

// ---- Cheats ----

ANomadsSite* UNomadsCampsite::CheatPlaceSite(ENomadsSiteKind Kind, const FVector& Location, bool bFinished)
{
	ANomadsSite* Site = ANomadsSite::Designate(this, Kind, Location);
	if (Site && bFinished)
	{
		Site->Finish();
		if (Kind == ENomadsSiteKind::Campfire && Site->GetFuel() <= 0.0f)
		{
			Site->SetFuel(1.0f);
		}
	}
	return Site;
}
