#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GameplayTagContainer.h"
#include "NomadsUnitAIController.generated.h"

class UStateTreeAIComponent;

/**
 * AI controller for units.
 * - Replaces the default path follower with UCrowdFollowingComponent, so every unit joins the Detour Crowd
 *   and steers around the others.
 * - Runs the unit's StateTree (ANomadsUnit::UnitStateTree) in its StateTree AI component: the unit's "brain".
 *   Shared by all unit types; each type picks its own tree. See Notes/unit-state-system-plan.md.
 */
UCLASS()
class NOMADS_V1_API ANomadsUnitAIController : public AAIController
{
	GENERATED_BODY()

public:
	ANomadsUnitAIController(const FObjectInitializer& ObjectInitializer);

	UStateTreeAIComponent* GetStateTreeComponent() const { return StateTreeComponent; }

	/** Sends a StateTree event (e.g. Unit.Order.Move) to the unit's running tree. Does nothing if no tree runs. */
	UFUNCTION(BlueprintCallable, Category = "Unit|State")
	void SendUnitEvent(FGameplayTag EventTag);

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** Runs the possessed unit's StateTree. Started on possess, not on BeginPlay. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|State")
	TObjectPtr<UStateTreeAIComponent> StateTreeComponent;

	/** Push neighbours apart when they bunch up (also while standing still at the goal). */
	UPROPERTY(EditAnywhere, Category = "Crowd")
	bool bSeparation = true;

	UPROPERTY(EditAnywhere, Category = "Crowd", meta = (ClampMin = 0))
	float SeparationWeight = 2.0f;
};
