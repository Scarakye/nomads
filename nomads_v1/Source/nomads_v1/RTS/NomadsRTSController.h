#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NomadsRTSController.generated.h"

class ANomadsUnit;
class ANomadsResource;
class ANomadsResourcePatch;
class ANomadsCameraPawn;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * RTS-style player input (default bindings live in the Input Mapping Context asset, IMC_RTS):
 *   Select (LMB)              click = select one unit (empty ground clears; a resource = inspect it); drag = box-select
 *   Select Add (Shift held)   add to the selection instead of replacing it
 *   Command (RMB)             on another nomad: meet it (trade needed water / plants); on a resource: gather it;
 *                             on a stockpile: eat / drink; on ground: move, spread in a grid around the point
 *   Pan (WASD) / screen edges pan camera;  Zoom (mouse wheel);  Elevate (E up / Q down)
 *   Camera Rotate (MMB)       hold + move: left/right = turn, up/down = tilt;  click = reset turn and tilt
 *
 * Use the Blueprint child BP_NomadsRTSController for values, input assets and Blueprint hooks.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsRTSController : public APlayerController
{
	GENERATED_BODY()

public:
	ANomadsRTSController();

	/** The units currently selected (invalid/destroyed ones are skipped). */
	UFUNCTION(BlueprintPure, Category = "Selection")
	TArray<ANomadsUnit*> GetSelectedUnits() const;

	/** Select one unit. bAdditive = keep the current selection. */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SelectUnit(ANomadsUnit* Unit, bool bAdditive);

	UFUNCTION(BlueprintCallable, Category = "Selection")
	void ClearSelection();

	/** Select only this unit (like a click on it) and glide the camera to it. Used by the Nomads list. */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SelectAndFocusUnit(ANomadsUnit* Unit);

	/** Order the selected units to a world point (snapped to the NavMesh). Returns false if nothing was ordered. */
	UFUNCTION(BlueprintCallable, Category = "Orders")
	bool IssueMoveOrderTo(FVector WorldTarget);

	/** Order the selected units to gather a resource. Returns false if nothing was ordered. */
	UFUNCTION(BlueprintCallable, Category = "Orders")
	bool IssueGatherOrder(ANomadsResource* Resource);

	/** Order the selected units to eat / drink at a stockpile (each uses its higher need: Water -> Thirsty, Plants -> Hungry). */
	UFUNCTION(BlueprintCallable, Category = "Orders")
	bool IssueConsumeOrder(ANomadsResourcePatch* Patch);

	/** Selected nomads (except Target itself) walk to Target and trade what either needs. False if nobody was sent. */
	UFUNCTION(BlueprintCallable, Category = "Orders")
	bool IssueMeetOrder(ANomadsUnit* Target);

	/** Show a resource's inspect label (null = inspect nothing). Only one resource is inspected at a time. */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void InspectResource(ANomadsResource* Resource);

	UFUNCTION(BlueprintPure, Category = "Selection")
	ANomadsResource* GetInspectedResource() const { return InspectedResource.Get(); }

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** F12: show/hide the cheat area of the HUD (works in every build configuration). */
	void OnCheatsKey();

	// --- Blueprint hooks (implement in BP_NomadsRTSController) ---

	/** The selection changed (after a click, a box-select or a Blueprint call). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Selection")
	void OnSelectionChanged(const TArray<ANomadsUnit*>& Selected);

	/** A move order went out. Target is the snapped point; Units are the units that received it. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Orders")
	void OnMoveOrderIssued(FVector Target, const TArray<ANomadsUnit*>& Units);

	/** A gather order went out to these units. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Orders")
	void OnGatherOrderIssued(ANomadsResource* Resource, const TArray<ANomadsUnit*>& Units);

	/** The inspected resource changed (null = none). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Selection")
	void OnResourceInspected(ANomadsResource* Resource);

	// --- Input assets (set in BP_NomadsRTSController) ---

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> SelectAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> SelectAddAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> CommandAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> PanAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ZoomAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> CameraRotateAction;

	/** Axis: +1 = camera up, -1 = camera down. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> CameraElevateAction;

	// --- Tuning ---

	/** Mouse must move this far (pixels) before a click becomes a drag (box-select, camera rotate). */
	UPROPERTY(EditAnywhere, Category = "Selection", meta = (ClampMin = 0))
	float DragThreshold = 8.0f;

	/** A click selects the nearest unit within this many pixels of the cursor. */
	UPROPERTY(EditAnywhere, Category = "Selection", meta = (ClampMin = 0))
	float ClickSelectRadius = 30.0f;

	/** Centre-to-centre distance between units in a formation. Unit width is 60. */
	UPROPERTY(EditAnywhere, Category = "Orders", meta = (ClampMin = 60, Units = "cm"))
	float FormationSpacing = 100.0f;

	/** How far (cm) from the clicked point to search for walkable NavMesh. Keep Z small so clicks near a cliff edge don't snap to the tier below. */
	UPROPERTY(EditAnywhere, Category = "Orders")
	FVector CursorNavSnapExtent = FVector(150.0f, 150.0f, 150.0f);

	/** How far (cm) from each formation slot to search for walkable NavMesh. Slots with none fall back to the clicked point. */
	UPROPERTY(EditAnywhere, Category = "Orders")
	FVector SlotNavSnapExtent = FVector(50.0f, 50.0f, 150.0f);

	/** Seconds the camera takes to glide to a nomad picked in the Nomads list. 0 = instant. */
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = 0, Units = "s"))
	float FocusDuration = 0.5f;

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
	// --- Input handlers ---
	void OnSelectPressed();
	void OnSelectReleased();
	void OnSelectAddPressed()  { bSelectAddHeld = true; }
	void OnSelectAddReleased() { bSelectAddHeld = false; }
	void OnCommandPressed();
	void OnPan(const FInputActionValue& Value);
	void OnPanReleased();
	void OnZoom(const FInputActionValue& Value);
	void OnRotatePressed();
	void OnRotateReleased();
	void OnElevate(const FInputActionValue& Value);
	void OnElevateReleased();

	// --- Selection ---
	void UpdateSelectionBox();
	void SelectInScreenRect(const FVector2D& A, const FVector2D& B, bool bAdditive);
	void SelectNearestToCursor(const FVector2D& Cursor, bool bAdditive);
	void AddToSelection(ANomadsUnit* Unit);
	void ClearSelectionSilently();
	void BroadcastSelectionIfChanged();

	// --- Orders ---
	bool GetCursorNavLocation(FVector& OutLocation) const;
	ANomadsResource* GetResourceUnderCursor() const;
	/** The stockpile under the cursor (its disc or one of its piles), or null. */
	ANomadsResourcePatch* GetPatchUnderCursor() const;
	TArray<FVector> BuildGridSlots(const FVector& Target, const FVector& Forward, int32 Count) const;
	void AssignSlots(const TArray<ANomadsUnit*>& Units, const TArray<FVector>& Slots) const;

	// --- Camera ---
	void UpdateCameraPan(float DeltaTime);
	void UpdateCameraRotate();

	/** Last cursor position inside the viewport (used when a button is released outside it). */
	FVector2D LastMouse = FVector2D::ZeroVector;

	TArray<TWeakObjectPtr<ANomadsUnit>> SelectedUnits;
	TWeakObjectPtr<ANomadsResource> InspectedResource;
	bool bSelectionDirty = false;

	/** Nearest nomad to Cursor on screen, within ClickSelectRadius (the same pick as a select click), or null. */
	ANomadsUnit* GetUnitNearCursor(const FVector2D& Cursor) const;

	bool bSelectAddHeld = false;
	bool bLeftDown = false;
	bool bBoxActive = false;
	FVector2D DragStart = FVector2D::ZeroVector;

	FVector2D PanInput = FVector2D::ZeroVector;
	float ElevateInput = 0.0f;

	bool bRotating = false;
	FVector2D RotateAnchor = FVector2D::ZeroVector;
	float RotateTotalMoved = 0.0f; // pixels moved during this middle-button hold
};
