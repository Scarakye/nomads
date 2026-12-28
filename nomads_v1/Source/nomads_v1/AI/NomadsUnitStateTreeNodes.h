#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "GameplayTagContainer.h"
#include "NomadsResource.h"
#include "Survival/NomadsSurvivalComponent.h"
#include "Tasks/StateTreeAITask.h"
#include "Conditions/StateTreeAIConditionBase.h"
#include "NomadsUnitStateTreeNodes.generated.h"

class AAIController;
class ANomadsResourcePatch;
class ANomadsSite;

/**
 * Reusable StateTree building blocks for any ANomadsUnit (nomads, animals, raiders, caravans).
 * They appear in the StateTree editor under "Nomads|Unit" for trees using the "StateTree AI Component" schema.
 * Each one finds its unit through the AIController context, which the schema fills in automatically.
 * Design notes: Notes/unit-state-system-plan.md.
 */

// ---------------------------------------------------------------------------------------------------------------
// Unit: Set State
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsSetUnitStateTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** State to show on the unit while this StateTree state is active, e.g. Unit.State.Idle. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (Categories = "Unit.State"))
	FGameplayTag StateTag;
};

/** Tells the unit which state it is in (label above the head + OnUnitStateChanged). Runs until the state ends. */
USTRUCT(meta = (DisplayName = "Unit: Set State", Category = "Nomads|Unit"))
struct FNomadsSetUnitStateTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsSetUnitStateTaskData;

	FNomadsSetUnitStateTask();
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Move To Order
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsMoveToOrderTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** The move this task started; used to tell when it ends. */
	FAIRequestID MoveId;
	bool bRetriedEarlyArrival = false;
};

/** Walks to the unit's last player order. Succeeds on arrival, fails if the way is blocked. */
USTRUCT(meta = (DisplayName = "Unit: Move To Order", Category = "Nomads|Unit"))
struct FNomadsMoveToOrderTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsMoveToOrderTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Wander
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsWanderTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Closest a wander point may be (cm). */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float MinRadius = 300.0f;

	/** Furthest a wander point may be (cm). */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float MaxRadius = 800.0f;

	/** While walking, look for resources within the unit's ResourceSightRadius. On spotting one, the unit takes it
	 *  as its gather job and this task succeeds early (pair with a "Has Gather Job" transition). */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bLookForResources = false;

	/** The point picked (bind it to other tasks if useful). */
	UPROPERTY(EditAnywhere, Category = Output)
	FVector WanderPoint = FVector::ZeroVector;

	FAIRequestID MoveId;
};

/** Picks a random reachable NavMesh point around the unit and walks there. Succeeds on arrival
 *  (or early, if Look For Resources is on and a resource is spotted). */
USTRUCT(meta = (DisplayName = "Unit: Wander", Category = "Nomads|Unit"))
struct FNomadsWanderTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsWanderTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Rest
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsRestTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** The walk before resting: to a spot with more space (MS1 T6), or next to Companion (MS2 T11). */
	FAIRequestID MoveId;

	/** It sits down near this one, facing them. */
	TWeakObjectPtr<ANomadsUnit> Companion;
};

/** Stands still and refills stamina (unit's StaminaRegenPerSecond). Succeeds at the unit's rest-until level (RestUntilFraction).
 *  If the unit ran out of stamina with an order queued, that order starts at its rest target (GetRestTargetFraction) and its event ends this state. */
