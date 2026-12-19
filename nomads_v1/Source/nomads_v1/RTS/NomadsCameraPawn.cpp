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
}

void ANomadsCameraPawn::Pan(const FVector2D& Direction, float DeltaSeconds)
{
	if (Direction.IsNearlyZero())
	{
		return;
	}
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
