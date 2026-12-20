#include "NomadsCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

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
	SpringArm->bEnableCameraLag = true;            // softens pan stops
	SpringArm->CameraLagSpeed = 10.0f;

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
	ResetRotation();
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

	// Ease towards the zoom target so wheel notches feel smooth.
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaSeconds, ZoomInterpSpeed);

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
	FocusDuration = Duration;
	FocusElapsed = 0.0f;
	bFocusing = Duration > 0.0f;

	if (!bFocusing)
	{
		SetActorLocation(FVector(FocusTarget.X, FocusTarget.Y, Pivot.Z));
	}
}

void ANomadsCameraPawn::Pan(const FVector2D& Direction, float DeltaSeconds)
{
	if (Direction.IsNearlyZero())
	{
		return;
	}
	bFocusing = false; // the player took over: stop any focus glide
	// At yaw 0, screen-up = world +X and screen-right = world +Y.
	// Turning that by the camera's yaw keeps "W" pointing up the screen after rotating.
	const float ZoomScale = SpringArm->TargetArmLength / FMath::Max(DefaultArmLength, 1.0f);
	const FVector ScreenDelta(Direction.Y, Direction.X, 0.0f);
	const FVector WorldDelta = FRotator(0.0f, CurrentYaw, 0.0f).RotateVector(ScreenDelta);
	AddActorWorldOffset(WorldDelta * PanSpeed * ZoomScale * DeltaSeconds);
}

void ANomadsCameraPawn::Zoom(float Steps)
{
	TargetArmLength = FMath::Clamp(TargetArmLength - Steps * ZoomStep, MinArmLength, MaxArmLength);
}

void ANomadsCameraPawn::Rotate(float YawDelta, float PitchDelta)
{
	CurrentYaw = FRotator::NormalizeAxis(CurrentYaw + YawDelta);
	CurrentPitch = FMath::Clamp(CurrentPitch + PitchDelta, MinPitch, MaxPitch);
	ApplyRotation();
}

void ANomadsCameraPawn::ApplyRotation()
{
	// The arm ignores the pawn's own rotation (bInherit* = false), so this is the camera's world angle.
	SpringArm->SetRelativeRotation(FRotator(CurrentPitch, CurrentYaw, 0.0f));
}

void ANomadsCameraPawn::Elevate(float Direction, float DeltaSeconds)
{
	if (FMath::IsNearlyZero(Direction))
	{
		return;
	}
	// Straight up/down in the world, keeping the camera's angle (zoom instead slides along the view).
	FVector Location = GetActorLocation();
	Location.Z = FMath::Clamp(Location.Z + Direction * ElevateSpeed * DeltaSeconds,
		StartHeight + MinHeightOffset, StartHeight + MaxHeightOffset);
	SetActorLocation(Location);
}
