#include "NomadsSiteNodes.h"
#include "AIController.h"
#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Campsite/NomadsSite.h"
#include "EngineUtils.h"
#include "Environment/NomadsTimeWeather.h"
#include "Log/NomadsActivityLogComponent.h"
#include "NomadsGameplayTags.h"
#include "NomadsResourcePatch.h"
#include "NomadsUnit.h"
#include "Search/NomadsSearchComponent.h"
#include "StateTreeExecutionContext.h"
#include "Status/NomadsStatusComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NomadsSiteNodes)

namespace
{
	/** The unit the AI controller is driving, or null. (Own name: Unreal may compile several .cpp files as one.) */
	ANomadsUnit* GetSiteUnit(const AAIController* AIController)
	{
		return AIController ? Cast<ANomadsUnit>(AIController->GetPawn()) : nullptr;
	}
}

// --- Unit: Should Build + Unit: Build -----------------------------------------------------------------------------

bool FNomadsShouldBuildCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	const bool bBuild = Unit && Unit->ShouldBuild();
	return bBuild != Data.bInvert;
}

namespace
{
	// Phases of FNomadsBuildTaskData::Phase.
	constexpr uint8 BuildToSite = 0;
	constexpr uint8 BuildPuttingDown = 1; // at the site
	constexpr uint8 BuildWorking = 2;
	constexpr uint8 BuildToPatch = 3; // to fetch material, or to put a full bag down
	constexpr uint8 BuildAtPatch = 4;
	constexpr uint8 BuildWaiting = 5; // nothing to do right now, or about to search
	constexpr float BuildLookAgainSeconds = 2.0f;
	constexpr float BuildStuckSeconds = 30.0f; // no closer for this long: try another way
	constexpr float BuildProgressCm = 50.0f;
	constexpr float BuildGiveUpSeconds = 30.0f; // after a walk that failed, no site picks it for this long
	constexpr float BuildBoredSeconds = 30.0f; // like the other actions without units (OtherBoredSeconds)

	/** Ends the job without a word: the site picks it, or someone nearer, again when there is something to do. */
	EStateTreeRunStatus LeaveQuietly(ANomadsUnit* Unit, float RetryDelay = 0.0f)
	{
		Unit->LeaveSite();
		if (RetryDelay > 0.0f)
		{
			Unit->DelaySiteWork(RetryDelay);
		}
		return EStateTreeRunStatus::Succeeded;
	}

	EStateTreeRunStatus GiveUpSite(ANomadsUnit* Unit, const TCHAR* Goal)
	{
		Unit->AddLogEntry(FString::Printf(TEXT("Couldn't reach the %s (gave up the job)"), Goal));
		return LeaveQuietly(Unit, BuildGiveUpSeconds);
	}

	/** Waits where it is, and looks again every BuildLookAgainSeconds. */
	EStateTreeRunStatus WaitHere(FNomadsBuildTaskData& Data)
	{
		Data.Phase = BuildWaiting;
		Data.Timer = 0.0f;
		Data.MoveId = FAIRequestID::InvalidRequest;
		return EStateTreeRunStatus::Running;
	}

	/** Starts (or starts again) the walk of this phase. False = no way. */
	bool StartBuildWalk(ANomadsUnit* Unit, FNomadsBuildTaskData& Data, uint8 Phase)
	{
		Data.Phase = Phase;
		Data.Timer = 0.0f;
		Data.Closest = TNumericLimits<float>::Max();
		if (Phase == BuildToSite)
		{
			Data.MoveId = Unit->StartMoveToSite(Data.Site.Get(), Data.StandGap);
		}
		else
		{
			Unit->ClearStandPoint();
			const ANomadsResourcePatch* Patch = Data.Patch.Get();
			Data.MoveId = Patch ? Unit->StartMoveToPatch(Patch, Data.AimFraction) : FAIRequestID::InvalidRequest;
		}
		return Data.MoveId.IsValid();
	}

