#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "NomadsUnitAIController.generated.h"

/**
 * AI controller for units. Its only job for now: replace the default path follower
 * with UCrowdFollowingComponent, so every unit joins the Detour Crowd and steers around the others.
 */
UCLASS()
class NOMADS_V1_API ANomadsUnitAIController : public AAIController
{
	GENERATED_BODY()

public:
	ANomadsUnitAIController(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BeginPlay() override;

	/** Push neighbours apart when they bunch up (also while standing still at the goal). */
	UPROPERTY(EditAnywhere, Category = "Crowd")
	bool bSeparation = true;

	UPROPERTY(EditAnywhere, Category = "Crowd", meta = (ClampMin = 0))
	float SeparationWeight = 2.0f;
};
