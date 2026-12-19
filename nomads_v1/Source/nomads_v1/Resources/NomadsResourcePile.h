#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsResource.h"
#include "NomadsResourcePile.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * A pile of delivered resources of one type, sitting on a resource patch.
 * Spawned and filled by ANomadsResourcePatch; shows "Type: Amount" above it and grows with the amount.
 * Placeholder look: a sphere sunk to its middle (a hemisphere). Walk-through; mouse clicks still hit it.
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

	/** Placeholder hemisphere: a sphere whose centre sits on the ground. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** "Rock: 23" above the pile. Turns to face the camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pile")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Pile")
	ENomadsResourceType ResourceType = ENomadsResourceType::Rock;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Pile")
	int32 Amount = 0;

	// --- Look ---

	/** Pile width (cm) when it holds 1 unit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 1, Units = "cm"))
	float MinDiameter = 50.0f;

	/** Pile width (cm) when full (Max Amount units). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 1, Units = "cm"))
	float MaxDiameter = 180.0f;

	/** Most units one pile holds. The pile reaches MaxDiameter at this amount. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile", meta = (ClampMin = 1, DisplayName = "Max Amount"))
	int32 AmountForMaxSize = 50;

	/** Height of the hemisphere compared to its width (0.5 = a true half-sphere). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (ClampMin = 0.05, ClampMax = 1))
	float HeightRatio = 0.5f;

	/** Tint by type (needs a material with a "Color" parameter, e.g. BasicShapeMaterial). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look")
	bool bColorByType = true;

	/** Label height above the top of the pile (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pile|Look", meta = (Units = "cm"))
	float LabelOffset = 30.0f;

private:
	void UpdateLook();
};
