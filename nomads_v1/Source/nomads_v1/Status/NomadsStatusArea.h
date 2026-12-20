#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsStatusTypes.h"
#include "NomadsStatusArea.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPrimitiveComponent;

/**
 * A box volume that exposes every nomad standing inside it to ONE status effect (a mud pit = Wet, a fire = Burned...).
 * Resize it by scaling the box (Box Extent in Details). Resources / points of interest inside it can boost the effect
 * for nomads working at them: see FNomadsStatusModifier on ANomadsResource.
 * The coloured floor slab and label are placeholders so the area is readable in play. Design: Notes/nomad-status.md.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsStatusArea : public AActor
{
	GENERATED_BODY()

public:
	ANomadsStatusArea();

	UFUNCTION(BlueprintPure, Category = "Status Area")
	ENomadsStatusEffect GetEffect() const { return Effect; }

	/** Multiplies time elapsed towards the effect for nomads inside (1 = normal). */
	UFUNCTION(BlueprintPure, Category = "Status Area")
	float GetTimeMultiplier() const { return TimeMultiplier; }

	/** Added to the start chance for nomads inside. */
	UFUNCTION(BlueprintPure, Category = "Status Area")
	float GetBonusChance() const { return BonusChance; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION()
	void HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	// --- Components ---

	/** The area. Overlaps pawns only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Status Area")
	TObjectPtr<UBoxComponent> Box;

	/** Flat coloured slab on the floor of the box (placeholder look). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Status Area")
	TObjectPtr<UStaticMeshComponent> FloorSlab;

	/** Effect name above the area. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Status Area")
	TObjectPtr<UTextRenderComponent> NameLabel;

	// --- Tuning (per instance) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area")
	ENomadsStatusEffect Effect = ENomadsStatusEffect::Wet;

	/** Time multiplier for nomads inside, on top of any point-of-interest multiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area", meta = (ClampMin = 0))
	float TimeMultiplier = 1.0f;

	/** Added to the start chance for nomads inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area", meta = (ClampMin = 0, ClampMax = 1))
	float BonusChance = 0.0f;

	// --- Look ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area|Look")
	bool bShowFloorSlab = true;

	/** Floor slab colour. Leave alpha alone; opaque. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area|Look")
	FLinearColor Color = FLinearColor(0.2f, 0.4f, 0.9f);

	/** Colour the slab and label from the effect's default colour (turn off to use Color). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area|Look")
	bool bColorByEffect = true;

	/** Label height above the box's top (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status Area|Look", meta = (Units = "cm"))
	float LabelOffset = 60.0f;

private:
	static FLinearColor GetDefaultEffectColor(ENomadsStatusEffect Effect);
	void ApplyLook();
};
