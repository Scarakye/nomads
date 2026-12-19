#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "NomadsCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

/**
 * Free RTS camera. The player "is" this pawn; units are separate actors.
 * The RTS controller feeds it pan and zoom input.
 */
UCLASS()
class NOMADS_V1_API ANomadsCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ANomadsCameraPawn();
	virtual void Tick(float DeltaSeconds) override;

	/** Direction in screen terms: X = right, Y = up/forward. Length 0..1. */
	void Pan(const FVector2D& Direction, float DeltaSeconds);

	/** Positive = zoom in (one mouse-wheel notch = 1). */
	void Zoom(float Steps);

	/** Turn (yaw) and tilt (pitch) by these many degrees. Tilt stays between MinPitch and MaxPitch. */
	void Rotate(float YawDelta, float PitchDelta);

	/** Back to the level-start turn and tilt. Zoom and position are kept. */
	void ResetRotation();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	/** Pan speed (cm/s) at the default zoom; scales with zoom so it feels the same on screen. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float PanSpeed = 2500.0f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float DefaultArmLength = 2500.0f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MinArmLength = 800.0f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MaxArmLength = 6000.0f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float ZoomStep = 300.0f;

	/** Starting camera tilt; -90 = straight down. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "deg"))
	float Pitch = -55.0f;

	/** Steepest tilt allowed (most top-down). */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate", meta = (Units = "deg", ClampMin = -89, ClampMax = 0))
	float MinPitch = -85.0f;

	/** Flattest tilt allowed (closest to the horizon). */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate", meta = (Units = "deg", ClampMin = -89, ClampMax = 0))
	float MaxPitch = -20.0f;

private:
	void ApplyRotation();

	float TargetArmLength = 0.0f;
	float CurrentPitch = 0.0f;
	float CurrentYaw = 0.0f;
};
