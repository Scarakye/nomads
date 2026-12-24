#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "NomadsCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

/**
 * Free RTS camera. The player "is" this pawn; units are separate actors.
 * The RTS controller feeds it pan and zoom input.
 *
 * The edge of the map never comes into view (MS3 T8): every frame the pawn works out which ground the screen would
 * show. Too much = the camera comes closer, too near an edge = it slides inwards. The pawn's location, zoom and tilt
 * are what the player ASKED for; the spring arm gets what is SHOWN. Notes/hud-world.md, "T8".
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

	/** Positive = zoom in (one mouse-wheel notch = 1; a notch moves ZoomStep x SpeedScale). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void Zoom(float Steps);

	/** Turn (yaw) and tilt (pitch) by these many degrees x SpeedScale. Tilt stays between MinPitch and MaxPitch. */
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
	 * Takes Duration / SpeedScale seconds (0 = instant). Any manual pan cancels it. No following afterwards.
	 * A point so near the edge of the map that it can't be shown at this zoom also zooms in.
	 */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void FocusOnLocation(const FVector& WorldPoint, float Duration);

	/** Height (cm) above or below where the camera started. */
	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetHeightOffset() const { return GetActorLocation().Z - StartHeight; }

	/** true = ignore pan, zoom, turn, tilt and height (a menu or the black screen is up). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetInputLocked(bool bLocked) { bInputLocked = bLocked; }

	UFUNCTION(BlueprintPure, Category = "Camera")
	float GetSpeedScale() const { return SpeedScale; }

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void SetSpeedScale(float NewScale) { SpeedScale = FMath::Clamp(NewScale, 0.1f, 3.0f); }

	/** The area the view stays inside (X, Y) and the lowest ground (Min.Z). Invalid = no limit on this map. */
	UFUNCTION(BlueprintPure, Category = "Camera")
	FBox GetViewBounds() const;

	/** What the screen shows now, on the lowest ground: the four corners, then the point below the camera. For tests. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	TArray<FVector> GetViewFootprint() const;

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
	float DefaultArmLength = 2500.0f; // all arm lengths are "as seen through a 90 degree lens": a narrower lens stands further back

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MinArmLength = 800.0f;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "cm"))
	float MaxArmLength = 3600.0f;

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
	float MaxPitch = -22.0f;

	/** The lens (horizontal field of view). The camera stands further back for a narrower one, so nomads keep their size. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Units = "deg", ClampMin = 20, ClampMax = 120))
	float FieldOfView = 60.0f;

	/** All camera movement x this: pan, zoom step, turn, tilt, height, glide. Cheat slider "Camera speed". */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0.1, ClampMax = 3))
	float SpeedScale = 0.7f;

	/** How quickly the view follows the pawn (softens pan stops). 0 = instant. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0))
	float FollowSpeed = 10.0f;

	/** Off = the old free camera: the edge of the map can come into view. */
	UPROPERTY(EditAnywhere, Category = "Camera|Edge")
	bool bKeepViewOnMap = true;

	/** Maps without a journey (the Gym): the view stays this far inside the NavMesh volume. */
	UPROPERTY(EditAnywhere, Category = "Camera|Edge", meta = (Units = "cm", ClampMin = 0))
	float NavBoundsMargin = 200.0f;

	/** Maps without a journey: height of the ground at the map's edge. */
	UPROPERTY(EditAnywhere, Category = "Camera|Edge", meta = (Units = "cm"))
	float EdgeGroundZ = 0.0f;

private:
	/** The screen's half width and half height at 1 unit of distance (from the real window shape). */
	void GetLensTangents(float& OutH, float& OutV) const;
	/** Spring arm cm per asked-for arm cm (1 at a 90 degree lens). */
	float GetLensScale() const;
	/** The tilt shown: never so flat that the top of the screen reaches the horizon. */
	float GetShownPitch(const FBox& Bounds) const;
	/**
	 * For a pivot this high and this asked-for arm: brings the arm (then the height) down until the view fits inside
	 * Bounds, and returns where the pivot may then be.
	 */
	FBox2D FitView(const FBox& Bounds, float& InOutArm, float& InOutPivotZ) const;
	/** Is WorldPoint on screen (with a small margin) for this pivot and asked-for arm? */
	bool IsPointInView(const FVector& WorldPoint, const FVector& Pivot, float Arm, const FBox& Bounds) const;
	/** Moves the spring arm: follow, zoom ease and the edge limit. */
	void UpdateView(float DeltaSeconds);

	void ApplyRotation();

	// Smooth focus move (FocusOnLocation)
	bool bFocusing = false;
	FVector2D FocusStart = FVector2D::ZeroVector;
	FVector2D FocusTarget = FVector2D::ZeroVector;
	float FocusDuration = 0.0f;
	float FocusElapsed = 0.0f;

	// Eased values, before the edge limit, and what the limit made of them.
	FVector SmoothedPivot = FVector::ZeroVector;
	float SmoothedArm = 0.0f;
	FVector ShownPivot = FVector::ZeroVector;
	float ShownArm = 0.0f;
	bool bInputLocked = false;

	float TargetArmLength = 0.0f;
	float StartHeight = 0.0f;
	float CurrentPitch = 0.0f;
	float CurrentYaw = 0.0f;
};