	/** Waits beside its site. A search may have ended far away: it walks back first (arriving asks for the next step again). */
	EStateTreeRunStatus WaitAtSite(ANomadsUnit* Unit, FNomadsBuildTaskData& Data)
	{
		if (Unit->IsInSiteReach(Data.Site.Get()) || !StartBuildWalk(Unit, Data, BuildToSite))
		{
			return WaitHere(Data);
		}
		Unit->LogAction(NomadsTags::Unit_State_Building, FString::Printf(TEXT("Going back to the %s to wait (%.0f m)"), ANomadsUnit::GetSiteName(Data.Site.Get()),
			FVector::Dist2D(Unit->GetActorLocation(), Data.Site->GetActorLocation()) / 100.0f), TEXT(" for"));
		return EStateTreeRunStatus::Running;
	}

	/** One tick of a walk. Succeeded = there; Failed = every try used up. */
	EStateTreeRunStatus TickBuildWalk(ANomadsUnit* Unit, FNomadsBuildTaskData& Data, float DeltaTime)
	{
		const bool bToSite = Data.Phase == BuildToSite;
		const AActor* Goal = bToSite ? static_cast<const AActor*>(Data.Site.Get()) : Data.Patch.Get();
		if (!Goal)
		{
			return EStateTreeRunStatus::Failed;
		}
		if (Unit->AreFeetHeld())
		{
			return EStateTreeRunStatus::Running;
		}
		bool bSucceeded = false;
		const bool bEnded = Unit->HasMoveFinished(Data.MoveId, bSucceeded);
		if (bToSite)
		{
			// To the end of the walk, not just into reach: each builder has its own place around the site.
			if (bEnded && Unit->IsInSiteReach(Data.Site.Get()))
			{
				return EStateTreeRunStatus::Succeeded;
			}
		}
		else if (Unit->IsInDropOffReach(Data.Patch.Get()))
		{
			return EStateTreeRunStatus::Succeeded;
		}
		const float Distance = static_cast<float>(FVector::Dist2D(Unit->GetActorLocation(), Goal->GetActorLocation()));
		if (Distance < Data.Closest - BuildProgressCm)
		{
			Data.Closest = Distance;
			Data.Timer = 0.0f;
		}
		Data.Timer += DeltaTime;
		if (!bEnded && Data.Timer < BuildStuckSeconds)
		{
			return EStateTreeRunStatus::Running;
		}
		// Close enough to work, only its own place is out of reach (a crowd).
		if (bToSite && Unit->IsInSiteReach(Data.Site.Get()))
		{
			return EStateTreeRunStatus::Succeeded;
		}
		return Data.Retries++ < Data.MaxRetries && StartBuildWalk(Unit, Data, Data.Phase) ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;
	}

	/** The nearest stockpile that holds this type. */
	ANomadsResourcePatch* FindStockOf(const ANomadsUnit* Unit, ENomadsResourceType Type)
	{
		ANomadsResourcePatch* Best = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (TActorIterator<ANomadsResourcePatch> It(Unit->GetWorld()); It; ++It)
		{
			const double Distance = FVector::Dist2D(Unit->GetActorLocation(), It->GetActorLocation());
			if (It->GetStoredAmount(Type) > 0 && Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = *It;
			}
		}
		return Best;
	}

