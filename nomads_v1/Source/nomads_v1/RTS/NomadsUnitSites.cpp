// A nomad and the campsite (MS4): building and feeding sites (T12, T13), packing (T8), living inside the zone (T6),
// evenings at the fire (T7, T9, T10). Notes: Notes/campsite-behaviour.md.
#include "NomadsUnit.h"
#include "AIController.h"
#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Campsite/NomadsSite.h"
#include "Components/CapsuleComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "EngineUtils.h"
#include "Log/NomadsActivityLogComponent.h"
#include "NavigationSystem.h"
#include "NomadsGameplayTags.h"
#include "NomadsResourcePatch.h"
#include "Search/NomadsSearchComponent.h"
#include "Survival/NomadsSurvivalComponent.h"

namespace
{
	/** A nomad that already carries what the site lacks is picked as if it stood this much closer (cm). */
	constexpr double CarrierBonus = 2000.0;
	/** ... and one that doesn't know where to get it as if it stood this much further away: only when nobody knows. */
	constexpr double UnknownPenalty = 1000000.0;

	/** Units of this type the site lacks that none of its nomads (Except left out) is getting or carrying. */
	int32 CountUnclaimed(const ANomadsSite* Site, ENomadsResourceType Type, const ANomadsUnit* Except)
	{
		int32 Left = Site->GetMissing(Type);
		if (Left > 0)
		{
			for (const ANomadsUnit* Unit : Site->GetNomads())
			{
				if (Unit != Except)
				{
					Left -= FMath::Max(Unit->GetSiteClaim(Type), Unit->GetCarriedAmount(Type));
				}
			}
		}
		return FMath::Max(0, Left);
	}
}

// --- Building and feeding sites -----------------------------------------------------------------------------------

const TCHAR* ANomadsUnit::GetSiteName(const ANomadsSite* Site)
{
	return Site && Site->GetKind() == ENomadsSiteKind::Stockpile ? TEXT("stockpile") : TEXT("campfire");
}

bool ANomadsUnit::JoinSite(ANomadsSite* Site, bool bByPlayer)
{
	if (!IsValid(Site) || bLeaving || (bByPlayer && RefuseOrderIfDown()))
	{
		return false;
	}
	if (SiteJob.Get() == Site)
	{
		bSiteJobByPlayer |= bByPlayer;
		return true;
	}
	if (!bByPlayer && !CanBePickedForSite(Site))
	{
		return false;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	if (bByPlayer)
	{
		ReleaseHold();
	}
	LeaveSite(); // one site at a time
	ClearGatherTarget(); // it replaces what the nomad chose for itself, and an earlier order
	bGatherJobOrdered = false;
	ClearMeetTarget();
	ClearDeliveryOrder();
	SiteJob = Site;
	bSiteJobByPlayer = bByPlayer;
	if (!bByPlayer)
	{
		return true; // the tree's "Should Build" takes it there
	}
	AddLogEntry(FString::Printf(TEXT("Ordered: %s the %s (%.0f m away)"), Site->IsFinished() ? TEXT("feed") : TEXT("build"), GetSiteName(Site),
		FVector::Dist2D(GetActorLocation(), Site->GetActorLocation()) / 100.0f));
	if (QueueIfMustRest(ENomadsOrderKind::Build, bWasAutonomous))
	{
		return true; // starts when rested to the order's rest target, or when the rescue is over
	}
	ActiveOrderKind = ENomadsOrderKind::None; // the job itself is what counts from here (GetActiveOrder)
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Build);
	}
	return true;
}

void ANomadsUnit::LeaveSite()
{
	if (SiteJob.IsExplicitlyNull())
	{
		return;
	}
	ANomadsSite* Site = SiteJob.Get();
	SiteJob = nullptr; // first: the site asks GetSite()
	bSiteJobByPlayer = false;
	bWorkingOnSite = false;
	ClearSiteClaim();
	if (bGatheringForSite)
	{
		ClearGatherTarget();
	}
	if (Search)
	{
		Search->ClearJobWant();
	}
	if (QueuedOrderKind == ENomadsOrderKind::Build)
	{
		QueuedOrderKind = ENomadsOrderKind::None; // the rest itself goes on
		UpdateStateLabel();
	}
	if (SuspendedOrderKind == ENomadsOrderKind::Build)
	{
		SuspendedOrderKind = ENomadsOrderKind::None;
	}
	if (Site)
	{
		Site->RemoveNomad(this);
	}
}

