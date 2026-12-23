#include "NomadBipedAnimInstance.h"
#include "Animation/AnimNodeBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(NomadBipedAnimInstance)

void FNomadBipedAnimProxy::StartBlend(float Seconds)
{
	bTakeFromPose = true; // LastPose is copied at the next evaluation
	BlendSeconds = Seconds;
	BlendLeft = Seconds;
}

void FNomadBipedAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimSingleNodeInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	BlendLeft = FMath::Max(0.0f, BlendLeft - DeltaSeconds);
}

bool FNomadBipedAnimProxy::Evaluate(FPoseContext& Output)
{
	const bool bResult = FAnimSingleNodeInstanceProxy::Evaluate(Output);
	if (bTakeFromPose)
	{
		bTakeFromPose = false;
		FromPose = LastPose;
	}
	const int32 NumBones = Output.Pose.GetNumBones();
	// Another number of bones (first pose ever, or another body): nothing to fade from.
	if (BlendLeft > 0.0f && BlendSeconds > 0.0f && FromPose.Num() == NumBones)
	{
		const float OldShare = FMath::SmoothStep(0.0f, 1.0f, BlendLeft / BlendSeconds);
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			Output.Pose[Bone].BlendWith(FromPose[Bone.GetInt()], OldShare);
		}
	}
	LastPose.SetNumUninitialized(NumBones);
	for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
	{
		LastPose[Bone.GetInt()] = Output.Pose[Bone];
	}
	return bResult;
}

void UNomadBipedAnimInstance::StartBlend(float Seconds)
{
	GetProxyOnGameThread<FNomadBipedAnimProxy>().StartBlend(Seconds);
}

FAnimInstanceProxy* UNomadBipedAnimInstance::CreateAnimInstanceProxy()
{
	return new FNomadBipedAnimProxy(this);
}
