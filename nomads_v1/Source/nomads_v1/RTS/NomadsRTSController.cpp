#include "NomadsRTSController.h"
#include "Discovery/NomadsDiscovery.h"
#include "nomads_v1.h"
#include "NomadsCameraPawn.h"
#include "NomadsHUD.h"
#include "NomadsHudWidget.h"
#include "NomadsUnit.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsResourcePile.h"
#include "NomadsEnvProp.h"
#include "NomadsHighlight.h"
#include "Campsite/NomadsBuildTool.h"
#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavigationSystem.h"

namespace
{
	/** nomads.Highlight 1|0: soft white outline on hovered / selected resources, stockpiles and props. */
	TAutoConsoleVariable<int32> CVarNomadsHighlight(TEXT("nomads.Highlight"), 1,
		TEXT("1 = hovered / selected environment objects get a soft white outline. 0 = off."), ECVF_Default);
}

ANomadsRTSController::ANomadsRTSController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void ANomadsRTSController::BeginPlay()
{
	Super::BeginPlay();

	// Keep the cursor visible and usable while the game also gets mouse buttons.
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen);
	SetInputMode(InputMode);

	// Switch on our key bindings (the Input Mapping Context asset).
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (InputMapping)
		{
			Subsystem->AddMappingContext(InputMapping, 0);
		}
		else
		{
			UE_LOG(LogNomads, Warning, TEXT("%s has no InputMapping set: no controls. Use BP_NomadsRTSController."), *GetName());
		}
	}
}

void ANomadsRTSController::OnCheatsKey()
{
	if (const ANomadsHUD* RTSHUD = GetHUD<ANomadsHUD>())
	{
		if (UNomadsHudWidget* Widget = RTSHUD->GetHudWidget())
		{
			Widget->ToggleCheatsVisible();
		}
	}
}

void ANomadsRTSController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Raw key bind (no Input Action asset needed): F12 toggles the cheat area, also in packaged builds.
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::F12, IE_Pressed, this, &ANomadsRTSController::OnCheatsKey);
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Input)
	{
		UE_LOG(LogNomads, Error, TEXT("Enhanced Input is not the project's input component class."));
		return;
	}

	// "Started" = button went down, "Completed" = button came up, "Triggered" = every frame while active.
	if (SelectAction)
	{
		Input->BindAction(SelectAction, ETriggerEvent::Started, this, &ANomadsRTSController::OnSelectPressed);
		Input->BindAction(SelectAction, ETriggerEvent::Completed, this, &ANomadsRTSController::OnSelectReleased);
	}
	if (SelectAddAction)
	{
		Input->BindAction(SelectAddAction, ETriggerEvent::Started, this, &ANomadsRTSController::OnSelectAddPressed);
		Input->BindAction(SelectAddAction, ETriggerEvent::Completed, this, &ANomadsRTSController::OnSelectAddReleased);
	}
	if (CommandAction)
	{
		Input->BindAction(CommandAction, ETriggerEvent::Started, this, &ANomadsRTSController::OnCommandPressed);
	}
	if (PanAction)
	{
		Input->BindAction(PanAction, ETriggerEvent::Triggered, this, &ANomadsRTSController::OnPan);
		Input->BindAction(PanAction, ETriggerEvent::Completed, this, &ANomadsRTSController::OnPanReleased);
	}
	if (ZoomAction)
	{
		Input->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &ANomadsRTSController::OnZoom);
	}
	if (CameraRotateAction)
	{
		Input->BindAction(CameraRotateAction, ETriggerEvent::Started, this, &ANomadsRTSController::OnRotatePressed);
		Input->BindAction(CameraRotateAction, ETriggerEvent::Completed, this, &ANomadsRTSController::OnRotateReleased);
	}
	if (CameraElevateAction)
	{
		Input->BindAction(CameraElevateAction, ETriggerEvent::Triggered, this, &ANomadsRTSController::OnElevate);
		Input->BindAction(CameraElevateAction, ETriggerEvent::Completed, this, &ANomadsRTSController::OnElevateReleased);
	}
}

void ANomadsRTSController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	FVector2D Mouse;
	if (GetMousePosition(Mouse.X, Mouse.Y))
	{
		LastMouse = Mouse;
	}

	UpdateSelectionBox();
	UpdateCameraRotate();
	UpdateCameraPan(DeltaTime);
	UpdateHover();
	UpdateBuildTool();
}

// ---------------------------------------------------------------------------
// Selection
// ---------------------------------------------------------------------------

