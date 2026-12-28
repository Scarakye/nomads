#include "NomadsUnitStateTreeNodes.h"
#include "nomads_v1.h"
#include "AIController.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NomadsGameplayTags.h"
#include "NomadsUnit.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "Survival/NomadsSurvivalComponent.h"
#include "Log/NomadsActivityLogComponent.h"
#include "Components/CapsuleComponent.h"
#include "StateTreeExecutionContext.h"
#include "EngineUtils.h"
#include "World/NomadsJourneySubsystem.h"
#include "Campsite/NomadsCampsite.h"
#include "Campsite/NomadsSite.h"
#include "Search/NomadsSearchComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NomadsUnitStateTreeNodes)

namespace
{
	/** The unit the AI controller is driving, or null. */
	ANomadsUnit* GetUnit(const AAIController* AIController)
	{
		return AIController ? Cast<ANomadsUnit>(AIController->GetPawn()) : nullptr;
	}

	/** Shared by the move tasks: Running while the move goes on, then Succeeded/Failed. */
	EStateTreeRunStatus MoveStatus(const ANomadsUnit* Unit, FAIRequestID MoveId)
	{
		if (!Unit)
		{
			return EStateTreeRunStatus::Failed;
		}
		bool bSucceeded = false;
		if (Unit->HasMoveFinished(MoveId, bSucceeded))
		{
			return bSucceeded ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
		}
		return EStateTreeRunStatus::Running;
	}

	/** Shared by the move tasks: if the state ends early (e.g. new order, got tired), stop walking. */
	void StopIfStillMoving(ANomadsUnit* Unit, FAIRequestID MoveId)
	{
		bool bSucceeded = false;
		if (Unit && MoveId.IsValid() && !Unit->HasMoveFinished(MoveId, bSucceeded))
		{
			Unit->StopMove();
		}
	}
}

// --- Unit: Set State ----------------------------------------------------------------------------------------------

FNomadsSetUnitStateTask::FNomadsSetUnitStateTask()
{
	// Does its work once on enter; no need to tick.
	bShouldCallTick = false;
}

EStateTreeRunStatus FNomadsSetUnitStateTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (Unit && Data.StateTag.IsValid()) // an unset tag changes nothing (ST_Nomad "Rescuing": see the Rescue task)
	{
		Unit->SetUnitState(Data.StateTag);
	}
	// Keep running: the state's other tasks and transitions decide when it ends.
	return EStateTreeRunStatus::Running;
}

// --- Unit: Move To Order ------------------------------------------------------------------------------------------

EStateTreeRunStatus FNomadsMoveToOrderTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	Data.bRetriedEarlyArrival = false;
	Data.MoveId = Unit->StartMove(Unit->GetOrderGoal());
	return Data.MoveId.IsValid() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FNomadsMoveToOrderTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (Unit && Unit->GetsBoredOfAction(DeltaTime))
	{
		return EStateTreeRunStatus::Succeeded; // ExitState stops the walk
	}
	const EStateTreeRunStatus Status = MoveStatus(Unit, Data.MoveId);
	// A crowd detour can look like overshooting the goal. Retry once if we are still
	// more than a body length away and the destination itself is reachable.
	if (Status == EStateTreeRunStatus::Succeeded && !Data.bRetriedEarlyArrival)
	{
		const FVector Here = Unit->GetActorLocation();
		const FVector Goal = Unit->GetOrderGoal();
		constexpr double EarlyArrivalToleranceInRadii = 2.0;
		if (FVector::Dist2D(Here, Goal) > EarlyArrivalToleranceInRadii * Unit->GetCapsuleComponent()->GetScaledCapsuleRadius())
		{
			const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(Unit, Here, Goal, Unit);
			if (Path && Path->IsValid() && !Path->IsPartial())
			{
				Data.bRetriedEarlyArrival = true;
				Data.MoveId = Unit->StartMove(Goal);
				return Data.MoveId.IsValid() ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
			}
		}
	}
	return Status;
}

void FNomadsMoveToOrderTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	StopIfStillMoving(GetUnit(Data.AIController), Data.MoveId);
}

// --- Unit: Wander -------------------------------------------------------------------------------------------------

namespace
{
	/** May a strolling nomad take a resource it sees as its job? Not with a full bag, not while bored,
	 *  not while a job is paused by the night (that one is kept), and not while it still has to walk into the light:
	 *  taking work there ended the walk before it began, every frame, and the nomad stood at the rim (QA T5 round 1). */
	bool MayPickUpWork(const ANomadsUnit* Unit)
	{
		return !Unit->IsCarryFull() && !Unit->IsBoredPause() && !(Unit->HasGatherTarget() && !Unit->CanDoGatherJob())
			&& !(Unit->MustStayInLight() && !Unit->IsTargetLit(Unit))
			&& !(Unit->MustStayInZone() && Unit->IsOutsideZone()); // the same with the walk back into the campsite (MS4 T6)
	}
}

EStateTreeRunStatus FNomadsWanderTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	const UNavigationSystemV1* NavSys = Unit ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(Unit->GetWorld()) : nullptr;
	if (!NavSys)
	{
		return EStateTreeRunStatus::Failed;
	}

	// A job outside the zone is over with the order that led there (MS4 T6). Kept, it would block every new one.
	if (Unit->HasGatherTarget() && !Unit->MayChooseTarget(Unit->GetGatherTarget()))
	{
		Unit->ClearGatherTarget();
	}

	// Already standing near a resource? Take it as the job straight away.
	if (Data.bLookForResources && MayPickUpWork(Unit))
	{
		if (ANomadsResource* Seen = Unit->FindNearestResource(Unit->GetResourceSightRadius()))
		{
			Unit->SetGatherTarget(Seen);
			return EStateTreeRunStatus::Succeeded;
		}
	}

	// The NavMesh gives a random point within MaxRadius. Try a few times to get one at least MinRadius away,
	// so wandering looks like walking somewhere, not shuffling on the spot.
	const FVector Origin = Unit->GetActorLocation();
	const float MaxRadius = FMath::Max(Data.MaxRadius, Data.MinRadius);
	bool bFound = false;
	FNavLocation Point;
	FVector Light;
	float LightRadius = 0.0f;
	if (Unit->MustStayInLight() && Unit->FindLightToGoTo(Light, LightRadius))
	{
		// Night: stroll inside the nearest light; from outside, walk to it.
		bFound = NavSys->GetRandomPointInNavigableRadius(Light, LightRadius * Unit->GetLightRoamFraction(), Point);
		if (bFound && FVector::Dist2D(Origin, Light) > LightRadius)
		{
			Unit->BeginLightWalk();
			if (!Unit->HasNoWayToLight()) // already said tonight, and it could not get there
			{
				Unit->LogAction(NomadsTags::Unit_State_Wandering, FString::Printf(TEXT("Getting dark: heading to the light (%.0f m)"), FVector::Dist2D(Origin, Light) / 100.0f), TEXT(" for"));
			}
		}
	}
	else if (Unit->MustStayInZone())
	{
		// Life inside the campsite zone (MS4 T6): stroll in it; from outside, walk back in where it is nearest.
		const UNomadsCampsite* Camp = UNomadsCampsite::Get(Unit);
		const bool bOutside = Unit->IsOutsideZone();
		if (bOutside)
		{
			// Two metres past the edge if that is still inside, else it would stop right on the line.
			FVector Goal = Camp->GetClosestPointInside(Origin);
			const FVector Deeper = Goal + (Goal - Origin).GetSafeNormal2D() * 200.0;
			Goal = Camp->IsInside(Deeper) ? Deeper : Goal;
			if (NavSys->ProjectPointToNavigation(Goal, Point, FVector(100.0, 100.0, 1000.0)) && Camp->IsInside(Point.Location))
			{
				const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(Unit, Origin, Point.Location, Unit);
				bFound = Path && Path->IsValid() && !Path->IsPartial();
			}
		}
		for (int32 Try = 0; Try < 5 && !bFound; ++Try)
		{
			FVector Candidate;
			if (!Camp->FindRandomPointInside(Origin, MaxRadius, Candidate))
			{
				break;
			}
			Point.Location = Candidate;
			bFound = bOutside || Try == 4 || FVector::Dist2D(Origin, Candidate) >= Data.MinRadius;
		}
		if (bFound)
		{
			Unit->BeginZoneWalk(); // also for a stroll: a way from one part of the zone to another may lead outside
			if (bOutside)
			{
				Unit->LogAction(NomadsTags::Unit_State_Wandering, FString::Printf(TEXT("Walking back to the campsite (%.0f m)"),
					FVector::Dist2D(Origin, Point.Location) / 100.0f), TEXT(" for"));
			}
		}
		else if (bOutside)
		{
			Unit->BeginZoneWalk(); // no way in: ExitState starts the pause before the next try
		}
	}
	else
	{
		for (int32 Try = 0; Try < 5; ++Try)
		{
			FNavLocation Candidate;
			if (NavSys->GetRandomReachablePointInRadius(Origin, MaxRadius, Candidate))
			{
				Point = Candidate;
				bFound = true;
				if (FVector::Dist2D(Origin, Candidate.Location) >= Data.MinRadius)
				{
					break;
				}
			}
		}
	}
	if (!bFound)
	{
		return EStateTreeRunStatus::Failed;
	}

	Data.WanderPoint = Point.Location;
	Data.MoveId = Unit->StartMove(Point.Location);
	if (Data.MoveId.IsValid())
	{
		return EStateTreeRunStatus::Running;
	}
	Unit->NoteLightWalkEnded();
	return EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FNomadsWanderTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);

	// "Comes across a resource": anything within sight while strolling becomes the gather job.
	if (Unit && Data.bLookForResources && MayPickUpWork(Unit))
	{
		if (ANomadsResource* Seen = Unit->FindNearestResource(Unit->GetResourceSightRadius()))
		{
			Unit->SetGatherTarget(Seen);
			return EStateTreeRunStatus::Succeeded; // ExitState stops the stroll
		}
	}
	const EStateTreeRunStatus Status = MoveStatus(Unit, Data.MoveId);
	if (Unit && Status != EStateTreeRunStatus::Running)
	{
		Unit->NoteLightWalkEnded();
	}
	return Status;
}

void FNomadsWanderTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	StopIfStillMoving(Unit, Data.MoveId);
	if (Unit)
	{
		Unit->EndZoneWalk();
		Unit->EndLightWalk();
	}
}

// --- Unit: Rest ---------------------------------------------------------------------------------------------------

EStateTreeRunStatus FNomadsRestTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	Unit->StopMove();

	// Resting by its own choice (not exhausted): it may sit down near someone, or look for more space first.
	Data.Companion = nullptr;
	Unit->SetWalkingToRest(false);
	FVector Spot;
	if (Unit->GetActiveOrder() != ENomadsOrderKind::None || Unit->GetQueuedOrder() != ENomadsOrderKind::None || Unit->IsExhausted())
	{
		return EStateTreeRunStatus::Running;
	}
	if (ANomadsUnit* Companion = Unit->PickRestCompanion(Spot))
	{
		Data.Companion = Companion;
		Data.MoveId = Unit->StartMove(Spot);
		Unit->AddLogEntry(FString::Printf(TEXT("Resting near %s (%.0f m away)"), *Companion->GetNomadName().ToString(),
			FVector::Dist2D(Unit->GetActorLocation(), Companion->GetActorLocation()) / 100.0f));
		if (!Data.MoveId.IsValid())
		{
			Unit->FaceTowards(Companion->GetActorLocation()); // can't get closer: from here then
		}
	}
	else if (Unit->PickSpaceSpot(Spot))
	{
		Data.MoveId = Unit->StartMove(Spot);
		if (Data.MoveId.IsValid())
		{
			Unit->AddLogEntry(FString::Printf(TEXT("Wants some space: walking %.0f m before resting"),
				FVector::Dist2D(Unit->GetActorLocation(), Spot) / 100.0f));
		}
	}
	Unit->SetWalkingToRest(Data.MoveId.IsValid());
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNomadsRestTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (Data.MoveId.IsValid())
	{
		bool bSucceeded = false;
		if (!Unit->IsExhausted() && !Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			return EStateTreeRunStatus::Running; // still walking: no rest yet
		}
		Unit->StopMove(); // there (or out of stamina on the way): rest here
		Unit->SetWalkingToRest(false);
		Data.MoveId = FAIRequestID::InvalidRequest;
		if (const ANomadsUnit* Companion = Data.Companion.Get())
		{
			Unit->FaceTowards(Companion->GetActorLocation());
		}
	}
	Unit->AddStamina(Unit->GetStaminaRegenPerSecond() * DeltaTime);
	if (Unit->GetStamina() >= Unit->GetRestUntilStamina())
	{
		Unit->LogAction(NomadsTags::Unit_State_Resting, FString::Printf(TEXT("Rested to %.0f%%"), 100.0f * Unit->GetStamina() / Unit->GetMaxStamina()), TEXT(" by resting for"));
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

void FNomadsRestTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	StopIfStillMoving(GetUnit(Data.AIController), Data.MoveId);
}

