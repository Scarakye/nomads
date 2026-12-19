#include "NomadsUnit.h"
#include "NomadsUnitAIController.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Navigation/PathFollowingComponent.h"
#include "UObject/ConstructorHelpers.h"

ANomadsUnit::ANomadsUnit()
{
	// --- Size: default capsule. Change it in BP_NomadsUnit; the placeholder meshes follow it. ---
	// Metrics source of truth: Notes/unit-control-plan.md (radius 30, height 180).
	GetCapsuleComponent()->InitCapsuleSize(30.0f, 90.0f);
	// Clicks trace on the Visibility channel to find the ground; units must not block them.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// --- Control: spawned or placed units get our crowd AI controller automatically ---
	AIControllerClass = ANomadsUnitAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// --- Movement ---
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;       // face where we walk
	Move->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	Move->MaxWalkSpeed = 400.0f;
	Move->MaxAcceleration = 1500.0f;
	Move->BrakingDecelerationWalking = 1500.0f;
	Move->bUseRVOAvoidance = false;               // Detour Crowd does avoidance; never run both

	// --- Placeholder visuals (engine basic shapes are 100 uu, pivot at centre) ---
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	auto SetupVisual = [this](UStaticMeshComponent* Visual, UStaticMesh* Asset)
	{
		Visual->SetupAttachment(GetCapsuleComponent());
		Visual->SetStaticMesh(Asset);
		Visual->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Visual->SetCanEverAffectNavigation(false);
	};

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	SetupVisual(BodyMesh, CylinderMesh.Object);

	NoseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NoseMesh"));
	SetupVisual(NoseMesh, CubeMesh.Object);

	SelectionRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionRing"));
	SetupVisual(SelectionRing, CylinderMesh.Object);
	SelectionRing->SetCastShadow(false);
	SelectionRing->SetVisibility(false);

	FitPlaceholderToCapsule();
}

void ANomadsUnit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Runs whenever the unit is placed, spawned or edited, so Blueprint capsule changes show at once.
	FitPlaceholderToCapsule();
}

void ANomadsUnit::FitPlaceholderToCapsule()
{
	if (!bFitPlaceholderToCapsule)
	{
		return;
	}
	// Engine basic shapes are 100 uu across with the pivot in the centre.
	const float Radius = GetCapsuleComponent()->GetUnscaledCapsuleRadius();
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();

	BodyMesh->SetRelativeScale3D(FVector(Radius * 2.0f / 100.0f, Radius * 2.0f / 100.0f, HalfHeight * 2.0f / 100.0f));

	NoseMesh->SetRelativeLocation(FVector(Radius, 0.0f, HalfHeight * 0.5f));
	NoseMesh->SetRelativeScale3D(FVector(Radius / 120.0f, Radius / 150.0f, Radius / 150.0f));

	const float RingScale = Radius * 2.0f * SelectionRingScale / 100.0f;
	SelectionRing->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfHeight + 2.0f));
	SelectionRing->SetRelativeScale3D(FVector(RingScale, RingScale, 0.02f));
}

void ANomadsUnit::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Listen for "move finished" from the AI's path follower, to fire OnMoveFinished.
	if (AAIController* AI = Cast<AAIController>(NewController))
	{
		if (UPathFollowingComponent* PathFollowing = AI->GetPathFollowingComponent())
		{
			PathFollowing->OnRequestFinished.AddUObject(this, &ANomadsUnit::HandleMoveFinished);
		}
	}
}

void ANomadsUnit::HandleMoveFinished(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	OnMoveFinished(Result.IsSuccess());
}

void ANomadsUnit::BeginPlay()
{
	Super::BeginPlay();
	ApplyColor(BodyMesh, BodyColor);
	ApplyColor(NoseMesh, BodyColor * 0.4f);
	ApplyColor(SelectionRing, SelectionColor);
}

void ANomadsUnit::ApplyColor(UStaticMeshComponent* Visual, const FLinearColor& Color)
{
	// BasicShapeMaterial exposes a "Color" vector parameter.
	if (UMaterialInstanceDynamic* MID = Visual->CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void ANomadsUnit::SetSelected(bool bNewSelected)
{
	if (bSelected == bNewSelected)
	{
		return;
	}
	bSelected = bNewSelected;
	SelectionRing->SetVisibility(bSelected);
	OnSelectedChanged(bSelected);
}

void ANomadsUnit::MoveToLocation(const FVector& Goal)
{
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		const EPathFollowingRequestResult::Type Result = AI->MoveToLocation(Goal, AcceptanceRadius,
			/*bStopOnOverlap*/ false,
			/*bUsePathfinding*/ true,
			/*bProjectDestinationToNavigation*/ true,
			/*bCanStrafe*/ false,
			/*FilterClass*/ nullptr,
			/*bAllowPartialPath*/ true);

		if (Result != EPathFollowingRequestResult::Failed)
		{
			OnMoveOrdered(Goal);
		}
	}
}
