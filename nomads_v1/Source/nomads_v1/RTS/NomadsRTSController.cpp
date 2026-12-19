#include "NomadsRTSController.h"
#include "NomadsCameraPawn.h"
#include "NomadsHUD.h"
#include "NomadsUnit.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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
}

void ANomadsRTSController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	UpdateSelectionInput();

	if (WasInputKeyJustPressed(EKeys::RightMouseButton))
	{
		IssueMoveOrder();
	}

	UpdateCameraInput(DeltaTime);
}

// ---------------------------------------------------------------------------
// Selection
// ---------------------------------------------------------------------------

void ANomadsRTSController::UpdateSelectionInput()
{
	FVector2D Mouse;
	if (!GetMousePosition(Mouse.X, Mouse.Y))
	{
		return; // cursor is outside the viewport
	}

	ANomadsHUD* RTSHUD = GetHUD<ANomadsHUD>();
	const bool bShift = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);

	if (WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		bLeftDown = true;
		bBoxActive = false;
		DragStart = Mouse;
	}

	if (bLeftDown && !bBoxActive && FVector2D::Distance(DragStart, Mouse) > DragThreshold)
	{
		bBoxActive = true; // the click has become a drag
	}

	if (bLeftDown && RTSHUD)
	{
		RTSHUD->SetSelectionBox(DragStart, Mouse, bBoxActive);
	}

	if (bLeftDown && WasInputKeyJustReleased(EKeys::LeftMouseButton))
	{
		if (bBoxActive)
		{
			SelectInScreenRect(DragStart, Mouse, bShift);
		}
		else
		{
			SelectNearestToCursor(Mouse, bShift);
		}
		bLeftDown = false;
		bBoxActive = false;
		if (RTSHUD)
		{
			RTSHUD->SetSelectionBox(FVector2D::ZeroVector, FVector2D::ZeroVector, false);
		}
	}
}

void ANomadsRTSController::SelectInScreenRect(const FVector2D& A, const FVector2D& B, bool bAdditive)
{
	if (!bAdditive)
	{
		ClearSelection();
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

void ANomadsRTSController::SelectNearestToCursor(const FVector2D& Cursor, bool bAdditive)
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

	if (!bAdditive)
	{
		ClearSelection(); // clicking empty ground clears the selection
	}
	if (Best)
	{
		AddToSelection(Best);
	}
}

void ANomadsRTSController::ClearSelection()
{
	for (const TWeakObjectPtr<ANomadsUnit>& Unit : SelectedUnits)
	{
		if (Unit.IsValid())
		{
			Unit->SetSelected(false);
		}
	}
	SelectedUnits.Reset();
}

void ANomadsRTSController::AddToSelection(ANomadsUnit* Unit)
{
	if (Unit && !Unit->IsSelected())
	{
		Unit->SetSelected(true);
		SelectedUnits.Add(Unit);
	}
}

// ---------------------------------------------------------------------------
// Move orders
// ---------------------------------------------------------------------------

void ANomadsRTSController::IssueMoveOrder()
{
	TArray<ANomadsUnit*> Units;
	for (const TWeakObjectPtr<ANomadsUnit>& Unit : SelectedUnits)
	{
		if (Unit.IsValid())
		{
			Units.Add(Unit.Get());
		}
	}
	if (Units.Num() == 0)
	{
		return;
	}

	FVector Target;
	if (!GetCursorNavLocation(Target))
	{
		return; // clicked somewhere units can't stand (sky, water, wall top)
	}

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
}

bool ANomadsRTSController::GetCursorNavLocation(FVector& OutLocation) const
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, /*bTraceComplex*/ false, Hit))
	{
		return false;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSys)
	{
		return false;
	}

	// Small vertical extent so a click near a cliff edge doesn't snap to the tier below.
	FNavLocation NavLocation;
	if (NavSys->ProjectPointToNavigation(Hit.Location, NavLocation, FVector(150.0f, 150.0f, 150.0f)))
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
		if (NavSys && NavSys->ProjectPointToNavigation(Slot, NavLocation, FVector(50.0f, 50.0f, 150.0f)))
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
		Units[Pair.Unit]->MoveToLocation(Slots[Pair.Slot]);

		if (bDebugOrders)
		{
			DrawDebugCircle(GetWorld(), Slots[Pair.Slot] + FVector(0, 0, 5), 30.0f, 16, FColor::Cyan,
				false, 1.5f, 0, 2.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
		}
	}
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------

void ANomadsRTSController::UpdateCameraInput(float DeltaTime)
{
	ANomadsCameraPawn* CameraPawn = GetPawn<ANomadsCameraPawn>();
	if (!CameraPawn)
	{
		return;
	}

	UpdateRotateInput(CameraPawn);

	FVector2D Pan = FVector2D::ZeroVector;
	if (IsInputKeyDown(EKeys::W)) { Pan.Y += 1.0f; }
	if (IsInputKeyDown(EKeys::S)) { Pan.Y -= 1.0f; }
	if (IsInputKeyDown(EKeys::D)) { Pan.X += 1.0f; }
	if (IsInputKeyDown(EKeys::A)) { Pan.X -= 1.0f; }

	// Screen-edge pan (not while box-dragging, so dragging to the edge doesn't scroll away).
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

	if (WasInputKeyJustPressed(EKeys::MouseScrollUp))   { CameraPawn->Zoom(1.0f); }
	if (WasInputKeyJustPressed(EKeys::MouseScrollDown)) { CameraPawn->Zoom(-1.0f); }
}

void ANomadsRTSController::UpdateRotateInput(ANomadsCameraPawn* CameraPawn)
{
	FVector2D Mouse;
	if (!GetMousePosition(Mouse.X, Mouse.Y))
	{
		return;
	}

	if (WasInputKeyJustPressed(EKeys::MiddleMouseButton))
	{
		bRotating = true;
		RotateAnchor = Mouse; // the cursor is held here while rotating
		RotateTotalMoved = 0.0f;
	}

	if (!bRotating)
	{
		return;
	}

	if (!IsInputKeyDown(EKeys::MiddleMouseButton))
	{
		bRotating = false;
		// Barely moved while held = a click, not a drag: reset the camera's turn and tilt.
		if (RotateTotalMoved <= DragThreshold)
		{
			CameraPawn->ResetRotation();
		}
		return;
	}

	// How far the mouse moved since last frame, in pixels. Then put the cursor back,
	// so it never reaches the screen edge (which would stop the rotation).
	const FVector2D Moved = Mouse - RotateAnchor;
	RotateTotalMoved += Moved.Size();
	SetMouseLocation(FMath::RoundToInt(RotateAnchor.X), FMath::RoundToInt(RotateAnchor.Y));

	// Screen Y grows downwards, so mouse-up is a negative Y. Mouse-up = tilt towards the horizon.
	const float PitchSign = bInvertPitch ? 1.0f : -1.0f;
	CameraPawn->Rotate(Moved.X * RotateDegreesPerPixel, Moved.Y * PitchDegreesPerPixel * PitchSign);
}