USTRUCT(meta = (DisplayName = "Unit: Rest", Category = "Nomads|Unit"))
struct FNomadsRestTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsRestTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Move To Resource
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsMoveToResourceTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Extra gap (cm) between the resource's edge and where the unit stands. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float StandGap = 15.0f;

	/** Seconds without getting closer before the unit picks another spot (e.g. blocked by other nomads). */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0.1, Units = "s"))
	float StuckSeconds = 1.0f;

	/** How many new spots to try before giving up and dropping the job. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0))
	int32 MaxRetries = 4;

	FAIRequestID MoveId;
	float BestGap = 0.0f;
	float TimeSinceProgress = 0.0f;
	int32 Retries = 0;
	// No free place (MS3 T14): it stands (maybe watching Watched) and looks again now and then.
	bool bWaiting = false;
	float WaitSeconds = 0.0f;
	TWeakObjectPtr<ANomadsUnit> Watched;
};

/** Walks next to the unit's gather job resource. Picks the nearest free spot around it (avoiding spots other nomads
 *  have claimed or stand on) and tries another spot when blocked. Succeeds when within gather reach; fails (and drops
 *  the job) if the resource is gone or no spot can be reached after MaxRetries. */
USTRUCT(meta = (DisplayName = "Unit: Move To Resource", Category = "Nomads|Unit"))
struct FNomadsMoveToResourceTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsMoveToResourceTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Harvest
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsHarvestTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Gap (cm) between the resource's edge and where the unit stands after stepping closer. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float StandGap = 15.0f;

	// Stepping closer after the resource shrank away (not editable).
	FAIRequestID MoveId;
	int32 Steps = 0;
	float Timer = 0.0f;
};

/** Gathers from the unit's gather job resource: +1 carried unit every GatherSecondsPerUnit of work, drains stamina
 *  (GatherStaminaDrainPerSecond). The work done is stored on the unit (GetGatherProgress), so a rest or a meal in between
 *  doesn't lose it. When the resource has shrunk out of reach, it steps closer first (no work meanwhile; MS2 T2).
 *  Succeeds when the bag is full (job kept) or the resource runs out (job cleared); fails if it can't get in reach. */
USTRUCT(meta = (DisplayName = "Unit: Harvest", Category = "Nomads|Unit"))
struct FNomadsHarvestTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsHarvestTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Drop Off
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsDropOffTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Where on the patch to aim, as a share of its radius from the centre towards the unit (keeps piles clear). */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, ClampMax = 1))
	float AimFraction = 0.8f;

	FAIRequestID MoveId;

	/** The load is dropped and the order to eat / drink was sent: wait for the tree to switch. */
	bool bWaitingForMeal = false;

	uint8 Phase = 0; // named in the .cpp
	TWeakObjectPtr<ANomadsResourcePatch> Patch; // where it was dropped
	TWeakObjectPtr<ANomadsSite> Site; // a campfire that needs something in the bag comes first (MS4 T13)
};

/** Walks to the nearest resource patch and drops everything carried, then may take supplies along. Both are shown with an
 *  animation (MS2 T23); the goods change hands at its start. Succeeds after that (or if the bag is empty); fails if there is no patch or it can't be reached. */
USTRUCT(meta = (DisplayName = "Unit: Drop Off", Category = "Nomads|Unit"))
struct FNomadsDropOffTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsDropOffTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Is Carry Full (condition)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsIsCarryFullConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result: true when the bag is NOT full. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when the unit carries as much as its CarryCapacity allows. */
USTRUCT(meta = (DisplayName = "Unit: Is Carry Full", Category = "Nomads|Unit"))
struct FNomadsIsCarryFullCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsIsCarryFullConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Has Gather Job (condition)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsHasGatherJobConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result: true when the unit has NO gather job. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when the unit has a gather job whose resource still exists with units left. */
USTRUCT(meta = (DisplayName = "Unit: Has Gather Job", Category = "Nomads|Unit"))
struct FNomadsHasGatherJobCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsHasGatherJobConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Is Tired (condition)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsIsTiredConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result: true when the unit is NOT tired. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when the unit's stamina is at or below its tired level (TiredFraction, the "(tired)" label). For resting use "Unit: Should Rest". */
USTRUCT(meta = (DisplayName = "Unit: Is Tired", Category = "Nomads|Unit"))
struct FNomadsIsTiredCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsIsTiredConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Rest (condition)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldRestConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result: true when the unit should NOT rest. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when the unit should switch to resting: stamina ran out (always, orders too), an order waits for a rest, or it is
 *  tired (TiredFraction) while not carrying out a player order. False while it already rests. Use on transitions into Resting (root: On Tick). */
