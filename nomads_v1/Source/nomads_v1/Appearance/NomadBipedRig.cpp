#include "NomadBipedRig.h"
#include "NomadBipedAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
#include "UObject/StrongObjectPtr.h"
#include "RTS/NomadsUnit.h"

// Nomad outline (look-dev, provisional). The overlay is ONE shared material instance made in the Editor
// (MI_NomadInk: Width 5 cm, Ink colour). Kept in this .cpp so no header change is needed. Notes/look-dev.md.
namespace
{
	/** nomads.Outline 1/0: the on/off switch. Takes effect within a frame, in PIE too. */
	TAutoConsoleVariable<int32> CVarNomadOutline(TEXT("nomads.Outline"), 1,
		TEXT("1 = draw the ink outline on map nomads (needs /Game/Nomads/LookDev/MI_NomadInk), 0 = off (base materials only)."),
		ECVF_Default);

	/** nomads.OutlineBand 1 = screen-space exterior band (post-process, needs custom stencil); this turns the hull off. */
	TAutoConsoleVariable<int32> CVarNomadOutlineBand(TEXT("nomads.OutlineBand"), 0,
		TEXT("1 = nomads write the custom stencil for the exterior outline band and the hull overlay is hidden. 0 = hull baseline (nomads.Outline)."),
		ECVF_Default);

	/** nomads.OutlineBandShared 1 = every nomad writes stencil 1 (one merged mask); 0 = one stencil value per unit. */
	TAutoConsoleVariable<int32> CVarNomadOutlineBandShared(TEXT("nomads.OutlineBandShared"), 1,
		TEXT("1 = all nomads share one stencil value (touching nomads merge), 0 = per-unit stencil values (touching nomads get a line)."),
		ECVF_Default);

	const TCHAR* InkPath = TEXT("/Game/Nomads/LookDev/MI_NomadInk.MI_NomadInk");
	TStrongObjectPtr<UMaterialInterface> InkMaterial; // null = asset missing; nullable by design

	UMaterialInterface* GetInk(bool bTryLoad)
	{
		if (!InkMaterial.IsValid() && bTryLoad)
		{
			InkMaterial.Reset(Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, InkPath, nullptr, LOAD_NoWarn | LOAD_Quiet)));
		}
		return InkMaterial.Get();
	}

	/** Puts the outline on (or takes it off) one part. Only touches an empty overlay slot or one that already holds the ink. */
	void SyncOutline(USkeletalMeshComponent* Comp, bool bTryLoad)
	{
		UMaterialInterface* Current = Comp->GetOverlayMaterial();
		UMaterialInterface* Ink = GetInk(bTryLoad);
		const bool bIsInk = Current && Ink && Current->GetMaterial() == Ink->GetMaterial(); // the instance or a variant of it
		const ANomadsUnit* Unit = Cast<ANomadsUnit>(Comp->GetOwner()); // visible nomad parts only, not the tool preview
		const bool bVisiblePart = Unit && Comp->GetSkeletalMeshAsset();
		const bool bBand = bVisiblePart && CVarNomadOutlineBand.GetValueOnGameThread() != 0;
		const bool bWanted = CVarNomadOutline.GetValueOnGameThread() != 0 && Ink && bVisiblePart && !bBand; // the band replaces the hull

		// Band mask: the whole assembled nomad writes custom stencil (the post-process material reads it).
		// Value 1 for everyone, or 1..200 per unit. The setters do nothing when the value is unchanged.
		if (Comp->bRenderCustomDepth != bBand)
		{
			Comp->SetRenderCustomDepth(bBand);
		}
		if (bBand)
		{
			const int32 Stencil = CVarNomadOutlineBandShared.GetValueOnGameThread() != 0 ? 1 : 1 + static_cast<int32>(Unit->GetUniqueID() % 200);
			if (Comp->CustomDepthStencilValue != Stencil)
			{
				Comp->SetCustomDepthStencilValue(Stencil);
			}
		}

		if (bWanted && !Current)
		{
			Comp->SetOverlayMaterial(Ink);
		}
		else if (!bWanted && bIsInk)
		{
			Comp->SetOverlayMaterial(nullptr);
		}
	}
}

