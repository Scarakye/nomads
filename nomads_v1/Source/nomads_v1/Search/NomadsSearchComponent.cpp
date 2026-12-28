#include "Search/NomadsSearchComponent.h"

#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Discovery/NomadsDiscovery.h"
#include "EngineUtils.h"
#include "Environment/NomadsTimeWeather.h"
#include "Memory/NomadsMemoryComponent.h"
#include "AI/NomadsGameplayTags.h"
#include "NavigationData.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NomadsResource.h"
#include "NomadsUnit.h"
#include "nomads_v1.h"
#include "Survival/NomadsSurvivalComponent.h"

UNomadsSearchComponent::UNomadsSearchComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;
}

float UNomadsSearchComponent::GetCellSize() const
{
	return UNomadsCampSettings::Get(this)->ExploreCellSize;
}

float UNomadsSearchComponent::GetMaxSearchSeconds() const
{
	return UNomadsCampSettings::Get(this)->SearchGiveUpSeconds;
}

FIntPoint UNomadsSearchComponent::ToCell(const FVector& Point) const
{
	const float Size = GetCellSize();
	return FIntPoint(FMath::FloorToInt32(Point.X / Size), FMath::FloorToInt32(Point.Y / Size));
}

void UNomadsSearchComponent::ForgetGround()
{
	SeenCells.Reset();
	NoWayCells.Reset();
	GivenUp.Reset();
}

ANomadsResource* UNomadsSearchComponent::FindKnown(ENomadsResourceType Type, ENomadsSearchArea Area, const AActor* Except) const
{
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	const UNomadsCampsite* Zone = UNomadsCampsite::Get(this);
	if (!Unit)
	{
		return nullptr;
	}
	const FVector Here = Unit->GetActorLocation();
	ANomadsResource* Best = nullptr;
	double BestDistSq = TNumericLimits<double>::Max();
	for (TActorIterator<ANomadsResource> It(GetWorld()); It; ++It)
	{
		if (!IsValid(*It) || *It == Except || It->GetResourceType() != Type || It->IsDepleted() || It->IsWorkSite()
			|| !Unit->GetMemory()->Remembers(*It))
		{
			continue;
		}
		if (Area != ENomadsSearchArea::Anywhere && Zone
			&& Zone->IsActorInside(*It) != (Area == ENomadsSearchArea::InsideZone))
		{
			continue;
		}
		const double DistSq = FVector::DistSquared2D(Here, It->GetClosestPointTo(Here));
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			Best = *It;
		}
	}
	return Best;
}

bool UNomadsSearchComponent::IsBlocked(ENomadsResourceType Type) const
{
	const FGiveUp* Given = GivenUp.Find(Type);
	if (!Given || GetWorld()->GetTimeSeconds() >= Given->Until)
	{
		return false;
	}
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	const UNomadsSurvivalComponent* Survival = Unit ? Unit->GetSurvival() : nullptr;
	return !(Given->bZoneOnly && Survival && Survival->GetNeedAmount(Type) >= Survival->GetUrgentThreshold());
}

bool UNomadsSearchComponent::GetNeedWanted(ENomadsResourceType& OutType) const
{
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	const UNomadsSurvivalComponent* Survival = Unit ? Unit->GetSurvival() : nullptr;
	if (!Survival || Unit->IsDown())
	{
		return false;
	}
	ENomadsResourceType Order[2] = { ENomadsResourceType::Water, ENomadsResourceType::Plants };
	if (Survival->GetNeedAmount(Order[1]) > Survival->GetNeedAmount(Order[0]))
	{
		Swap(Order[0], Order[1]);
	}
	const ANomadsTimeWeather* Sky = nullptr;
	for (TActorIterator<ANomadsTimeWeather> It(GetWorld()); It; ++It)
	{
		Sky = *It;
		break;
	}
	for (const ENomadsResourceType Type : Order)
	{
		const bool bUrgent = Survival->GetNeedAmount(Type) >= Survival->GetUrgentThreshold();
		// Not urgent: not on a player's order (a build order is fine) and not in the dark.
		const bool bMayNow = bUrgent || (!(Sky && Sky->IsDark())
			&& (Unit->GetActiveOrder() == ENomadsOrderKind::None || Unit->GetActiveOrder() == ENomadsOrderKind::Build));
		if (Survival->IsNeedy(Type) && bMayNow && !IsBlocked(Type) && !Survival->HasKnownSource(Type))
		{
			OutType = Type;
			return true;
		}
	}
	return false;
}

bool UNomadsSearchComponent::GetWanted(ENomadsResourceType& OutType) const
{
	if (GetNeedWanted(OutType))
	{
		return true;
	}
	if (JobWant.IsSet() && !IsBlocked(JobWant.GetValue()) && !FindKnown(JobWant.GetValue()))
	{
		OutType = JobWant.GetValue();
		return true;
	}
	return false;
}

bool UNomadsSearchComponent::ShouldSearch() const
{
	// Asked every tick by the tree. A rest, a meal, a rescue and packing come first; a running search is not restarted.
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	ENomadsResourceType Type;
	if (!Unit || bSearching || Unit->IsDown() || Unit->IsLeaving()
		|| Unit->GetUnitState() == NomadsTags::Unit_State_Resting
		|| Unit->GetUnitState() == NomadsTags::Unit_State_Consuming
		|| Unit->GetUnitState() == NomadsTags::Unit_State_Rescuing)
	{
		return false;
	}
	return GetWanted(Type);
}

