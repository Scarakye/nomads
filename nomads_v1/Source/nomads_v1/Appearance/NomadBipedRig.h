#pragma once

#include "CoreMinimal.h"
#include "UObject/GCObject.h"
#include "NomadBipedLookup.h"
#include "NomadMorphLibrary.h"

class USkeletalMeshComponent;
class UNomadBipedAnimInstance;

/**
 * Seven base skeletal mesh components and one optional head-set follower share the assembly routine.
 * Shared by the gen tool preview and map units, so both always assemble the same way.
 * The Torso is the leader; its followers use Leader Pose and copy its animation. No gameplay collision.
 * Not a UObject: the owner (unit component or preview viewport) just keeps one as a member. It keeps its own components alive.
 */
class NOMADS_V1_API FNomadBipedRig : public FGCObject
{
public:
	/** Called once per new component: register / attach it where it belongs, using the full-body transform given. */
	using FAttachFn = TFunction<void(USkeletalMeshComponent*, const FTransform&)>;

	/**
	 * Creates the base components and the optional follower. Lookup (may be null) supplies the placement (MeshOffset, MeshYaw).
	 * BaseTransform is applied after that: relative to the capsule for a unit (lowered to the feet), world for the preview.
	 */
	void Build(UObject* Outer, const UNomadBipedLookup* InLookup, const FTransform& BaseTransform, const FAttachFn& Attach);

	/**
	 * Assembly: translates the genes, sets each mesh, empties every part that has no gene or no mapped mesh
	 * (so a re-roll never leaves old pieces behind), and points the followers at the Torso.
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
	 * PoseAnim (what the unit does in place: resting, gathering, collapsed...; null = none): plays at 1x while the unit is
	 * standing still, looping, or once with its last frame held; null or moving returns to Stand / Walk.
	 * WalkAnim: a walk to use instead of the lookup's (heavy load, tired; null = the lookup's).
	 */
	void UpdateMotion(float GroundSpeed, UAnimSequence* PoseAnim = nullptr, bool bLoopPose = false, UAnimSequence* WalkAnim = nullptr);

	/** Every change of animation fades in from the pose shown at that moment, over this long (s). 0 = cut. */
	float BlendSeconds = 0.2f;

	bool IsBuilt() const { return Parts.Num() > 0; }

	/** The component showing a part (null if not built). */
	USkeletalMeshComponent* GetComponent(ENomadBodyPart Part) const;

	// FGCObject
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
	virtual FString GetReferencerName() const override { return TEXT("FNomadBipedRig"); }

private:
	void ApplyWings(const TArray<FNomadBipedChoice>& Choices, TArray<FString>& OutMissing);

	// The paired rig follows Chest by attachment and evaluates its own skeleton.
	TObjectPtr<USkeletalMeshComponent> DogFan;
	ENomadDogFanDemo AppliedDogFanDemo = ENomadDogFanDemo::Disabled;

	/** The Torso's animation player, made on first use. Null while the Torso has no mesh. */
	UNomadBipedAnimInstance* GetLeaderAnim() const;

	TArray<TObjectPtr<USkeletalMeshComponent>> Parts; // GetParts() order, then HeadAccessory; [0] = Torso (leader)
	TObjectPtr<UNomadBipedLookup> Lookup;

	/** -1 = pose not set yet, 0 = standing, 1 = walking, 2 = in a pose. Reset by Apply so a new torso gets its animation. */
	int32 MotionState = -1;

	/** The pose playing while MotionState is 2, or the walk while it is 1 (a different one restarts it). */
	TObjectPtr<UAnimSequence> CurrentAnim;
	bool bCurrentLoops = false;

	/** What the last Apply used, so flipping nomads.Morph / nomads.Morph.Debug can redraw without a new roll. */
	TArray<FNomadGene> LastGenes;
	FNomadMorphAppearance LastMorph;
	int32 AppliedSwitches = -1; // NomadMorph::SwitchState() at the last Apply; -1 = never applied

	FString MorphStatus = TEXT("Original");
	FNomadMorphAppearance EffectiveMorph;
};