void ANomadsRTSController::OnSelectPressed()
{
	if (BuildTool != ENomadsBuildTool::None)
	{
		// The left button belongs to the tool: no selecting, no box.
		FVector Point;
		if (GetCursorGround(Point))
		{
			const bool bBrush = BuildTool == ENomadsBuildTool::PaintZone || BuildTool == ENomadsBuildTool::EraseZone;
			UseBuildToolAt(Point);
			if (bBrush)
			{
				LastPaintPoint = Point; // held: UpdateBuildTool goes on painting from here
			}
		}
		return;
	}
	bLeftDown = true;
	bBoxActive = false;
	DragStart = LastMouse;
}

void ANomadsRTSController::OnSelectReleased()
{
	LastPaintPoint.Reset();
	if (!bLeftDown)
	{
		return;
	}
	if (bBoxActive)
	{
		SelectInScreenRect(DragStart, LastMouse, bSelectAddHeld);
	}
	else
	{
		SelectNearestToCursor(LastMouse, bSelectAddHeld);
	}
	bLeftDown = false;
	bBoxActive = false;
	if (ANomadsHUD* RTSHUD = GetHUD<ANomadsHUD>())
	{
		RTSHUD->SetSelectionBox(FVector2D::ZeroVector, FVector2D::ZeroVector, false);
	}
	BroadcastSelectionIfChanged();
}

void ANomadsRTSController::UpdateSelectionBox()
{
	if (!bLeftDown)
	{
		return;
	}
	if (!bBoxActive && FVector2D::Distance(DragStart, LastMouse) > DragThreshold)
	{
		bBoxActive = true; // the click has become a drag
	}
	if (ANomadsHUD* RTSHUD = GetHUD<ANomadsHUD>())
	{
		RTSHUD->SetSelectionBox(DragStart, LastMouse, bBoxActive);
	}
}

void ANomadsRTSController::SelectInScreenRect(const FVector2D& A, const FVector2D& B, bool bAdditive)
{
	if (!bAdditive)
	{
		ClearSelectionSilently();
		SelectEnvironmentActor(nullptr); // a box-select replaces the selection: a selected resource lets go
	}

	const FBox2D Rect(FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)),
	                  FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y)));

	// Screen projection: turn each unit's world position into a pixel and test it against the box.
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		FVector2D Screen;
		if (!It->IsDead() && ProjectWorldLocationToScreen(It->GetActorLocation(), Screen, /*bPlayerViewportRelative*/ true)
			&& Rect.IsInside(Screen))
		{
			AddToSelection(*It);
		}
	}
}

ANomadsUnit* ANomadsRTSController::GetUnitNearCursor(const FVector2D& Cursor) const
{
	ANomadsUnit* Best = nullptr;
	float BestDistSq = FMath::Square(ClickSelectRadius);

	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		FVector2D Screen;
		if (!It->IsDead() && ProjectWorldLocationToScreen(It->GetActorLocation(), Screen, true)) // a body can't be picked
		{
			const float DistSq = FVector2D::DistSquared(Screen, Cursor);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best = *It;
			}
		}
	}
	return Best;
}

void ANomadsRTSController::SelectNearestToCursor(const FVector2D& Cursor, bool bAdditive)
{
	ANomadsUnit* Best = GetUnitNearCursor(Cursor);

	// No unit near the cursor: is it on a resource, stockpile or prop? Then select it (outline sticks; a resource is
	// also inspected), replacing the unit selection.
	AActor* Env = Best ? nullptr : PickEnvActorUnderCursor();
	InspectResource(Cast<ANomadsResource>(Env));
	SelectEnvironmentActor(Env);

	if (!bAdditive || Env)
	{
		ClearSelectionSilently(); // clicking empty ground or an environment object clears the selection
	}
	if (Best)
	{
		AddToSelection(Best);
	}
}

void ANomadsRTSController::SelectEnvironmentActor(AActor* Actor)
{
	AActor* Previous = SelectedEnvActor.Get();
	SelectedEnvActor = Actor;
	SelectedSite = ANomadsSite::FindFor(Actor); // one place decides it, so the site panel can't get out of step
	if (Previous != Actor)
	{
		RefreshHighlight(Previous); // back to hover or none
	}
	RefreshHighlight(Actor);
}

// ---------------------------------------------------------------------------
// Environment highlight (soft white outline)
// ---------------------------------------------------------------------------

void ANomadsRTSController::RefreshHighlight(AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}
	ENomadsHighlight Level = ENomadsHighlight::None;
	if (CVarNomadsHighlight.GetValueOnGameThread() != 0)
	{
		if (Actor == SelectedEnvActor.Get())
		{
			Level = ENomadsHighlight::Selected;
		}
		else if (Actor == HoveredEnvActor.Get())
		{
			Level = ENomadsHighlight::Hover;
		}
	}
	FNomadsHighlight::Apply(Actor, Level);
}