void ANomadsUnit::DelaySiteWork(float Seconds)
{
	SiteRetryTime = GetWorld() ? GetWorld()->GetTimeSeconds() + Seconds : 0.0f;
}

bool ANomadsUnit::CanBePickedForSite(const ANomadsSite* Site) const
{
	// Own choices give way. Not: the player's orders, a rescue, a life in danger, a needed rest, a bored nomad.
	return Site && GetWorld() && !IsDown() && !bHeldStill && !bLeaving && GetRunningBrain()
		&& SiteJob.Get() == nullptr && GetActiveOrder() == ENomadsOrderKind::None && QueuedOrderKind == ENomadsOrderKind::None
		&& SuspendedOrderKind == ENomadsOrderKind::None && UnitState != NomadsTags::Unit_State_Rescuing
		&& !bExhausted && !IsTired() && !(bRestFromExhaustion && UnitState == NomadsTags::Unit_State_Resting)
		&& !(Survival && Survival->IsUrgent()) && !IsBoredPause() && !bBoredDelivery
		&& GetWorld()->GetTimeSeconds() >= SiteRetryTime;
}

void ANomadsUnit::PickNomadsForSite(ANomadsSite* Site)
{
	if (!IsValid(Site) || !Site->GetWorld())
	{
		return;
	}
	// A finished fire only needs one nomad to bring its wood.
	int32 Free = (Site->IsFinished() ? FMath::Min(1, Site->GetMaxNomads()) : Site->GetMaxNomads()) - Site->GetNomadCount();
	if (Free <= 0)
	{
		return;
	}
	int32 Missing = 0;
	int32 Unclaimed = 0;
	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		Missing += Site->GetMissing(Type);
		Unclaimed += CountUnclaimed(Site, Type, nullptr);
	}
	if (Missing > 0)
	{
		Free = FMath::Min(Free, Unclaimed); // no more nomads than there are things left to get
	}
	else if (Site->IsFinished())
	{
		Free = 0;
	}
	if (Free <= 0)
	{
		return;
	}

	// What still has to be found: types nobody is getting and no stockpile holds.
	TArray<ENomadsResourceType, TInlineAllocator<4>> ToFind;
	bool bInStock = false;
	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		if (Missing > 0 && CountUnclaimed(Site, Type, nullptr) > 0)
		{
			bool bHere = false;
			for (TActorIterator<ANomadsResourcePatch> It(Site->GetWorld()); It && !bHere; ++It)
			{
				bHere = It->GetStoredAmount(Type) > 0;
			}
			bInStock |= bHere;
			if (!bHere)
			{
				ToFind.Add(Type);
			}
		}
	}

	TArray<TPair<double, ANomadsUnit*>> Candidates;
	for (TActorIterator<ANomadsUnit> It(Site->GetWorld()); It; ++It)
	{
		if (!It->CanBePickedForSite(Site))
		{
			continue;
		}
		double Distance = FVector::Dist2D(It->GetActorLocation(), Site->GetActorLocation());
		bool bCarries = false;
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			if (Site->GetMissing(Type) > 0 && It->GetCarriedAmount(Type) > 0)
			{
				Distance -= CarrierBonus;
				bCarries = true;
				break;
			}
		}
		if (!bCarries && !bInStock && ToFind.Num() > 0
			&& !ToFind.ContainsByPredicate([&It](ENomadsResourceType Type) { return It->FindForSite(Type) != nullptr; }))
		{
			Distance += UnknownPenalty;
		}
		Candidates.Emplace(Distance, *It);
	}
	Candidates.Sort([](const TPair<double, ANomadsUnit*>& A, const TPair<double, ANomadsUnit*>& B) { return A.Key < B.Key; });
	for (const TPair<double, ANomadsUnit*>& Candidate : Candidates)
	{
		if (Site->AddNomad(Candidate.Value, false) && --Free <= 0)
		{
			break;
		}
	}
}

