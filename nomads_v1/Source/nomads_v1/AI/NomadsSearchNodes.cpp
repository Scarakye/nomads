#include "NomadsSearchNodes.h"
#include "StateTreeExecutionContext.h"

// Stubs for the shared first build (MS4): never true, and the task fails at once.

bool FNomadsShouldSearchCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	return Data.bInvert;
}

EStateTreeRunStatus FNomadsSearchTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	return EStateTreeRunStatus::Failed;
}

EStateTreeRunStatus FNomadsSearchTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	return EStateTreeRunStatus::Failed;
}

void FNomadsSearchTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
}