void ANomadsRTSController::UpdateHover()
{
	// A selected object that went dark lets go (its last witness died).
	if (SelectedEnvActor.IsValid() && !ANomadsDiscovery::CanSeeActor(this, SelectedEnvActor.Get()))
	{
		InspectResource(nullptr);
		SelectEnvironmentActor(nullptr);
	}

	const bool bEnabled = CVarNomadsHighlight.GetValueOnGameThread() != 0;

	// Hover = the environment object under the cursor. A nomad under the cursor wins (nomads are not outlined here),
	// and nothing is hovered while dragging a box or turning the camera.
	AActor* NewHover = nullptr;
	FVector2D Mouse;
	if (bEnabled && BuildTool == ENomadsBuildTool::None && !bRotating && !bBoxActive && GetMousePosition(Mouse.X, Mouse.Y) && !GetUnitNearCursor(Mouse))
	{
		NewHover = PickEnvActorUnderCursor();
	}

	AActor* OldHover = HoveredEnvActor.Get();
	HoveredEnvActor = NewHover;
	if (OldHover != NewHover)
	{
		RefreshHighlight(OldHover); // back to selected or none
	}
	// Re-applied every tick (cheap, two actors): a selected stockpile gets new piles, a display mesh may appear late.
	RefreshHighlight(NewHover);
	AActor* Selected = SelectedEnvActor.Get();
	if (Selected && Selected != NewHover)
	{
		RefreshHighlight(Selected);
	}

	UpdateHighlightPostProcess(bEnabled && (IsValid(NewHover) || IsValid(Selected)));
}

void ANomadsRTSController::UpdateHighlightPostProcess(bool bAnyHighlight)
{
	// The outline material is a post-process blendable on the camera. Weight 0 = the pass is skipped (no cost when
	// nothing is highlighted). Created lazily, on the first highlight.
	if (!HighlightMID)
	{
		if (!bAnyHighlight || bHighlightMissingLogged)
		{
			return;
		}
		UMaterialInterface* Material = HighlightMaterial.LoadSynchronous();
		if (!Material)
		{
			bHighlightMissingLogged = true;
			UE_LOG(LogNomads, Warning, TEXT("Highlight material %s not found: no outline. Run Content/Python/NomadsEnv/setup_highlight.py (Notes/interact-env.md)."),
				*HighlightMaterial.ToString());
			return;
		}
		HighlightMID = UMaterialInstanceDynamic::Create(Material, this);
	}

	UCameraComponent* Camera = HighlightCamera.Get();
	if (!Camera)
	{
		const APawn* ControlledPawn = GetPawn();
		Camera = ControlledPawn ? ControlledPawn->FindComponentByClass<UCameraComponent>() : nullptr;
		if (!Camera)
		{
			return;
		}
		Camera->PostProcessSettings.AddBlendable(HighlightMID.Get(), 1.0f);
		HighlightCamera = Camera;
	}

	for (FWeightedBlendable& Blendable : Camera->PostProcessSettings.WeightedBlendables.Array)
	{
		if (Blendable.Object.Get() == static_cast<UObject*>(HighlightMID.Get()))
		{
			Blendable.Weight = bAnyHighlight ? 1.0f : 0.0f;
		}
	}
	if (bAnyHighlight)
	{
		// Pushed every tick so values edited on the controller during PIE take effect at once.
		HighlightMID->SetVectorParameterValue(TEXT("InkColor"), HighlightColor);
		HighlightMID->SetScalarParameterValue(TEXT("WidthPx"), HighlightWidthPx);
		HighlightMID->SetScalarParameterValue(TEXT("Softness"), HighlightSoftnessPx);
		HighlightMID->SetScalarParameterValue(TEXT("HoverOpacity"), HoverOpacity);
		HighlightMID->SetScalarParameterValue(TEXT("SelectedOpacity"), SelectedOpacity);
	}
}

void ANomadsRTSController::InspectResource(ANomadsResource* Resource)
{
	ANomadsResource* Previous = InspectedResource.Get();
	if (Previous == Resource)
	{
		return;
	}
	if (Previous)
	{
		Previous->SetInspected(false);
	}
	InspectedResource = Resource;
	if (Resource)
	{
		Resource->SetInspected(true);
	}
	OnResourceInspected(Resource);
}

ANomadsResource* ANomadsRTSController::GetResourceUnderCursor() const
{
	return Cast<ANomadsResource>(PickEnvActorUnderCursor());
}

AActor* ANomadsRTSController::ResolveEnvTarget(AActor* Hit)
{
	if (!Hit)
	{
		return nullptr;
	}
	if (Hit->IsA<ANomadsSite>() || Hit->IsA<ANomadsResource>() || Hit->IsA<ANomadsResourcePatch>() || Hit->IsA<ANomadsEnvProp>())
	{
		return Hit;
	}
	if (Hit->IsA<ANomadsResourcePile>())
	{
		// A pile is spawned with its stockpile as owner: the pile stands for the stockpile.
		AActor* Owner = Hit->GetOwner();
		return Owner && Owner->IsA<ANomadsResourcePatch>() ? Owner : Hit;
	}
	return nullptr;
}

