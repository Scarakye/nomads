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
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ANomadsCameraPawn();
	virtual void Tick(float DeltaSeconds) override;

	/** Direction in screen terms: X = right, Y = up/forward. Length 0..1. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void Pan(const FVector2D& Direction, float DeltaSeconds);

	/** Positive = zoom in (one mouse-wheel notch = 1). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void Zoom(float Steps);

	/** Turn (yaw) and tilt (pitch) by these many degrees. Tilt stays between MinPitch and MaxPitch. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void Rotate(float YawDelta, float PitchDelta);

	/** Back to the level-start turn and tilt. Zoom and position are kept. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ResetRotation();

	/** Move straight up (+) or down (-). Direction -1..1. Height stays within the limits below. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void Elevate(float Direction, float DeltaSeconds);

	/**
	 * Glide so WorldPoint ends up in the centre of the screen. Keeps zoom, turn, tilt and height; only moves sideways.
	 * Takes Duration seconds (0 = instant). Any manual pan cancels it. No following afterwards.
	 */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void FocusOnLocation(const FVector& WorldPoint, float Duration);

	/** Height (cm) above or below where the camera started. */
	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetHeightOffset() const { return GetActorLocation().Z - StartHeight; }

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

	/** How quickly the camera eases to a new zoom. Higher = snappier. 0 = instant. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0))
	float ZoomInterpSpeed = 10.0f;

	/** Starting camera tilt; -90 = straight down. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "deg"))
	float Pitch = -55.0f;

	/** Up/down speed (cm/s) for Elevate. */
	UPROPERTY(EditAnywhere, Category = "Camera|Height", meta = (Units = "cm", ClampMin = 0))
	float ElevateSpeed = 1500.0f;

	/** Lowest the camera can go, relative to its start height (negative = below). */
	UPROPERTY(EditAnywhere, Category = "Camera|Height", meta = (Units = "cm"))
	float MinHeightOffset = -400.0f;

	/** Highest the camera can go, relative to its start height. */
	UPROPERTY(EditAnywhere, Category = "Camera|Height", meta = (Units = "cm"))
	float MaxHeightOffset = 2000.0f;

	/** Steepest tilt allowed (most top-down). */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate", meta = (Units = "deg", ClampMin = -89, ClampMax = 0))
	float MinPitch = -85.0f;

	/** Flattest tilt allowed (closest to the horizon). */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate", meta = (Units = "deg", ClampMin = -89, ClampMax = 0))
	float MaxPitch = -20.0f;

private:
	void ApplyRotation();

	// Smooth focus move (FocusOnLocation)
	bool bFocusing = false;
	FVector2D FocusStart = FVector2D::ZeroVector;
	FVector2D FocusTarget = FVector2D::ZeroVector;
	float FocusDuration = 0.0f;
	float FocusElapsed = 0.0f;

	float TargetArmLength = 0.0f;
	float StartHeight = 0.0f;
	float CurrentPitch = 0.0f;
	float CurrentYaw = 0.0f;
};
