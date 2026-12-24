#include "NomadsCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "SceneView.h"
#include "World/NomadsJourneySubsystem.h"

// How close the fit must be (cm), and the least the top screen edge looks down (degrees below the horizon).
static constexpr float FitSlack = 0.5f;
static constexpr float MinTopEdgeDegrees = 3.0f;

ANomadsCameraPawn::ANomadsCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->bDoCollisionTest = false;          // don't pull in when a wall is between camera and focus
	SpringArm->bUsePawnControlRotation = false;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritYaw = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bEnableCameraLag = false;           // the pawn smooths itself, BEFORE the edge limit (UpdateView)

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
}

void ANomadsCameraPawn::BeginPlay()
{
	Super::BeginPlay();

	// Apply the Details-panel starting values.
	TargetArmLength = DefaultArmLength;
	SpringArm->TargetArmLength = DefaultArmLength;
	StartHeight = GetActorLocation().Z;

	// The arm is placed by UpdateView every frame: pawn movement later in the same frame must not drag it over the edge.
	SpringArm->bEnableCameraLag = false;
	SpringArm->SetUsingAbsoluteLocation(true);
	Camera->SetFieldOfView(FieldOfView);
	SmoothedPivot = GetActorLocation();
	SmoothedArm = DefaultArmLength;

	ResetRotation();
	UpdateView(0.0f);
}

void ANomadsCameraPawn::ResetRotation()
{
	CurrentPitch = FMath::Clamp(Pitch, MinPitch, MaxPitch);
	CurrentYaw = 0.0f;
	ApplyRotation();
}

void ANomadsCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Smooth focus move: slide sideways from start to target with an ease-in/ease-out curve.
	if (bFocusing)
	{
		FocusElapsed += DeltaSeconds;
		const float Alpha = FMath::Clamp(FocusElapsed / FMath::Max(FocusDuration, KINDA_SMALL_NUMBER), 0.0f, 1.0f);
		const FVector2D Position = FMath::Lerp(FocusStart, FocusTarget, FMath::SmoothStep(0.0f, 1.0f, Alpha));
		FVector Location = GetActorLocation();
		Location.X = Position.X;
		Location.Y = Position.Y;
		SetActorLocation(Location);
		bFocusing = Alpha < 1.0f;
	}

	UpdateView(DeltaSeconds);
}

void ANomadsCameraPawn::FocusOnLocation(const FVector& WorldPoint, float Duration)
{
	// The camera looks at this pawn's position along its view direction (down and forward).
	// To put WorldPoint in the screen centre, move the pawn so that line passes through WorldPoint at WorldPoint's height.
	const FVector ViewDir = FRotator(CurrentPitch, CurrentYaw, 0.0f).Vector();
	const FVector Pivot = GetActorLocation();
	const float Distance = (ViewDir.Z < -KINDA_SMALL_NUMBER) ? (WorldPoint.Z - Pivot.Z) / ViewDir.Z : 0.0f;

	FocusStart = FVector2D(Pivot.X, Pivot.Y);
	FocusTarget = FVector2D(WorldPoint.X - ViewDir.X * Distance, WorldPoint.Y - ViewDir.Y * Distance);

	// Near the edge of the map the camera can't centre the point: zoom in until it is on screen at all.
	const FBox Bounds = GetViewBounds();
	if (bKeepViewOnMap && Bounds.IsValid)
	{
		for (float Arm = TargetArmLength; ; Arm = FMath::Max(Arm - ZoomStep, MinArmLength))
		{
			float FitArm = Arm;
			float FitZ = static_cast<float>(Pivot.Z);
			const FBox2D Allowed = FitView(Bounds, FitArm, FitZ);
			const FVector There(FMath::Clamp(FocusTarget.X, Allowed.Min.X, Allowed.Max.X),
				FMath::Clamp(FocusTarget.Y, Allowed.Min.Y, Allowed.Max.Y), FitZ);
			if (IsPointInView(WorldPoint, There, FitArm, Bounds) || Arm <= MinArmLength)
			{
				TargetArmLength = Arm;
				FocusTarget = FVector2D(There);
				break;
			}
		}
	}

	FocusDuration = Duration / FMath::Max(SpeedScale, 0.1f);
	FocusElapsed = 0.0f;
	bFocusing = Duration > 0.0f;

	if (!bFocusing)
	{
		SetActorLocation(FVector(FocusTarget.X, FocusTarget.Y, Pivot.Z));
		SmoothedPivot = GetActorLocation(); // instant means instant: no easing after it
		SmoothedArm = TargetArmLength;
		UpdateView(0.0f);
	}
}