AActor* ANomadsRTSController::PickEnvActorUnderCursor() const
{
	// Units ignore the Visibility channel, so these traces pass through them and hit what is behind.
	FHitResult Hit;
	// Fog of war: what the player can't see can't be hovered, selected or ordered (Notes/discovery-memory.md).
	auto Visible = [this, &Hit](AActor* Found) { return Found && ANomadsDiscovery::CanSeePoint(this, Hit.ImpactPoint) ? Found : nullptr; };
	if (bPickWithComplexCollision && GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ true, Hit))
	{
		// Real triangles: finds a tree's leaves and campfires (no simple collision).
		if (AActor* Found = Visible(ResolveEnvTarget(Hit.GetActor())))
		{
			return Found;
		}
	}
	// Simple collision (what every pick used before): a tree's trunk, grass, stockpile disc.
	if (GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
	{
		return Visible(ResolveEnvTarget(Hit.GetActor()));
	}
	return nullptr;
}

TArray<ANomadsUnit*> ANomadsRTSController::GetSelectedUnits() const
{
	TArray<ANomadsUnit*> Result;
	for (const TWeakObjectPtr<ANomadsUnit>& Unit : SelectedUnits)
	{
		if (Unit.IsValid())
		{
			Result.Add(Unit.Get());
		}
	}
	return Result;
}

void ANomadsRTSController::SelectUnit(ANomadsUnit* Unit, bool bAdditive)
{
	if (!bAdditive)
	{
		ClearSelectionSilently();
	}
	AddToSelection(Unit);
	BroadcastSelectionIfChanged();
}

void ANomadsRTSController::ClearSelection()
{
	ClearSelectionSilently();
	BroadcastSelectionIfChanged();
}

void ANomadsRTSController::DropFromSelection(ANomadsUnit* Unit)
{
	if (Unit && SelectedUnits.Remove(Unit) > 0)
	{
		Unit->SetSelected(false);
		bSelectionDirty = true;
		BroadcastSelectionIfChanged();
	}
}

void ANomadsRTSController::SelectAndFocusUnit(ANomadsUnit* Unit)
{
	if (!IsValid(Unit) || Unit->IsDead())
	{
		return;
	}
	InspectResource(nullptr);
	SelectUnit(Unit, /*bAdditive*/ false);
	if (ANomadsCameraPawn* CameraPawn = GetPawn<ANomadsCameraPawn>())
	{
		CameraPawn->FocusOnLocation(Unit->GetActorLocation(), FocusDuration);
	}
}

void ANomadsRTSController::ClearSelectionSilently()
{
	for (const TWeakObjectPtr<ANomadsUnit>& Unit : SelectedUnits)
	{
		if (Unit.IsValid())
		{
			Unit->SetSelected(false);
		}
	}
	bSelectionDirty |= SelectedUnits.Num() > 0;
	SelectedUnits.Reset();
}

void ANomadsRTSController::AddToSelection(ANomadsUnit* Unit)
{
	if (Unit && !Unit->IsDead() && !Unit->IsSelected())
	{
		// Selecting a nomad lets go of a selected resource / stockpile / prop (and its outline).
		InspectResource(nullptr);
		SelectEnvironmentActor(nullptr);
		Unit->SetSelected(true);
		SelectedUnits.Add(Unit);
		bSelectionDirty = true;
	}
}

void ANomadsRTSController::BroadcastSelectionIfChanged()
{
	// One event per player action, not one per unit added or removed.
	if (bSelectionDirty)
	{
		bSelectionDirty = false;
		OnSelectionChanged(GetSelectedUnits());
	}
}

// ---------------------------------------------------------------------------
// Move orders
// ---------------------------------------------------------------------------

void ANomadsRTSController::OnCommandPressed()
{
	// With a Build tool on, right-click only puts the tool away: no order.
	if (BuildTool != ENomadsBuildTool::None)
	{
		StopBuildTool();
		return;
	}
	// RMB on an unselected nomad (same pick as a select click) = go and meet it. Like left-click, a nomad wins over a
	// resource. Selected nomads are skipped, so clicking right beside your own nomads still gathers / moves.
	ANomadsUnit* Clicked = GetUnitNearCursor(LastMouse);
	if (Clicked && !GetSelectedUnits().Contains(Clicked))
	{
		IssueMeetOrder(Clicked);
		return;
	}
	// RMB on a resource = gather it; on a stockpile = deliver the bag (or eat / drink if the bag is empty);
	// on a prop (campfire) or anywhere else = move there.
	AActor* Env = PickEnvActorUnderCursor();
	if (CommandSite(Env))
	{
		return;
	}
	if (ANomadsResource* Resource = Cast<ANomadsResource>(Env))
	{
		IssueGatherOrder(Resource);
		return;
	}
	if (ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Env))
	{
		IssueStockpileOrder(Patch);
		return;
	}

	FVector Target;
	if (GetCursorNavLocation(Target))
	{
		IssueMoveOrderTo(Target);
	}
	// else: clicked somewhere units can't stand (sky, water, wall top), so no order.
}