// --- Unit: Move To Resource --------------------------------------------------------------------------------------

namespace
{
	/**
	 * Picks a free spot next to the resource for Unit, claims it and starts walking there. False if no move started.
	 * With OutFull: a taken spot is not walked to; false and OutFull = true when every spot is taken (MS3 T14).
	 */
	bool StartMoveToFreeSpot(ANomadsUnit* Unit, ANomadsResource* Resource, float StandGap, FAIRequestID& OutMoveId, bool* OutFull = nullptr)
	{
		const UWorld* World = Unit->GetWorld();
		const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		const float UnitRadius = Unit->GetCapsuleComponent()->GetScaledCapsuleRadius();
		const FVector Here = Unit->GetActorLocation();
		const FVector Centre = Resource->GetActorLocation();
		const float Footprint = Resource->GetFootprintRadius();

		// Spots other nomads on the same resource have claimed or are standing on.
		TArray<FVector> Taken;
		for (TActorIterator<ANomadsUnit> It(World); It; ++It)
		{
			if (*It == Unit || It->GetGatherTarget() != Resource)
			{
				continue;
			}
			FVector Claimed;
			if (It->GetStandPoint(Claimed))
			{
				Taken.Add(Claimed);
			}
			if (It->IsInGatherReach(Resource))
			{
				Taken.Add(It->GetActorLocation());
			}
		}

		// A ring of candidate spots: one every ~2.5 unit-widths around the resource (8 to 48 spots), plus the spot
		// straight towards the unit. Each is just outside the real edge, so long shapes (the lake) work too.
		const float Perimeter = 2.0f * PI * (Footprint + UnitRadius + StandGap);
		const int32 NumSpots = FMath::Clamp(FMath::RoundToInt(Perimeter / (UnitRadius * 2.5f)), 8, 48);
		TArray<FVector, TInlineAllocator<49>> Probes;
		Probes.Add(Here);
		for (int32 Index = 0; Index < NumSpots; ++Index)
		{
			const float Angle = 2.0f * PI * Index / NumSpots;
			Probes.Add(Centre + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * (Footprint + 500.0f));
		}

		const float MinSpacing = UnitRadius * 2.2f; // two nomads side by side, with a little room
		bool bFound = false;
		FVector Best = FVector::ZeroVector;
		float BestScore = TNumericLimits<float>::Max();
		for (const FVector& Probe : Probes)
		{
			const FVector Edge = Resource->GetClosestPointTo(Probe);
			FVector Out = (Probe - Edge).GetSafeNormal2D();
			if (Out.IsNearlyZero())
			{
				Out = (Probe - Centre).GetSafeNormal2D();
			}
			if (Out.IsNearlyZero())
			{
				Out = FVector::ForwardVector;
			}
			// Look for the NavMesh at the unit's feet, with little height tolerance, so a spot never lands on top of
			// something (a rock or a ledge) instead of on the ground beside it.
			FVector Spot = Edge + Out * (UnitRadius + StandGap);
			Spot.Z = Here.Z - Unit->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			if (NavSys)
			{
				FNavLocation NavPoint;
				bool bOnNav = NavSys->ProjectPointToNavigation(Spot, NavPoint, FVector(100.0f, 100.0f, 60.0f));
				if (!bOnNav)
				{
					// Resource on another tier (a pit, a plateau)? Look at the ground it stands on instead of the unit's feet.
					// Not at its middle: that of a medium rock is already 80 cm up, too far from the ground (MS3 T20).
					Spot.Z = Resource->GetGroundZ() + 5.0f;
					bOnNav = NavSys->ProjectPointToNavigation(Spot, NavPoint, FVector(100.0f, 100.0f, 60.0f));
				}
				if (!bOnNav)
				{
					// Sunk into the ground, like a pond: its shore is 1 m above its floor, so look further up and down.
					// Still far less than the 4 m between two tiers.
					Spot.Z = Centre.Z + 5.0f;
					bOnNav = NavSys->ProjectPointToNavigation(Spot, NavPoint, FVector(100.0f, 100.0f, 160.0f));
				}
				if (!bOnNav)
				{
					continue; // nowhere to stand here (e.g. a wall or the water's far side)
				}
				Spot = NavPoint.Location;
			}
			// Nearest spot wins; a spot already taken costs a lot, so it's used only if every spot is taken.
			float Score = FVector::Dist2D(Here, Spot);
			for (const FVector& Other : Taken)
			{
				if (FVector::Dist2D(Other, Spot) < MinSpacing)
				{
					Score += 100000.0f;
					break;
				}
			}
			if (Score < BestScore)
			{
				BestScore = Score;
				Best = Spot;
				bFound = true;
			}
		}
		if (!bFound)
		{
			return false;
		}
		if (OutFull && BestScore >= 100000.0f)
		{
			*OutFull = true;
			return false;
		}
		Unit->SetStandPoint(Best);
		OutMoveId = Unit->StartMove(Best);
		return OutMoveId.IsValid();
	}

	/** "6 Water, 4 Plants": the hauling bag with types, for log lines (same helper in NomadsUnit.cpp). */
	FString BagSummary(const ANomadsUnit* Unit)
	{
		FString Text;
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			const int32 Count = Unit->GetCarriedAmount(Type);
			if (Count > 0)
			{
				Text += FString::Printf(TEXT("%s%d %s"), Text.IsEmpty() ? TEXT("") : TEXT(", "), Count, *ANomadsResource::GetResourceTypeName(Type));
			}
		}
		return Text;
	}

	/** How far (cm) the unit still has to walk to its claimed spot. Progress is measured against this, not the
	 *  distance to the resource: walking around a rock to a far-side spot keeps the same distance to the rock. */
	float DistanceToSpot(const ANomadsUnit* Unit)
	{
		FVector Spot;
		return Unit->GetStandPoint(Spot) ? FVector::Dist2D(Unit->GetActorLocation(), Spot) : 0.0f;
	}

	/** "Water", "Wood"... of the unit's gather job (empty if none). */
	FString JobTypeName(const ANomadsUnit* Unit)
	{
		const ANomadsResource* Resource = Unit ? Unit->GetGatherTarget() : nullptr;
		return Resource ? ANomadsResource::GetResourceTypeName(Resource->GetResourceType()) : FString();
	}

	/** Really beside the resource: at the gap it aimed for, with some room for the crowd. (In reach alone can be a step away.) */
	bool IsBeside(const ANomadsUnit* Unit, const ANomadsResource* Resource, float StandGap)
	{
		return Unit->IsInGatherReach(Resource) && Unit->GetGapTo(Resource) <= StandGap + 15.0f;
	}

	/** Turns to the nearest part of the resource. */
	void FaceResource(ANomadsUnit* Unit, const ANomadsResource* Resource)
	{
		const FVector Here = Unit->GetActorLocation();
		const FVector ToResource = (Resource->GetClosestPointTo(Here) - Here).GetSafeNormal2D();
		if (!ToResource.IsNearlyZero())
		{
			Unit->SetActorRotation(ToResource.Rotation());
		}
	}

	/** Arrived (possibly early, partway along the walk): claim the spot actually stood on, so the planned spot is freed. */
	void ClaimCurrentSpot(ANomadsUnit* Unit)
	{
		Unit->SetStandPoint(Unit->GetActorLocation());
	}
}

namespace
{
	/** Another nomad that is working this resource right now (null = none). */
	ANomadsUnit* FindWorkerOn(const ANomadsUnit* Unit, const ANomadsResource* Resource)
	{
		for (TActorIterator<ANomadsUnit> It(Unit->GetWorld()); It; ++It)
		{
			if (*It != Unit && It->GetWorkingResource() == Resource)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Another nomad got within gathering reach, so the resource can be reached: what stops this one is the lack of room. */
	bool IsSomeoneElseAt(const ANomadsUnit* Unit, const ANomadsResource* Resource)
	{
		for (TActorIterator<ANomadsUnit> It(Unit->GetWorld()); It; ++It)
		{
			if (*It != Unit && It->IsInGatherReach(Resource))
			{
				return true;
			}
		}
		return false;
	}

	/** A builder looks for another one next, instead of walking to the same one again and again. */
	void NoteFailedForSite(ANomadsUnit* Unit, const ANomadsResource* Resource)
	{
		if (Unit->IsGatheringForSite())
		{
			Unit->NoteNoRoom(Resource);
		}
	}

	/** Gives this resource up for something else, and leaves it out of its own choices for a while. */
	EStateTreeRunStatus DoSomethingElse(ANomadsUnit* Unit, const ANomadsResource* Resource)
	{
		Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("No free place at the %s: doing something else"), *JobTypeName(Unit)), TEXT(" after"));
		Unit->NoteNoRoom(Resource);
		Unit->ClearGatherTarget();
		return EStateTreeRunStatus::Failed;
	}

	/** Every place is taken (MS3 T14): wait, watch a worker, or give the job up and do as it likes. Chosen once per wait. */
	EStateTreeRunStatus StartNoRoom(ANomadsUnit* Unit, const ANomadsResource* Resource, FNomadsMoveToResourceTaskData& Data)
	{
		Unit->StopMove();
		Unit->ClearStandPoint();
		// Only an order is worth waiting for. A job the nomad picked itself it simply drops.
		const ENomadsNoRoom Choice = Unit->IsGatherJobOrdered() ? Unit->ChooseNoRoom() : ENomadsNoRoom::OwnChoice;
		if (Choice == ENomadsNoRoom::OwnChoice)
		{
			return DoSomethingElse(Unit, Resource);
		}
		Data.bWaiting = true;
		Data.WaitSeconds = 0.0f;
		Data.Watched = Choice == ENomadsNoRoom::Watch ? FindWorkerOn(Unit, Resource) : nullptr;
		const ANomadsUnit* Worker = Data.Watched.Get();
		Unit->LogAction(NomadsTags::Unit_State_Gathering, Worker
			? FString::Printf(TEXT("No free place at the %s: watching %s until there is one"), *JobTypeName(Unit), *Worker->GetNomadName().ToString())
			: FString::Printf(TEXT("No free place at the %s: waiting for one"), *JobTypeName(Unit)), TEXT(" for"));
		return EStateTreeRunStatus::Running;
	}
}