void ANomadsCameraPawn::Pan(const FVector2D& Direction, float DeltaSeconds)
{
	if (bInputLocked || Direction.IsNearlyZero())
	{
		return;
	}
	bFocusing = false; // the player took over: stop any focus glide
	// At yaw 0, screen-up = world +X and screen-right = world +Y.
	// Turning that by the camera's yaw keeps "W" pointing up the screen after rotating.
	const float ZoomScale = (ShownArm > 0.0f ? ShownArm : TargetArmLength) / FMath::Max(DefaultArmLength, 1.0f);
	const FVector ScreenDelta(Direction.Y, Direction.X, 0.0f);
	const FVector WorldDelta = FRotator(0.0f, CurrentYaw, 0.0f).RotateVector(ScreenDelta);
	AddActorWorldOffset(WorldDelta * PanSpeed * SpeedScale * ZoomScale * DeltaSeconds);
}

void ANomadsCameraPawn::Zoom(float Steps)
{
	if (bInputLocked || FMath::IsNearlyZero(Steps))
	{
		return;
	}
	// Zooming in while the edge limit holds the camera closer than asked: count from what is on screen,
	// so the first notch does something.
	if (Steps > 0.0f && ShownArm > 0.0f)
	{
		TargetArmLength = FMath::Min(TargetArmLength, FMath::Max(ShownArm, MinArmLength));
	}
	TargetArmLength = FMath::Clamp(TargetArmLength - Steps * ZoomStep * SpeedScale, MinArmLength, MaxArmLength);
}

void ANomadsCameraPawn::Rotate(float YawDelta, float PitchDelta)
{
	if (bInputLocked)
	{
		return;
	}
	CurrentYaw = FRotator::NormalizeAxis(CurrentYaw + YawDelta * SpeedScale);
	// Tilting down while the edge limit holds the camera steeper than asked: count from what is on screen (as Zoom does).
	if (PitchDelta < 0.0f)
	{
		CurrentPitch = FMath::Max(GetShownPitch(GetViewBounds()), MinPitch);
	}
	CurrentPitch = FMath::Clamp(CurrentPitch + PitchDelta * SpeedScale, MinPitch, MaxPitch);
	ApplyRotation();
}

void ANomadsCameraPawn::ApplyRotation()
{
	// The arm ignores the pawn's own rotation (bInherit* = false), so this is the camera's world angle.
	SpringArm->SetRelativeRotation(FRotator(GetShownPitch(GetViewBounds()), CurrentYaw, 0.0f));
}

void ANomadsCameraPawn::Elevate(float Direction, float DeltaSeconds)
{
	if (bInputLocked || FMath::IsNearlyZero(Direction))
	{
		return;
	}
	// Straight up/down in the world, keeping the camera's angle (zoom instead slides along the view).
	FVector Location = GetActorLocation();
	Location.Z = FMath::Clamp(Location.Z + Direction * ElevateSpeed * SpeedScale * DeltaSeconds,
		StartHeight + MinHeightOffset, StartHeight + MaxHeightOffset);
	SetActorLocation(Location);
}

// ---------------------------------------------------------------------------
// The edge of the map (MS3 T8)
// ---------------------------------------------------------------------------

FBox ANomadsCameraPawn::GetViewBounds() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return FBox(ForceInit);
	}
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	if (Journey && Journey->IsJourney())
	{
		return Journey->GetMapBounds(); // all the ground, lowest Z = the ground at the edge
	}
	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
	{
		FBox Box = It->GetComponentsBoundingBox(true);
		if (Box.IsValid)
		{
			Box.Min.X += NavBoundsMargin;
			Box.Min.Y += NavBoundsMargin;
			Box.Max.X -= NavBoundsMargin;
			Box.Max.Y -= NavBoundsMargin;
			Box.Min.Z = EdgeGroundZ;
			Box.Max.Z = FMath::Max(Box.Max.Z, Box.Min.Z);
			return Box;
		}
	}
	return FBox(ForceInit);
}

void ANomadsCameraPawn::GetLensTangents(float& OutH, float& OutV) const
{
	// The engine's own projection knows the window shape and which way it widens: read it back from the matrix.
	const APlayerController* Player = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	if (LocalPlayer && LocalPlayer->ViewportClient && LocalPlayer->ViewportClient->Viewport)
	{
		FSceneViewProjectionData Data;
		if (LocalPlayer->GetProjectionData(LocalPlayer->ViewportClient->Viewport, Data)
			&& Data.ProjectionMatrix.M[0][0] > 0.0 && Data.ProjectionMatrix.M[1][1] > 0.0)
		{
			OutH = static_cast<float>(1.0 / Data.ProjectionMatrix.M[0][0]);
			OutV = static_cast<float>(1.0 / Data.ProjectionMatrix.M[1][1]);
			return;
		}
	}
	// No window (a script without a viewport): 16:9.
	OutH = FMath::Tan(FMath::DegreesToRadians(FieldOfView * 0.5f));
	OutV = OutH * 9.0f / 16.0f;
}

