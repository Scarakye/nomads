#include "NomadsSiteNodes.h"
#include "AIController.h"
#include "NomadsUnit.h"
#include "StateTreeExecutionContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NomadsSiteNodes)

// The conditions are final. The two tasks are empty for now (first header build): nothing enters their states yet.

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

EStateTreeRunStatus FNomadsBuildTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FNomadsBuildTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return EStateTreeRunStatus::Failed;
}

void FNomadsBuildTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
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

bool FNomadsShouldGoToFireCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const ANomadsUnit* Unit = GetSiteUnit(Data.AIController);
	const bool bGo = Unit && Unit->ShouldGoToFire();
	return bGo != Data.bInvert;
}

EStateTreeRunStatus FNomadsSitByFireTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FNomadsSitByFireTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return EStateTreeRunStatus::Failed;
}

void FNomadsSitByFireTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
}
