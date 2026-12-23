#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsResource.h"
#include "NomadsResourcePile.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * A pile of delivered resources of one type, sitting on a resource patch.
 * Spawned and filled by ANomadsResourcePatch; shows "Type: Amount" above it and grows with the amount.
 * Water fills a fixed barrel in bands. Walk-through, with a visibility trace for mouse clicks.
 * Use the Blueprint child BP_ResourcePile for values and look.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsResourcePile : public AActor
{
	GENERATED_BODY()

public:
	ANomadsResourcePile();

	/** Sets type and amount together (used by the patch when it creates the pile). */
	UFUNCTION(BlueprintCallable, Category = "Pile")
	void SetContents(ENomadsResourceType NewType, int32 NewAmount);

	UFUNCTION(BlueprintCallable, Category = "Pile")
	void SetAmount(int32 NewAmount);

	UFUNCTION(BlueprintPure, Category = "Pile")
	ENomadsResourceType GetResourceType() const { return ResourceType; }

	UFUNCTION(BlueprintPure, Category = "Pile")
	int32 GetAmount() const { return Amount; }

	/** Most units one pile holds (the patch starts a new pile in another slot after this). */
	UFUNCTION(BlueprintPure, Category = "Pile")
	int32 GetMaxAmount() const { return AmountForMaxSize; }

	UFUNCTION(BlueprintPure, Category = "Pile")
	bool IsFull() const { return Amount >= AmountForMaxSize; }

	/** Width (cm) of a full pile. The patch spaces its slots with this. */
	UFUNCTION(BlueprintPure, Category = "Pile")
	float GetMaxDiameter() const { return MaxDiameter; }

	/** Scale of the pile mesh when holding Count units (also used for the patch's Editor preview). */
	FVector GetMeshScaleFor(int32 Count) const;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Amount changed. Use it for effects or a nicer visual. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Pile")
	void OnAmountChanged(int32 NewAmount);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pile")
	TObjectPtr<USceneComponent> Root;

	/** Main clickable mesh. Falls back to the original hemisphere without assigned art. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** The water surface moves separately so the barrel and its click target never resize. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pile")
	TObjectPtr<UStaticMeshComponent> WaterSurface;

	/** "Rock: 23" above the pile. Turns to face the camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pile")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Pile")
	ENomadsResourceType ResourceType = ENomadsResourceType::Rock;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Pile")
	int32 Amount = 0;

	// --- Look ---

	/** Solid piles fit a 100 cm circle and are 50 cm high. Water uses the 120 x 100 cm barrel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look")
	TMap<ENomadsResourceType, TObjectPtr<UStaticMesh>> PileMeshes;

	/** Surface fitting the open barrel. Both water meshes must be set to enable the barrel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look")
	TObjectPtr<UStaticMesh> WaterSurfaceMesh;

	/** Number of visible levels, from the first unit to Max Amount. Empty slots have no barrel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 1))
	int32 WaterBandCount = 5;

	/** Pile width (cm) when it holds 1 unit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 1, Units = "cm"))
	float MinDiameter = 50.0f;

	/** Pile width (cm) when full (Max Amount units). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 1, Units = "cm"))
	float MaxDiameter = 180.0f;

	/** Most units one pile holds. The pile reaches MaxDiameter at this amount. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile", meta = (ClampMin = 1, DisplayName = "Max Amount"))
	int32 AmountForMaxSize = 50;

	/** Solid pile height relative to its width (also used for the placeholder hemisphere). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 0.05, ClampMax = 1))
	float HeightRatio = 0.5f;

	/** Tint the placeholder by type (needs a material with a "Color" parameter, e.g. BasicShapeMaterial). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look")
	bool bColorByType = true;

	/** Label height above the top of the pile (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (Units = "cm"))
	float LabelOffset = 30.0f;

private:
	void UpdateLook();
};
