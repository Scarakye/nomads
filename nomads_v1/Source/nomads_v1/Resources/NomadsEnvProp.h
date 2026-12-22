#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsEnvProp.generated.h"

class UStaticMeshComponent;

/**
 * A scenery object that is not gathered from, e.g. a campfire. It is a real game element: the cursor can hover it
 * (soft white outline) and LMB-select it (outline sticks), and RMB on it with nomads selected is a plain move order.
 * Walk-through by default (only the mouse trace sees it). Use a Blueprint child with the mesh set, e.g. BP_Campfire_Medium.
 * Campfires: tick "Is Light Source" so the time / weather system can light them (item 19).
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsEnvProp : public AActor
{
	GENERATED_BODY()

public:
	ANomadsEnvProp();

	UFUNCTION(BlueprintPure, Category = "Prop")
	FText GetPropName() const { return PropName; }

	UFUNCTION(BlueprintPure, Category = "Prop")
	bool IsLightSource() const { return bIsLightSource; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** The art. Pivot at the bottom centre (as the campfire meshes are). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	FText PropName;

	/** Marks a campfire / lamp for the time and weather system (lights it at night). No effect by itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	bool bIsLightSource = false;

	/** On: the mouse trace can hit the mesh (needed to hover / select it). Never blocks walking or the NavMesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	bool bClickable = true;
};
