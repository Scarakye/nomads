#pragma once

#include "CoreMinimal.h"
#include "AITypes.h"
#include "Tasks/StateTreeAITask.h"
#include "Conditions/StateTreeAIConditionBase.h"
#include "NomadsSearchNodes.generated.h"

class AAIController;

/** StateTree blocks for exploring (MS4 T14, T16). The logic is in UNomadsSearchComponent. Notes: Notes/campsite-search.md. */

// ---------------------------------------------------------------------------------------------------------------
// Unit: Should Search (condition)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsShouldSearchConditionData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	/** Flip the result. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bInvert = false;
};

/** True when a need or a job wants a resource this nomad knows no source of. Root: On Tick > Searching. */
USTRUCT(meta = (DisplayName = "Unit: Should Search", Category = "Nomads|Unit"))
struct FNomadsShouldSearchCondition : public FStateTreeAIConditionBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsShouldSearchConditionData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;
};

// ---------------------------------------------------------------------------------------------------------------
// Unit: Search (task)
// ---------------------------------------------------------------------------------------------------------------

USTRUCT()
struct FNomadsSearchTaskData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;

	FAIRequestID MoveId;
	FVector Goal = FVector::ZeroVector;
	float Elapsed = 0.0f;
};

/** Walks to ground the nomad has not seen until what it wants turns up (succeeds). Fails when it gives up. */
USTRUCT(meta = (DisplayName = "Unit: Search", Category = "Nomads|Unit"))
struct FNomadsSearchTask : public FStateTreeAITaskBase
{
	GENERATED_BODY()

	using FInstanceDataType = FNomadsSearchTaskData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