EStateTreeRunStatus FNomadsMoveToResourceTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Retries = 0;
	Data.TimeSinceProgress = 0.0f;
	Data.bWaiting = false;
	Data.Watched = nullptr;
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit || !Unit->HasGatherTarget())
	{
		if (Unit)
		{
			Unit->ClearGatherTarget();
		}
		return EStateTreeRunStatus::Failed;
	}
	ANomadsResource* Resource = Unit->GetGatherTarget();
	if (IsBeside(Unit, Resource, Data.StandGap))
	{
		ClaimCurrentSpot(Unit);
		return EStateTreeRunStatus::Succeeded;
	}
	bool bFull = false;
	// Only an ordered nomad minds a full resource; on its own it still crowds in.
	if (!StartMoveToFreeSpot(Unit, Resource, Data.StandGap, Data.MoveId, Unit->IsGatherJobOrdered() ? &bFull : nullptr))
	{
		if (bFull && !Unit->IsInGatherReach(Resource))
		{
			return StartNoRoom(Unit, Resource, Data);
		}
		if (Unit->IsInGatherReach(Resource))
		{
			ClaimCurrentSpot(Unit); // no better spot, but it can work from here
			return EStateTreeRunStatus::Succeeded;
		}
		if (IsSomeoneElseAt(Unit, Resource))
		{
			return StartNoRoom(Unit, Resource, Data);
		}
		UE_LOG(LogNomads, Log, TEXT("%s gave up on %s: no reachable spot around it."), *Unit->GetName(), *Resource->GetName());
		Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("Couldn't reach %s: no spot to stand on (gave up the job)"), *JobTypeName(Unit)), TEXT(" after"));
		NoteFailedForSite(Unit, Resource);
		Unit->ClearGatherTarget();
		return EStateTreeRunStatus::Failed;
	}
	Data.BestGap = DistanceToSpot(Unit);
	Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("Heading to %s (%s, %.0f m)"), *JobTypeName(Unit),
		Unit->IsGatheringForSite() ? *FString::Printf(TEXT("for the %s"), ANomadsUnit::GetSiteName(Unit->GetSite()))
			: Unit->IsGatherJobOrdered() ? TEXT("ordered") : TEXT("own choice"), Data.BestGap / 100.0f), TEXT(" for"));
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNomadsMoveToResourceTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (!Unit->HasGatherTarget())
	{
		Unit->ClearGatherTarget(); // someone else emptied it on the way
		return EStateTreeRunStatus::Failed;
	}
	if (Unit->IsSiteNeedCovered())
	{
		Unit->ClearGatherTarget(); // others have brought enough meanwhile
		return EStateTreeRunStatus::Failed;
	}
	if (Unit->AreFeetHeld())
	{
		return EStateTreeRunStatus::Running; // still getting up or handing something over: not stuck
	}
	ANomadsResource* Resource = Unit->GetGatherTarget();
	if (IsBeside(Unit, Resource, Data.StandGap))
	{
		ClaimCurrentSpot(Unit);
		return EStateTreeRunStatus::Succeeded;
	}
	if (Data.bWaiting)
	{
		const ANomadsUnit* Worker = Data.Watched.Get();
		Unit->FaceTowards(Worker ? Worker->GetActorLocation() : Resource->GetActorLocation());
		Data.WaitSeconds += DeltaTime;
		if (Data.WaitSeconds < Unit->GetNoRoomRetrySeconds())
		{
			return EStateTreeRunStatus::Running;
		}
		Data.WaitSeconds = 0.0f;
		bool bFull = false;
		if (StartMoveToFreeSpot(Unit, Resource, Data.StandGap, Data.MoveId, &bFull))
		{
			Data.bWaiting = false;
			Data.Retries = 0;
			Data.TimeSinceProgress = 0.0f;
			Data.BestGap = DistanceToSpot(Unit);
		}
		return EStateTreeRunStatus::Running;
	}

	// Blocked? Either the walk ended short, or the unit hasn't got closer to its spot for StuckSeconds.
	const float Gap = DistanceToSpot(Unit);
	if (Gap < Data.BestGap - 10.0f)
	{
		Data.BestGap = Gap;
		Data.TimeSinceProgress = 0.0f;
	}
	else
	{
		Data.TimeSinceProgress += DeltaTime;
	}
	bool bSucceeded = false;
	const bool bMoveEnded = Unit->HasMoveFinished(Data.MoveId, bSucceeded);
	// It gets no closer (crowd, or the NavMesh ends here) but can reach the resource: good enough.
	if (Unit->IsInGatherReach(Resource) && (bMoveEnded || Data.TimeSinceProgress >= 0.5f * Data.StuckSeconds))
	{
		ClaimCurrentSpot(Unit);
		return EStateTreeRunStatus::Succeeded;
	}
	if (!bMoveEnded && Data.TimeSinceProgress < Data.StuckSeconds)
	{
		return EStateTreeRunStatus::Running;
	}

	// Try another free spot (the crowd has changed since the last pick), up to MaxRetries times.
	if (Data.Retries < Data.MaxRetries)
	{
		++Data.Retries;
		Data.TimeSinceProgress = 0.0f;
		Unit->ClearStandPoint(); // don't block our own old spot
		bool bFull = false;
		if (StartMoveToFreeSpot(Unit, Resource, Data.StandGap, Data.MoveId, Unit->IsGatherJobOrdered() ? &bFull : nullptr))
		{
			Data.BestGap = DistanceToSpot(Unit);
			return EStateTreeRunStatus::Running;
		}
		if (bFull)
		{
			return StartNoRoom(Unit, Resource, Data);
		}
	}
	// Others are at it and it can't get through to its spot: that is no room either, not a lost job.
	if (IsSomeoneElseAt(Unit, Resource))
	{
		return StartNoRoom(Unit, Resource, Data);
	}
	UE_LOG(LogNomads, Log, TEXT("%s gave up on %s after %d tries: still %.0f cm from the edge."),
		*Unit->GetName(), *Resource->GetName(), Data.Retries,
		FVector::Dist2D(Unit->GetActorLocation(), Resource->GetClosestPointTo(Unit->GetActorLocation())) - Unit->GetCapsuleComponent()->GetScaledCapsuleRadius());
	Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("Couldn't reach %s after %d tries (gave up the job)"), *JobTypeName(Unit), Data.Retries), TEXT(" after"));
	NoteFailedForSite(Unit, Resource);
	Unit->ClearGatherTarget(); // no reachable spot: give up the job
	return EStateTreeRunStatus::Failed;
}

void FNomadsMoveToResourceTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	StopIfStillMoving(GetUnit(Data.AIController), Data.MoveId);
}

// --- Unit: Harvest ------------------------------------------------------------------------------------------------

EStateTreeRunStatus FNomadsHarvestTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	// Work done towards the next unit is NOT reset here: it lives on the unit and survives rests and meals.
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Steps = 0;
	Data.Timer = 0.0f;
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	const bool bWorkSite = Unit && Unit->HasGatherTarget() && Unit->GetGatherTarget()->IsWorkSite();
	if (Unit && Unit->IsCarryFull() && !bWorkSite)
	{
		return EStateTreeRunStatus::Succeeded; // bag already full: deliver first (job kept)
	}
	if (!Unit || !Unit->HasGatherTarget() || !Unit->IsInGatherReach(Unit->GetGatherTarget()))
	{
		if (Unit)
		{
			if (Unit->HasGatherTarget())
			{
				Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("Not close enough to %s to gather (gave up the job)"), *JobTypeName(Unit)), TEXT(" after"));
			}
			Unit->ClearGatherTarget();
		}
		return EStateTreeRunStatus::Failed;
	}
	Unit->StopMove();

	FaceResource(Unit, Unit->GetGatherTarget());
	return EStateTreeRunStatus::Running;
}

namespace
{
	constexpr int32 HarvestMaxSteps = 4;

	/**
	 * Rocks shrink while they are gathered, so the edge moves away from the nomads around them. Out of reach = walk to a spot by
	 * the new edge and go on there. Running = not working now; Succeeded = in reach, work; Failed = can't get there (job dropped).
	 */
	EStateTreeRunStatus StayBeside(ANomadsUnit* Unit, FNomadsHarvestTaskData& Data, float DeltaTime)
	{
		ANomadsResource* Resource = Unit->GetGatherTarget();
		Data.Timer += DeltaTime;
		if (Data.MoveId.IsValid())
		{
			bool bSucceeded = false;
			if (!Unit->HasMoveFinished(Data.MoveId, bSucceeded) && !IsBeside(Unit, Resource, Data.StandGap) && Data.Timer < 3.0f)
			{
				return EStateTreeRunStatus::Running;
			}
			Unit->StopMove();
			Data.MoveId = FAIRequestID::InvalidRequest;
			Data.Timer = 0.0f;
			ClaimCurrentSpot(Unit);
			FaceResource(Unit, Resource);
		}
		if (Unit->IsInGatherReach(Resource))
		{
			Data.Steps = 0;
			return EStateTreeRunStatus::Succeeded;
		}
		if (Data.Steps > 0 && Data.Timer < 1.0f)
		{
			return EStateTreeRunStatus::Running; // the NavMesh needs a moment to follow the new size
		}
		if (Data.Steps >= HarvestMaxSteps)
		{
			Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("No room left beside the %s (gave up the job)"), *JobTypeName(Unit)), TEXT(" after"));
			Unit->ClearGatherTarget();
			return EStateTreeRunStatus::Failed;
		}
		++Data.Steps;
		Data.Timer = 0.0f;
		if (!StartMoveToFreeSpot(Unit, Resource, Data.StandGap, Data.MoveId))
		{
			Data.MoveId = FAIRequestID::InvalidRequest;
		}
		return EStateTreeRunStatus::Running;
	}
}

EStateTreeRunStatus FNomadsHarvestTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (!Unit->HasGatherTarget())
	{
		Unit->ClearGatherTarget(); // ran out (maybe another nomad took the last unit): job done
		return EStateTreeRunStatus::Succeeded;
	}
	if (Unit->IsSiteNeedCovered())
	{
		Unit->ClearGatherTarget(); // its site needs no more: back there with it
		return EStateTreeRunStatus::Succeeded;
	}
	if (Unit->AreFeetHeld())
	{
		return EStateTreeRunStatus::Running; // hands and feet are busy: no work meanwhile
	}
	if (const EStateTreeRunStatus Place = StayBeside(Unit, Data, DeltaTime); Place != EStateTreeRunStatus::Succeeded)
	{
		return Place;
	}

	Unit->AddStamina(-Unit->GetGatherStaminaDrainPerSecond() * DeltaTime);

	// Point of interest: just work (tires the unit; status modifiers apply). Nothing is taken. Runs until tired, re-ordered or bored.
	if (Unit->GetGatherTarget()->IsWorkSite())
	{
		return Unit->GetsBoredOfAction(DeltaTime) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
	}

	// Keep facing the work, not only on arrival: once in a while a nomad gathered with its back to a rock (MS2 T2).
	FaceResource(Unit, Unit->GetGatherTarget());

	// The work done is kept on the unit, so a rest or a meal in between doesn't lose a nearly finished unit.
	float Progress = Unit->GetGatherProgress() + DeltaTime;
	const float SecondsPerUnit = FMath::Max(0.05f, Unit->GetSecondsPerUnitOf(Unit->GetGatherTarget()));
	while (Progress >= SecondsPerUnit)
	{
		if (Unit->IsCarryFull())
		{
			Unit->SetGatherProgress(Progress);
			return EStateTreeRunStatus::Succeeded; // full: go deliver, keep the job to come back
		}
		Progress -= SecondsPerUnit;
		ANomadsResource* Resource = Unit->GetGatherTarget();
		const ENomadsResourceType Type = Resource->GetResourceType(); // read before taking: the last unit removes it
		const bool bLastUnit = Resource->GetAmount() <= 1;
		const UNomadsCampsite* Camp = UNomadsCampsite::Get(Unit);
		const bool bLoose = Camp && Camp->GetPickUpSecondsPerUnit(Resource) > 0.0f;
		const int32 Taken = Resource->TakeUnits(1);
		// One line per unit (MS2 T9): it replaces the "Heading to ..." line. Closed, so nothing rewrites it later.
		Unit->LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("%s 1 %s (%.0f s of work)"),
			bLoose ? TEXT("Picked up") : TEXT("Gathered"), *ANomadsResource::GetResourceTypeName(Type), SecondsPerUnit), TEXT(""), true);
		if (UNomadsActivityLogComponent* Log = Unit->GetActivityLog())
		{
			Log->CloseLine(NomadsTags::Unit_State_Gathering);
		}
		Unit->AddCarried(Type, Taken);
		if (UNomadsJourneySubsystem* Journey = bLoose ? nullptr : UNomadsJourneySubsystem::Get(Unit)) // loose: it was counted when it was gathered
		{
			Journey->NotifyGathered(Type, Taken);
		}
		if (bLastUnit)
		{
			Unit->ClearGatherTarget(); // also resets the progress
			return EStateTreeRunStatus::Succeeded;
		}
		if (Unit->IsSiteNeedCovered())
		{
			Unit->ClearGatherTarget();
			return EStateTreeRunStatus::Succeeded;
		}
		if (Unit->GetsBoredNow())
		{
			return EStateTreeRunStatus::Succeeded; // the job is gone: deliver the part load, or wander off
		}
	}
	Unit->SetGatherProgress(Progress);
	// Finish as soon as the last unit fills the bag, instead of waiting for the next tick of work.
	return Unit->IsCarryFull() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Running;
}

void FNomadsHarvestTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	StopIfStillMoving(GetUnit(Data.AIController), Data.MoveId);
}

// --- Unit: Drop Off -----------------------------------------------------------------------------------------------

namespace
{
	// Phases of FNomadsDropOffTaskData::Phase.
	constexpr uint8 DropWalk = 0;
	constexpr uint8 DropPutDown = 1;
	constexpr uint8 DropTake = 2;
	constexpr uint8 DropToSite = 3; // a site needs something in the bag (MS4 T13): that comes first, the rest goes on to the stockpile
	constexpr uint8 DropAtSite = 4;
	constexpr float DropStandGap = 15.0f;

