#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Campsite/NomadsSite.h" // ENomadsSiteKind
#include "NomadsRTSController.generated.h"

class ANomadsUnit;
class ANomadsResource;
class ANomadsResourcePatch;
class ANomadsCameraPawn;
class AStaticMeshActor;
class UInputAction;
class UInputMappingContext;
class UCameraComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
struct FInputActionValue;

/** What the mouse does while a Build tool is on (MS4 T1, T2, T5). */
UENUM(BlueprintType)
enum class ENomadsBuildTool : uint8
{
	None,
	Campfire,
	Stockpile,
	PaintZone,
	EraseZone
};

/**
 * RTS-style player input (default bindings live in the Input Mapping Context asset, IMC_RTS):
 *   Select (LMB)              click = select one unit (empty ground clears; a resource / stockpile / prop = select it: white outline sticks,
 *                             resources are also inspected); drag = box-select. Hovering those objects gives a soft white outline too.
 *   Select Add (Shift held)   add to the selection instead of replacing it
 *   Command (RMB)             on another nomad: meet it (trade needed water / plants); on a resource: gather it;
 *                             on the stockpile: deliver the bag (force delivery; empty bag = eat / drink there);
 *                             on ground (or a prop): move, spread in a grid around the point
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

	/** Takes a unit out of the selection (it died) and tells the HUD. */
	void DropFromSelection(ANomadsUnit* Unit);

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

	/**
	 * Selected nomads carry their bag to a stockpile and drop it off (force delivery). A nomad with an empty bag
	 * eats / drinks there instead (as IssueConsumeOrder). Returns false if nothing was ordered.
	 */
	UFUNCTION(BlueprintCallable, Category = "Orders")
	bool IssueStockpileOrder(ANomadsResourcePatch* Patch);

	/** Show a resource's inspect label (null = inspect nothing). Only one resource is inspected at a time. */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void InspectResource(ANomadsResource* Resource);

	UFUNCTION(BlueprintPure, Category = "Selection")
	ANomadsResource* GetInspectedResource() const { return InspectedResource.Get(); }

	/**
	 * Select one environment object (a resource, stockpile or prop): its white outline sticks. Null = select nothing.
	 * Resources are also inspected (label). Selecting a nomad or another object clears it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SelectEnvironmentActor(AActor* Actor);

	UFUNCTION(BlueprintPure, Category = "Selection")
	AActor* GetSelectedEnvironmentActor() const { return SelectedEnvActor.Get(); }

	/** The environment object the cursor is over (a nomad under the cursor wins and gives null), or null. */
	UFUNCTION(BlueprintPure, Category = "Selection")
	AActor* GetHoveredEnvironmentActor() const { return HoveredEnvActor.Get(); }

	// --- Build menu (MS4; Notes/build-menu.md) ---

	/** The Build menu is open (the zone's edge shows while it is). */
	UFUNCTION(BlueprintPure, Category = "Build")
	bool IsBuildMenuOpen() const;

	/** Closing the menu also stops the tool. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	void SetBuildMenuOpen(bool bOpen);

	UFUNCTION(BlueprintPure, Category = "Build")
	ENomadsBuildTool GetBuildTool() const;

	UFUNCTION(BlueprintCallable, Category = "Build")
	void StartBuildTool(ENomadsBuildTool Tool);

	UFUNCTION(BlueprintCallable, Category = "Build")
	void StopBuildTool();

	/** A left click of the active tool at a ground point. False = no tool, or not allowed there. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	bool UseBuildToolAt(FVector Point);

	/** May a site of this kind be designated at this ground point. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	bool CanPlaceSiteAt(ENomadsSiteKind Kind, FVector Point) const;

	/** Select a site (its panel shows). Null = none. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	void SelectSite(ANomadsSite* Site);

	UFUNCTION(BlueprintPure, Category = "Build")
	ANomadsSite* GetSelectedSite() const;

	/** The paint / erase brush under the cursor, for the HUD to draw. False = no brush tool is on. */
	bool GetBrush(FVector& OutCentre, float& OutRadius, bool& bOutErase) const;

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

	/** How far (cm) from the clicked point to search for walkable NavMesh (a click in the middle of the largest fire needs 190). Keep Z small so clicks near a cliff edge don't snap to the tier below. */
	UPROPERTY(EditAnywhere, Category = "Orders")
	FVector CursorNavSnapExtent = FVector(200.0f, 200.0f, 150.0f);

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

	// --- Build menu ---

	/** Colour and strength of the placement preview. */
	UPROPERTY(EditAnywhere, Category = "Build")
	FLinearColor PreviewAllowedColor = FLinearColor(0.09f, 0.97f, 0.31f);

	UPROPERTY(EditAnywhere, Category = "Build")
	FLinearColor PreviewBlockedColor = FLinearColor(1.0f, 0.045f, 0.035f);

	UPROPERTY(EditAnywhere, Category = "Build", meta = (ClampMin = 0, ClampMax = 1))
	float PreviewOpacity = 0.68f;

	// --- Environment highlight (soft white outline on hovered / selected resources, stockpile, props) ---
	// Console: nomads.Highlight 0|1 switches it off / on. Notes/interact-env.md.

	/** The post-process material that draws the outline (made by Content/Python/NomadsEnv/setup_highlight.py). Missing = no outline, one warning. */
	UPROPERTY(EditAnywhere, Category = "Highlight")
	TSoftObjectPtr<UMaterialInterface> HighlightMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Nomads/LookDev/MI_ResourceHighlight.MI_ResourceHighlight")));

	/** Outline colour. Soft white by default. */
	UPROPERTY(EditAnywhere, Category = "Highlight")
	FLinearColor HighlightColor = FLinearColor(1.0f, 1.0f, 1.0f);

	/** Solid part of the outline, in screen pixels at 1080p (scales with the screen height). */
	UPROPERTY(EditAnywhere, Category = "Highlight", meta = (ClampMin = 0, ClampMax = 12))
	float HighlightWidthPx = 2.0f;

	/** Extra pixels over which the outline fades out (more = softer glow). */
	UPROPERTY(EditAnywhere, Category = "Highlight", meta = (ClampMin = 0, ClampMax = 12))
	float HighlightSoftnessPx = 3.0f;

	/** Strength while only hovered (0..1). */
	UPROPERTY(EditAnywhere, Category = "Highlight", meta = (ClampMin = 0, ClampMax = 1))
	float HoverOpacity = 0.55f;

	/** Strength while selected (0..1). */
	UPROPERTY(EditAnywhere, Category = "Highlight", meta = (ClampMin = 0, ClampMax = 1))
	float SelectedOpacity = 0.9f;

	/**
	 * On: the cursor pick also tests the real triangles, so a tree's leaves or a campfire (which has no simple collision)
	 * can be hovered, selected and ordered. Off: only the simple collision (a tree's trunk) counts, as before.
	 */
	UPROPERTY(EditAnywhere, Category = "Highlight")
	bool bPickWithComplexCollision = true;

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
	/** What the cursor is over among resources, stockpiles (a pile gives its stockpile) and props. Null = none. */
	AActor* PickEnvActorUnderCursor() const;
	/** Resource / stockpile / prop that Hit belongs to, or null. */
	static AActor* ResolveEnvTarget(AActor* Hit);

	// --- Environment highlight ---
	void UpdateHover();
	void UpdateHighlightPostProcess(bool bAnyHighlight);
	void RefreshHighlight(AActor* Actor);
	// --- Build menu ---
	/** Moves the preview, or paints while the button is held. */
	void UpdateBuildTool();
	/** The ground under the cursor. */
	bool GetCursorGround(FVector& OutPoint) const;
	/** Selected nomads answer this site. False = there is no site order to give, so the usual right-click applies. */
	bool CommandSite(AActor* Env);
	/** Move order for these nomads only, in formation. */
	bool MoveUnitsTo(const TArray<ANomadsUnit*>& Units, FVector WorldTarget);

	bool bBuildMenuOpen = false;
	ENomadsBuildTool BuildTool = ENomadsBuildTool::None;
	TWeakObjectPtr<ANomadsSite> SelectedSite;

	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> Preview;

	/** Set while the left button paints: the last point, so a fast stroke leaves no gaps. */
	TOptional<FVector> LastPaintPoint;

	TArray<FVector> BuildGridSlots(const FVector& Target, const FVector& Forward, int32 Count) const;
	void AssignSlots(const TArray<ANomadsUnit*>& Units, const TArray<FVector>& Slots) const;

	// --- Camera ---
	void UpdateCameraPan(float DeltaTime);
	void UpdateCameraRotate();

	/** Last cursor position inside the viewport (used when a button is released outside it). */
	FVector2D LastMouse = FVector2D::ZeroVector;

	TArray<TWeakObjectPtr<ANomadsUnit>> SelectedUnits;
	TWeakObjectPtr<ANomadsResource> InspectedResource;
	TWeakObjectPtr<AActor> SelectedEnvActor;
	TWeakObjectPtr<AActor> HoveredEnvActor;
	bool bSelectionDirty = false;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HighlightMID;
	TWeakObjectPtr<UCameraComponent> HighlightCamera;
	bool bHighlightMissingLogged = false;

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
