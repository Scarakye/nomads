#include "NomadsSearchNodes.h"

#include "AI/NomadsGameplayTags.h"
#include "AIController.h"
#include "NomadsUnit.h"
#include "Search/NomadsSearchComponent.h"
#include "StateTreeExecutionContext.h"

namespace NomadsSearchNodesPrivate
{
	ANomadsUnit* GetUnit(const AAIController* AIController)
	{
		return AIController ? Cast<ANomadsUnit>(AIController->GetPawn()) : nullptr;
	}

	UNomadsSearchComponent* GetSearch(const ANomadsUnit* Unit)
	{
		return Unit ? Unit->GetSearch() : nullptr;
	}

	/** Walks to the next unseen place. False = there is none left. */
	bool WalkOn(ANomadsUnit& Unit, UNomadsSearchComponent& Search, FNomadsSearchTaskData& Data)
	{
		if (!Search.GetExploreGoal(Data.Goal))
		{
			return false;
		}
		Data.MoveId = Unit.StartMove(Data.Goal);
		if (!Data.MoveId.IsValid())
		{
			Search.MarkSeen(Data.Goal); // try another one next tick
		}
		return true;
	}
}

bool FNomadsShouldSearchCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	const UNomadsSearchComponent* Search = NomadsSearchNodesPrivate::GetSearch(NomadsSearchNodesPrivate::GetUnit(Data.AIController));
	return (Search && Search->ShouldSearch()) != Data.bInvert;
}

EStateTreeRunStatus FNomadsSearchTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	Data.MoveId = FAIRequestID::InvalidRequest;
	Data.Elapsed = 0.0f;
	ANomadsUnit* Unit = NomadsSearchNodesPrivate::GetUnit(Data.AIController);
	UNomadsSearchComponent* Search = NomadsSearchNodesPrivate::GetSearch(Unit);
	if (!Search)
	{
		return EStateTreeRunStatus::Failed;
	}
	// Set here, not only in ST_Nomad: without it the walk back to the zone takes a searching nomad for a free one.
	Unit->SetUnitState(NomadsTags::Unit_State_Searching);
	Search->BeginSearch();
	if (!NomadsSearchNodesPrivate::WalkOn(*Unit, *Search, Data))
	{
		Search->EndSearch(true);
		return EStateTreeRunStatus::Failed;
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FNomadsSearchTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = NomadsSearchNodesPrivate::GetUnit(Data.AIController);
	UNomadsSearchComponent* Search = NomadsSearchNodesPrivate::GetSearch(Unit);
	if (!Search)
	{
		return EStateTreeRunStatus::Failed;
	}
	ENomadsResourceType Wanted;
	if (!Search->GetWanted(Wanted))
	{
		return EStateTreeRunStatus::Succeeded; // found, or no longer wanted
	}
	Data.Elapsed += DeltaTime;
	bool bArrived = false;
	const bool bStopped = !Data.MoveId.IsValid() || Unit->HasMoveFinished(Data.MoveId, bArrived);
	if (bStopped && Data.MoveId.IsValid())
	{
		Search->MarkSeen(Data.Goal);
	}
	// Walk on when it has arrived, or as soon as it can see where it was heading.
	if (Data.Elapsed >= Search->GetMaxSearchSeconds()
		|| ((bStopped || Search->HasSeen(Data.Goal)) && !NomadsSearchNodesPrivate::WalkOn(*Unit, *Search, Data)))
	{
		Search->EndSearch(true);
		return EStateTreeRunStatus::Failed;
	}
	return EStateTreeRunStatus::Running;
}

void FNomadsSearchTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& Data = Context.GetInstanceData(*this);
	ANomadsUnit* Unit = NomadsSearchNodesPrivate::GetUnit(Data.AIController);
	bool bArrived = false;
	if (Unit && Data.MoveId.IsValid() && !Unit->HasMoveFinished(Data.MoveId, bArrived))
	{
		Unit->StopMove();
	}
	if (UNomadsSearchComponent* Search = NomadsSearchNodesPrivate::GetSearch(Unit))
	{
		Search->EndSearch(false);
	}
}
