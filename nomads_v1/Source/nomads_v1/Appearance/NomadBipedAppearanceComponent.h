#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NomadBipedRig.h"
#include "NomadBipedAppearanceComponent.generated.h"

class UNomadBipedLookup;

/**
 * Gives a nomad its seven-part biped body, built from its own genes (no new roll).
 * Lives on ANomadsUnit (GetAppearance()). Does nothing until Lookup is set (BP_NomadsUnit > Appearance > Lookup),
 * so units without it keep the cylinder placeholder.
 * Assembles when the genes are generated AND from genes already present at BeginPlay, and drives the shared walk
 * from the unit's horizontal speed. Notes/biped.md.
 */
UCLASS(ClassGroup = (Nomads), meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadBipedAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNomadBipedAppearanceComponent();

	/** Rebuilds the visible parts from the unit's current genes. Called automatically; callable by hand. */
	UFUNCTION(BlueprintCallable, Category = "Appearance")
	void RefreshAppearance();

	/** True once the biped parts exist (a Lookup is set). */
	UFUNCTION(BlueprintPure, Category = "Appearance")
	bool HasBipedBody() const { return Rig.IsBuilt(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Part + trait -> mesh, plus walk animation, standing pose and placement. Empty = this unit keeps its cylinder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UNomadBipedLookup> Lookup;

private:
	UFUNCTION()
	void HandleGenesGenerated();

	FNomadBipedRig Rig;
};