void FNomadBipedRig::Build(UObject* Outer, const UNomadBipedLookup* InLookup, const FTransform& BaseTransform, const FAttachFn& Attach)
{
	if (IsValid(DogFan.Get()))
	{
		DogFan->DestroyComponent();
	}
	DogFan = nullptr;
	Lookup = const_cast<UNomadBipedLookup*>(InLookup); // read-only use; non-const only so the GC reference compiles cleanly
	Parts.Reset();

	const float Yaw = InLookup ? InLookup->MeshYaw : -90.0f;
	const FVector Offset = InLookup ? InLookup->MeshOffset : FVector::ZeroVector;
	// Local placement first (turn + offset from the feet), then the base (capsule bottom, or the preview's origin).
	const FTransform Full = FTransform(FRotator(0.0f, Yaw, 0.0f), Offset) * BaseTransform;

	// The last component is the single reusable head-set follower.
	const int32 ComponentCount = NomadBiped::GetParts().Num() + 1;
	for (int32 Index = 0; Index < ComponentCount; ++Index)
	{
		USkeletalMeshComponent* Comp = NewObject<USkeletalMeshComponent>(Outer, NAME_None, RF_Transient);
		Comp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName); // visuals only
		Comp->SetCanEverAffectNavigation(false);
		Comp->SetVisibility(false);                                                // shown once it has a mesh
		Parts.Add(Comp);
		Attach(Comp, Full);
	}

	AppliedDogFanDemo = ENomadDogFanDemo::Disabled;
	if (InLookup && (!InLookup->WingSets.IsEmpty() || InLookup->DogFan.Demo != ENomadDogFanDemo::Disabled))
	{
		DogFan = NewObject<USkeletalMeshComponent>(Outer, NAME_None, RF_Transient);
		DogFan->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		DogFan->SetGenerateOverlapEvents(false);
		DogFan->SetCanEverAffectNavigation(false);
		DogFan->bUseAttachParentBound = false;
		DogFan->SetVisibility(false);
		Attach(DogFan, Full);
		DogFan->AddTickPrerequisiteComponent(Parts[0]);
		DogFan->SetComponentTickEnabled(false);
	}
}

USkeletalMeshComponent* FNomadBipedRig::GetComponent(ENomadBodyPart Part) const
{
	if (Part == ENomadBodyPart::Wings)
	{
		return DogFan.Get();
	}
	const int32 Index = Part == ENomadBodyPart::HeadAccessory
		? NomadBiped::GetParts().Num() : NomadBiped::GetParts().IndexOfByKey(Part);
	return Parts.IsValidIndex(Index) ? Parts[Index].Get() : nullptr;
}