USTRUCT(meta = (DisplayName = "Unit: Should Rest", Category = "Nomads|Unit"))
struct FNomadsShouldRestCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldRestConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Survive (eat / drink)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsSurviveTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Where the walk to the stockpile aims, as a share of the patch radius from its centre towards the unit. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, ClampMax = 1))
	float AimFraction = 0.8f;

	/** Gap (cm) between a Water / Plants resource's edge and where the unit stands to drink / eat from it. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float StandGap = 15.0f;

	// Progress of the run (not editable).
	uint8 Phase = 0; // 0 = walk to the source, 1 = wait for a gift, 2 = eating / drinking, 3 = taking supplies along (named in the .cpp)
	ENomadsResourceType Type = ENomadsResourceType::Water;
	ENomadsSurvivalSource Source = ENomadsSurvivalSource::None;
	TWeakObjectPtr<ANomadsResourcePatch> Patch;   // set when the units come from a stockpile
	TWeakObjectPtr<ANomadsResource> Resource;     // set when it drinks / eats straight from a Water / Plants resource
	float Timer = 0.0f;
	bool bConsumedAny = false;
	FAIRequestID MoveId;
};

/** Eats or drinks. With a player order (Unit.Order.Consume): walks to the ordered stockpile and uses the needier of Water / Plants.
 *  On its own: asks the unit's Survival component for a source (own supply, the nearer of a stockpile or a Water / Plants
 *  resource in range, else a nearby carrier). A resource loses 1 unit per sip / bite.
 *  Succeeds when the need is low enough or the source runs dry; fails (and starts a retry cooldown) if nothing worked. */
USTRUCT(meta = (DisplayName = "Unit: Survive", Category = "Nomads|Unit"))
struct FNomadsSurviveTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsSurviveTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Has Survival Need (condition)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsHasSurvivalNeedConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result: true when there is NO survival need to act on. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;

	/** Only count needs at or above the Survival component's UrgentThreshold (80 %): use this on Gathering / Delivering to interrupt work. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bUrgentOnly = false;
};

/** True when the unit is Thirsty / Hungry past its threshold AND has a way to fix it (own supply, a stockpile in range or a carrier),
 *  and is not waiting out a retry cooldown. Use it on Idle / Wandering transitions into the Surviving state. */
USTRUCT(meta = (DisplayName = "Unit: Has Survival Need", Category = "Nomads|Unit"))
struct FNomadsHasSurvivalNeedCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsHasSurvivalNeedConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Meet Nomad
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsMeetNomadTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Arrived when the gap between the two nomads' capsules is at most this (cm). */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float MeetReach = 120.0f;

	/** Walk again when the other nomad has moved this far (cm) from where we were heading. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float RepathDistance = 150.0f;

	/** Give up after this many seconds without arriving. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 1, Units = "s"))
	float Timeout = 30.0f;

	FAIRequestID MoveId;
	FVector Heading = FVector::ZeroVector;
	float Timer = 0.0f;
};

/** Player order: walks to the unit's meet target (re-aims if it moves). On arrival both nomads check whether either
 *  needs Water / Plants the other can spare, and a gift starts (survival give code). Succeeds on arrival; fails if
 *  the target is gone, unreachable or not reached in Timeout. */
USTRUCT(meta = (DisplayName = "Unit: Meet Nomad", Category = "Nomads|Unit"))
struct FNomadsMeetNomadTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsMeetNomadTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Wants To Watch (condition) + Unit: Watch (task)   (batch 3, Notes/nomad-behaviour.md)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsWantsToWatchConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;
};

/** Idle / Wandering: a gathering nomad is within the unit's WatchStartRange and a WatchChance roll (once per
 *  WatchDecisionInterval) passes. On true the watch target is stored on the unit. Use On Tick -> Watching. */
