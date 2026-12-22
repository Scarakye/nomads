#include "NomadsRTSController.h"
#include "nomads_v1.h"
#include "NomadsCameraPawn.h"
#include "NomadsHUD.h"
#include "NomadsHudWidget.h"
#include "NomadsUnit.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "NavigationSystem.h"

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
}

// ---------------------------------------------------------------------------
// Selection
// ---------------------------------------------------------------------------

void ANomadsRTSController::OnSelectPressed()
{
	bLeftDown = true;
	bBoxActive = false;
	DragStart = LastMouse;
}

void ANomadsRTSController::OnSelectReleased()
{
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
	}

	const FBox2D Rect(FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)),
	                  FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y)));

	// Screen projection: turn each unit's world position into a pixel and test it against the box.
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		FVector2D Screen;
		if (ProjectWorldLocationToScreen(It->GetActorLocation(), Screen, /*bPlayerViewportRelative*/ true)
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
		if (ProjectWorldLocationToScreen(It->GetActorLocation(), Screen, true))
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

	// No unit near the cursor: is it on a resource? Then inspect it (like selecting it), replacing the unit selection.
	ANomadsResource* Resource = Best ? nullptr : GetResourceUnderCursor();
	InspectResource(Resource);

	if (!bAdditive || Resource)
	{
		ClearSelectionSilently(); // clicking empty ground or a resource clears the selection
	}
	if (Best)
	{
		AddToSelection(Best);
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
	// Units ignore the Visibility channel, so this trace passes through them and hits the resource behind.
	FHitResult Hit;
	if (GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
	{
		return Cast<ANomadsResource>(Hit.GetActor());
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

void ANomadsRTSController::SelectAndFocusUnit(ANomadsUnit* Unit)
{
	if (!IsValid(Unit))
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
	if (Unit && !Unit->IsSelected())
	{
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
	// RMB on an unselected nomad (same pick as a select click) = go and meet it. Like left-click, a nomad wins over a
	// resource. Selected nomads are skipped, so clicking right beside your own nomads still gathers / moves.
	ANomadsUnit* Clicked = GetUnitNearCursor(LastMouse);
	if (Clicked && !GetSelectedUnits().Contains(Clicked))
	{
		IssueMeetOrder(Clicked);
		return;
	}
	// RMB on a resource = gather it; anywhere else = move there.
	if (ANomadsResource* Resource = GetResourceUnderCursor())
	{
		IssueGatherOrder(Resource);
		return;
	}
	// RMB on a stockpile (patch or one of its piles) = eat / drink there.
	if (ANomadsResourcePatch* Patch = GetPatchUnderCursor())
	{
		IssueConsumeOrder(Patch);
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
	if (!IsValid(Target))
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
	FHitResult Hit;
	if (GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit) && Hit.GetActor())
	{
		if (ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Hit.GetActor()))
		{
			return Patch;
		}
		// A pile is spawned with the patch as its owner.
		return Cast<ANomadsResourcePatch>(Hit.GetActor()->GetOwner());
	}
	return nullptr;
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
	const TArray<ANomadsUnit*> Units = GetSelectedUnits();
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
