#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Misc/EnumRange.h"
#include "Status/NomadsStatusTypes.h"
#include "NomadsResource.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/** What a resource gives when gathered. */
UENUM(BlueprintType)
enum class ENomadsResourceType : uint8
{
	Plants,
	Wood,
	Water,
	Rock
};
// Lets C++ loop over every type: for (ENomadsResourceType T : TEnumRange<ENomadsResourceType>()). Keep Last up to date.
ENUM_RANGE_BY_FIRST_AND_LAST(ENomadsResourceType, ENomadsResourceType::Plants, ENomadsResourceType::Rock);

/**
 * A gatherable object on the map (a rock, a tree, a bush, a pond...).
 * Holds Amount units of ResourceType. Nomads take units from it; at 0 it is removed from the map.
 * LMB-click inspects it (label above it); RMB-click with nomads selected orders them to gather it.
 * Use the Blueprint child BP_NomadsResource for values and look. Design: Notes/unit-state-system-plan.md (Gathering).
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsResource : public AActor
{
	GENERATED_BODY()

public:
	ANomadsResource();

	UFUNCTION(BlueprintPure, Category = "Resource")
	ENomadsResourceType GetResourceType() const { return ResourceType; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetAmount() const { return Amount; }

	UFUNCTION(BlueprintPure, Category = "Resource")
	bool IsDepleted() const { return Amount <= 0; }

	/**
	 * Removes up to Count units and returns how many were actually taken.
	 * When the last unit is taken, calls OnDepleted and removes the resource from the map.
	 */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	int32 TakeUnits(int32 Count);

	/** Units at full size: what it had when it appeared on the map. */
	UFUNCTION(BlueprintPure, Category = "Resource")
	int32 GetFullAmount() const { return StartAmount; }

	/**
	 * Sets what is left, from 0 to the full amount, and the size that goes with it. For a map the tribe comes back to (MS3 T23):
	 * nobody took or gave anything, so there are no events. 0 = the resource disappears.
	 */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	void SetAmountLeft(int32 NewAmount);

	/** Shows or hides the inspect label, then calls OnInspectedChanged. */
	UFUNCTION(BlueprintCallable, Category = "Resource")
	void SetInspected(bool bNewInspected);

	UFUNCTION(BlueprintPure, Category = "Resource")
	bool IsInspected() const { return bInspected; }

	/** Rough radius (cm) of the resource on the ground, from its mesh bounds. */
	UFUNCTION(BlueprintPure, Category = "Resource")
	float GetFootprintRadius() const;

	/** Height (cm) of the resource's underside: the ground a rock, tree or plant stands on. A pond's is below its shore. */
	UFUNCTION(BlueprintPure, Category = "Resource")
	float GetGroundZ() const;

	/**
	 * The point on the resource's edge closest to Point (from its collision shape; falls back to its bounding box).
	 * Nomads use it to stand next to the real edge of long or big resources (a lake, a big rock).
	 */
	UFUNCTION(BlueprintPure, Category = "Resource")
	FVector GetClosestPointTo(const FVector& Point) const;

	/** Work site = a point of interest: nomads work at it (Gathering state) but nothing is taken from it. */
	UFUNCTION(BlueprintPure, Category = "Resource")
	bool IsWorkSite() const { return bWorkSite; }

	/** True if wandering nomads also pick this work site on their own (otherwise only on player orders). */
	UFUNCTION(BlueprintPure, Category = "Resource")
	bool DoWanderersWork() const { return bWanderersWork; }

	/** Status effect boosts for nomads working here (bonus start chance, time multiplier). */
	const TArray<FNomadsStatusModifier>& GetStatusModifiers() const { return StatusModifiers; }

	/** Display name of a resource type, e.g. "Rock". */
	UFUNCTION(BlueprintPure, Category = "Resource")
	static FString GetResourceTypeName(ENomadsResourceType Type);

	/** Default placeholder colour of a type (shared by resources and piles). */
	UFUNCTION(BlueprintPure, Category = "Resource")
	static FLinearColor GetDefaultTypeColor(ENomadsResourceType Type);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// --- Blueprint hooks (implement in BP_NomadsResource) ---

	UFUNCTION(BlueprintImplementableEvent, Category = "Resource")
	void OnInspectedChanged(bool bNowInspected);

	/** Some units were taken. NewAmount is what is left. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Resource")
	void OnAmountChanged(int32 NewAmount);

	/** The last unit was taken. The resource is removed right after this. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Resource")
	void OnDepleted();

	// --- Components ---

	/** Placeholder look. Blocks the Visibility channel so mouse clicks find it, and shapes the NavMesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resource")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Text above the resource, shown while inspected. Turns to face the camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resource")
	TObjectPtr<UTextRenderComponent> InspectLabel;

	/** The real art (Display Mesh below). Never blocks movement; sits on the ground under the placeholder, scale is its own. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	TObjectPtr<UStaticMeshComponent> DisplayVisual;

	// --- Tuning (per instance) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	ENomadsResourceType ResourceType = ENomadsResourceType::Rock;

	/** Units left. Set per placed resource. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource", meta = (ClampMin = 0))
	int32 Amount = 20;

	/**
	 * On: solid (blocks units, cuts the NavMesh), e.g. rocks, trees, water.
	 * Off: walk-through (only mouse clicks hit it, NavMesh unaffected), e.g. grass.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	bool bBlocksMovement = true;

	// --- Point of interest (work site) ---

	/**
	 * On: this is a point of interest. Nomads can be ordered to work at it (RMB, same as gathering) and keep working until
	 * tired or re-ordered; nothing is taken, it never runs out, no bag space is used. Use Status Modifiers below to make
	 * working here more likely to cause a status effect.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Point of Interest")
	bool bWorkSite = false;

	/** Name shown in the inspect label of a work site. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Point of Interest", meta = (EditCondition = "bWorkSite"))
	FString WorkSiteName = TEXT("Point of interest");

	/** On: wandering nomads that spot it start working here by themselves (can trap them until they are re-ordered). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Point of Interest", meta = (EditCondition = "bWorkSite"))
	bool bWanderersWork = false;

	/** Status effect boosts for nomads working at this resource or point of interest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Status")
	TArray<FNomadsStatusModifier> StatusModifiers;

	// --- Look ---

	/** Tint the placeholder mesh by type (needs a material with a "Color" parameter, e.g. BasicShapeMaterial). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	bool bColorByType = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	TMap<ENomadsResourceType, FLinearColor> TypeColors;

	/** Label height above the top of the mesh (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look", meta = (Units = "cm"))
	float LabelOffset = 40.0f;

	/**
	 * The final art for this resource (e.g. SM_Tree_Small, SM_Grass_Large). Leave empty to show the placeholder mesh.
	 * Gameplay (footprint, collision, standing spot, label) still comes from the placeholder root, so size and shape that
	 * to the trunk / base. The display mesh is placed with its pivot on the placeholder's lowest point, uses its own
	 * materials, and shrinks with the resource.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	TObjectPtr<UStaticMesh> DisplayMesh;

	/** Size of the display mesh (1 = as authored). Grass is 2 (batch 3: all grass twice as big). Not affected by the placeholder's scale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	FVector DisplayScale = FVector::OneVector;

	/** Display mesh offset from the placeholder's lowest point (cm, in the resource's own axes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look", meta = (Units = "cm"))
	FVector DisplayOffset = FVector::ZeroVector;

	/** On: hide the placeholder mesh when a display mesh is set (it still shapes collision and the NavMesh). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	bool bHideBaseMesh = true;

	/**
	 * On: the cursor can hit the display mesh itself (so a tree's leaves can be hovered, selected and ordered, not only the
	 * trunk). It is still walk-through: only the mouse trace sees it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Look")
	bool bDisplayClickable = true;

	// --- Depletion look ---

	/** Shrink the mesh as units are taken (bottom stays on the ground). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Depletion")
	bool bShrinkWhenDepleted = true;

	/** Which axes shrink: 1 = shrinks, 0 = keeps its size. Rocks (1,1,1) get smaller; grass, trees, water (0,0,1) get shorter/lower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Depletion")
	FVector ShrinkAxes = FVector(1.0f, 1.0f, 1.0f);

	/** Size (share of the full size) with only the last unit left. Shrinking is linear from full size down to this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource|Depletion", meta = (ClampMin = 0.01, ClampMax = 1))
	float MinShrinkScale = 0.4f;

	/** Units at the start of play (full size). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Resource|Depletion")
	int32 StartAmount = 0;

private:
	bool bInspected = false;

	void ApplyTypeColor();
	void ApplyCollisionMode();
	void UpdateLabel();
	void PlaceLabel();
	void UpdateDepletionLook();
	/** Shows / hides / places the display mesh from the placeholder's current (full-size) bounds. */
	void ApplyDisplayVisual();

	/** Full-size mesh scale and location, captured at the start of play. */
	FVector FullScale = FVector::OneVector;
	FVector FullLocation = FVector::ZeroVector;
};