bool ANomadsUnit::ShouldBuild() const
{
	// Every tick for every nomad (the tree's "Should Build"). False while its own steps run, else the state would restart.
	if (!SiteJob.IsValid() || IsDown() || bHeldStill || bLeaving || bExhausted || SuspendedOrderKind != ENomadsOrderKind::None
		|| GetActiveOrder() != ENomadsOrderKind::Build)
	{
		return false;
	}
	if (UnitState == NomadsTags::Unit_State_Gathering)
	{
		return !(bGatheringForSite && HasGatherTarget());
	}
	return UnitState != NomadsTags::Unit_State_Building && UnitState != NomadsTags::Unit_State_Searching
		&& UnitState != NomadsTags::Unit_State_Consuming && UnitState != NomadsTags::Unit_State_Rescuing
		&& !(UnitState == NomadsTags::Unit_State_Resting && bRestFromExhaustion); // a rest from 0 % runs to its end
}

int32 ANomadsUnit::GetUnclaimedForSite(const ANomadsSite* Site, ENomadsResourceType Type) const
{
	return IsValid(Site) ? CountUnclaimed(Site, Type, this) : 0;
}

bool ANomadsUnit::IsGatheringForSite() const
{
	return bGatheringForSite && SiteJob.IsValid();
}

bool ANomadsUnit::IsSiteNeedCovered() const
{
	const ANomadsResource* Resource = GatherTarget.Get();
	if (!IsGatheringForSite() || !Resource)
	{
		return false;
	}
	const ENomadsResourceType Type = Resource->GetResourceType();
	return GetCarriedAmount(Type) >= GetUnclaimedForSite(SiteJob.Get(), Type);
}

ANomadsResource* ANomadsUnit::FindForSite(ENomadsResourceType Type) const
{
	if (!Search || !GetWorld())
	{
		return nullptr;
	}
	const ANomadsResource* Failed = GetWorld()->GetTimeSeconds() < NoRoomUntil ? NoRoomResource.Get() : nullptr;
	ANomadsResource* Found = Search->FindKnown(Type, ENomadsSearchArea::InsideZone, Failed);
	return Found ? Found : Search->FindKnown(Type, ENomadsSearchArea::Anywhere, Failed);
}

ANomadsSite* ANomadsUnit::FindSiteForBag() const
{
	const UNomadsCampsite* Camp = GetCarriedTotal() > 0 ? UNomadsCampsite::Get(this) : nullptr;
	if (!Camp)
	{
		return nullptr;
	}
	ANomadsSite* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (ANomadsSite* Site : Camp->GetSites())
	{
		if (!IsValid(Site))
		{
			continue;
		}
		const double Distance = FVector::Dist2D(GetActorLocation(), Site->GetActorLocation());
		if (Distance >= BestDistance)
		{
			continue;
		}
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			if (GetCarriedAmount(Type) > 0 && GetUnclaimedForSite(Site, Type) > 0)
			{
				Best = Site;
				BestDistance = Distance;
				break;
			}
		}
	}
	return Best;
}

const AActor* ANomadsUnit::ChooseDropOffTarget() const
{
	if (!bDeliveryOrdered)
	{
		if (const ANomadsSite* Site = FindSiteForBag())
		{
			return Site;
		}
	}
	return ChooseDropOffPatch();
}

int32 ANomadsUnit::DropOffAtSite(ANomadsSite* Site)
{
	if (!IsValid(Site))
	{
		return 0;
	}
	int32 Dropped = 0;
	FString Delivered; // "1 Rock, 2 Wood"
	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		const int32 Held = GetCarriedAmount(Type);
		const int32 Taken = Held > 0 ? Site->Deliver(Type, Held) : 0;
		if (Taken > 0)
		{
			AddCarried(Type, -Taken);
			Dropped += Taken;
			Delivered += FString::Printf(TEXT("%s%d %s"), Delivered.IsEmpty() ? TEXT("") : TEXT(", "), Taken, *ANomadsResource::GetResourceTypeName(Type));
		}
	}
	if (Dropped > 0)
	{
		LogAction(UnitState, FString::Printf(TEXT("Brought %s to the %s"), *Delivered, GetSiteName(Site)), TEXT(""), true);
		if (ActivityLog)
		{
			ActivityLog->CloseLine(UnitState); // stays, whatever comes next
		}
		FaceTowards(Site->GetActorLocation());
		PlayAction(DropOffAnimation, false);
	}
	return Dropped;
}

bool ANomadsUnit::IsInSiteReach(const ANomadsSite* Site) const
{
	return IsValid(Site) && FVector::Dist2D(GetActorLocation(), Site->GetActorLocation())
		<= Site->GetFootprintRadius() + GetCapsuleComponent()->GetScaledCapsuleRadius() + GatherReach;
}