	/** Puts down up to Count units the site doesn't need, right here. Returns how many. */
	int32 DropUnneeded(ANomadsUnit* Unit, const ANomadsSite* Site, int32 Count)
	{
		UNomadsCampsite* Camp = UNomadsCampsite::Get(Unit);
		int32 Dropped = 0;
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			const int32 Units = FMath::Min(Unit->GetCarriedAmount(Type), Count - Dropped);
			if (Camp && Units > 0 && Site->GetMissing(Type) == 0 && Camp->DropLoose(Type, Units, Unit->GetActorLocation()))
			{
				Unit->AddCarried(Type, -Units);
				Unit->AddLogEntry(FString::Printf(TEXT("Put %d %s on the ground to make room"), Units, *ANomadsResource::GetResourceTypeName(Type)));
				Dropped += Units;
			}
		}
		return Dropped;
	}

	/** What comes next for its site? Called on entering the state and after every step. */
	EStateTreeRunStatus NextBuildStep(ANomadsUnit* Unit, FNomadsBuildTaskData& Data)
	{
		Unit->SetWorkingOnSite(false);
		ANomadsSite* Site = Unit->GetSite();
		Data.Site = Site;
		if (!Site)
		{
			return LeaveQuietly(Unit);
		}
		if (Unit->IsGatheringForSite())
		{
			if (Unit->HasGatherTarget() && !Unit->IsCarryFull() && !Unit->IsSiteNeedCovered())
			{
				return EStateTreeRunStatus::Succeeded; // back from a rest or a rescue: on with the gathering, work done is kept
			}
			Unit->ClearGatherTarget();
		}
		Unit->ClearSiteClaim();
		UNomadsSearchComponent* Search = Unit->GetSearch();
		if (Search)
		{
			Search->ClearJobWant();
		}

		int32 Missing = 0;
		bool bHasSome = false;
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			const int32 Lacks = Site->GetMissing(Type);
			Missing += Lacks;
			bHasSome |= Lacks > 0 && Unit->GetCarriedAmount(Type) > 0;
		}
		if (Missing == 0 && Site->IsFinished())
		{
			return LeaveQuietly(Unit);
		}

		// 1. Bring what is in the bag, or go and work. The walk ends in one or the other.
		if (bHasSome || Missing == 0)
		{
			if (Unit->IsInSiteReach(Site))
			{
				Data.Phase = BuildToSite;
				Data.MoveId = FAIRequestID::InvalidRequest;
				return EStateTreeRunStatus::Running; // the next tick sees that it is there
			}
			if (!StartBuildWalk(Unit, Data, BuildToSite))
			{
				return GiveUpSite(Unit, ANomadsUnit::GetSiteName(Site));
			}
			Unit->LogAction(NomadsTags::Unit_State_Building, FString::Printf(TEXT("Heading to the %s to %s (%.0f m)"), ANomadsUnit::GetSiteName(Site),
				bHasSome ? TEXT("bring material") : TEXT("build it"),
				FVector::Dist2D(Unit->GetActorLocation(), Site->GetActorLocation()) / 100.0f), TEXT(" for"));
			return EStateTreeRunStatus::Running;
		}

		// 2. Get something nobody else is getting: from a stockpile, else from a place it knows.
		ENomadsResourceType Unknown = ENomadsResourceType::Wood;
		bool bUnknown = false;
		for (const bool bFromStock : { true, false })
		{
			for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
			{
				const int32 Wanted = FMath::Min(Unit->GetUnclaimedForSite(Site, Type), Unit->GetCarryCapacity());
				if (Wanted <= 0)
				{
					continue;
				}
				ANomadsResourcePatch* Stock = bFromStock ? FindStockOf(Unit, Type) : nullptr;
				ANomadsResource* Resource = bFromStock ? nullptr : Unit->FindForSite(Type);
				if (!Stock && !Resource)
				{
					bUnknown |= !bFromStock;
					Unknown = bFromStock ? Unknown : Type;
					continue;
				}

				if (Unit->IsCarryFull())
				{
					// No room: a stockpile takes the bag. Without one, what is in the way goes on the ground here.
					Data.Patch = Unit->FindNearestPatch();
					if (Data.Patch.IsValid())
					{
						return StartBuildWalk(Unit, Data, BuildToPatch) ? EStateTreeRunStatus::Running : GiveUpSite(Unit, TEXT("stockpile"));
					}
					if (DropUnneeded(Unit, Site, Wanted) == 0)
					{
						return LeaveQuietly(Unit, BuildGiveUpSeconds);
					}
				}
				Data.Type = Type;
				Unit->SetSiteClaim(Type, FMath::Min(Wanted, Unit->GetCarryCapacity() - Unit->GetCarriedTotal()));
				if (Stock)
				{
					Data.Patch = Stock;
					if (!StartBuildWalk(Unit, Data, BuildToPatch))
					{
						return GiveUpSite(Unit, TEXT("stockpile"));
					}
					Unit->LogAction(NomadsTags::Unit_State_Building, FString::Printf(TEXT("Heading to the stockpile to fetch %s for the %s"),
						*ANomadsResource::GetResourceTypeName(Type), ANomadsUnit::GetSiteName(Site)), TEXT(" for"));
					return EStateTreeRunStatus::Running;
				}
				Unit->SetGatherTarget(Resource);
				Unit->SetGatheringForSite(true); // after SetGatherTarget, which starts a job of its own
				return EStateTreeRunStatus::Succeeded; // on to the Gathering state, and back here with the material
			}
		}

		// 3. It knows no place for it: search (the tree's "Should Search" takes over). Given up for now: the picked ones go.
		if (bUnknown && Search)
		{
			Search->SetJobWant(Unknown);
			if (Search->ShouldSearch())
			{
				Unit->SetSiteClaim(Unknown, Unit->GetUnclaimedForSite(Site, Unknown));
				return WaitHere(Data); // for the tree, one tick
			}
			if (Unit->IsSiteJobFromPlayer())
			{
				return WaitAtSite(Unit, Data); // without a claim: someone else may know a place
			}
			return LeaveQuietly(Unit, UNomadsCampSettings::Get(Unit)->SearchRetrySeconds);
		}

		// 4. Others are bringing the rest. One the player added waits, the others go back to their own things.
		return Unit->IsSiteJobFromPlayer() ? WaitAtSite(Unit, Data) : LeaveQuietly(Unit);
	}

	EStateTreeRunStatus ArriveAtSite(ANomadsUnit* Unit, FNomadsBuildTaskData& Data)
	{
		ANomadsSite* Site = Data.Site.Get();
		Data.Retries = 0;
		Unit->StopMove();
		Unit->SetStandPoint(Unit->GetActorLocation());
		Unit->FaceTowards(Site->GetActorLocation());
		if (Unit->DropOffAtSite(Site) > 0)
		{
			Data.Phase = BuildPuttingDown;
			return EStateTreeRunStatus::Running;
		}
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			if (Site->GetMissing(Type) > 0)
			{
				return NextBuildStep(Unit, Data); // someone else's load came first
			}
		}
		if (Site->IsFinished())
		{
			return NextBuildStep(Unit, Data);
		}
		Data.Phase = BuildWorking;
		Unit->SetWorkingOnSite(true);
		Unit->RollActionBoredom(NomadsTags::Unit_State_Building, ENomadsOrderKind::Build, BuildBoredSeconds);
		Unit->LogAction(NomadsTags::Unit_State_Building, FString::Printf(TEXT("Building the %s"), ANomadsUnit::GetSiteName(Site)), TEXT(" for"));
		return EStateTreeRunStatus::Running;
	}

	EStateTreeRunStatus ArriveAtPatch(ANomadsUnit* Unit, FNomadsBuildTaskData& Data)
	{
		ANomadsResourcePatch* Patch = Data.Patch.Get();
		Data.Retries = 0;
		Unit->StopMove();
		Data.Phase = BuildAtPatch;
		if (Unit->IsCarryFull())
		{
			return Unit->DropOffAll(Patch) > 0 ? EStateTreeRunStatus::Running : LeaveQuietly(Unit, BuildGiveUpSeconds);
		}
		const FVector Pile = Patch->GetPileLocation(Data.Type); // read first: the last unit removes the pile
		const int32 Room = Unit->GetCarryCapacity() - Unit->GetCarriedTotal();
		const int32 Taken = Patch->Withdraw(Data.Type, FMath::Min3(Room, Unit->GetSiteClaim(Data.Type), Patch->GetStoredAmount(Data.Type)));
		if (Taken > 0)
		{
			Unit->AddCarried(Data.Type, Taken);
			Unit->LogAction(NomadsTags::Unit_State_Building, FString::Printf(TEXT("Took %d %s from the stockpile for the %s"), Taken,
				*ANomadsResource::GetResourceTypeName(Data.Type), ANomadsUnit::GetSiteName(Data.Site.Get())), TEXT(""), true);
			if (UNomadsActivityLogComponent* Log = Unit->GetActivityLog())
			{
				Log->CloseLine(NomadsTags::Unit_State_Building); // stays, whatever comes next
			}
			Unit->PlayTake(Pile);
		}
		return EStateTreeRunStatus::Running;
	}
}

