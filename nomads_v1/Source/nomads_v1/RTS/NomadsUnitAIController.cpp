#include "NomadsUnitAIController.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "NomadsUnit.h"

ANomadsUnitAIController::ANomadsUnitAIController(const FObjectInitializer& ObjectInitializer)
	// AAIController creates a subobject called "PathFollowingComponent".
	// This line swaps its class for the crowd version before it is created.
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCrowdFollowingComponent>(TEXT("PathFollowingComponent")))
{
	StateTreeComponent = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("StateTree"));
	// Which tree to run depends on the unit we control, so we start it ourselves in OnPossess.
	StateTreeComponent->SetStartLogicAutomatically(false);
	// AI debugging tools (Gameplay Debugger, visual logger) look for the "brain" here.
	BrainComponent = StateTreeComponent;
}

void ANomadsUnitAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	const ANomadsUnit* Unit = Cast<ANomadsUnit>(InPawn);
	UStateTree* Tree = Unit ? Unit->GetUnitStateTree() : nullptr;
	if (Tree)
	{
		StateTreeComponent->SetStateTree(Tree);
		StateTreeComponent->StartLogic();
	}
}

void ANomadsUnitAIController::OnUnPossess()
{
	StateTreeComponent->StopLogic(TEXT("Unpossessed"));
	Super::OnUnPossess();
}

void ANomadsUnitAIController::SendUnitEvent(FGameplayTag EventTag)
{
	if (StateTreeComponent->IsRunning())
	{
		StateTreeComponent->SendStateTreeEvent(EventTag);
	}
}

void ANomadsUnitAIController::BeginPlay()
{
	Super::BeginPlay();

	if (UCrowdFollowingComponent* Crowd = Cast<UCrowdFollowingComponent>(GetPathFollowingComponent()))
	{
		Crowd->SetCrowdAvoidanceQuality(ECrowdAvoidanceQuality::High);
		Crowd->SetCrowdSeparation(bSeparation);
		Crowd->SetCrowdSeparationWeight(SeparationWeight);
	}
}
