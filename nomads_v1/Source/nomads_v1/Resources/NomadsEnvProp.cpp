#include "NomadsEnvProp.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "NavAreas/NavArea_Null.h"

ANomadsEnvProp::ANomadsEnvProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(true);

	Blocker = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Mesh);
	Blocker->SetUsingAbsoluteScale(true);
	Blocker->SetUsingAbsoluteRotation(true);
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision); // on in BeginPlay, for light sources
	Blocker->SetCanEverAffectNavigation(false);
	Blocker->SetGenerateOverlapEvents(false);
	Blocker->bDynamicObstacle = true;
	Blocker->SetAreaClassOverride(UNavArea_Null::StaticClass());
}

void ANomadsEnvProp::BeginPlay()
{
	Super::BeginPlay();
	if (!bIsLightSource || !Mesh->GetStaticMesh())
	{
		return;
	}
	// An upright capsule as wide as the fire. Its straight part is as tall as a nomad, so the full width counts at every height.
	constexpr float NomadHeight = 200.0f;
	const FBoxSphereBounds Bounds = Mesh->CalcBounds(Mesh->GetComponentTransform());
	const float Radius = FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y) + BlockerMargin;
	Blocker->SetCapsuleSize(Radius, Radius + NomadHeight * 0.5f);
	Blocker->SetWorldLocation(FVector(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z - Bounds.BoxExtent.Z + NomadHeight * 0.5f));
	Blocker->SetCollisionObjectType(ECC_WorldStatic);
	Blocker->SetCollisionResponseToAllChannels(ECR_Ignore); // the mouse still hits the mesh
	Blocker->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Blocker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// Switched on last: this is what tells the navigation system to rebuild the ground around the fire with the final size.
	Blocker->SetCanEverAffectNavigation(true);
}

void ANomadsEnvProp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bClickable)
	{
		// Mouse trace only (Visibility). The campfire meshes have no simple collision, so the cursor pick uses the
		// triangles (complex trace); see ANomadsRTSController::PickEnvActorUnderCursor.
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	else
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}