void FNomadBipedRig::Apply(const TArray<FNomadGene>& Genes, TArray<FString>& OutMissing, const FNomadMorphAppearance& Morph)
{
	if (!IsBuilt())
	{
		return;
	}
	LastGenes = Genes;
	LastMorph = Morph;
	AppliedSwitches = NomadMorph::SwitchState();

	TArray<FNomadBipedChoice> Choices;
	NomadBiped::Resolve(Genes, Lookup, Choices, OutMissing, true);

	// Coat morph: decided ONCE for the whole assembly, after the base meshes and head set (Notes/morph-pilot.md).
	const FNomadMorphResult Coat = NomadMorph::Resolve(Choices, Morph, Lookup ? Lookup->MorphLibrary.Get() : nullptr);
	MorphStatus = Coat.Status;
	EffectiveMorph = Coat.Shown;

	// The mesh each part shows: its painted copy while a morph shows, else the lookup's own mesh (the original art).
	TArray<USkeletalMesh*> Shown;
	for (int32 i = 0; i < Choices.Num(); ++i)
	{
		Shown.Add(Coat.bActive && Coat.Meshes.IsValidIndex(i) && Coat.Meshes[i] ? Coat.Meshes[i] : Choices[i].Mesh);
	}

	// Only a new TORSO mesh needs the pose set again. Swapping any other part must not restart the walk (all limbs keep their phase).
	USkeletalMeshComponent* Leader = Parts[0];
	const bool bLeaderChanged = Leader->GetSkeletalMeshAsset() != Shown[0];
	// A torso swap mid-walk (original <-> painted copy, or a torso re-roll) keeps the walk where it was: same skeleton, same clip.
	const bool bKeepWalk = bLeaderChanged && MotionState == 1 && Leader->GetSkeletalMeshAsset() != nullptr;
	const float WalkPosition = bKeepWalk ? Leader->GetPosition() : 0.0f;
	const float WalkRate = bKeepWalk ? Leader->GetPlayRate() : 0.0f;

	// Every part is set every time: a part with no choice gets nullptr, so nothing from the last roll stays visible.
	for (int32 i = 0; i < Parts.Num() && i < Shown.Num(); ++i)
	{
		USkeletalMeshComponent* Comp = Parts[i];
		if (Comp->GetSkeletalMeshAsset() != Shown[i])
		{
			Comp->SetSkeletalMeshAsset(Shown[i]);
		}
		Comp->SetVisibility(Shown[i] != nullptr);
		// Base slot 0: the shared morph instance, or no override at all (the mesh's own material). No stale override stays behind.
		if (Coat.bActive && Shown[i])
		{
			if (Comp->GetMaterial(0) != Coat.Material)
			{
				Comp->SetMaterial(0, Coat.Material);
			}
		}
		else if (Comp->GetNumOverrideMaterials() > 0)
		{
			Comp->EmptyOverrideMaterials();
		}
		SyncOutline(Comp, true); // new / changed parts get the outline; emptied parts lose it
	}

	// Followers copy the Torso's pose. Re-applied after the meshes change so the bone map is rebuilt.
	for (int32 i = 1; i < Parts.Num(); ++i)
	{
		Parts[i]->SetLeaderPoseComponent(Leader->GetSkeletalMeshAsset() ? Leader : nullptr, true);
	}

	if (bLeaderChanged)
	{
		MotionState = -1; // new torso: it has no animation yet, set the pose again
		UAnimSequence* Walk = CurrentAnim ? CurrentAnim.Get() : Lookup ? Lookup->WalkAnimation.Get() : nullptr;
		if (bKeepWalk && Walk && GetLeaderAnim())
		{
			Leader->SetAnimation(Walk);
			Leader->Play(true);
			Leader->SetPosition(WalkPosition, false);
			Leader->SetPlayRate(WalkRate);
			MotionState = 1;
		}
		else
		{
			UpdateMotion(0.0f);
		}
	}
	ApplyWings(Choices, OutMissing);
}

