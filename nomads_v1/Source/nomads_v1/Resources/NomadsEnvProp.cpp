#include "NomadsEnvProp.h"
#include "Components/StaticMeshComponent.h"

ANomadsEnvProp::ANomadsEnvProp()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(true);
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