bool ANomadsRTSController::IssueGatherOrder(ANomadsResource* Resource)
{
	const TArray<ANomadsUnit*> Units = GetSelectedUnits();
	if (Units.Num() == 0 || !IsValid(Resource) || Resource->IsDepleted())
	{
		return false;
	}
	for (ANomadsUnit* Unit : Units)
	{
		Unit->GatherResource(Resource);
	}
	if (bDebugOrders)
	{
		DrawDebugSphere(GetWorld(), Resource->GetActorLocation(), Resource->GetFootprintRadius() + 20.0f, 16, FColor::Yellow, false, 1.5f);
	}
	OnGatherOrderIssued(Resource, Units);
	return true;
}

bool ANomadsRTSController::IssueMeetOrder(ANomadsUnit* Target)
{
	if (!IsValid(Target) || Target->IsDead())
	{
		return false;
	}
	bool bSent = false;
	for (ANomadsUnit* Unit : GetSelectedUnits())
	{
		if (Unit != Target)
		{
			Unit->MeetNomad(Target);
			bSent = true;
		}
	}
	if (bSent && bDebugOrders)
	{
		DrawDebugSphere(GetWorld(), Target->GetActorLocation(), 80.0f, 12, FColor::Cyan, false, 1.5f);
	}
	return bSent;
}

ANomadsResourcePatch* ANomadsRTSController::GetPatchUnderCursor() const
{
	return Cast<ANomadsResourcePatch>(PickEnvActorUnderCursor());
}

bool ANomadsRTSController::IssueStockpileOrder(ANomadsResourcePatch* Patch)
{
	const TArray<ANomadsUnit*> Units = GetSelectedUnits();
	if (Units.Num() == 0 || !IsValid(Patch))
	{
		return false;
	}
	for (ANomadsUnit* Unit : Units)
	{
		if (Unit->GetCarriedTotal() > 0)
		{
			Unit->OrderDeliverToStockpile(Patch); // force delivery (behaviour-2, Notes/nomad-behaviour.md)
		}
		else
		{
			Unit->ConsumeAtPatch(Patch); // nothing to deliver: eat / drink there, as before
		}
	}
	if (bDebugOrders)
	{
		DrawDebugSphere(GetWorld(), Patch->GetActorLocation(), Patch->GetRadius(), 16, FColor::Blue, false, 1.5f);
	}
	return true;
}

bool ANomadsRTSController::IssueConsumeOrder(ANomadsResourcePatch* Patch)
{
	const TArray<ANomadsUnit*> Units = GetSelectedUnits();
	if (Units.Num() == 0 || !IsValid(Patch))
	{
		return false;
	}
	for (ANomadsUnit* Unit : Units)
	{
		Unit->ConsumeAtPatch(Patch);
	}
	if (bDebugOrders)
	{
		DrawDebugSphere(GetWorld(), Patch->GetActorLocation(), Patch->GetRadius(), 16, FColor::Blue, false, 1.5f);
	}
	return true;
}

bool ANomadsRTSController::IssueMoveOrderTo(FVector WorldTarget)
{
	return MoveUnitsTo(GetSelectedUnits(), WorldTarget);
}

bool ANomadsRTSController::MoveUnitsTo(const TArray<ANomadsUnit*>& Units, FVector WorldTarget)
{
	if (Units.Num() == 0)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation NavLocation;
	if (!NavSys || !NavSys->ProjectPointToNavigation(WorldTarget, NavLocation, CursorNavSnapExtent))
	{
		return false;
	}
	const FVector Target = NavLocation.Location;

	// Formation faces from the group's centre towards the target.
	FVector Centroid = FVector::ZeroVector;
	for (const ANomadsUnit* Unit : Units)
	{
		Centroid += Unit->GetActorLocation();
	}
	Centroid /= Units.Num();
	FVector Forward = (Target - Centroid).GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = FVector::ForwardVector;
	}

	const TArray<FVector> Slots = BuildGridSlots(Target, Forward, Units.Num());
	AssignSlots(Units, Slots);

	if (bDebugOrders)
	{
		DrawDebugSphere(GetWorld(), Target, 25.0f, 8, FColor::Green, false, 1.0f);
	}

	OnMoveOrderIssued(Target, Units);
	return true;
}

