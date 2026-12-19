#include "NomadsUnitAIController.h"
#include "Navigation/CrowdFollowingComponent.h"

ANomadsUnitAIController::ANomadsUnitAIController(const FObjectInitializer& ObjectInitializer)
	// AAIController creates a subobject called "PathFollowingComponent".
	// This line swaps its class for the crowd version before it is created.
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCrowdFollowingComponent>(TEXT("PathFollowingComponent")))
{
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