void FNomadBipedRig::ApplyWings(const TArray<FNomadBipedChoice>& Choices, TArray<FString>& OutMissing)
{
	const int32 Wing = NomadBiped::FindPrimaryGeneIndex(LastGenes, ENomadBodyPart::Wings);
	const bool bStudy = Lookup && Lookup->DogFan.Demo != ENomadDogFanDemo::Disabled;
	auto ReportMissing = [&]()
	{
		if (!bStudy && Wing != INDEX_NONE)
		{
			OutMissing.Add(FString::Printf(TEXT("Wings / %s on %s"), *LastGenes[Wing].TraitId.ToString(), *Choices[0].TraitId.ToString()));
		}
	};
	if (!DogFan)
	{
		ReportMissing();
		return;
	}

	static const FName Chest(TEXT("Chest"));
	static const FName WingMount(TEXT("WingMount"));
	static const FName StudyTraits[] = {
		FName(TEXT("Dog")), FName(TEXT("Cat")), FName(TEXT("Rabbit")), FName(TEXT("Cat")),
		FName(TEXT("Dog")), FName(TEXT("Dog")), FName(TEXT("Rabbit"))
	}; // NomadBiped::GetParts() order; a T19 clean head resolves to a different profile ID.

	// The opt-in MS2 study retains its exact seven-part check. A genetic pair
	// depends only on its torso fit, independent of head sets and the coat.
	FNomadDogFanFit Fit = Lookup->DogFan;
	if (!bStudy && Wing != INDEX_NONE)
	{
		const FNomadWingSet* Set = Lookup->WingSets.Find(LastGenes[Wing].TraitId);
		const FTransform* Mount = Set ? Set->ChestMounts.Find(Choices[0].TraitId) : nullptr;
		if (Mount && Mount->IsValid())
		{
			Fit.Demo = ENomadDogFanDemo::Folded;
			Fit.HostTorso = Choices[0].Mesh;
			Fit.PairMesh = Set->PairMesh;
			Fit.FoldSpreadAnimation = Set->FoldSpreadAnimation;
			Fit.ChestRelativeTransform = *Mount;
		}
	}
	USkeletalMeshComponent* Host = Parts[0];
	USkeletalMesh* HostMesh = Host->GetSkeletalMeshAsset();
	USkeletalMesh* PairMesh = Fit.PairMesh.Get();
	UAnimSequence* Clip = Fit.FoldSpreadAnimation.Get();
	bool bFits = Fit.Demo != ENomadDogFanDemo::Disabled
		&& Fit.HostTorso && Choices[0].Mesh == Fit.HostTorso.Get()
		&& HostMesh && HostMesh->GetSkeleton() && HostMesh->GetSkeleton() == Fit.HostTorso->GetSkeleton()
		&& Host->GetBoneIndex(Chest) != INDEX_NONE
		&& PairMesh && PairMesh->GetSkeleton() && PairMesh->GetSkeleton() != HostMesh->GetSkeleton()
		&& PairMesh->GetRefSkeleton().FindBoneIndex(WingMount) == 0
		&& Clip && Clip->GetSkeleton() == PairMesh->GetSkeleton() && Clip->GetPlayLength() >= 0.4f;

	for (int32 Index = 0; bStudy && bFits && Index < UE_ARRAY_COUNT(StudyTraits); ++Index)
	{
		bFits = Choices.IsValidIndex(Index) && Choices[Index].Mesh && Choices[Index].TraitId == StudyTraits[Index];
	}

	if (bFits && DogFan->GetAttachParent() != Host)
	{
		bFits = DogFan->AttachToComponent(Host, FAttachmentTransformRules::SnapToTargetIncludingScale, Chest);
	}

	if (!bFits)
	{
		ReportMissing();
		DogFan->SetVisibility(false);
		if (DogFan->GetSkeletalMeshAsset())
		{
			DogFan->Stop();
			DogFan->SetAnimation(nullptr);
			DogFan->SetSkeletalMeshAsset(nullptr);
			SyncOutline(DogFan, false);
		}
		DogFan->SetComponentTickEnabled(false);
		AppliedDogFanDemo = ENomadDogFanDemo::Disabled;
		return;
	}

	DogFan->SetRelativeTransform(Fit.ChestRelativeTransform);
	const bool bMeshChanged = DogFan->GetSkeletalMeshAsset() != PairMesh;
	if (bMeshChanged)
	{
		DogFan->SetSkeletalMeshAsset(PairMesh);
	}
	UAnimSingleNodeInstance* Player = DogFan->GetSingleNodeInstance();
	if (bMeshChanged || !Player || Player->GetCurrentAsset() != Clip || AppliedDogFanDemo != Fit.Demo)
	{
		const bool bCycle = Fit.Demo == ENomadDogFanDemo::Cycle;
		DogFan->PlayAnimation(Clip, bCycle);
		if (!bCycle)
		{
			DogFan->Stop();
			DogFan->SetPosition(Fit.Demo == ENomadDogFanDemo::Spread ? 0.4f : 0.0f, false);
		}
		AppliedDogFanDemo = Fit.Demo;
	}
	DogFan->SetComponentTickEnabled(true);
	DogFan->SetVisibility(true);
	if (!bStudy)
	{
		SyncOutline(DogFan, true);
	}
}

FString FNomadBipedRig::GetMorphFingerprint(const FNomadMorphAppearance& Morph) const
{
	return NomadMorph::Fingerprint(Morph, Lookup ? Lookup->MorphLibrary.Get() : nullptr);
}