	/** The load is down. When that movement is over: a meal (after an ORDERED delivery), or supplies to take along. */
	EStateTreeRunStatus ContinueDelivery(ANomadsUnit* Unit, FNomadsDropOffTaskData& Data)
	{
		if (Unit->IsPlayingAction())
		{
			return EStateTreeRunStatus::Running;
		}
		ANomadsResourcePatch* Patch = Data.Patch.Get();
		if (Data.Phase == DropPutDown && Patch)
		{
			Data.Phase = DropTake;
			if (Unit->IsDeliveryOrdered() && Unit->StartMealAfterDelivery(Patch))
			{
				Data.bWaitingForMeal = true;
				return EStateTreeRunStatus::Running; // Unit.Order.Consume takes the tree to Surviving
			}
			if (UNomadsSurvivalComponent* Survival = Unit->GetSurvival())
			{
				Survival->TryPickUpSupplies(Patch); // stockpile visit: maybe take some water / plants along
			}
			if (Unit->IsPlayingAction())
			{
				return EStateTreeRunStatus::Running;
			}
		}
		// Anything left didn't fit (patch slots all used): keep it and stop the job loop.
		return Unit->GetCarriedTotal() == 0 ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
	}

	/** The drop itself. */
	EStateTreeRunStatus DeliverAt(ANomadsUnit* Unit, ANomadsResourcePatch* Patch, FNomadsDropOffTaskData& Data)
	{
		Data.Patch = Patch;
		Data.Phase = DropPutDown;
		Unit->DropOffAll(Patch);
		return ContinueDelivery(Unit, Data);
	}

	EStateTreeRunStatus StartPatchDelivery(ANomadsUnit* Unit, FNomadsDropOffTaskData& Data)
	{
		Data.Phase = DropWalk;
		Data.Site = nullptr;
		ANomadsResourcePatch* Patch = Unit->ChooseDropOffPatch(); // the ordered stockpile, else the nearest with room
		if (!Patch)
		{
			Unit->LogAction(NomadsTags::Unit_State_Delivering, TEXT("Couldn't deliver: no stockpile has room"), TEXT(" after"));
			return EStateTreeRunStatus::Failed; // no patch in the level, or all full
		}
		if (Unit->IsInDropOffReach(Patch))
		{
			return DeliverAt(Unit, Patch, Data);
		}

		// Aims for the near side of the patch (not its centre, where the piles are).
		Data.MoveId = Unit->StartMoveToPatch(Patch, Data.AimFraction);
		if (!Data.MoveId.IsValid())
		{
			Unit->LogAction(NomadsTags::Unit_State_Delivering, TEXT("Couldn't deliver: no path to the stockpile"), TEXT(" after"));
			return EStateTreeRunStatus::Failed;
		}
		Unit->LogAction(NomadsTags::Unit_State_Delivering, FString::Printf(TEXT("Heading to stockpile to deliver %s (%.0f m)"), *BagSummary(Unit),
			FVector::Dist2D(Unit->GetActorLocation(), Patch->GetActorLocation()) / 100.0f), TEXT(" for"));
		return EStateTreeRunStatus::Running;
	}

	/** Does the site still lack something in the bag? */
	bool DoesSiteNeedBag(const ANomadsUnit* Unit, const ANomadsSite* Site)
	{
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			if (Unit->GetCarriedAmount(Type) > 0 && Site->GetMissing(Type) > 0)
			{
				return true;
			}
		}
		return false;
	}

	/** To a site that needs something in the bag, else to the stockpile. After a site: the rest. */
	EStateTreeRunStatus StartDelivery(ANomadsUnit* Unit, FNomadsDropOffTaskData& Data)
	{
		const bool bBeenAtSite = Data.Phase == DropAtSite;
		if (Unit->GetCarriedTotal() == 0)
		{
			return EStateTreeRunStatus::Succeeded; // nothing (left) to deliver
		}
		ANomadsSite* Site = Unit->IsDeliveryOrdered() ? nullptr : Unit->FindSiteForBag();
		if (Site)
		{
			Data.MoveId = Unit->StartMoveToSite(Site, DropStandGap);
			if (Data.MoveId.IsValid())
			{
				Data.Site = Site;
				Data.Phase = DropToSite;
				Unit->LogAction(NomadsTags::Unit_State_Delivering, FString::Printf(TEXT("Heading to the %s with %s (%.0f m)"), ANomadsUnit::GetSiteName(Site),
					*BagSummary(Unit), FVector::Dist2D(Unit->GetActorLocation(), Site->GetActorLocation()) / 100.0f), TEXT(" for"));
				return EStateTreeRunStatus::Running;
			}
		}
		if (bBeenAtSite && !Unit->ChooseDropOffPatch())
		{
			return EStateTreeRunStatus::Succeeded; // no stockpile, but there is room in the bag again: back to work
		}
		return StartPatchDelivery(Unit, Data);
	}
}

EStateTreeRunStatus FNomadsDropOffTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.bWaitingForMeal = false;
	Data.Phase = DropWalk;
	Data.Patch = nullptr;
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	Unit->ClearStandPoint(); // leaving the resource: free the spot for other nomads
	return StartDelivery(Unit, Data);
}

EStateTreeRunStatus FNomadsDropOffTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (Data.bWaitingForMeal)
	{
		return EStateTreeRunStatus::Running;
	}
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (Unit && Data.Phase == DropAtSite)
	{
		return Unit->IsPlayingAction() ? EStateTreeRunStatus::Running : StartDelivery(Unit, Data);
	}
	if (Unit && Data.Phase == DropToSite)
	{
		ANomadsSite* Site = Data.Site.Get();
		if (!Site || !DoesSiteNeedBag(Unit, Site))
		{
			return StartDelivery(Unit, Data); // removed, or someone else was faster
		}
		if (Unit->IsInSiteReach(Site))
		{
			Unit->StopMove();
			Unit->DropOffAtSite(Site);
			Data.Phase = DropAtSite;
			return EStateTreeRunStatus::Running;
		}
		bool bEnded = false;
		return Unit->HasMoveFinished(Data.MoveId, bEnded) ? StartPatchDelivery(Unit, Data) : EStateTreeRunStatus::Running; // no way there
	}
	if (Unit && Data.Phase != DropWalk)
	{
		return ContinueDelivery(Unit, Data);
	}
	ANomadsResourcePatch* Patch = Unit ? Unit->ChooseDropOffPatch() : nullptr;
	if (!Patch)
	{
		if (Unit)
		{
			Unit->LogAction(NomadsTags::Unit_State_Delivering, TEXT("Couldn't deliver: no stockpile has room"), TEXT(" after"));
		}
		return EStateTreeRunStatus::Failed;
	}
	if (Unit->GetsBoredOfAction(DeltaTime))
	{
		return EStateTreeRunStatus::Succeeded;
	}
	// Drop off as soon as the unit steps onto the patch, even before reaching the exact aim point.
	if (Unit->IsInDropOffReach(Patch))
	{
		Unit->StopMove();
		return DeliverAt(Unit, Patch, Data);
	}
	bool bSucceeded = false;
	if (Unit->HasMoveFinished(Data.MoveId, bSucceeded))
	{
		Unit->LogAction(NomadsTags::Unit_State_Delivering, TEXT("Couldn't reach the stockpile"), TEXT(" after"));
		return EStateTreeRunStatus::Failed; // the walk ended off the patch: unreachable
	}
	return EStateTreeRunStatus::Running;
}

void FNomadsDropOffTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	StopIfStillMoving(Unit, Data.MoveId);
	if (Unit)
	{
		Unit->ClearStandPoint(); // its place at a site
	}
	// Sustained = a new delivery order re-entered this same state: keep that order's flag.
	if (Unit && Transition.ChangeType != EStateTreeStateChangeType::Sustained)
	{
		Unit->EndDeliveryTrip(Transition.CurrentRunStatus == EStateTreeRunStatus::Failed);
	}
}

// --- Unit: Is Carry Full ------------------------------------------------------------------------------------------

bool FNomadsIsCarryFullCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	// A delivery order (player, RMB on a stockpile) counts as full, so the Deliver state runs with a part load.
	// A builder goes by its site's needs, not by its bag (MS4 T12).
	const bool bFull = Unit && ((Unit->IsCarryFull() && !Unit->GetSite()) || Unit->IsDeliveryOrdered()
		|| Unit->IsBoredDelivery() || Unit->ShouldDeliverSiteRemainder());
	return bFull != Data.bInvert;
}

// --- Unit: Has Gather Job -----------------------------------------------------------------------------------------

bool FNomadsHasGatherJobCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	// Building can go straight to Gathering's Deliver child, even with a part load and no gathering target.
	const bool bHasJob = Unit && (Unit->CanDoGatherJob() || Unit->ShouldDeliverSiteRemainder());
	return bHasJob != Data.bInvert;
}

// --- Unit: Is Tired -----------------------------------------------------------------------------------------------

bool FNomadsIsTiredCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	const bool bTired = Unit && Unit->IsTired();
	return bTired != Data.bInvert;
}

// --- Unit: Should Rest --------------------------------------------------------------------------------------------

bool FNomadsShouldRestCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	const bool bRest = Unit && Unit->WantsToRest();
	return bRest != Data.bInvert;
}

// --- Unit: Survive ------------------------------------------------------------------------------------------------

namespace
{
	// Phases of FNomadsSurviveTaskData::Phase.
	constexpr uint8 PhaseWalk = 0;
	constexpr uint8 PhaseWait = 1;
	constexpr uint8 PhaseUse = 2;
	constexpr uint8 PhaseTake = 3;

	/** Walks towards the near side of the patch (like Drop Off). Returns the move id (invalid if it could not start). */
	FAIRequestID StartMoveToPatch(ANomadsUnit* Unit, const ANomadsResourcePatch* Patch, float AimFraction)
	{
		return Unit->StartMoveToPatch(Patch, AimFraction);
	}

	/** "drinking" / "eating" for the label. */
	FString UseText(ENomadsResourceType Type)
	{
		return Type == ENomadsResourceType::Water ? TEXT("drinking") : TEXT("eating");
	}

	/** At the source: eat or drink from now on. */
	EStateTreeRunStatus BeginUse(ANomadsUnit* Unit, UNomadsSurvivalComponent* Survival, FNomadsSurviveTaskData& Data)
	{
		Unit->StopMove();
		Unit->SetConsuming(true); // cleared in ExitState
		Data.Phase = PhaseUse;
		Data.Timer = 0.0f;
		Survival->SetActivity(UseText(Data.Type));
		return EStateTreeRunStatus::Running;
	}

	/** Ends the run: a failed run (nothing eaten or drunk) starts the retry cooldown. */
	EStateTreeRunStatus EndSurvive(UNomadsSurvivalComponent* Survival, const FNomadsSurviveTaskData& Data)
	{
		if (!Data.bConsumedAny)
		{
			Survival->StartCooldown();
			return EStateTreeRunStatus::Failed;
		}
		return EStateTreeRunStatus::Succeeded;
	}

	/** Done, or no use going on. A stockpile visit ends with the pick-up roll, and the movement for it. */
	EStateTreeRunStatus FinishSurvive(ANomadsUnit* Unit, UNomadsSurvivalComponent* Survival, FNomadsSurviveTaskData& Data)
	{
		ANomadsResourcePatch* Patch = Data.Patch.Get();
		if (Patch && Unit->IsInDropOffReach(Patch))
		{
			Survival->TryPickUpSupplies(Patch);
			if (Unit->IsPlayingAction())
			{
				Unit->SetConsuming(false);
				Survival->SetActivity(TEXT("taking supplies"));
				Data.Phase = PhaseTake;
				return EStateTreeRunStatus::Running;
			}
		}
		return EndSurvive(Survival, Data);
	}
}

