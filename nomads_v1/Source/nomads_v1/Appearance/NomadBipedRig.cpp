#include "NomadBipedRig.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/CollisionProfile.h"

void FNomadBipedRig::Build(UObject* Outer, const UNomadBipedLookup* InLookup, const FTransform& BaseTransform, const FAttachFn& Attach)
{
	Lookup = const_cast<UNomadBipedLookup*>(InLookup); // read-only use; non-const only so the GC reference compiles cleanly
	Parts.Reset();

	const float Yaw = InLookup ? InLookup->MeshYaw : -90.0f;
	const FVector Offset = InLookup ? InLookup->MeshOffset : FVector::ZeroVector;
	// Local placement first (turn + offset from the feet), then the base (capsule bottom, or the preview's origin).
	const FTransform Full = FTransform(FRotator(0.0f, Yaw, 0.0f), Offset) * BaseTransform;

	for (const ENomadBodyPart Part : NomadBiped::GetParts())
	{
		USkeletalMeshComponent* Comp = NewObject<USkeletalMeshComponent>(Outer, NAME_None, RF_Transient);
		Comp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName); // visuals only
		Comp->SetCanEverAffectNavigation(false);
		Comp->SetVisibility(false);                                                // shown once it has a mesh
		Parts.Add(Comp);
		Attach(Comp, Full);
	}
}

USkeletalMeshComponent* FNomadBipedRig::GetComponent(ENomadBodyPart Part) const
{
	const int32 Index = NomadBiped::GetParts().IndexOfByKey(Part);
	return Parts.IsValidIndex(Index) ? Parts[Index].Get() : nullptr;
}

void FNomadBipedRig::Apply(const TArray<FNomadGene>& Genes, TArray<FString>& OutMissing)
{
	if (!IsBuilt())
	{
		return;
	}

	TArray<FNomadBipedChoice> Choices;
	NomadBiped::Resolve(Genes, Lookup, Choices, OutMissing);

	// Only a new TORSO mesh needs the pose set again. Swapping any other part must not restart the walk (all limbs keep their phase).
	const bool bLeaderChanged = Parts[0]->GetSkeletalMeshAsset() != Choices[0].Mesh;

	// Every part is set every time: a part with no choice gets nullptr, so nothing from the last roll stays visible.
	for (int32 i = 0; i < Parts.Num() && i < Choices.Num(); ++i)
	{
		USkeletalMeshComponent* Comp = Parts[i];
		if (Comp->GetSkeletalMeshAsset() != Choices[i].Mesh)
		{
			Comp->SetSkeletalMeshAsset(Choices[i].Mesh);
		}
		Comp->SetVisibility(Choices[i].Mesh != nullptr);
	}

	// Followers copy the Torso's pose. Re-applied after the meshes change so the bone map is rebuilt.
	USkeletalMeshComponent* Leader = Parts[0];
	for (int32 i = 1; i < Parts.Num(); ++i)
	{
		Parts[i]->SetLeaderPoseComponent(Leader->GetSkeletalMeshAsset() ? Leader : nullptr, true);
	}

	if (bLeaderChanged)
	{
		MotionState = -1; // new torso: it has no animation yet, set the pose again
		UpdateMotion(0.0f);
	}
}

void FNomadBipedRig::UpdateMotion(float GroundSpeed)
{
	if (!IsBuilt() || !Parts[0]->GetSkeletalMeshAsset())
	{
		return;
	}
	USkeletalMeshComponent* Leader = Parts[0];
	const float Threshold = Lookup ? Lookup->StandingSpeedThreshold : 10.0f;
	const float Authored = Lookup ? FMath::Max(1.0f, Lookup->AuthoredWalkSpeed) : 400.0f;
	UAnimSequence* Walk = Lookup ? Lookup->WalkAnimation.Get() : nullptr;
	UAnimSequence* Stand = Lookup ? Lookup->StandingAnimation.Get() : nullptr;

	const bool bWalking = GroundSpeed > Threshold && Walk != nullptr;
	const int32 NewState = bWalking ? 1 : 0;
	if (NewState != MotionState)
	{
		MotionState = NewState;
		Leader->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		if (bWalking)
		{
			Leader->PlayAnimation(Walk, true);
		}
		else
		{
			// Standing: one frame of the standing animation held still (null = the mesh's reference pose).
			Leader->SetAnimation(Stand);
			Leader->SetPosition(0.0f, false);
			Leader->SetPlayRate(0.0f);
			Leader->Play(false);
		}
	}
	if (bWalking)
	{
		Leader->SetPlayRate(GroundSpeed / Authored);
	}
}

void FNomadBipedRig::AddReferencedObjects(FReferenceCollector& Collector)
{
	Collector.AddReferencedObjects(Parts);
	Collector.AddReferencedObject(Lookup);
}