UNomadBipedAnimInstance* FNomadBipedRig::GetLeaderAnim() const
{
	USkeletalMeshComponent* Leader = Parts[0];
	// Does nothing when it is set already. Never call SetAnimationMode or PlayAnimation on the leader: they put the engine's
	// own player back, which can't fade.
	Leader->SetAnimInstanceClass(UNomadBipedAnimInstance::StaticClass());
	return Cast<UNomadBipedAnimInstance>(Leader->GetAnimInstance());
}

void FNomadBipedRig::UpdateMotion(float GroundSpeed, UAnimSequence* PoseAnim, bool bLoopPose, UAnimSequence* WalkAnim)
{
	// nomads.Morph / nomads.Morph.Debug flipped since the last Apply: redraw from the same genes and record (no new roll).
	if (AppliedSwitches >= 0 && AppliedSwitches != NomadMorph::SwitchState())
	{
		const TArray<FNomadGene> Genes = LastGenes;
		const FNomadMorphAppearance Morph = LastMorph;
		TArray<FString> Ignored; // the owner already reported missing meshes
		Apply(Genes, Ignored, Morph);
	}

	// Cheap pointer checks, so flipping nomads.Outline in PIE shows up at once.
	for (USkeletalMeshComponent* Comp : Parts)
	{
		SyncOutline(Comp, false);
	}
	if (DogFan && Lookup && Lookup->DogFan.Demo == ENomadDogFanDemo::Disabled && DogFan->GetSkeletalMeshAsset())
	{
		SyncOutline(DogFan, false);
	}
	if (!IsBuilt() || !Parts[0]->GetSkeletalMeshAsset())
	{
		return;
	}
	USkeletalMeshComponent* Leader = Parts[0];
	const float Threshold = Lookup ? Lookup->StandingSpeedThreshold : 10.0f;
	const float Authored = Lookup ? FMath::Max(1.0f, Lookup->AuthoredWalkSpeed) : 400.0f;
	UAnimSequence* Walk = WalkAnim ? WalkAnim : Lookup ? Lookup->WalkAnimation.Get() : nullptr;
	UAnimSequence* Stand = Lookup ? Lookup->StandingAnimation.Get() : nullptr;

	const bool bWalking = GroundSpeed > Threshold && Walk != nullptr;
	const bool bPosing = GroundSpeed <= Threshold && PoseAnim != nullptr;
	const int32 NewState = bWalking ? 1 : (bPosing ? 2 : 0);
	UAnimSequence* NewAnim = bWalking ? Walk : (bPosing ? PoseAnim : nullptr);
	if (NewState != MotionState || CurrentAnim != NewAnim || (bPosing && bCurrentLoops != bLoopPose))
	{
		UNomadBipedAnimInstance* Anim = GetLeaderAnim();
		if (!Anim)
		{
			return; // tried again next frame
		}
		// From one walk to another (the bag got heavy): same point in the stride, so the legs don't jump.
		const float Stride = MotionState == 1 && bWalking && CurrentAnim && CurrentAnim->GetPlayLength() > 0.0f
			? Leader->GetPosition() / CurrentAnim->GetPlayLength() : 0.0f;
		MotionState = NewState;
		CurrentAnim = NewAnim;
		bCurrentLoops = bLoopPose;
		Anim->StartBlend(BlendSeconds);
		if (bPosing)
		{
			// At normal speed from the start (standing leaves the rate at 0). A non-looping one stops on its last frame and holds it.
			Leader->SetAnimation(PoseAnim);
			Leader->Play(bLoopPose);
			Leader->SetPosition(0.0f, false);
			Leader->SetPlayRate(1.0f);
		}
		else if (bWalking)
		{
			Leader->SetAnimation(Walk);
			Leader->Play(true);
			if (Stride > 0.0f)
			{
				Leader->SetPosition(Stride * Walk->GetPlayLength(), false);
			}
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
	Collector.AddReferencedObject(DogFan);
	Collector.AddReferencedObject(Lookup);
	Collector.AddReferencedObject(CurrentAnim);
}