EStateTreeRunStatus FNomadsSurviveTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.Timer = 0.0f;
	Data.bConsumedAny = false;
	Data.Patch = nullptr;
	Data.Resource = nullptr;
	Data.Source = ENomadsSurvivalSource::None;
	Data.MoveId = FAIRequestID::InvalidRequest;

	ANomadsUnit* Unit = GetUnit(Data.AIController);
	UNomadsSurvivalComponent* Survival = Unit ? Unit->GetSurvival() : nullptr;
	if (!Survival)
	{
		return EStateTreeRunStatus::Failed;
	}
	Unit->ClearStandPoint();

	// 1) Player order: use the ordered stockpile, whichever of Water / Plants is needed more.
	ENomadsSurvivalSource Source = ENomadsSurvivalSource::None;
	ANomadsUnit* Carrier = nullptr;
	ANomadsResource* Resource = nullptr;
	bool bAfterDelivery = false;
	if (ANomadsResourcePatch* Ordered = Survival->TakeOrderedPatch(bAfterDelivery))
	{
		if (bAfterDelivery)
		{
			// The meal after an ordered delivery: the gather job stays, the nomad goes back to it afterwards.
			ANomadsResourcePatch* SourcePatch = nullptr;
			if (!Survival->ChooseMealAfterDelivery(Ordered, Data.Type, Source, SourcePatch, Carrier, Resource))
			{
				return EStateTreeRunStatus::Failed;
			}
			// From its own supply: it still stands at the stockpile and fills up there afterwards.
			Data.Patch = Source == ENomadsSurvivalSource::OwnSupply ? Ordered : SourcePatch;
			Data.Resource = Resource;
		}
		else
		{
			Unit->ClearGatherTarget(); // a player order replaces any gather job (needs do NOT: the nomad returns to work after eating)
			if (!Survival->ChooseOrderedAction(Ordered, Data.Type))
			{
				return EStateTreeRunStatus::Failed; // nothing to satisfy, or nothing suitable stored: back to Idle
			}
			Source = ENomadsSurvivalSource::Stockpile;
			Data.Patch = Ordered;
		}
	}
	// 2) Its own choice: own supply, the nearer of a stockpile or a Water / Plants resource in range, or a nearby carrier.
	else
	{
		ANomadsResourcePatch* Patch = nullptr;
		if (!Survival->ChooseAction(Data.Type, Source, Patch, Carrier, Resource))
		{
			Survival->StartCooldown();
			return EStateTreeRunStatus::Failed;
		}
		Data.Patch = Patch;
		Data.Resource = Resource;
	}
	Data.Source = Source;

	Survival->NotifyStarted(Data.Type, Source);
	switch (Source)
	{
	case ENomadsSurvivalSource::OwnSupply:
		return BeginUse(Unit, Survival, Data);

	case ENomadsSurvivalSource::Stockpile:
		if (Unit->IsInDropOffReach(Data.Patch.Get()))
		{
			return BeginUse(Unit, Survival, Data);
		}
		Data.MoveId = StartMoveToPatch(Unit, Data.Patch.Get(), Data.AimFraction);
		if (!Data.MoveId.IsValid())
		{
			Survival->StartCooldown();
			return EStateTreeRunStatus::Failed;
		}
		Data.Phase = PhaseWalk;
		Survival->SetActivity(TEXT("walking to stockpile"));
		return EStateTreeRunStatus::Running;

	case ENomadsSurvivalSource::Carrier:
		Unit->StopMove();
		if (!Survival->RequestFrom(Carrier, Data.Type))
		{
			Survival->StartCooldown();
			return EStateTreeRunStatus::Failed;
		}
		Data.Phase = PhaseWait; // RequestFrom already set the "asking X for Water" text
		return EStateTreeRunStatus::Running;

	case ENomadsSurvivalSource::Resource:
		if (Unit->IsInGatherReach(Resource))
		{
			return BeginUse(Unit, Survival, Data);
		}
		// Same free-spot search as gathering (claims a spot by the edge, e.g. on the lake shore).
		if (!StartMoveToFreeSpot(Unit, Resource, Data.StandGap, Data.MoveId))
		{
			Survival->StartCooldown();
			return EStateTreeRunStatus::Failed;
		}
		Data.Phase = PhaseWalk;
		Survival->SetActivity(FString::Printf(TEXT("walking to %s"), *ANomadsResource::GetResourceTypeName(Data.Type)));
		return EStateTreeRunStatus::Running;

	default:
		return EStateTreeRunStatus::Failed;
	}
}

EStateTreeRunStatus FNomadsSurviveTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	UNomadsSurvivalComponent* Survival = Unit ? Unit->GetSurvival() : nullptr;
	if (!Survival)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (Data.Phase == PhaseTake)
	{
		return Unit->IsPlayingAction() ? EStateTreeRunStatus::Running : EndSurvive(Survival, Data);
	}

	if (Data.Phase == PhaseWalk && Data.Source == ENomadsSurvivalSource::Resource)
	{
		ANomadsResource* Resource = Data.Resource.Get();
		if (!IsValid(Resource) || Resource->IsDepleted())
		{
			return FinishSurvive(Unit, Survival, Data); // used up by others on the way
		}
		bool bSucceeded = false;
		const bool bMoveEnded = Unit->HasMoveFinished(Data.MoveId, bSucceeded);
		// In reach, or standing on the spot it walked to (the nearest place by the edge): drink / eat.
		if (Unit->IsInGatherReach(Resource) || (bMoveEnded && bSucceeded))
		{
			return BeginUse(Unit, Survival, Data);
		}
		return bMoveEnded ? FinishSurvive(Unit, Survival, Data) : EStateTreeRunStatus::Running; // the walk ended short: unreachable
	}

	if (Data.Phase == PhaseWalk)
	{
		ANomadsResourcePatch* Patch = Data.Patch.Get();
		if (!Patch || Patch->GetStoredAmount(Data.Type) <= 0)
		{
			return FinishSurvive(Unit, Survival, Data); // someone emptied it on the way
		}
		if (Unit->IsInDropOffReach(Patch))
		{
			return BeginUse(Unit, Survival, Data);
		}
		bool bSucceeded = false;
		if (Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			return FinishSurvive(Unit, Survival, Data); // the walk ended off the patch: unreachable
		}
		return EStateTreeRunStatus::Running;
	}

	if (Data.Phase == PhaseWait)
	{
		// The gift arrives in the personal supply; then use it like any own supply.
		if (Survival->GetSupply(Data.Type) > 0)
		{
			return BeginUse(Unit, Survival, Data);
		}
		Data.Timer += DeltaTime;
		return Data.Timer >= Survival->GetRequestTimeout() ? FinishSurvive(Unit, Survival, Data) : EStateTreeRunStatus::Running;
	}

	// PhaseUse: one unit every UseSeconds, from the stockpile, the resource, or the personal supply (also where a gift lands).
	Data.Timer += DeltaTime;
	if (Data.Timer < Survival->GetUseSeconds())
	{
		return EStateTreeRunStatus::Running;
	}
	Data.Timer -= Survival->GetUseSeconds();

	bool bUsed = false;
	switch (Data.Source)
	{
	case ENomadsSurvivalSource::Stockpile:
		if (ANomadsResourcePatch* Patch = Data.Patch.Get())
		{
			bUsed = Patch->Withdraw(Data.Type, 1) > 0;
			if (bUsed)
			{
				Survival->ApplyRestore(Data.Type);
			}
		}
		break;
	case ENomadsSurvivalSource::Resource:
		if (ANomadsResource* Resource = Data.Resource.Get())
		{
			// One unit per sip / bite. The last unit removes the resource (its normal depletion).
			bUsed = IsValid(Resource) && !Resource->IsDepleted() && Resource->TakeUnits(1) > 0;
			if (bUsed)
			{
				Survival->ApplyRestore(Data.Type);
			}
		}
		break;
	default:
		bUsed = Survival->ConsumeFromSupply(Data.Type);
		break;
	}
	if (bUsed)
	{
		Survival->NotifyUsed(Data.Type, Data.Source);
	}
	Data.bConsumedAny |= bUsed;
	if (!bUsed || !Survival->NeedsMore(Data.Type))
	{
		return FinishSurvive(Unit, Survival, Data);
	}
	return EStateTreeRunStatus::Running;
}

void FNomadsSurviveTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	StopIfStillMoving(Unit, Data.MoveId);
	if (Unit)
	{
		Unit->SetConsuming(false);
	}
	if (Unit && Data.Source == ENomadsSurvivalSource::Resource)
	{
		Unit->ClearStandPoint(); // free the spot by the resource for others
	}
	if (Unit && Unit->GetSurvival())
	{
		Unit->GetSurvival()->SetActivity(FString()); // also covers being interrupted by an order or by tiredness
	}
}

// --- Unit: Has Survival Need --------------------------------------------------------------------------------------

bool FNomadsHasSurvivalNeedCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	const UNomadsSurvivalComponent* Survival = Unit ? Unit->GetSurvival() : nullptr;
	bool bNeed = false;
	if (Survival)
	{
		ENomadsResourceType Type;
		ENomadsSurvivalSource Source;
		ANomadsResourcePatch* Patch = nullptr;
		ANomadsUnit* Carrier = nullptr;
		ANomadsResource* Resource = nullptr;
		// A sleeper wakes for an urgent meal. Awake nomads at the fire still eat at the usual threshold.
		const bool bUrgentOnly = Data.bUrgentOnly || Unit->GetUnitState() == NomadsTags::Unit_State_Sleeping;
		bNeed = Survival->ChooseAction(Type, Source, Patch, Carrier, Resource, bUrgentOnly);
	}
	return bNeed != Data.bInvert;
}

// --- Unit: Meet Nomad ---------------------------------------------------------------------------------------------

namespace
{
	/** Gap (cm) between the two nomads' capsules, flat. */
	float MeetGap(const ANomadsUnit* A, const ANomadsUnit* B)
	{
		return FVector::Dist2D(A->GetActorLocation(), B->GetActorLocation())
			- A->GetCapsuleComponent()->GetScaledCapsuleRadius() - B->GetCapsuleComponent()->GetScaledCapsuleRadius();
	}

	/** Both nomads trade what they need (survival gift code), then the task ends. */
	EStateTreeRunStatus FinishMeeting(ANomadsUnit* Unit, ANomadsUnit* Target)
	{
		Unit->StopMove();
		if (UNomadsSurvivalComponent* Survival = Unit->GetSurvival())
		{
			Survival->MeetWith(Target);
		}
		Unit->ClearMeetTarget();
		return EStateTreeRunStatus::Succeeded;
	}
}

EStateTreeRunStatus FNomadsMeetNomadTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Timer = 0.0f;
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	ANomadsUnit* Target = Unit ? Unit->GetMeetTarget() : nullptr;
	if (!Unit || !IsValid(Target) || Target->IsDead())
	{
		return EStateTreeRunStatus::Failed;
	}
	Unit->ClearStandPoint();
	if (MeetGap(Unit, Target) <= Data.MeetReach)
	{
		return FinishMeeting(Unit, Target);
	}
	Data.Heading = Target->GetActorLocation();
	Data.MoveId = Unit->StartMove(Data.Heading);
	if (!Data.MoveId.IsValid())
	{
		Unit->LogAction(NomadsTags::Unit_State_Meeting, FString::Printf(TEXT("Couldn't reach %s: no path"), *Target->GetNomadName().ToString()), TEXT(" after"));
		Unit->ClearMeetTarget();
		return EStateTreeRunStatus::Failed;
	}
	Unit->LogAction(NomadsTags::Unit_State_Meeting, FString::Printf(TEXT("Heading to %s (ordered, %.0f m)"), *Target->GetNomadName().ToString(),
		FVector::Dist2D(Unit->GetActorLocation(), Data.Heading) / 100.0f), TEXT(", took"));
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNomadsMeetNomadTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (Unit && Unit->GetsBoredOfAction(DeltaTime))
	{
		return EStateTreeRunStatus::Succeeded;
	}
	ANomadsUnit* Target = Unit ? Unit->GetMeetTarget() : nullptr;
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (!IsValid(Target) || Target->IsDead())
	{
		Unit->ClearMeetTarget();
		return EStateTreeRunStatus::Failed;
	}
	if (MeetGap(Unit, Target) <= Data.MeetReach)
	{
		return FinishMeeting(Unit, Target);
	}
	Data.Timer += DeltaTime;
	if (Data.Timer >= Data.Timeout)
	{
		Unit->LogAction(NomadsTags::Unit_State_Meeting, FString::Printf(TEXT("Couldn't reach %s in time (gave up)"), *Target->GetNomadName().ToString()), TEXT(" after"));
		Unit->ClearMeetTarget();
		return EStateTreeRunStatus::Failed;
	}
	// The other nomad moved on, or our walk ended short (crowd): walk again towards where it is now.
	bool bSucceeded = false;
	const bool bMoveEnded = Unit->HasMoveFinished(Data.MoveId, bSucceeded);
	if (bMoveEnded || FVector::Dist2D(Data.Heading, Target->GetActorLocation()) > Data.RepathDistance)
	{
		Data.Heading = Target->GetActorLocation();
		Data.MoveId = Unit->StartMove(Data.Heading);
		if (!Data.MoveId.IsValid())
		{
			Unit->LogAction(NomadsTags::Unit_State_Meeting, FString::Printf(TEXT("Couldn't reach %s: no path"), *Target->GetNomadName().ToString()), TEXT(" after"));
			Unit->ClearMeetTarget();
			return EStateTreeRunStatus::Failed;
		}
	}
	return EStateTreeRunStatus::Running;
}

void FNomadsMeetNomadTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	StopIfStillMoving(GetUnit(Data.AIController), Data.MoveId);
}

// --- Unit: Wants To Watch / Unit: Watch (batch 3) -----------------------------------------------------------------

bool FNomadsWantsToWatchCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	return Unit && Unit->TryChooseWatchTarget();
}

EStateTreeRunStatus FNomadsWatchTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	ANomadsUnit* Worker = Unit ? Unit->GetWatchTarget() : nullptr;
	if (!Worker || !Worker->HasGatherTarget())
	{
		return EStateTreeRunStatus::Failed;
	}
	Unit->StopMove();
	Data.Elapsed = 0.0f;
	Data.Duration = Unit->RollWatchSeconds();
	const FVector ToWorker = (Worker->GetActorLocation() - Unit->GetActorLocation()).GetSafeNormal2D();
	if (!ToWorker.IsNearlyZero())
	{
		Unit->SetActorRotation(ToWorker.Rotation());
	}
	Unit->RollActionBoredom(NomadsTags::Unit_State_Watching, ENomadsOrderKind::None, Data.Duration);
	Unit->LogAction(NomadsTags::Unit_State_Watching, FString::Printf(TEXT("Watching %s gather %s"), *Worker->GetNomadName().ToString(),
		*ANomadsResource::GetResourceTypeName(Worker->GetGatherTarget()->GetResourceType())), TEXT(" for"), true);
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNomadsWatchTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	if (Unit->GetsBoredOfAction(DeltaTime))
	{
		return EStateTreeRunStatus::Succeeded;
	}
	const ANomadsUnit* Worker = Unit->GetWatchTarget();
	// The worker may rest or deliver between bouts of work: keep watching while it still has its gather job nearby.
	if (!Worker || !Worker->HasGatherTarget()
		|| FVector::Dist2D(Unit->GetActorLocation(), Worker->GetActorLocation()) > Unit->GetWatchKeepRange())
	{
		Unit->LogAction(NomadsTags::Unit_State_Watching, FString::Printf(TEXT("Stopped watching after %.0f s: %s stopped gathering nearby"), Data.Elapsed,
			Worker ? *Worker->GetNomadName().ToString() : TEXT("the other nomad")), TEXT(""));
		return EStateTreeRunStatus::Succeeded;
	}
	Data.Elapsed += DeltaTime;
	if (Data.Elapsed >= Data.Duration)
	{
		Unit->LogAction(NomadsTags::Unit_State_Watching, FString::Printf(TEXT("Finished watching %s (%.0f s)"), *Worker->GetNomadName().ToString(), Data.Elapsed), TEXT(""));
		return EStateTreeRunStatus::Succeeded;
	}
	return EStateTreeRunStatus::Running;
}

void FNomadsWatchTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (ANomadsUnit* Unit = GetUnit(Data.AIController))
	{
		Unit->ClearWatchTarget();
	}
}

// --- Unit: Should Rescue / Unit: Should Go To Light (MS1) ---------------------------------------------------------

bool FNomadsShouldRescueCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	const bool bRescue = Unit && Unit->TryChooseRescueTarget();
	return bRescue != Data.bInvert;
}

bool FNomadsShouldGoToLightCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	const bool bGo = Unit && Unit->ShouldGoToLight();
	return bGo != Data.bInvert;
}

// --- Unit: Rescue (MS1 T4) ----------------------------------------------------------------------------------------

namespace
{
	// Phases of FNomadsRescueTaskData::Phase.
	constexpr uint8 RescueToStockpile = 0;
	constexpr uint8 RescueToTarget = 1;
	constexpr uint8 RescueGiving = 2;
	constexpr uint8 RescueToWait = 3;
	constexpr uint8 RescueWaiting = 4;
	constexpr uint8 RescueTaking = 5;
	constexpr uint8 RescueToResource = 6;
	constexpr uint8 RescueSearching = 7; // it should bring something nobody knows a source of (MS4 T16)
	constexpr float RescueGrabGap = 15.0f; // cm to the plant's / water's edge, as when eating there
	constexpr int32 RescueMaxRetries = 3;

	/** Gave up: this nomad waits a moment before it chooses another rescue (else the root check loops). */
	EStateTreeRunStatus FailRescue(ANomadsUnit* Unit)
	{
		Unit->DelayRescue();
		return EStateTreeRunStatus::Failed;
	}

	/** Gave up because the source couldn't be reached: the target remembers it, so that another one is chosen. */
	EStateTreeRunStatus FailRescueSource(ANomadsUnit* Unit, const AActor* Source)
	{
		if (ANomadsUnit* Target = Unit->GetRescueTarget(); Target && Source)
		{
			Target->MarkRescueSourceFailed(Source);
		}
		return FailRescue(Unit);
	}

	/** Nothing left to do for this target (dead, or someone else got it up). */
	bool RescueIsOver(const ANomadsUnit* Unit, const ANomadsUnit* Target)
	{
		if (!IsValid(Target))
		{
			return true;
		}
		if (Target->IsDead())
		{
			Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("%s died before help came"), *Target->GetNomadName().ToString()), TEXT(" after"));
			return true;
		}
		if (!Target->IsCollapsed())
		{
			Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("%s is already up"), *Target->GetNomadName().ToString()), TEXT(" after"));
			return true;
		}
		return false;
	}

	/** Is it the one picked to bring Target something (and is there something for it to bring)? */
	bool CanBringHelp(const ANomadsUnit* Unit, const ANomadsUnit* Target, ENomadsResourceType& OutType, ANomadsResourcePatch*& OutPatch,
		ANomadsResource*& OutResource)
	{
		for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
		{
			if (Target->GetRescueBringer(Type) == Unit
				&& Unit->GetSurvival()->FindRescueSupply(Target, OutType, OutPatch, &OutResource, nullptr, &Type))
			{
				return true;
			}
		}
		return false;
	}

	/** Has it a reason to be there: a player order, or picked by the target as bringer or caller? Else it goes back to its own life. */
	bool StaysForRescue(const ANomadsUnit* Unit, const ANomadsUnit* Target)
	{
		return Unit->GetActiveOrder() == ENomadsOrderKind::Rescue || Target->GetRescueCaller() == Unit
			|| Target->GetRescueBringer(ENomadsResourceType::Water) == Unit || Target->GetRescueBringer(ENomadsResourceType::Plants) == Unit;
	}

	EStateTreeRunStatus LeaveRescueToOthers(ANomadsUnit* Unit, const ANomadsUnit* Target)
	{
		Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Others are helping %s"), *Target->GetNomadName().ToString()), TEXT(" after"));
		return EStateTreeRunStatus::Succeeded;
	}

	/** Close by: wait, and call while nobody is bringing anything. */
	void UpdateWaiting(ANomadsUnit* Unit, const ANomadsUnit* Target)
	{
		const bool bCall = Target->GetRescueCaller() == Unit;
		const ENomadsRescueStage Stage = bCall ? ENomadsRescueStage::Calling : ENomadsRescueStage::Waiting;
		if (Unit->GetRescueStage() == Stage)
		{
			return;
		}
		Unit->SetRescueStage(Stage, false);
		const FString Name = Target->GetNomadName().ToString();
		Unit->GetSurvival()->SetActivity(FString(bCall ? TEXT("calling for help for ") : TEXT("waiting beside ")) + Name);
		if (bCall)
		{
			Unit->AddLogEntry(FString::Printf(TEXT("Staying beside %s and calling for help"), *Name));
		}
	}

	EStateTreeRunStatus WalkToRescueTarget(ANomadsUnit* Unit, const ANomadsUnit* Target, FNomadsRescueTaskData& Data)
	{
		Data.Phase = RescueToTarget;
		Data.MoveId = Unit->StartMove(Target->GetActorLocation());
		return Data.MoveId.IsValid() ? EStateTreeRunStatus::Running : FailRescue(Unit);
	}

	/** At the stockpile: fill the supply, then carry it to the target. */
	EStateTreeRunStatus FetchAndCarry(ANomadsUnit* Unit, const ANomadsUnit* Target, FNomadsRescueTaskData& Data)
	{
		UNomadsSurvivalComponent* Survival = Unit->GetSurvival();
		Survival->TryPickUpSupplies(Data.Patch.Get());
		if (Survival->GetSupply(Data.Type) <= 0)
		{
			return FailRescue(Unit); // someone emptied it on the way
		}
		if (Unit->IsPlayingAction())
		{
			Data.Phase = RescueTaking; // walks on when it has taken it
			return EStateTreeRunStatus::Running;
		}
		return WalkToRescueTarget(Unit, Target, Data);
	}

	EStateTreeRunStatus StartRescueTrip(ANomadsUnit* Unit, const ANomadsUnit* Target, FNomadsRescueTaskData& Data);

	/** At a plant or water: a quick grab of one unit with the Take movement, not a gather job (MS3 T3). */
	EStateTreeRunStatus GrabAndCarry(ANomadsUnit* Unit, const ANomadsUnit* Target, FNomadsRescueTaskData& Data)
	{
		ANomadsResource* Resource = Data.Resource.Get();
		Unit->StopMove();
		Unit->ClearStandPoint();
		if (!IsValid(Resource) || Resource->IsDepleted())
		{
			return StartRescueTrip(Unit, Target, Data); // used up on the way: choose again
		}
		const FVector Where = Resource->GetActorLocation(); // the last unit removes the resource
		if (Resource->TakeUnits(1) <= 0)
		{
			return FailRescue(Unit);
		}
		Unit->GetSurvival()->AddSupply(Data.Type, 1);
		Unit->PlayTake(Where);
		Unit->AddLogEntry(FString::Printf(TEXT("Grabbed 1 %s for %s"), *ANomadsResource::GetResourceTypeName(Data.Type), *Target->GetNomadName().ToString()));
		Data.Phase = RescueTaking;
		return EStateTreeRunStatus::Running;
	}

	/** Walks to the next place it hasn't seen. False = there is none left. */
	bool SearchOnForRescue(ANomadsUnit* Unit, FNomadsRescueTaskData& Data)
	{
		UNomadsSearchComponent* Search = Unit->GetSearch();
		if (!Search->GetExploreGoal(Data.Goal))
		{
			return false;
		}
		Data.MoveId = Unit->StartMove(Data.Goal);
		if (!Data.MoveId.IsValid())
		{
			Search->MarkSeen(Data.Goal); // another one next time
		}
		return true;
	}

	void EndRescueSearch(ANomadsUnit* Unit, FNomadsRescueTaskData& Data, bool bGaveUp)
	{
		if (Data.Phase != RescueSearching)
		{
			return;
		}
		Data.Phase = RescueToWait;
		Unit->StopMove();
		Data.MoveId = FAIRequestID::InvalidRequest;
		if (UNomadsSearchComponent* Search = Unit->GetSearch())
		{
			Search->EndSearch(bGaveUp);
			Search->ClearJobWant();
		}
		if (bGaveUp)
		{
			Unit->NoteRescueSearchFailed();
		}
	}

	/** Picked to bring something nobody knows a source of: look for one. It stays in Rescuing, so the rescue is never lost. */
	bool StartRescueSearch(ANomadsUnit* Unit, const ANomadsUnit* Target, FNomadsRescueTaskData& Data)
	{
		UNomadsSearchComponent* Search = Unit->GetSearch();
		if (!Search || !Unit->MaySearchForRescue())
		{
			return false;
		}
		for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
		{
			if (Target->GetRescueBringer(Type) != Unit)
			{
				continue;
			}
			Data.Type = Type;
			Search->SetJobWant(Type);
			ENomadsResourceType Wanted;
			if (!Search->GetWanted(Wanted))
			{
				Search->ClearJobWant(); // given up on it a moment ago
				Unit->NoteRescueSearchFailed();
				return false;
			}
			Search->BeginSearch();
			Data.Phase = RescueSearching;
			Data.SearchTime = 0.0f;
			if (SearchOnForRescue(Unit, Data))
			{
				Unit->SetRescueStage(ENomadsRescueStage::OnTheWay, false);
				Unit->GetSurvival()->SetActivity(FString::Printf(TEXT("searching for %s for %s"),
					*ANomadsResource::GetResourceTypeName(Type), *Target->GetNomadName().ToString()));
				return true;
			}
			EndRescueSearch(Unit, Data, true); // everything seen already
			return false;
		}
		return false;
	}

	EStateTreeRunStatus StartRescueTrip(ANomadsUnit* Unit, const ANomadsUnit* Target, FNomadsRescueTaskData& Data)
	{
		UNomadsSurvivalComponent* Survival = Unit->GetSurvival();
		ANomadsResourcePatch* Patch = nullptr;
		Unit->ClearStandPoint();
		Data.Retries = 0;
		Data.Timer = 0.0f;
		ANomadsResource* Resource = nullptr;
		if (!CanBringHelp(Unit, Target, Data.Type, Patch, Resource))
		{
			if (!StaysForRescue(Unit, Target))
			{
				return LeaveRescueToOthers(Unit, Target);
			}
			if (StartRescueSearch(Unit, Target, Data))
			{
				return EStateTreeRunStatus::Running;
			}
			Unit->SetRescueStage(ENomadsRescueStage::OnTheWay, false);
			Survival->SetActivity(FString::Printf(TEXT("going to %s"), *Target->GetNomadName().ToString()));
			const EStateTreeRunStatus Walk = WalkToRescueTarget(Unit, Target, Data);
			Data.Phase = RescueToWait;
			return Walk;
		}
		Unit->SetRescueStage(ENomadsRescueStage::OnTheWay, true);
		Data.Patch = Patch;
		Data.Resource = Resource;
		Survival->SetActivity(FString::Printf(TEXT("bringing %s to %s"), *ANomadsResource::GetResourceTypeName(Data.Type),
			*Target->GetNomadName().ToString()));
		Survival->MoveBagToSupply(); // water / plants in the bag go into the supply, which is what gets handed over
		if (Resource)
		{
			if (Unit->IsInGatherReach(Resource))
			{
				return GrabAndCarry(Unit, Target, Data);
			}
			Data.Phase = RescueToResource;
			return StartMoveToFreeSpot(Unit, Resource, RescueGrabGap, Data.MoveId) ? EStateTreeRunStatus::Running : FailRescueSource(Unit, Resource);
		}
		if (!Patch)
		{
			return WalkToRescueTarget(Unit, Target, Data);
		}
		if (Unit->IsInDropOffReach(Patch))
		{
			return FetchAndCarry(Unit, Target, Data);
		}
		Data.Phase = RescueToStockpile;
		Data.MoveId = StartMoveToPatch(Unit, Patch, Data.AimFraction);
		return Data.MoveId.IsValid() ? EStateTreeRunStatus::Running : FailRescueSource(Unit, Patch);
	}
}