USTRUCT(meta = (DisplayName = "Unit: Wants To Watch", Category = "Nomads|Unit"))
struct FNomadsWantsToWatchCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsWantsToWatchConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FNomadsWatchTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	float Elapsed = 0.0f;
	float Duration = 0.0f;
};

/** Stands still and watches the unit's watch target gather (no stamina use; the Knowledge component gives the learning).
 *  Succeeds after a random WatchMinSeconds..WatchMaxSeconds, or early when the watched nomad gives up its gather job or
 *  walks out of range. Logs "Watching <name> gather <type>". Clears the watch target on exit (orders / needs break it). */
USTRUCT(meta = (DisplayName = "Unit: Watch", Category = "Nomads|Unit"))
struct FNomadsWatchTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsWatchTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Rescue + Unit: Should Go To Light (conditions, MS1)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldRescueConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when this nomad is the fastest free helper for a collapsed nomad (it stores who). Root: On Tick > Rescuing. */
USTRUCT(meta = (DisplayName = "Unit: Should Rescue", Category = "Nomads|Unit"))
struct FNomadsShouldRescueCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldRescueConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FNomadsShouldGoToLightConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when a nomad without an order stands in the dark (MS1 T5). Root: On Tick > Wandering. */
USTRUCT(meta = (DisplayName = "Unit: Should Go To Light", Category = "Nomads|Unit"))
struct FNomadsShouldGoToLightCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldGoToLightConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Rescue (MS1 T4)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsRescueTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Close enough to hand over when the gap between the two nomads' capsules is at most this (cm). */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float GiveReach = 120.0f;

	/** Where on a stockpile to aim, as a share of its radius from the centre. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, ClampMax = 1))
	float AimFraction = 0.8f;

	TWeakObjectPtr<ANomadsResourcePatch> Patch;
	/** A plant or water it grabs one unit from (MS3 T3). */
	TWeakObjectPtr<ANomadsResource> Resource;
	ENomadsResourceType Type = ENomadsResourceType::Water;
	FAIRequestID MoveId;
	uint8 Phase = 0;
	float Timer = 0.0f;
	int32 Retries = 0;
	/** Knows no source: where it is looking now, and for how long already (MS4 T16). */
	FVector Goal = FVector::ZeroVector;
	float SearchTime = 0.0f;
};

/** Helps the unit's rescue target (MS3 T3). The collapsed nomad picks who brings what and who calls: a bringer uses its
 *  supply or bag, else fetches from a stockpile or grabs from a plant / water; the caller waits close by and calls. A player
 *  order stays and waits. Succeeds when the target is up or gone, or when it is no longer needed there. */
USTRUCT(meta = (DisplayName = "Unit: Rescue", Category = "Nomads|Unit"))
struct FNomadsRescueTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsRescueTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Leave (condition) + Unit: Leave (task)   (MS3 T22)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldLeaveConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when the tribe is leaving and nothing comes before it for this nomad. Root: On Tick > Leaving. */
USTRUCT(meta = (DisplayName = "Unit: Should Leave", Category = "Nomads|Unit"))
struct FNomadsShouldLeaveCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldLeaveConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FNomadsLeaveTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Where on the stockpile to aim, as a share of its radius from the centre. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, ClampMax = 1))
	float AimFraction = 0.8f;

	FAIRequestID MoveId;
	uint8 Phase = 0;
	float Timer = 0.0f;
	int32 Retries = 0;
	float Closest = 0.0f; // nearest it has been to the stockpile on this walk (cm)
	float RetryWait = 0.0f; // pause before walking there again after a walk that ended short
	TWeakObjectPtr<ANomadsResourcePatch> Patch;
};

/** Packs at the stockpile (a fair share), walks to its spot at the map edge and waits there. */
USTRUCT(meta = (DisplayName = "Unit: Leave", Category = "Nomads|Unit"))
struct FNomadsLeaveTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsLeaveTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