float ANomadsCameraPawn::GetLensScale() const
{
	return 1.0f / FMath::Tan(FMath::DegreesToRadians(FieldOfView * 0.5f));
}

/** Where the five points of the view land on the ground, seen from the pivot: corners, then the point below the camera. */
static void GetViewOffsets(const FRotator& Rotation, float TanH, float TanV, float PhysicalArm, float PivotHeight,
	TArray<FVector2D, TInlineAllocator<5>>& Out)
{
	const FRotationMatrix Matrix(Rotation);
	const FVector Forward = Matrix.GetUnitAxis(EAxis::X);
	const FVector Right = Matrix.GetUnitAxis(EAxis::Y);
	const FVector Up = Matrix.GetUnitAxis(EAxis::Z);
	const FVector CameraOffset = -Forward * PhysicalArm;
	const float CameraHeight = FMath::Max(PivotHeight + static_cast<float>(CameraOffset.Z), 1.0f);

	for (const FVector2D& Corner : { FVector2D(-1, 1), FVector2D(1, 1), FVector2D(1, -1), FVector2D(-1, -1) })
	{
		const FVector Ray = Forward + Right * (Corner.X * TanH) + Up * (Corner.Y * TanV);
		const double Down = FMath::Max(-Ray.Z, 0.01); // GetShownPitch keeps every ray pointing down
		Out.Add(FVector2D(CameraOffset) + FVector2D(Ray) * (CameraHeight / Down));
	}
	Out.Add(FVector2D(CameraOffset));
}

float ANomadsCameraPawn::GetShownPitch(const FBox& Bounds) const
{
	if (!bKeepViewOnMap || !Bounds.IsValid)
	{
		return CurrentPitch;
	}
	float TanH, TanV;
	GetLensTangents(TanH, TanV);
	// The top corners must still look down at the ground, or no position on the map would hide the horizon.
	const float Flattest = -(FMath::RadiansToDegrees(FMath::Atan(TanV)) + MinTopEdgeDegrees);
	const float Shown = FMath::Min(CurrentPitch, Flattest);

	// A very wide window at a flat tilt: even the closest zoom shows more ground than the map has, so tilt down until it fits.
	const FVector2D Room(Bounds.Max.X - Bounds.Min.X, Bounds.Max.Y - Bounds.Min.Y);
	auto Fits = [&](float Tilt)
	{
		TArray<FVector2D, TInlineAllocator<5>> Points;
		GetViewOffsets(FRotator(Tilt, CurrentYaw, 0.0f), TanH, TanV, MinArmLength * GetLensScale(), 0.0f, Points);
		FBox2D View(ForceInit);
		for (const FVector2D& Point : Points)
		{
			View += Point;
		}
		return View.GetSize().X <= Room.X && View.GetSize().Y <= Room.Y;
	};
	if (Fits(Shown))
	{
		return Shown;
	}
	float Steep = MinPitch;
	float Flat = Shown;
	while (Flat - Steep > 0.1f)
	{
		const float Mid = (Flat + Steep) * 0.5f;
		(Fits(Mid) ? Steep : Flat) = Mid;
	}
	return Steep;
}

FBox2D ANomadsCameraPawn::FitView(const FBox& Bounds, float& InOutArm, float& InOutPivotZ) const
{
	float TanH, TanV;
	GetLensTangents(TanH, TanV);
	const FRotator Rotation(GetShownPitch(Bounds), CurrentYaw, 0.0f);
	const float LensScale = GetLensScale();
	const float Height = FMath::Max(InOutPivotZ - static_cast<float>(Bounds.Min.Z), 0.0f);
	const FVector2D Room(Bounds.Max.X - Bounds.Min.X, Bounds.Max.Y - Bounds.Min.Y);

	auto Outline = [&](float Arm, float PivotHeight)
	{
		TArray<FVector2D, TInlineAllocator<5>> Points;
		GetViewOffsets(Rotation, TanH, TanV, Arm * LensScale, PivotHeight, Points);
		FBox2D Box(ForceInit);
		for (const FVector2D& Point : Points)
		{
			Box += Point;
		}
		return Box;
	};
	auto Fits = [&](float Arm, float PivotHeight)
	{
		const FVector2D Size = Outline(Arm, PivotHeight).GetSize();
		return Size.X <= Room.X && Size.Y <= Room.Y;
	};
	/** Largest value in [Low, High] that fits, given that Low does. */
	auto Largest = [](float Low, float High, TFunctionRef<bool(float)> Test)
	{
		while (High - Low > FitSlack)
		{
			const float Mid = (Low + High) * 0.5f;
			(Test(Mid) ? Low : High) = Mid;
		}
		return Low;
	};

	float PivotHeight = Height;
	if (!Fits(InOutArm, PivotHeight))
	{
		if (Fits(MinArmLength, PivotHeight))
		{
			InOutArm = Largest(MinArmLength, InOutArm, [&](float Arm) { return Fits(Arm, PivotHeight); });
		}
		else // still too much ground at the closest zoom: the camera is raised too high, bring it down
		{
			InOutArm = MinArmLength;
			PivotHeight = Largest(0.0f, Height, [&](float Raised) { return Fits(MinArmLength, Raised); });
			InOutPivotZ -= Height - PivotHeight;
		}
	}

	const FBox2D View = Outline(InOutArm, PivotHeight);
	FBox2D Allowed(FVector2D(Bounds.Min) - View.Min, FVector2D(Bounds.Max) - View.Max);
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		if (Allowed.Min[Axis] > Allowed.Max[Axis]) // a map smaller than the view: stay in the middle
		{
			Allowed.Min[Axis] = Allowed.Max[Axis] = (Allowed.Min[Axis] + Allowed.Max[Axis]) * 0.5;
		}
	}
	return Allowed;
}

