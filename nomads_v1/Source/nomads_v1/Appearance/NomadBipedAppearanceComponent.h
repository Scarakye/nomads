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

	const UNomadBipedLookup* GetBipedLookup() const { return Lookup.Get(); }

	/**
	 * Sets this nomad's morph: ONE palette + marking for its whole body, then redraws (no gene change, walk keeps going).
	 * PaletteId None = Original. MarkingId None = Plain. Console: nomads.Morph.Set <Palette|Original> [Marking].
	 */
	UFUNCTION(BlueprintCallable, Category = "Appearance|Morph")
	void SetMorph(FName PaletteId, FName MarkingId);

	/**
	 * Rolls a random palette + marking from the existing morph library for this nomad's current body (NomadMorph::Roll:
	 * the Gen Tool's chances, equal chances while the config's morph pools are empty) and applies it. No Lookup = nothing.
	 * This overload uses a fresh random seed (cheat button, Blueprint/Python).
	 */
	UFUNCTION(BlueprintCallable, Category = "Appearance|Morph")
	void RandomiseMorph();

	/** Same with a fixed seed (the Gen Tool's morph seed domain): the same seed + genes always give the same morph. For tests and scripts. */
	UFUNCTION(BlueprintCallable, Category = "Appearance|Morph")
	void RandomiseMorphSeeded(int32 Seed);

	/** Same, from a caller-owned stream (map start: seeded per nomad, so a map seed repeats exactly). */
	void RandomiseMorphFromStream(FRandomStream& Stream);

	/** The requested record (what this nomad "is"). */
	UFUNCTION(BlueprintPure, Category = "Appearance|Morph")
	FNomadMorphAppearance GetMorph() const { return Morph; }

	/** What is on screen now (empty palette = Original). Differs from GetMorph after a fallback or with nomads.Morph 0. */
	UFUNCTION(BlueprintPure, Category = "Appearance|Morph")
	FNomadMorphAppearance GetEffectiveMorph() const { return Rig.GetEffectiveMorph(); }

	/** Readable coat state: "Lagoon / Star", "Lagoon / Plain (fallback: ...)", "Original (...)". */
	UFUNCTION(BlueprintPure, Category = "Appearance|Morph")
	FString GetMorphStatus() const { return Rig.GetMorphStatus(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Part + trait -> mesh, plus walk animation, standing pose and placement. Empty = this unit keeps its cylinder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UNomadBipedLookup> Lookup;

	/** Every change of animation (walk, sit, pick up, get up...) fades in from the current pose over this long. 0 = cut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (ClampMin = 0, ClampMax = 1, Units = "s"))
	float PoseBlendSeconds = 0.2f;

	/** This nomad's morph record. Empty palette = Original, so nomads without one look exactly as before. Blueprint: GetMorph / SetMorph. */
	UPROPERTY(EditAnywhere, Category = "Appearance|Morph")
	FNomadMorphAppearance Morph;

private:
	UFUNCTION()
	void HandleGenesGenerated();

	FNomadBipedRig Rig;
};
