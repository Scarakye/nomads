#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UPrimitiveComponent;
class ANomadsResourcePile;

/**
 * A drop-off area. Nomads with a full bag walk here and deposit what they carry.
 * Has a fixed number of pile slots. A delivered type fills its non-full piles first, then starts a new pile in the
 * first free slot. A pile holds up to its Max Amount. When every slot is used, the rest stays with the nomad.
 * In the Editor each slot shows a footprint ring at full pile size (hidden in game); drag the slot diamonds to move them.
 * Walk-through flat disc; place it on the ground. Use the Blueprint child BP_ResourcePatch for values and look.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsResourcePatch : public AActor
{
	GENERATED_BODY()

public:
	ANomadsResourcePatch();

	/** Stores up to Count units of a type in piles. Returns how many were accepted (the rest didn't fit). */
	UFUNCTION(BlueprintCallable, Category = "Patch")
	int32 Deposit(ENomadsResourceType Type, int32 Count);

	/** Takes up to Count units of a type out of the piles (last pile first; an emptied pile is removed and its slot freed).
	 *  Returns how many were taken. Used by nomads that eat, drink or pick up supplies. */
	UFUNCTION(BlueprintCallable, Category = "Patch")
	int32 Withdraw(ENomadsResourceType Type, int32 Count);

	/** True if at least one more unit of this type fits (a non-full pile of it, or a free slot). */
	UFUNCTION(BlueprintPure, Category = "Patch")
	bool CanAccept(ENomadsResourceType Type) const;

	/** Units of a type stored here, all piles together. */
	UFUNCTION(BlueprintPure, Category = "Patch")
	int32 GetStoredAmount(ENomadsResourceType Type) const;

	/** Where units of this type lie: the pile Withdraw takes from next. No such pile = the middle of the patch. */
	UFUNCTION(BlueprintPure, Category = "Patch")
	FVector GetPileLocation(ENomadsResourceType Type) const;

	/** Radius (cm) of the patch disc. Nomads within it (plus their own radius) can drop off. */
	UFUNCTION(BlueprintPure, Category = "Patch")
	float GetRadius() const { return Radius; }

	/** Spreads the slots evenly on a ring so full piles never touch, and resizes the disc to fit them. */
	UFUNCTION(CallInEditor, Category = "Patch|Slots")
	void RearrangeSlots();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Stock of a type changed. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Patch")
	void OnStockChanged(ENomadsResourceType Type, int32 NewAmount);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Patch")
	TObjectPtr<USceneComponent> Root;

	/** Flat placeholder disc showing the patch area. Walk-through; mouse clicks still hit it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Patch")
	TObjectPtr<UStaticMeshComponent> Disc;

	// --- Tuning ---

	/** Disc radius (cm). Set automatically when the slots are arranged; adjust after if you like. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch", meta = (ClampMin = 50, Units = "cm"))
	float Radius = 200.0f;

	/** The pile actor to spawn (set to BP_ResourcePile in BP_ResourcePatch). Its Max Diameter sets slot spacing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch")
	TSubclassOf<ANomadsResourcePile> PileClass;

	/** How many piles fit on this patch. Changing it re-spreads the slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch|Slots", meta = (ClampMin = 1, ClampMax = 16))
	int32 SlotCount = 4;

	/** Space (cm) between two full piles, and between a full pile and the disc edge, when arranging. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch|Slots", meta = (ClampMin = 0, Units = "cm"))
	float SlotGap = 20.0f;

	/** Slot positions relative to the patch. Drag the diamonds in the viewport to move them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch|Slots", meta = (MakeEditWidget))
	TArray<FVector> SlotOffsets;

	/** Editor only: show full-size piles in the slots instead of footprint rings. */
	UPROPERTY(EditAnywhere, Category = "Patch|Slots")
	bool bPreviewFullPiles = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch|Look")
	FLinearColor DiscColor = FLinearColor(0.45f, 0.35f, 0.2f);

	/**
	 * Final art for the disc (e.g. SM_Stockpile_Dirt, a flat 620 x 620 cm patch with its pivot at the bottom centre).
	 * Empty = the placeholder cylinder tinted by Disc Color. When set, it is scaled sideways to match Radius,
	 * keeps its own vertex colours, and replaces the placeholder as the walk-through click surface.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch|Look")
	TObjectPtr<UStaticMesh> DiscDisplayMesh;

	/** Height (cm) of the display disc above the patch's root (the dirt art sits just above the ground). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Patch|Look", meta = (Units = "cm"))
	float DiscDisplayHeight = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Patch|Look")
	FLinearColor SlotPreviewColor = FLinearColor(0.2f, 0.15f, 0.08f);

	/** Stored units per type (all piles together). Read-only here; filled by deliveries. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Patch")
	TMap<ENomadsResourceType, int32> Stock;

	/** The pile in each slot (empty = free). Same order as SlotOffsets. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Patch")
	TArray<TObjectPtr<ANomadsResourcePile>> SlotPiles;

private:
	const ANomadsResourcePile* GetPileDefaults() const;
	FVector GetSlotLocation(int32 Slot) const;
	void SpreadSlotsOnRing();
	void BuildSlotPreviews();

	UPROPERTY()
	TObjectPtr<UStaticMesh> PreviewDiscMesh;

	/** The placeholder disc's tintable material (put back if Disc Display Mesh is cleared). */
	UPROPERTY()
	TObjectPtr<UMaterialInterface> PlaceholderDiscMaterial;

	UPROPERTY()
	TObjectPtr<UStaticMesh> PreviewPileMesh;

	/** Editor-only preview parts, rebuilt whenever the patch is edited. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrimitiveComponent>> SlotPreviews;
};