bool ANomadsCameraPawn::IsPointInView(const FVector& WorldPoint, const FVector& Pivot, float Arm, const FBox& Bounds) const
{
	float TanH, TanV;
	GetLensTangents(TanH, TanV);
	const FRotationMatrix Matrix(FRotator(GetShownPitch(Bounds), CurrentYaw, 0.0f));
	const FVector Forward = Matrix.GetUnitAxis(EAxis::X);
	const FVector To = WorldPoint - (Pivot - Forward * (Arm * GetLensScale()));
	const double Depth = To | Forward;
	return Depth > 1.0
		&& FMath::Abs((To | Matrix.GetUnitAxis(EAxis::Y)) / Depth) <= TanH * 0.85
		&& FMath::Abs((To | Matrix.GetUnitAxis(EAxis::Z)) / Depth) <= TanV * 0.85;
}

void ANomadsCameraPawn::UpdateView(float DeltaSeconds)
{
	const FBox Bounds = GetViewBounds();
	const bool bLimit = bKeepViewOnMap && Bounds.IsValid;

	// The asked-for pawn position stays where the view can follow it, so panning back from an edge responds at once.
	if (bLimit)
	{
		FVector Location = GetActorLocation();
		float Arm = TargetArmLength;
		float Z = static_cast<float>(Location.Z);
		const FBox2D Allowed = FitView(Bounds, Arm, Z);
		Location.X = FMath::Clamp(Location.X, Allowed.Min.X, Allowed.Max.X);
		Location.Y = FMath::Clamp(Location.Y, Allowed.Min.Y, Allowed.Max.Y);
		SetActorLocation(Location);
	}

	// Ease first...
	const bool bSnap = DeltaSeconds <= 0.0f || FollowSpeed <= 0.0f;
	SmoothedPivot = bSnap ? GetActorLocation() : FMath::VInterpTo(SmoothedPivot, GetActorLocation(), DeltaSeconds, FollowSpeed);
	SmoothedArm = DeltaSeconds <= 0.0f ? TargetArmLength : FMath::FInterpTo(SmoothedArm, TargetArmLength, DeltaSeconds, ZoomInterpSpeed);

	// ...then limit, so no eased frame can show the edge either.
	ShownPivot = SmoothedPivot;
	ShownArm = SmoothedArm;
	if (bLimit)
	{
		float Z = static_cast<float>(ShownPivot.Z);
		const FBox2D Allowed = FitView(Bounds, ShownArm, Z);
		ShownPivot.X = FMath::Clamp(ShownPivot.X, Allowed.Min.X, Allowed.Max.X);
		ShownPivot.Y = FMath::Clamp(ShownPivot.Y, Allowed.Min.Y, Allowed.Max.Y);
		ShownPivot.Z = Z;
	}
	SpringArm->SetWorldLocation(ShownPivot);
	SpringArm->TargetArmLength = ShownArm * GetLensScale();
	ApplyRotation();
}

TArray<FVector> ANomadsCameraPawn::GetViewFootprint() const
{
	const FBox Bounds = GetViewBounds();
	const double GroundZ = Bounds.IsValid ? Bounds.Min.Z : EdgeGroundZ;
	float TanH, TanV;
	GetLensTangents(TanH, TanV);
	TArray<FVector2D, TInlineAllocator<5>> Offsets;
	GetViewOffsets(FRotator(GetShownPitch(Bounds), CurrentYaw, 0.0f), TanH, TanV, ShownArm * GetLensScale(),
		static_cast<float>(ShownPivot.Z - GroundZ), Offsets);

	TArray<FVector> Points;
	for (const FVector2D& Offset : Offsets)
	{
		Points.Add(FVector(ShownPivot.X + Offset.X, ShownPivot.Y + Offset.Y, GroundZ));
	}
	return Points;
}