bool ANomadsRTSController::GetCursorNavLocation(FVector& OutLocation) const
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
	{
		return false;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation NavLocation;
	if (NavSys && NavSys->ProjectPointToNavigation(Hit.Location, NavLocation, CursorNavSnapExtent))
	{
		OutLocation = NavLocation.Location;
		return true;
	}
	return false;
}

TArray<FVector> ANomadsRTSController::BuildGridSlots(const FVector& Target, const FVector& Forward, int32 Count) const
{
	TArray<FVector> Slots;
	Slots.Reserve(Count);

	const FVector Right(-Forward.Y, Forward.X, 0.0f);
	const int32 Columns = FMath::CeilToInt(FMath::Sqrt(static_cast<float>(Count)));
	const int32 Rows = FMath::DivideAndRoundUp(Count, Columns);

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());

	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Row = i / Columns;
		const int32 Col = i % Columns;
		// The last row may be short: centre it instead of leaving it hanging to one side.
		const int32 InThisRow = (Row == Rows - 1) ? Count - Row * Columns : Columns;

		const float Side = (Col - (InThisRow - 1) * 0.5f) * FormationSpacing;
		const float Back = (Row - (Rows - 1) * 0.5f) * FormationSpacing;
		FVector Slot = Target + Right * Side - Forward * Back;

		// Snap each slot to the NavMesh. If it falls off (wall, cliff, water) fall back to the target:
		// the crowd then pushes that unit to the nearest free space.
		FNavLocation NavLocation;
		if (NavSys && NavSys->ProjectPointToNavigation(Slot, NavLocation, SlotNavSnapExtent))
		{
			Slot = NavLocation.Location;
		}
		else
		{
			Slot = Target;
		}
		Slots.Add(Slot);
	}
	return Slots;
}