EStateTreeRunStatus FNomadsBuildTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Retries = 0;
	Data.Timer = 0.0f;
	Data.Patch = nullptr;
	ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	// Here too, not only by "Set State": without this state "Should Build" stays true and restarts the task every tick.
	Unit->SetUnitState(NomadsTags::Unit_State_Building);
	Unit->StopMove(); // whatever it was walking to
	return NextBuildStep(Unit, Data);
}

EStateTreeRunStatus FNomadsBuildTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	ANomadsSite* Site = Unit->GetSite();
	if (!Site)
	{
		return LeaveQuietly(Unit); // finished, removed, or sent away
	}
	if (Site != Data.Site.Get())
	{
		return NextBuildStep(Unit, Data); // the player moved it to another site
	}
	switch (Data.Phase)
	{
	case BuildToSite:
	{
		const bool bThere = !Data.MoveId.IsValid() && Unit->IsInSiteReach(Site);
		const EStateTreeRunStatus Walk = bThere ? EStateTreeRunStatus::Succeeded : TickBuildWalk(Unit, Data, DeltaTime);
		return Walk == EStateTreeRunStatus::Succeeded ? ArriveAtSite(Unit, Data)
			: Walk == EStateTreeRunStatus::Failed ? GiveUpSite(Unit, ANomadsUnit::GetSiteName(Site)) : Walk;
	}
	case BuildToPatch:
	{
		if (!Data.Patch.IsValid())
		{
			return NextBuildStep(Unit, Data); // that stockpile was removed
		}
		const EStateTreeRunStatus Walk = TickBuildWalk(Unit, Data, DeltaTime);
		return Walk == EStateTreeRunStatus::Succeeded ? ArriveAtPatch(Unit, Data)
			: Walk == EStateTreeRunStatus::Failed ? GiveUpSite(Unit, TEXT("stockpile")) : Walk;
	}
	case BuildPuttingDown:
	case BuildAtPatch:
		return Unit->IsPlayingAction() ? EStateTreeRunStatus::Running : NextBuildStep(Unit, Data);

	case BuildWorking:
		if (Unit->AreFeetHeld())
		{
			return EStateTreeRunStatus::Running; // hands are busy
		}
		if (Unit->GetsBoredOfAction(DeltaTime)) // it has left the site then
		{
			return EStateTreeRunStatus::Succeeded;
		}
		if (!Unit->IsInSiteReach(Site))
		{
			return NextBuildStep(Unit, Data);
		}
		Unit->FaceTowards(Site->GetActorLocation());
		Unit->AddStamina(-Unit->GetGatherStaminaDrainPerSecond() * DeltaTime);
		Site->AddWork(DeltaTime);
		return Site->IsFinished() ? LeaveQuietly(Unit) : EStateTreeRunStatus::Running;

	default: // BuildWaiting
		Data.Timer += DeltaTime;
		return Data.Timer < BuildLookAgainSeconds ? EStateTreeRunStatus::Running : NextBuildStep(Unit, Data);
	}
}

void FNomadsBuildTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	if (ANomadsUnit* Unit = GetSiteUnit(Data.AIController))
	{
		Unit->SetWorkingOnSite(false);
		Unit->ClearStandPoint();
		bool bSucceeded = false;
		if (Data.MoveId.IsValid() && !Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			Unit->StopMove();
		}
	}
}

// --- Unit: Should Return To Zone ----------------------------------------------------------------------------------

bool FNomadsShouldReturnToZoneCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	const bool bReturn = Unit && Unit->ShouldReturnToZone();
	return bReturn != Data.bInvert;
}

// --- Unit: Should Go To Fire + Unit: Sit By Fire ------------------------------------------------------------------

namespace
{
	constexpr float FireRetrySeconds = 30.0f; // no place, or no way to it: until the next try it lives as without a fire
	constexpr double FirePlaceCm = 60.0; // this close to its place counts as there
	constexpr double FireNearCm = 250.0; // every try used up (others in the way): this close will do
	constexpr int32 FireMaxRetries = 3;

	bool IsNight(const ANomadsUnit* Unit)
	{
		const TActorIterator<ANomadsTimeWeather> Sky(Unit->GetWorld());
		return Sky && Sky->IsDark();
	}

	bool IsColdNomad(const ANomadsUnit* Unit)
	{
		return Unit->GetStatus() && Unit->GetStatus()->GetAmount(ENomadsStatusEffect::Cold) > 0.0f;
	}

	EStateTreeRunStatus GiveUpFire(ANomadsUnit* Unit)
	{
		Unit->DelayFire(FireRetrySeconds);
		return EStateTreeRunStatus::Failed;
	}
}

bool FNomadsShouldGoToFireCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	bool bGo = Unit && Unit->ShouldGoToFire();
	if (bGo && !IsNight(Unit))
	{
		// By day, keep working if there is no reachable warm place. Waiting until EnterState
		// to find out would interrupt the current task on every retry. A condition may lose
		// to another transition, so never keep a reservation here.
		FVector Place, Fire;
		bGo = Unit->ClaimFirePlace(Place, Fire);
		if (bGo)
		{
			Unit->ClearFirePlace();
		}
		else
		{
			Unit->DelayFire(FireRetrySeconds);
		}
	}
	return bGo != Data.bInvert;
}

EStateTreeRunStatus FNomadsSitByFireTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.bSitting = false;
	Data.Retries = 0;
	ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	Unit->SetUnitState(NomadsTags::Unit_State_AtFire);
	Unit->SetWalkingToRest(true); // sits only once it is there
	if (!Unit->ClaimFirePlace(Data.Place, Data.Fire))
	{
		return GiveUpFire(Unit);
	}
	Data.MoveId = Unit->StartMove(Data.Place);
	if (!Data.MoveId.IsValid())
	{
		return GiveUpFire(Unit);
	}
	Unit->LogAction(NomadsTags::Unit_State_AtFire, FString::Printf(TEXT("%s: going to the campfire (%.0f m)"), IsNight(Unit) ? TEXT("Night") : TEXT("Cold"),
		FVector::Dist2D(Unit->GetActorLocation(), Data.Fire) / 100.0f), TEXT(" for"));
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNomadsSitByFireTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	if (!Unit)
	{
		return EStateTreeRunStatus::Failed;
	}
	// Morning (or warm again, by day), or this fire is out or gone: back to its day, or to another fire (the root check asks again).
	const bool bNight = IsNight(Unit);
	if ((!bNight && !IsColdNomad(Unit)) || !Unit->IsFireBurning())
	{
		return EStateTreeRunStatus::Succeeded;
	}
	if (!Data.bSitting)
	{
		bool bSucceeded = false;
		if (!Unit->HasMoveFinished(Data.MoveId, bSucceeded))
		{
			return EStateTreeRunStatus::Running;
		}
		const double Gap = FVector::Dist2D(Unit->GetActorLocation(), Data.Place);
		if (Gap > FirePlaceCm && Data.Retries < FireMaxRetries)
		{
			++Data.Retries;
			// Crowd avoidance can report arrival several metres short, even on repeated moves.
			// Retry the same place once, then try another before giving up on the fire.
			if (Data.Retries == 2 && Gap > FireNearCm)
			{
				Unit->ClaimFirePlace(Data.Place, Data.Fire);
			}
			Data.MoveId = Unit->StartMove(Data.Place);
			if (Data.MoveId.IsValid())
			{
				return EStateTreeRunStatus::Running;
			}
		}
		if (Gap > FireNearCm)
		{
			return GiveUpFire(Unit);
		}
		Unit->StopMove();
		Unit->SetWalkingToRest(false);
		Unit->FaceTowards(Data.Fire);
	}
	// By day it is here for the warmth: no use in a place too far out to get any (the inner places were taken).
	if (!bNight && FVector::Dist2D(Unit->GetActorLocation(), Data.Fire) > UNomadsCampSettings::Get(Unit)->WarmRadius)
	{
		return GiveUpFire(Unit);
	}
	// Keep the same place throughout. Decide before recovering stamina, including on the arrival tick.
	const bool bSleep = Unit->WantsToSleep(bNight);
	const FGameplayTag RestState = bSleep ? NomadsTags::Unit_State_Sleeping : NomadsTags::Unit_State_AtFire;
	if (!Data.bSitting || Unit->GetUnitState() != RestState)
	{
		Data.bSitting = true;
		Unit->SetUnitState(RestState);
		Unit->LogAction(RestState, bSleep ? TEXT("Sleeping by the campfire") : TEXT("Sitting by the campfire"), TEXT(" for"));
	}
	Unit->AddStamina(Unit->GetStaminaRegenPerSecond() * DeltaTime);
	return EStateTreeRunStatus::Running;
}

void FNomadsSitByFireTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	if (!Unit)
	{
		return;
	}
	bool bSucceeded = false;
	if (Data.MoveId.IsValid() && !Unit->HasMoveFinished(Data.MoveId, bSucceeded))
	{
		Unit->StopMove();
	}
	Unit->ClearFirePlace(); // its place is free for someone else
}
