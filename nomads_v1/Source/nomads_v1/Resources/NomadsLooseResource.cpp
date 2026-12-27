#include "Resources/NomadsLooseResource.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ANomadsLooseResource::ANomadsLooseResource()
{
	bBlocksMovement = false;
	bShrinkWhenDepleted = false;
}

void ANomadsLooseResource::Init(ENomadsResourceType Type, int32 Count, UStaticMesh* Art, UStaticMesh* PileLook, const FVector& PileScale)
{
	ResourceType = Type;
	Amount = Count;
	PileMesh = PileLook;
	PileSize = PileScale;

	if (PileLook && !Art)
	{
		// The pile's own art and colours.
		Mesh->SetStaticMesh(PileLook);
		Mesh->EmptyOverrideMaterials();
		Mesh->SetRelativeScale3D(PileScale);
		bColorByType = false;
	}
	else
	{
		// A low, small mound in the type's colour: half of it is below the ground.
		Mesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 0.4f));
		DisplayMesh = Art;
		DisplayOffset = FVector(0.0f, 0.0f, 20.0f);
	}
}

void ANomadsLooseResource::AddUnits(int32 Count)
{
	Amount += FMath::Max(0, Count);
	StartAmount = FMath::Max(StartAmount, Amount);
	// Refreshes the label.
	SetAmountLeft(Amount);
}