void ANomadsRTSController::AssignSlots(const TArray<ANomadsUnit*>& Units, const TArray<FVector>& Slots) const
{
	// Greedy matching: list every (unit, slot) pair, shortest distance first,
	// and take each pair whose unit and slot are both still free.
	// Units fill the slots on their own side, so paths cross less.
	struct FPair { int32 Unit; int32 Slot; double DistSq; };
	TArray<FPair> Pairs;
	Pairs.Reserve(Units.Num() * Slots.Num());
	for (int32 U = 0; U < Units.Num(); ++U)
	{
		for (int32 S = 0; S < Slots.Num(); ++S)
		{
			Pairs.Add({ U, S, FVector::DistSquared2D(Units[U]->GetActorLocation(), Slots[S]) });
		}
	}
	Pairs.Sort([](const FPair& A, const FPair& B) { return A.DistSq < B.DistSq; });

	TArray<bool> UnitTaken, SlotTaken;
	UnitTaken.Init(false, Units.Num());
	SlotTaken.Init(false, Slots.Num());

	for (const FPair& Pair : Pairs)
	{
		if (UnitTaken[Pair.Unit] || SlotTaken[Pair.Slot])
		{
			continue;
		}
		UnitTaken[Pair.Unit] = true;
		SlotTaken[Pair.Slot] = true;
		ANomadsUnit* Unit = Units[Pair.Unit];
		Unit->MoveToLocation(Slots[Pair.Slot]);

		if (bDebugOrders)
		{
			DrawDebugCircle(GetWorld(), Slots[Pair.Slot] + FVector(0, 0, 5), Unit->GetSimpleCollisionRadius(), 16,
				FColor::Cyan, false, 1.5f, 0, 2.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
		}
	}
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------

void ANomadsRTSController::OnPan(const FInputActionValue& Value)
{
	PanInput = Value.Get<FVector2D>();
}

void ANomadsRTSController::OnPanReleased()
{
	PanInput = FVector2D::ZeroVector;
}

void ANomadsRTSController::OnZoom(const FInputActionValue& Value)
{
	if (ANomadsCameraPawn* CameraPawn = GetPawn<ANomadsCameraPawn>())
	{
		CameraPawn->Zoom(Value.Get<float>());
	}
}

void ANomadsRTSController::UpdateCameraPan(float DeltaTime)
{
	ANomadsCameraPawn* CameraPawn = GetPawn<ANomadsCameraPawn>();
	if (!CameraPawn)
	{
		return;
	}

	FVector2D Pan = PanInput;

	// Screen-edge pan (not while box-dragging or rotating, so those don't scroll the view away).
	FVector2D Mouse;
	int32 SizeX = 0, SizeY = 0;
	GetViewportSize(SizeX, SizeY);
	if (EdgePanMargin > 0.0f && !bBoxActive && !bRotating && GetMousePosition(Mouse.X, Mouse.Y) && SizeX > 0)
	{
		if (Mouse.X <= EdgePanMargin)              { Pan.X -= 1.0f; }
		if (Mouse.X >= SizeX - 1 - EdgePanMargin)  { Pan.X += 1.0f; }
		if (Mouse.Y <= EdgePanMargin)              { Pan.Y += 1.0f; }
		if (Mouse.Y >= SizeY - 1 - EdgePanMargin)  { Pan.Y -= 1.0f; }
	}

	CameraPawn->Pan(Pan.GetClampedToMaxSize(1.0f), DeltaTime);
	CameraPawn->Elevate(ElevateInput, DeltaTime);
}

void ANomadsRTSController::OnElevate(const FInputActionValue& Value)
{
	ElevateInput = Value.Get<float>();
}

void ANomadsRTSController::OnElevateReleased()
{
	ElevateInput = 0.0f;
}

void ANomadsRTSController::OnRotatePressed()
{
	bRotating = true;
	RotateAnchor = LastMouse; // the cursor is held here while rotating
	RotateTotalMoved = 0.0f;
}

void ANomadsRTSController::OnRotateReleased()
{
	if (!bRotating)
	{
		return;
	}
	bRotating = false;

	// Barely moved while held = a click, not a drag: reset the camera's turn and tilt.
	if (RotateTotalMoved <= DragThreshold)
	{
		if (ANomadsCameraPawn* CameraPawn = GetPawn<ANomadsCameraPawn>())
		{
			CameraPawn->ResetRotation();
		}
	}
}

void ANomadsRTSController::UpdateCameraRotate()
{
	ANomadsCameraPawn* CameraPawn = GetPawn<ANomadsCameraPawn>();
	FVector2D Mouse;
	if (!bRotating || !CameraPawn || !GetMousePosition(Mouse.X, Mouse.Y))
	{
		return;
	}

	// How far the mouse moved since last frame, in pixels. Then put the cursor back,
	// so it never reaches the screen edge (which would stop the rotation).
	const FVector2D Moved = Mouse - RotateAnchor;
	RotateTotalMoved += Moved.Size();
	SetMouseLocation(FMath::RoundToInt(RotateAnchor.X), FMath::RoundToInt(RotateAnchor.Y));
	LastMouse = RotateAnchor;

	// Screen Y grows downwards, so mouse-up is a negative Y. Mouse-up = tilt towards the horizon.
	const float PitchSign = bInvertPitch ? 1.0f : -1.0f;
	CameraPawn->Rotate(Moved.X * RotateDegreesPerPixel, Moved.Y * PitchDegreesPerPixel * PitchSign);
}

// ---------------------------------------------------------------------------
// Build menu (MS4; Notes/build-menu.md)
// ---------------------------------------------------------------------------

namespace
{
	bool IsBrushTool(ENomadsBuildTool Tool)
	{
		return Tool == ENomadsBuildTool::PaintZone || Tool == ENomadsBuildTool::EraseZone;
	}

	bool IsPlacingTool(ENomadsBuildTool Tool)
	{
		return Tool == ENomadsBuildTool::Campfire || Tool == ENomadsBuildTool::Stockpile;
	}

	ENomadsSiteKind KindOf(ENomadsBuildTool Tool)
	{
		return Tool == ENomadsBuildTool::Campfire ? ENomadsSiteKind::Campfire : ENomadsSiteKind::Stockpile;
	}
}

bool ANomadsRTSController::IsBuildMenuOpen() const
{
	return bBuildMenuOpen;
}

void ANomadsRTSController::SetBuildMenuOpen(bool bOpen)
{
	bBuildMenuOpen = bOpen;
	if (!bOpen)
	{
		StopBuildTool();
	}
	if (UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		Camp->SetZoneShown(bOpen);
	}
}

ENomadsBuildTool ANomadsRTSController::GetBuildTool() const
{
	return BuildTool;
}

void ANomadsRTSController::StartBuildTool(ENomadsBuildTool Tool)
{
	StopBuildTool();
	if (Tool == ENomadsBuildTool::None)
	{
		return;
	}
	if (!bBuildMenuOpen)
	{
		SetBuildMenuOpen(true);
	}
	BuildTool = Tool;
}

void ANomadsRTSController::StopBuildTool()
{
	BuildTool = ENomadsBuildTool::None;
	LastPaintPoint.Reset();
	if (Preview)
	{
		Preview->Destroy();
		Preview = nullptr;
	}
}

bool ANomadsRTSController::UseBuildToolAt(FVector Point)
{
	if (IsPlacingTool(BuildTool))
	{
		const ENomadsSiteKind Kind = KindOf(BuildTool);
		if (!CanPlaceSiteAt(Kind, Point) || !ANomadsSite::Designate(this, Kind, Point))
		{
			return false;
		}
		StopBuildTool(); // one click, one site: back to the open menu to pick the next thing
		return true;
	}
	UNomadsCampsite* Camp = UNomadsCampsite::Get(this);
	if (IsBrushTool(BuildTool) && Camp)
	{
		Camp->PaintZone(Point, UNomadsCampSettings::Get(this)->BrushRadius, BuildTool == ENomadsBuildTool::EraseZone);
		return true;
	}
	return false;
}

bool ANomadsRTSController::CanPlaceSiteAt(ENomadsSiteKind Kind, FVector Point) const
{
	return NomadsBuild::CanPlace(this, Kind, Point);
}

bool ANomadsRTSController::GetCursorGround(FVector& OutPoint) const
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
	{
		return false;
	}
	OutPoint = Hit.Location;
	return true;
}

bool ANomadsRTSController::GetBrush(FVector& OutCentre, float& OutRadius, bool& bOutErase) const
{
	if (!IsBrushTool(BuildTool) || !GetCursorGround(OutCentre))
	{
		return false;
	}
	OutRadius = UNomadsCampSettings::Get(this)->BrushRadius;
	bOutErase = BuildTool == ENomadsBuildTool::EraseZone;
	return true;
}

void ANomadsRTSController::UpdateBuildTool()
{
	// A selected site that was just finished hides its marked mesh: move the outline to the real building.
	if (ANomadsSite* Site = SelectedSite.Get(); Site && Site->IsFinished() && SelectedEnvActor.Get() == Site)
	{
		SelectEnvironmentActor(Site->GetFinishedActor());
	}

	FVector Point;
	if (BuildTool == ENomadsBuildTool::None || !GetCursorGround(Point))
	{
		return;
	}

	if (IsBrushTool(BuildTool))
	{
		if (LastPaintPoint.IsSet())
		{
			// Fill the way since the last frame, in steps of a quarter brush.
			const float Step = FMath::Max(10.0f, UNomadsCampSettings::Get(this)->BrushRadius * 0.25f);
			const FVector From = LastPaintPoint.GetValue();
			const int32 Count = FMath::CeilToInt(FVector::Dist2D(From, Point) / Step);
			for (int32 i = 1; i <= Count; ++i)
			{
				UseBuildToolAt(FMath::Lerp(From, Point, static_cast<float>(i) / Count));
			}
			LastPaintPoint = Point;
		}
		return;
	}

	const ENomadsSiteKind Kind = KindOf(BuildTool);
	if (!Preview)
	{
		Preview = GetWorld()->SpawnActor<AStaticMeshActor>();
		if (!Preview)
		{
			return;
		}
		Preview->SetMobility(EComponentMobility::Movable);
		UStaticMeshComponent* Mesh = Preview->GetStaticMeshComponent();
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		NomadsBuild::SetSiteShape(this, *Mesh, Kind);
	}
	const bool bAllowed = CanPlaceSiteAt(Kind, Point);
	FVector Ground = Point;
	NomadsBuild::SnapToGround(this, Ground); // no walkable ground: stays where the cursor is, in red
	Preview->SetActorLocation(Ground);
	NomadsBuild::Tint(this, *Preview->GetStaticMeshComponent(), bAllowed ? PreviewAllowedColor : PreviewBlockedColor, PreviewOpacity);
}

void ANomadsRTSController::SelectSite(ANomadsSite* Site)
{
	ClearSelectionSilently();
	InspectResource(nullptr);
	AActor* Target = Site;
	if (Site && Site->IsFinished() && Site->GetFinishedActor())
	{
		Target = Site->GetFinishedActor();
	}
	SelectEnvironmentActor(Target);
	BroadcastSelectionIfChanged();
}

ANomadsSite* ANomadsRTSController::GetSelectedSite() const
{
	return SelectedSite.Get();
}

bool ANomadsRTSController::CommandSite(AActor* Env)
{
	ANomadsSite* Site = ANomadsSite::FindFor(Env);
	const TArray<ANomadsUnit*> Units = GetSelectedUnits();
	// Right-click on a finished stockpile still means deliver.
	if (!Site || Units.Num() == 0 || (Site->IsFinished() && Site->GetKind() == ENomadsSiteKind::Stockpile))
	{
		return false;
	}
	TArray<ANomadsUnit*> Refused;
	for (ANomadsUnit* Unit : Units)
	{
		if (!Site->AddNomad(Unit, /*bByPlayer*/ true))
		{
			Refused.Add(Unit);
		}
	}
	// A fire that needs nothing: those nomads just walk there, as before.
	MoveUnitsTo(Refused, Site->GetActorLocation());
	return true;
}
