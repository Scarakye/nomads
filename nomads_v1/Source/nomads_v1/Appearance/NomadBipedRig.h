#pragma once

#include "CoreMinimal.h"
#include "UObject/GCObject.h"
#include "NomadBipedLookup.h"
#include "NomadMorphLibrary.h"

class USkeletalMeshComponent;

/**
 * The seven skeletal mesh components of one biped (Torso, Head, arms, legs, Tail) and the one assembly routine.
 * Shared by the gen tool preview and map units, so both always assemble the same way.
 * The Torso is the leader; the other six use Leader Pose and copy its animation. No gameplay collision.
 * Not a UObject: the owner (unit component or preview viewport) just keeps one as a member. It keeps its own components alive.
 */
class NOMADS_V1_API FNomadBipedRig : public FGCObject
{
public:
	/** Called once per new component: register / attach it where it belongs, using the full-body transform given. */
	using FAttachFn = TFunction<void(USkeletalMeshComponent*, const FTransform&)>;

	/**
	 * Creates the seven components. Lookup (may be null) supplies the placement (MeshOffset, MeshYaw).
	 * BaseTransform is applied after that: relative to the capsule for a unit (lowered to the feet), world for the preview.
	 */
	void Build(UObject* Outer, const UNomadBipedLookup* InLookup, const FTransform& BaseTransform, const FAttachFn& Attach);

	/**
	 * Assembly: translates the genes, sets each mesh, empties every part that has no gene or no mapped mesh
	 * (so a re-roll never leaves old pieces behind), and points the six followers at the Torso.
	 * Morph: one palette + marking for the whole body (empty = Original). While it can show, the parts use their
	 * painted copies with one shared material on slot 0; otherwise the lookup's meshes with their own materials.
	 * OutMissing lists "Part / Trait" for every gene without a mesh.
	 */
	void Apply(const TArray<FNomadGene>& Genes, TArray<FString>& OutMissing, const FNomadMorphAppearance& Morph = FNomadMorphAppearance());

	/** The coat after the last Apply: "Lagoon / Star", "Lagoon / Plain (fallback: ...)", "Original (...)". */
	const FString& GetMorphStatus() const { return MorphStatus; }

	/** Palette + marking on screen after the last Apply (empty palette = Original). */
	const FNomadMorphAppearance& GetEffectiveMorph() const { return EffectiveMorph; }

	/** Text that changes whenever this record would show differently. For owners that only re-apply on change (portrait). */
	FString GetMorphFingerprint(const FNomadMorphAppearance& Morph) const;

	/**
	 * Walk driver: playback rate = ground speed / authored speed; below the threshold shows the standing frame.
	 * RestAnim (the unit's resting animation, passed only while it is sitting to rest; null = none): while the unit is
	 * standing still it plays ONCE at 1x and holds its last frame; null or moving returns to Stand / Walk.
	 * GatherAnim (passed only while the unit really gathers): loops at 1x while standing still.
	 */
	void UpdateMotion(float GroundSpeed, UAnimSequence* RestAnim = nullptr, UAnimSequence* GatherAnim = nullptr);

	bool IsBuilt() const { return Parts.Num() > 0; }

	/** The component showing a part (null if not built). */
	USkeletalMeshComponent* GetComponent(ENomadBodyPart Part) const;

	// FGCObject
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
	virtual FString GetReferencerName() const override { return TEXT("FNomadBipedRig"); }

private:
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts; // same order as NomadBiped::GetParts(); [0] = Torso (leader)
	TObjectPtr<UNomadBipedLookup> Lookup;

	/** -1 = pose not set yet, 0 = standing, 1 = walking, 2 = sitting to rest, 3 = gathering. Reset by Apply so a new torso gets its animation. */
	int32 MotionState = -1;

	/** The rest animation playing while MotionState is 2 (a different one restarts it). */
	TObjectPtr<UAnimSequence> SittingAnim;

	/** The gather animation playing while MotionState is 3 (a different one restarts it). */
	TObjectPtr<UAnimSequence> GatheringAnim;

	/** What the last Apply used, so flipping nomads.Morph / nomads.Morph.Debug can redraw without a new roll. */
	TArray<FNomadGene> LastGenes;
	FNomadMorphAppearance LastMorph;
	int32 AppliedSwitches = -1; // NomadMorph::SwitchState() at the last Apply; -1 = never applied

	FString MorphStatus = TEXT("Original");
	FNomadMorphAppearance EffectiveMorph;
};
