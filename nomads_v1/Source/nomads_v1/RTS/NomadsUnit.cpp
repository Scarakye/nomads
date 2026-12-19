#include "NomadsUnit.h"
#include "NomadsUnitAIController.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace NomadsUnitMetrics
{
	// Single source of truth is Notes/unit-control-plan.md. Change there first.
	constexpr float Radius = 30.0f;
	constexpr float HalfHeight = 90.0f;
}

ANomadsUnit::ANomadsUnit()
{
	using namespace NomadsUnitMetrics;

	// --- Size ---
	GetCapsuleComponent()->InitCapsuleSize(Radius, HalfHeight);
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
	BodyMesh->SetRelativeScale3D(FVector(Radius * 2.0f / 100.0f, Radius * 2.0f / 100.0f, HalfHeight * 2.0f / 100.0f));

	NoseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NoseMesh"));
	SetupVisual(NoseMesh, CubeMesh.Object);
	NoseMesh->SetRelativeLocation(FVector(Radius, 0.0f, HalfHeight * 0.5f));
	NoseMesh->SetRelativeScale3D(FVector(0.25f, 0.2f, 0.2f));

	SelectionRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionRing"));
	SetupVisual(SelectionRing, CylinderMesh.Object);
	SelectionRing->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfHeight + 2.0f));
	SelectionRing->SetRelativeScale3D(FVector(Radius * 2.8f / 100.0f, Radius * 2.8f / 100.0f, 0.02f));
	SelectionRing->SetCastShadow(false);
	SelectionRing->SetVisibility(false);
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
	bSelected = bNewSelected;
	SelectionRing->SetVisibility(bSelected);
}

void ANomadsUnit::MoveToLocation(const FVector& Goal)
{
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->MoveToLocation(Goal, AcceptanceRadius,
			/*bStopOnOverlap*/ false,
			/*bUsePathfinding*/ true,
			/*bProjectDestinationToNavigation*/ true,
			/*bCanStrafe*/ false,
			/*FilterClass*/ nullptr,
			/*bAllowPartialPath*/ true);
	}
}
