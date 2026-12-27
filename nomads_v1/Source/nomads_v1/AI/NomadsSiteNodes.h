#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "NomadsResource.h"
#include "Tasks/StateTreeAITask.h"
#include "Conditions/StateTreeAIConditionBase.h"
#include "NomadsSiteNodes.generated.h"

class AAIController;
class ANomadsResourcePatch;
class ANomadsSite;

/**
 * StateTree blocks for the campsite (MS4): building and feeding sites, walking back into the zone, sitting at the fire.
 * The decisions are functions of ANomadsUnit (RTS/NomadsUnitSites.cpp). Notes: Notes/campsite-behaviour.md.
 */

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Build (condition) + Unit: Build (task)   (T12, T13)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldBuildConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when the nomad has a site job and nothing comes before it. Root: On Tick > Building. */
USTRUCT(meta = (DisplayName = "Unit: Should Build", Category = "Nomads|Unit"))
struct FNomadsShouldBuildCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldBuildConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FNomadsBuildTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Where on a stockpile to aim when fetching material, as a share of its radius from the centre. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, ClampMax = 1))
	float AimFraction = 0.8f;

	/** Gap (cm) between the site's edge and where the nomad stands to work. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0, Units = "cm"))
	float StandGap = 15.0f;

	/** How many times to try another way to the site or the stockpile before giving the job up. */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (ClampMin = 0))
	int32 MaxRetries = 4;

	// Progress of the run (not editable).
	uint8 Phase = 0; // named in the .cpp
	FAIRequestID MoveId;
	int32 Retries = 0;
	float Timer = 0.0f;
	float Closest = 0.0f; // nearest it has been to the goal on this walk (cm)
	TWeakObjectPtr<ANomadsSite> Site;
	TWeakObjectPtr<ANomadsResourcePatch> Patch; // where it fetches material
	ENomadsResourceType Type = ENomadsResourceType::Wood;
};

/** One trip for the unit's site: brings what is in the bag, else fetches it from a stockpile, else sets a gather job (or a
 *  search) for it; with nothing missing it works at the site. Succeeds when the next step is another state's. */
USTRUCT(meta = (DisplayName = "Unit: Build", Category = "Nomads|Unit"))
struct FNomadsBuildTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsBuildTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Return To Zone (condition)   (T6)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldReturnToZoneConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when a nomad without an order is outside the campsite zone. Root: On Tick > Wandering (Wander walks back in). */
USTRUCT(meta = (DisplayName = "Unit: Should Return To Zone", Category = "Nomads|Unit"))
struct FNomadsShouldReturnToZoneCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldReturnToZoneConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Go To Fire (condition) + Unit: Sit By Fire (task)   (T7, T9, T10)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldGoToFireConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True for a free nomad at night, or a cold one, when a fire burns. Root: On Tick > At Fire. */
USTRUCT(meta = (DisplayName = "Unit: Should Go To Fire", Category = "Nomads|Unit"))
struct FNomadsShouldGoToFireCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldGoToFireConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

USTRUCT()
struct FNomadsSitByFireTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	FAIRequestID MoveId;
	FVector Place = FVector::ZeroVector;
	FVector Fire = FVector::ZeroVector;
	bool bSitting = false;
	/** Ended its walk too far from its place: tries used. */
	int32 Retries = 0;
};

/** Walks to the unit's own place around the fire, sits facing it and recovers stamina there (asleep when tired at night).
 *  Succeeds in the morning, when the fire goes out, or when a cold nomad has warmed up by day. */
USTRUCT(meta = (DisplayName = "Unit: Sit By Fire", Category = "Nomads|Unit"))
struct FNomadsSitByFireTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsSitByFireTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