FAIRequestID ANomadsUnit::StartMoveToSite(const ANomadsSite* Site, float StandGap)
{
	const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!IsValid(Site) || !NavSys)
	{
		return FAIRequestID::InvalidRequest;
	}
	ClearStandPoint();
	const FVector Centre = Site->GetActorLocation();
	const float UnitRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const float Ring = Site->GetFootprintRadius() + UnitRadius + StandGap;

	// Places others have claimed at this site, so that the builders stand around it, not on one heap.
	TArray<FVector> Taken;
	for (const ANomadsUnit* Other : Site->GetNomads())
	{
		FVector Claimed;
		if (Other != this && Other->GetStandPoint(Claimed))
		{
			Taken.Add(Claimed);
		}
	}

	const FVector Out = (GetActorLocation() - Centre).GetSafeNormal2D();
	const float FirstAngle = Out.IsNearlyZero() ? 0.0f : FMath::Atan2(Out.Y, Out.X); // the first place is straight ahead
	const int32 NumSpots = FMath::Clamp(FMath::RoundToInt(2.0f * PI * Ring / (UnitRadius * 2.5f)), 6, 24);
	FVector Best = FVector::ZeroVector;
	double BestScore = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < NumSpots; ++Index)
	{
		const float Angle = FirstAngle + 2.0f * PI * Index / NumSpots;
		FNavLocation Spot;
		if (!NavSys->ProjectPointToNavigation(Centre + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * Ring, Spot, FVector(50.0f, 50.0f, 200.0f)))
		{
			continue;
		}
		double Score = FVector::Dist2D(GetActorLocation(), Spot.Location);
		for (const FVector& Other : Taken)
		{
			if (FVector::Dist2D(Other, Spot.Location) < UnitRadius * 2.2f)
			{
				Score += 100000.0; // only when every place is taken
				break;
			}
		}
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Spot.Location;
		}
	}
	if (BestScore == TNumericLimits<double>::Max())
	{
		return FAIRequestID::InvalidRequest;
	}
	SetStandPoint(Best);
	return StartMove(Best);
}

FAIRequestID ANomadsUnit::StartMoveToPatch(const ANomadsResourcePatch* Patch, float AimFraction)
{
	const FVector Centre = Patch->GetActorLocation();
	FVector Dir = (GetActorLocation() - Centre).GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		Dir = FVector::ForwardVector;
	}
	FVector Aim = Centre + Dir * Patch->GetRadius() * AimFraction;
	if (const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation NavPoint;
		if (NavSys->ProjectPointToNavigation(Aim, NavPoint, FVector(100.0f, 100.0f, 200.0f)))
		{
			Aim = NavPoint.Location;
		}
	}
	return StartMove(Aim);
}

float ANomadsUnit::GetSecondsPerUnitOf(const ANomadsResource* Resource) const
{
	const UNomadsCampsite* Camp = UNomadsCampsite::Get(this);
	const float PickUp = Camp && Resource ? Camp->GetPickUpSecondsPerUnit(Resource) : 0.0f;
	return PickUp > 0.0f ? PickUp : GetGatherSecondsPerUnit();
}

// --- Packing at several stockpiles (T8) ---------------------------------------------------------------------------

void ANomadsUnit::NotePackedAt(const ANomadsResourcePatch* Patch)
{
	PackedAt.AddUnique(Patch);
}

bool ANomadsUnit::HasPackedAt(const ANomadsResourcePatch* Patch) const
{
	return PackedAt.Contains(Patch);
}

// --- Living inside the zone ---------------------------------------------------------------------------------------

bool ANomadsUnit::MustStayInZone() const { return false; }
bool ANomadsUnit::MayChooseTarget(const AActor* Target) const { return true; }
bool ANomadsUnit::ShouldReturnToZone() const { return false; }
void ANomadsUnit::BeginZoneWalk() {}
void ANomadsUnit::EndZoneWalk() {}

// --- At the campfire ----------------------------------------------------------------------------------------------

bool ANomadsUnit::ShouldGoToFire() const { return false; }
bool ANomadsUnit::ClaimFirePlace(FVector& OutPlace, FVector& OutFire) { return false; }
bool ANomadsUnit::WantsToSleep() const { return false; }