void UNomadsSearchComponent::BeginSearch()
{
	bSearching = true;
	bZoneOnly = false;
	NoWayCells.Reset(); // the nomad stands somewhere else now: try them again
	if (GetWanted(SearchingFor))
	{
		if (const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner()))
		{
			Unit->AddLogEntry(TEXT("Searching for ") + ANomadsResource::GetResourceTypeName(SearchingFor));
		}
	}
}

void UNomadsSearchComponent::EndSearch(bool bGaveUp)
{
	bSearching = false;
	if (!bGaveUp)
	{
		return;
	}
	FGiveUp& Given = GivenUp.FindOrAdd(SearchingFor);
	Given.Until = GetWorld()->GetTimeSeconds() + UNomadsCampSettings::Get(this)->SearchRetrySeconds;
	Given.bZoneOnly = bZoneOnly;
	if (const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner()))
	{
		Unit->AddLogEntry(FString::Printf(TEXT("Found no %s%s: gives up for now"),
			*ANomadsResource::GetResourceTypeName(SearchingFor), bZoneOnly ? TEXT(" in the campsite") : TEXT("")));
	}
}

bool UNomadsSearchComponent::GetExploreGoal(FVector& OutGoal)
{
	ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const ANavigationData* NavData = NavSys ? NavSys->GetDefaultNavDataInstance() : nullptr;
	if (!Unit || !NavData)
	{
		return false;
	}

	// A need that is not urgent yet keeps the search inside the campsite zone (MS4 T6). A job or a rescue may leave it.
	const UNomadsCampsite* Zone = UNomadsCampsite::Get(this);
	const UNomadsSurvivalComponent* Survival = Unit->GetSurvival();
	const bool bForOthers = JobWant.IsSet() || Unit->GetUnitState() == NomadsTags::Unit_State_Rescuing;
	ENomadsResourceType Need;
	bZoneOnly = !bForOthers && Zone && Zone->HasZone() && Survival && GetNeedWanted(Need)
		&& Survival->GetNeedAmount(Need) < Survival->GetUrgentThreshold();

	const FBox Map = NavData->GetBounds();
	const float Size = GetCellSize();
	const FVector Here = Unit->GetActorLocation();
	const FVector2D Forward(Unit->GetActorForwardVector().GetSafeNormal2D());
	const FIntPoint Low = ToCell(Map.Min);
	const FIntPoint High = ToCell(Map.Max);
	const FVector Extent(Size * 0.5f, Size * 0.5f, Map.GetExtent().Z + 100.0f);

	// Every unseen cell of the map, best first: near, and "ahead" counts as nearer.
	TArray<TPair<double, FVector>> Open; // score, middle of the cell
	for (int32 X = Low.X; X <= High.X; ++X)
	{
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (SeenCells.Contains(Cell) || NoWayCells.Contains(Cell))
			{
				continue;
			}
			const FVector Middle((X + 0.5f) * Size, (Y + 0.5f) * Size, Map.GetCenter().Z);
			const FVector2D Way = FVector2D(Middle - Here);
			const double Ahead = FVector2D::DotProduct(Way.GetSafeNormal(), Forward); // 1 ahead, -1 behind
			Open.Emplace(Way.Size() * (1.5 - 0.5 * Ahead), Middle);
		}
	}
	Open.Sort([](const TPair<double, FVector>& A, const TPair<double, FVector>& B) { return A.Key < B.Key; });

	int32 Tries = 8; // path checks are the expensive part: this many per call
	for (const TPair<double, FVector>& Candidate : Open)
	{
		FNavLocation OnNav;
		if (!NavSys->ProjectPointToNavigation(Candidate.Value, OnNav, Extent))
		{
			NoWayCells.Add(ToCell(Candidate.Value)); // water, a cliff: nothing to walk to
			continue;
		}
		// Projection at a cell edge may land in a neighbour. Both tasks immediately
		// ask again for an already seen goal, so skip only this destination.
		if (HasSeen(OnNav.Location) || (bZoneOnly && !Zone->IsInside(OnNav.Location)))
		{
			continue;
		}
		if (Tries-- == 0)
		{
			// Not "nothing left": the rest is for the next call. The nomad's own spot counts as arrived, so the caller asks again.
			OutGoal = Here;
			return true;
		}
		const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this, Here, OnNav.Location, Unit);
		if (Path && Path->IsValid() && !Path->IsPartial())
		{
			OutGoal = OnNav.Location;
			return true;
		}
		NoWayCells.Add(ToCell(Candidate.Value)); // no way there from here
	}
	UE_LOG(LogNomads, Log, TEXT("%s: nothing left to explore (%d cells without a way)"), *Unit->GetName(), NoWayCells.Num());
	return false;
}

void UNomadsSearchComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	if (!Unit || Unit->IsDown())
	{
		return;
	}
	// Ticks off the ground inside the nomad's sight (the same radius the fog of war uses).
	const ANomadsDiscovery* Fog = ANomadsDiscovery::Get(this);
	const float Radius = Fog ? Fog->GetVisionRadius(Unit) : 1500.0f;
	const float Size = GetCellSize();
	const FVector Here = Unit->GetActorLocation();
	const FIntPoint Home = ToCell(Here);
	const int32 Reach = FMath::CeilToInt32(Radius / Size);
	SeenCells.Add(Home);
	for (int32 X = Home.X - Reach; X <= Home.X + Reach; ++X)
	{
		for (int32 Y = Home.Y - Reach; Y <= Home.Y + Reach; ++Y)
		{
			const FVector2D Middle((X + 0.5f) * Size, (Y + 0.5f) * Size);
			if (FVector2D::DistSquared(Middle, FVector2D(Here)) <= FMath::Square(Radius))
			{
				SeenCells.Add(FIntPoint(X, Y));
			}
		}
	}
}
