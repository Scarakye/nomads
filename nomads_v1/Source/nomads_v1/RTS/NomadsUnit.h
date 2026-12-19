#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NomadsUnit.generated.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;

/**
 * Placeholder unit for the gym.
 * It never reads input: the RTS player controller selects it and gives it move orders,
 * and its AI controller (Detour Crowd) walks it along the NavMesh.
 * Size metrics live in Notes/unit-control-plan.md (radius 30, height 180).
 */
UCLASS()
class NOMADS_V1_API ANomadsUnit : public ACharacter
{
	GENERATED_BODY()

public:
	ANomadsUnit();

	/** Shows or hides the selection ring. */
	void SetSelected(bool bNewSelected);
	bool IsSelected() const { return bSelected; }

	/** Orders the unit to walk to a point (already snapped to the NavMesh by the caller). */
	void MoveToLocation(const FVector& Goal);

protected:
	virtual void BeginPlay() override;

	/** Placeholder body: a cylinder the size of the capsule. */
	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Small block on the front so you can see which way the unit faces. */
	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> NoseMesh;

	/** Flat disc under the feet, visible only while selected. */
	UPROPERTY(VisibleAnywhere, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> SelectionRing;

	UPROPERTY(EditAnywhere, Category = "Unit|Look")
	FLinearColor BodyColor = FLinearColor(0.85f, 0.75f, 0.55f);

	UPROPERTY(EditAnywhere, Category = "Unit|Look")
	FLinearColor SelectionColor = FLinearColor(0.1f, 1.0f, 0.2f);

	/** How close (cm) the unit must get to its goal to count as arrived. */
	UPROPERTY(EditAnywhere, Category = "Unit|Movement", meta = (ClampMin = 0, Units = "cm"))
	float AcceptanceRadius = 10.0f;

private:
	bool bSelected = false;

	void ApplyColor(UStaticMeshComponent* Visual, const FLinearColor& Color);
};