EStateTreeRunStatus FNomadsRescueTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Patch = nullptr;
	Data.Resource = nullptr;
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (Unit)
	{
		// Set here: the tag on the tree's "Set State" task is empty, so nothing else said "Rescuing" (QA T4 round 1).
		// "Only one goes", the end of a rescue order and the night / rest exceptions all read this state.
		Unit->SetUnitState(NomadsTags::Unit_State_Rescuing);
	}
	const ANomadsUnit* Target = Unit ? Unit->GetRescueTarget() : nullptr;
	if (!Target || !Unit->GetSurvival())
	{
		return EStateTreeRunStatus::Failed;
	}
	if (RescueIsOver(Unit, Target))
	{
		return EStateTreeRunStatus::Succeeded;
	}
	return StartRescueTrip(Unit, Target, Data);
}

EStateTreeRunStatus FNomadsRescueTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	UNomadsSurvivalComponent* Survival = Unit ? Unit->GetSurvival() : nullptr;
	if (!Survival)
	{
		return EStateTreeRunStatus::Failed;
	}
	ANomadsUnit* Target = Unit->GetRescueTarget();
	if (RescueIsOver(Unit, Target))
	{
		return EStateTreeRunStatus::Succeeded;
	}

	bool bSucceeded = false;
	if (Data.Phase == RescueSearching)
	{
		Data.SearchTime += DeltaTime;
		Data.Timer += DeltaTime;
		if (Data.Timer >= 0.5f)
		{
			Data.Timer = 0.0f;
			ENomadsResourceType Type;
			ANomadsResourcePatch* Patch = nullptr;
			ANomadsResource* Resource = nullptr;
			// Found some, or someone else brings it now: choose again.
			if (Target->GetRescueBringer(Data.Type) != Unit || CanBringHelp(Unit, Target, Type, Patch, Resource))
			{
				EndRescueSearch(Unit, Data, false);
				return StartRescueTrip(Unit, Target, Data);
			}
			if (Survival->IsUrgent())
			{
				Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Had to stop helping %s: too hungry or thirsty itself"), *Target->GetNomadName().ToString()), TEXT(" after"));
				return FailRescue(Unit);
			}
		}
		UNomadsSearchComponent* Search = Unit->GetSearch();
		const bool bStopped = !Data.MoveId.IsValid() || Unit->HasMoveFinished(Data.MoveId, bSucceeded);
		if (bStopped && Data.MoveId.IsValid())
		{
			Search->MarkSeen(Data.Goal);
		}
		if (Data.SearchTime >= Search->GetMaxSearchSeconds() || ((bStopped || Search->HasSeen(Data.Goal)) && !SearchOnForRescue(Unit, Data)))
		{
			EndRescueSearch(Unit, Data, true); // then it waits beside the target, like before
			return StartRescueTrip(Unit, Target, Data);
		}
		return EStateTreeRunStatus::Running;
	}
	if (Data.Phase == RescueToWait || Data.Phase == RescueWaiting)
	{
		Data.Timer += DeltaTime;
		if (Data.Timer >= 1.0f)
		{
			// Things change: it was given something, or the one who was fetching gave up.
			Data.Timer = 0.0f;
			ENomadsResourceType Type;
			ANomadsResourcePatch* Patch = nullptr;
			ANomadsResource* Resource = nullptr;
			if (CanBringHelp(Unit, Target, Type, Patch, Resource))
			{
				return StartRescueTrip(Unit, Target, Data);
			}
			if (!StaysForRescue(Unit, Target))
			{
				return LeaveRescueToOthers(Unit, Target);
			}
			if (Survival->IsUrgent())
			{
				Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Had to leave %s: too hungry or thirsty itself"), *Target->GetNomadName().ToString()), TEXT(" after"));
				return FailRescue(Unit);
			}
		}
		if (Data.Phase == RescueToWait)
		{
			const float Gap = MeetGap(Unit, Target);
			const bool bMoveEnded = Unit->HasMoveFinished(Data.MoveId, bSucceeded);
			// Others may already stand around the target: a bit further out will do.
			if (Gap <= Survival->GetWaitDistance() || (bMoveEnded && Gap <= 2.0f * Survival->GetWaitDistance()))
			{
				Unit->StopMove();
				Data.Phase = RescueWaiting;
			}
			else if (bMoveEnded)
			{
				if (++Data.Retries > RescueMaxRetries)
				{
					Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Couldn't reach %s"), *Target->GetNomadName().ToString()), TEXT(" after"));
					return FailRescue(Unit);
				}
				Data.MoveId = Unit->StartMove(Target->GetActorLocation());
			}
		}
		if (Data.Phase == RescueWaiting)
		{
			Unit->FaceTowards(Target->GetActorLocation()); // the crowd may push it a little
			UpdateWaiting(Unit, Target);
		}
		return EStateTreeRunStatus::Running;
	}

	if (Data.Phase == RescueTaking)
	{
		return Unit->IsPlayingAction() ? EStateTreeRunStatus::Running : WalkToRescueTarget(Unit, Target, Data);
	}

	// On the way to fetch, and the target now counts on someone else (it has it in hand, or this one can't any more).
	if ((Data.Phase == RescueToStockpile || Data.Phase == RescueToResource) && Target->GetRescueBringer(Data.Type) != Unit)
	{
		return StartRescueTrip(Unit, Target, Data);
	}

	if (Data.Phase == RescueToResource)
	{
		ANomadsResource* Resource = Data.Resource.Get();
		if (!IsValid(Resource) || Resource->IsDepleted())
		{
			return StartRescueTrip(Unit, Target, Data);
		}
		const bool bMoveEnded = Unit->HasMoveFinished(Data.MoveId, bSucceeded);
		if (Unit->IsInGatherReach(Resource) || (bMoveEnded && bSucceeded))
		{
			return GrabAndCarry(Unit, Target, Data);
		}
		if (bMoveEnded && (++Data.Retries > RescueMaxRetries || !StartMoveToFreeSpot(Unit, Resource, RescueGrabGap, Data.MoveId)))
		{
			Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Couldn't reach the %s"), *ANomadsResource::GetResourceTypeName(Data.Type)), TEXT(" after"));
			return FailRescueSource(Unit, Resource);
		}
		return EStateTreeRunStatus::Running;
	}

	if (Data.Phase == RescueToStockpile)
	{
		ANomadsResourcePatch* Patch = Data.Patch.Get();
		if (!Patch)
		{
			return FailRescue(Unit);
		}
		if (Unit->IsInDropOffReach(Patch))
		{
			Unit->StopMove();
			return FetchAndCarry(Unit, Target, Data);
		}
		if (Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			if (++Data.Retries > RescueMaxRetries)
			{
				Unit->LogAction(NomadsTags::Unit_State_Rescuing, TEXT("Couldn't reach the stockpile"), TEXT(" after"));
				return FailRescueSource(Unit, Patch);
			}
			Data.MoveId = StartMoveToPatch(Unit, Patch, Data.AimFraction);
		}
		return EStateTreeRunStatus::Running;
	}

	if (Data.Phase == RescueToTarget)
	{
		if (MeetGap(Unit, Target) <= Data.GiveReach)
		{
			Unit->StopMove();
			Unit->FaceTowards(Target->GetActorLocation());
			Data.Phase = RescueGiving;
			Data.Timer = 0.0f;
			Unit->SetRescueStage(ENomadsRescueStage::Helping, true);
			Survival->SetActivity(FString::Printf(TEXT("helping %s"), *Target->GetNomadName().ToString()));
		}
		else if (Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			if (++Data.Retries > RescueMaxRetries)
			{
				Unit->LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Couldn't reach %s"), *Target->GetNomadName().ToString()), TEXT(" after"));
				return FailRescue(Unit);
			}
			return WalkToRescueTarget(Unit, Target, Data);
		}
		return EStateTreeRunStatus::Running;
	}

	// RescueGiving
	if (Target->GetSurvival()->GetNeedAmount(Data.Type) < Target->GetSurvival()->GetCollapseThreshold())
	{
		return StartRescueTrip(Unit, Target, Data); // another helper met this need first; the other one is still open
	}
	Data.Timer += DeltaTime;
	if (Data.Timer < Survival->GetRescueSeconds())
	{
		return EStateTreeRunStatus::Running;
	}
	if (!Survival->GiveRescueUnit(Target, Data.Type))
	{
		return FailRescue(Unit);
	}
	// The other need may still be at 100 %: one more trip.
	return Target->GetSurvival()->IsAtCollapse() ? StartRescueTrip(Unit, Target, Data) : EStateTreeRunStatus::Succeeded;
}

void FNomadsRescueTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	if (Unit)
	{
		EndRescueSearch(Unit, Data, false);
	}
	StopIfStillMoving(Unit, Data.MoveId);
	if (Unit)
	{
		Unit->SetRescueStage(ENomadsRescueStage::None, false);
	}
	if (Unit && Unit->GetSurvival())
	{
		Unit->GetSurvival()->SetActivity(FString()); // also when interrupted by an order, a rest or a collapse
	}
}

// --- Unit: Should Leave / Unit: Leave (MS3 T22) -------------------------------------------------------------------

bool FNomadsShouldLeaveCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetUnit(Data.AIController);
	const bool bLeave = Unit && Unit->ShouldLeave();
	return bLeave != Data.bInvert;
}

