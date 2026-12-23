#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsEnvProp.generated.h"

class UStaticMeshComponent;
class UCapsuleComponent;

/**
 * A scenery object that is not gathered from, e.g. a campfire. It is a real game element: the cursor can hover it
 * (soft white outline) and LMB-select it (outline sticks), and RMB on it with nomads selected is a plain move order.
 * Walk-through by default (only the mouse trace sees it), except a light source: nomads walk around a fire (MS2 T6). Use a Blueprint child with the mesh set, e.g. BP_Campfire_Medium.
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
	virtual void BeginPlay() override;

	/** The art. Pivot at the bottom centre (as the campfire meshes are). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Light sources only: keeps nomads out of the fire. As wide as the mesh, set when the game starts; also cuts a hole in the NavMesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UCapsuleComponent> Blocker;

	/** Extra room (cm) around the mesh that nomads stay out of. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop", meta = (ClampMin = 0, Units = "cm"))
	float BlockerMargin = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	FText PropName;

	/** Marks a campfire / lamp for the time and weather system (lights it at night). No effect by itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	bool bIsLightSource = false;

	/** On: the mouse trace can hit the mesh (needed to hover / select it). The mesh itself never blocks walking (see Blocker). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prop")
	bool bClickable = true;
};
