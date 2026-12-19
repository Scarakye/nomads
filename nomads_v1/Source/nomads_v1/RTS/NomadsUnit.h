#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NomadsUnit.generated.h"

class UStaticMeshComponent;
struct FAIRequestID;
struct FPathFollowingResult;

/**
 * Placeholder unit for the gym.
 * It never reads input: the RTS player controller selects it and gives it move orders,
 * and its AI controller (Detour Crowd) walks it along the NavMesh.
 * Use the Blueprint child BP_NomadsUnit for values and look; size metrics in Notes/unit-control-plan.md.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsUnit : public ACharacter
{
	GENERATED_BODY()

public:
	ANomadsUnit();

	/** Shows or hides the selection ring, then calls OnSelectedChanged. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void SetSelected(bool bNewSelected);

	UFUNCTION(BlueprintPure, Category = "Unit")
	bool IsSelected() const { return bSelected; }

	/** Orders the unit to walk to a point. The point is snapped to the NavMesh. Calls OnMoveOrdered. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void MoveToLocation(const FVector& Goal);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;

	// --- Blueprint hooks (implement in BP_NomadsUnit) ---

	/** Selection turned on or off. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit")
	void OnSelectedChanged(bool bNowSelected);

	/** A move order was accepted; Goal is where the unit will try to go. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit")
	void OnMoveOrdered(FVector Goal);

	/** The current move ended. bReachedGoal is false if it was blocked, cancelled or replaced by a new order. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit")
	void OnMoveFinished(bool bReachedGoal);

	// --- Components ---

	/** Placeholder body: a cylinder sized to the capsule. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Small block on the front so you can see which way the unit faces. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> NoseMesh;

	/** Flat disc under the feet, visible only while selected. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> SelectionRing;

	// --- Tuning ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look")
	FLinearColor BodyColor = FLinearColor(0.85f, 0.75f, 0.55f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look")
	FLinearColor SelectionColor = FLinearColor(0.1f, 1.0f, 0.2f);

	/** Selection ring width compared to the body (1 = same as the capsule). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look", meta = (ClampMin = 1))
	float SelectionRingScale = 1.4f;

	/** If on, the placeholder meshes are resized to match the capsule. Turn off when using a real mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look")
	bool bFitPlaceholderToCapsule = true;

	/** How close (cm) the unit must get to its goal to count as arrived. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Movement", meta = (ClampMin = 0, Units = "cm"))
	float AcceptanceRadius = 10.0f;

private:
	bool bSelected = false;

	void FitPlaceholderToCapsule();
	void ApplyColor(UStaticMeshComponent* Visual, const FLinearColor& Color);
	void HandleMoveFinished(FAIRequestID RequestID, const FPathFollowingResult& Result);
};