namespace
{
	// Phases of FNomadsLeaveTaskData::Phase.
	constexpr uint8 LeaveToStockpile = 0;
	constexpr uint8 LeavePuttingDown = 1;
	constexpr uint8 LeaveTaking = 2;
	constexpr uint8 LeaveToEdge = 3;
	constexpr float LeaveRetrySeconds = 2.0f; // the walk to the edge ended short: try again (the journey handles a nomad that stays stuck)
	constexpr float LeaveStuckSeconds = 60.0f; // no closer to the stockpile for this long: give up (like the journey's walk limit)
	constexpr float LeaveProgressCm = 100.0f;

	/** True if a visit to the stockpile would change nothing: it is empty and there is no bag to put down. */
	bool HasNothingToPack(const ANomadsUnit* Unit, const ANomadsResourcePatch* Patch, ENomadsPackMode Mode)
	{
		for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants, ENomadsResourceType::Wood, ENomadsResourceType::Rock })
		{
			if (Patch->GetStoredAmount(Type) > 0)
			{
				return false;
			}
		}
		return Mode == ENomadsPackMode::SupplyOnly || Unit->GetCarriedTotal() == 0;
	}

	/** Nomads that share what is left in this stockpile: alive, leaving and not packed there yet (the asking one included). */
	int32 CountUnpacked(const UWorld* World, const ANomadsResourcePatch* Patch)
	{
		int32 Count = 0;
		for (TActorIterator<ANomadsUnit> It(World); It; ++It)
		{
			Count += It->IsLeaving() && !It->HasPacked() && !It->HasPackedAt(Patch) && !It->IsDead() ? 1 : 0;
		}
		return FMath::Max(1, Count);
	}

	/** Fills the supply, then (unless SupplyOnly) the bag, water and plants first. At most a fair share of each type. */
	void PackFrom(ANomadsUnit* Unit, ANomadsResourcePatch* Patch, ENomadsPackMode Mode)
	{
		UNomadsSurvivalComponent* Survival = Unit->GetSurvival();
		const int32 Sharing = CountUnpacked(Unit->GetWorld(), Patch);
		FString Packed;
		FVector Pile = FVector::ZeroVector;
		for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants, ENomadsResourceType::Wood, ENomadsResourceType::Rock })
		{
			int32 Share = FMath::DivideAndRoundUp(Patch->GetStoredAmount(Type), Sharing);
			if (Share <= 0)
			{
				continue;
			}
			const FVector ThisPile = Patch->GetPileLocation(Type); // read first: the last unit removes the pile
			int32 Taken = 0;
			if (Survival && UNomadsSurvivalComponent::IsSupplyType(Type))
			{
				const int32 Room = FMath::Max(0, Survival->GetMaxSupply() - Survival->GetSupply(Type));
				Taken = Survival->AddSupply(Type, Patch->Withdraw(Type, FMath::Min(Share, Room)));
				Share -= Taken;
			}
			const int32 BagRoom = FMath::Max(0, Unit->GetCarryCapacity() - Unit->GetCarriedTotal());
			if (Mode == ENomadsPackMode::AsMuchAsPossible && Share > 0 && BagRoom > 0)
			{
				Taken += Unit->AddCarried(Type, Patch->Withdraw(Type, FMath::Min(Share, BagRoom)));
			}
			if (Taken > 0)
			{
				Pile = ThisPile;
				Packed += FString::Printf(TEXT("%s%d %s"), Packed.IsEmpty() ? TEXT("") : TEXT(", "), Taken, *ANomadsResource::GetResourceTypeName(Type));
			}
		}
		Unit->AddLogEntry(Packed.IsEmpty() ? FString(TEXT("Nothing to pack in the stockpile")) : TEXT("Packed ") + Packed);
		if (!Packed.IsEmpty())
		{
			Unit->PlayTake(Pile);
		}
	}

	EStateTreeRunStatus WalkToEdge(ANomadsUnit* Unit, const UNomadsJourneySubsystem* Journey, FNomadsLeaveTaskData& Data)
	{
		Unit->SetPacked();
		Data.Phase = LeaveToEdge;
		Data.Timer = 0.0f;
		Data.MoveId = Journey->IsAtLeaveEdge(Unit) ? FAIRequestID::InvalidRequest : Unit->StartMove(Journey->GetLeaveSpot(Unit));
		return EStateTreeRunStatus::Running;
	}

	/** Is it worth a visit after the first stockpile: does it hold something there is still room for? */
	bool HasRoomForStock(const ANomadsUnit* Unit, const ANomadsResourcePatch* Patch, ENomadsPackMode Mode)
	{
		const UNomadsSurvivalComponent* Survival = Unit->GetSurvival();
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			if (Patch->GetStoredAmount(Type) > 0
				&& ((Mode == ENomadsPackMode::AsMuchAsPossible && !Unit->IsCarryFull())
					|| (Survival && UNomadsSurvivalComponent::IsSupplyType(Type) && Survival->GetSupply(Type) < Survival->GetMaxSupply())))
			{
				return true;
			}
		}
		return false;
	}

	/** The next stockpile to pack at (MS4 T8): those with water or plants first, then the nearest. Null = done. */
	ANomadsResourcePatch* FindNextPackStop(const ANomadsUnit* Unit, const UNomadsJourneySubsystem* Journey)
	{
		TArray<ANomadsResourcePatch*> Stockpiles;
		Stockpiles.Add(Journey->GetStockpile());
		if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(Unit))
		{
			for (const ANomadsSite* Site : Camp->GetSites())
			{
				Stockpiles.AddUnique(IsValid(Site) ? Cast<ANomadsResourcePatch>(Site->GetFinishedActor()) : nullptr);
			}
		}
		const ENomadsPackMode Mode = Journey->GetPackMode();
		const bool bFirst = !Unit->HasPackedAnywhere(); // the bag goes down there, so there is room for everything
		ANomadsResourcePatch* Best = nullptr;
		double BestScore = TNumericLimits<double>::Max();
		for (ANomadsResourcePatch* Patch : Stockpiles)
		{
			if (!IsValid(Patch) || Unit->HasPackedAt(Patch) || (bFirst ? HasNothingToPack(Unit, Patch, Mode) : !HasRoomForStock(Unit, Patch, Mode)))
			{
				continue;
			}
			const bool bFood = Patch->GetStoredAmount(ENomadsResourceType::Water) > 0 || Patch->GetStoredAmount(ENomadsResourceType::Plants) > 0;
			const double Score = FVector::Dist2D(Unit->GetActorLocation(), Patch->GetActorLocation()) + (bFood ? 0.0 : 1000000.0);
			if (Score < BestScore)
			{
				BestScore = Score;
				Best = Patch;
			}
		}
		return Best;
	}

	/** On to the next stockpile, or to the edge when there is none (left). */
	EStateTreeRunStatus WalkToNextStop(ANomadsUnit* Unit, const UNomadsJourneySubsystem* Journey, FNomadsLeaveTaskData& Data)
	{
		while (ANomadsResourcePatch* Patch = Unit->HasPacked() ? nullptr : FindNextPackStop(Unit, Journey))
		{
			Data.Patch = Patch;
			Data.Phase = LeaveToStockpile;
			Data.MoveId = FAIRequestID::InvalidRequest;
			Data.Timer = 0.0f;
			Data.RetryWait = 0.0f;
			Data.Closest = TNumericLimits<float>::Max();
			if (!Unit->IsInDropOffReach(Patch))
			{
				Data.MoveId = StartMoveToPatch(Unit, Patch, Data.AimFraction);
				if (!Data.MoveId.IsValid())
				{
					Unit->NotePackedAt(Patch); // no way there: leave with what it has
					continue;
				}
			}
			Unit->LogAction(NomadsTags::Unit_State_Leaving, TEXT("Packing for the move"), TEXT(" for"));
			return EStateTreeRunStatus::Running;
		}
		return WalkToEdge(Unit, Journey, Data);
	}
}

EStateTreeRunStatus FNomadsLeaveTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Patch = nullptr;
	Data.Timer = 0.0f;
	Data.RetryWait = 0.0f;
	Data.Closest = TNumericLimits<float>::Max();
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	const UNomadsJourneySubsystem* Journey = Unit ? UNomadsJourneySubsystem::Get(Unit) : nullptr;
	if (!Journey || !Unit->IsLeaving())
	{
		return EStateTreeRunStatus::Failed;
	}
	// Set here, not only by the tree's "Set State" task: without this state "Should Leave" stays true and restarts the walk every tick.
	Unit->SetUnitState(NomadsTags::Unit_State_Leaving);
	Unit->ClearStandPoint();
	if (!Unit->HasPacked() && !Unit->HasPackedAnywhere() && Journey->GetStockpile() && !FindNextPackStop(Unit, Journey))
	{
		Unit->AddLogEntry(TEXT("Nothing to pack in the stockpile"));
	}
	return WalkToNextStop(Unit, Journey, Data);
}

EStateTreeRunStatus FNomadsLeaveTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetUnit(Data.AIController);
	const UNomadsJourneySubsystem* Journey = Unit ? UNomadsJourneySubsystem::Get(Unit) : nullptr;
	if (!Journey || !Unit->IsLeaving())
	{
		return EStateTreeRunStatus::Succeeded; // cancelled or arrived
	}
	ANomadsResourcePatch* Patch = Data.Patch.Get();
	bool bSucceeded = false;
	switch (Data.Phase)
	{
	case LeaveToStockpile:
		if (!Patch)
		{
			return WalkToNextStop(Unit, Journey, Data);
		}
		if (!Unit->IsInDropOffReach(Patch))
		{
			// A walk that ends short (crowding) is tried again after a moment; no closer for LeaveStuckSeconds (ended or not) gives up.
			const float Distance = static_cast<float>(FVector::Dist2D(Unit->GetActorLocation(), Patch->GetActorLocation()));
			if (Distance < Data.Closest - LeaveProgressCm)
			{
				Data.Closest = Distance;
				Data.Timer = 0.0f;
			}
			else
			{
				Data.Timer += DeltaTime;
			}
			if (Data.Timer < LeaveStuckSeconds)
			{
				if (!Unit->HasMoveFinished(Data.MoveId, bSucceeded))
				{
					return EStateTreeRunStatus::Running;
				}
				Data.RetryWait += DeltaTime; // not at once: a crowd needs time to move on
				if (Data.RetryWait < LeaveRetrySeconds)
				{
					return EStateTreeRunStatus::Running;
				}
				Data.RetryWait = 0.0f;
				Data.MoveId = StartMoveToPatch(Unit, Patch, Data.AimFraction);
				if (Data.MoveId.IsValid())
				{
					return EStateTreeRunStatus::Running;
				}
			}
			Unit->AddLogEntry(TEXT("Couldn't reach the stockpile: leaving without packing there"));
			Unit->NotePackedAt(Patch);
			return WalkToNextStop(Unit, Journey, Data);
		}
		Unit->StopMove();
		if (Journey->GetPackMode() == ENomadsPackMode::AsMuchAsPossible && !Unit->HasPackedAnywhere())
		{
			Unit->DropOffAll(Patch); // the bag goes down first, so that everyone gets a fair share of it
		}
		Data.Phase = LeavePuttingDown;
		return EStateTreeRunStatus::Running;

	case LeavePuttingDown:
		if (Unit->IsPlayingAction())
		{
			return EStateTreeRunStatus::Running;
		}
		if (Patch)
		{
			PackFrom(Unit, Patch, Journey->GetPackMode());
			Unit->NotePackedAt(Patch); // now, not after the take movement: the others' shares must not count this one
		}
		Data.Phase = LeaveTaking;
		return EStateTreeRunStatus::Running;

	case LeaveTaking:
		return Unit->IsPlayingAction() ? EStateTreeRunStatus::Running : WalkToNextStop(Unit, Journey, Data);

	default: // LeaveToEdge: walk to the own spot and wait there
		if (Journey->IsAtLeaveEdge(Unit))
		{
			Unit->StopMove();
			Data.MoveId = FAIRequestID::InvalidRequest;
		}
		else if (!Data.MoveId.IsValid() || Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			Data.Timer += DeltaTime;
			if (Data.Timer >= LeaveRetrySeconds)
			{
				Data.Timer = 0.0f;
				Data.MoveId = Unit->StartMove(Journey->GetLeaveSpot(Unit));
			}
		}
		return EStateTreeRunStatus::Running;
	}
}

void FNomadsLeaveTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	StopIfStillMoving(GetUnit(Data.AIController), Data.MoveId);
}
