#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSingleNodeInstanceProxy.h"
#include "NomadBipedAnimInstance.generated.h"

/** The part that runs on the animation threads: keeps the last pose shown, and fades from it after StartBlend. */
USTRUCT()
struct FNomadBipedAnimProxy : public FAnimSingleNodeInstanceProxy
{
	GENERATED_BODY()

	FNomadBipedAnimProxy() = default;
	FNomadBipedAnimProxy(UAnimInstance* InAnimInstance) : FAnimSingleNodeInstanceProxy(InAnimInstance) {}

	void StartBlend(float Seconds);

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	TArray<FTransform> LastPose; // what was shown last, blends included
	TArray<FTransform> FromPose; // what the running blend started from
	bool bTakeFromPose = false;
	float BlendSeconds = 0.0f;
	float BlendLeft = 0.0f;
};

/**
 * Plays one animation at a time, like the engine's single-node player, but a new one can fade in from the pose shown at
 * that moment, whatever it is (MS2 T25). Used by FNomadBipedRig; Play, SetPosition, SetPlayRate... work as usual.
 */
UCLASS(Transient, NotBlueprintable)
class NOMADS_V1_API UNomadBipedAnimInstance : public UAnimSingleNodeInstance
{
	GENERATED_BODY()

public:
	/** Call when switching to another animation: fades from the pose shown now over Seconds. */
	void StartBlend(float Seconds);

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
