#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NomadsRTSController.generated.h"

class ANomadsUnit;
class ANomadsCameraPawn;

/**
 * RTS-style player input:
 *   LMB click        select one unit (empty ground = clear selection)
 *   LMB drag         box-select
 *   Shift + LMB      add to the selection
 *   RMB              move the selected units, spread in a grid around the point
 *   WASD / edges     pan camera, mouse wheel = zoom
 *   MMB hold + move  left/right = turn camera, up/down = tilt camera
 *   MMB click        reset camera turn and tilt to the level-start view
 *
 * Keys are read directly for this first version. Later: move to Enhanced Input action assets.
 */
UCLASS()
class NOMADS_V1_API ANomadsRTSController : public APlayerController
{
	GENERATED_BODY()

public:
	ANomadsRTSController();

	const TArray<TWeakObjectPtr<ANomadsUnit>>& GetSelectedUnits() const { return SelectedUnits; }

protected:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Mouse must move this far (pixels) before a click becomes a box drag. */
	UPROPERTY(EditAnywhere, Category = "Selection", meta = (ClampMin = 0))
	float DragThreshold = 8.0f;

	/** A click selects the nearest unit within this many pixels of the cursor. */
	UPROPERTY(EditAnywhere, Category = "Selection", meta = (ClampMin = 0))
	float ClickSelectRadius = 30.0f;

	/** Centre-to-centre distance between units in a formation. Unit width is 60. */
	UPROPERTY(EditAnywhere, Category = "Orders", meta = (ClampMin = 60, Units = "cm"))
	float FormationSpacing = 100.0f;

	/** Pan the camera when the cursor is within this many pixels of the screen edge. 0 = off. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0))
	float EdgePanMargin = 12.0f;

	/** Hold middle mouse + move left/right: degrees of turn per pixel of mouse movement. */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate", meta = (ClampMin = 0))
	float RotateDegreesPerPixel = 0.25f;

	/** Hold middle mouse + move up/down: degrees of tilt per pixel of mouse movement. */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate", meta = (ClampMin = 0))
	float PitchDegreesPerPixel = 0.15f;

	/** Off: mouse up tilts the camera towards the horizon. On: mouse up looks more top-down. */
	UPROPERTY(EditAnywhere, Category = "Camera|Rotate")
	bool bInvertPitch = false;

	/** Draw debug markers for move orders (target and slots). */
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDebugOrders = true;

private:
	// --- Selection ---
	void UpdateSelectionInput();
	void SelectInScreenRect(const FVector2D& A, const FVector2D& B, bool bAdditive);
	void SelectNearestToCursor(const FVector2D& Cursor, bool bAdditive);
	void ClearSelection();
	void AddToSelection(ANomadsUnit* Unit);

	// --- Orders ---
	void IssueMoveOrder();
	bool GetCursorNavLocation(FVector& OutLocation) const;
	TArray<FVector> BuildGridSlots(const FVector& Target, const FVector& Forward, int32 Count) const;
	void AssignSlots(const TArray<ANomadsUnit*>& Units, const TArray<FVector>& Slots) const;

	// --- Camera ---
	void UpdateCameraInput(float DeltaTime);
	void UpdateRotateInput(ANomadsCameraPawn* CameraPawn);

	bool bRotating = false;
	FVector2D RotateAnchor = FVector2D::ZeroVector;
	float RotateTotalMoved = 0.0f; // pixels moved during this middle-button hold

	TArray<TWeakObjectPtr<ANomadsUnit>> SelectedUnits;

	bool bLeftDown = false;
	bool bBoxActive = false;
	FVector2D DragStart = FVector2D::ZeroVector;
};
