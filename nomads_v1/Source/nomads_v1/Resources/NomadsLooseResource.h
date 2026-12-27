#pragma once

#include "CoreMinimal.h"
#include "NomadsResource.h"
#include "NomadsLooseResource.generated.h"

/**
 * Units lying on the ground (MS4 T15): what a removed stockpile held, or what a nomad put down.
 * A resource like any other for hover, orders, gathering and memory. Picking it up is quick
 * (UNomadsCampsite::GetPickUpSecondsPerUnit). Walk-through, and nomads never drop anything off on it.
 * Made by UNomadsCampsite::DropLoose.
 */
UCLASS(NotBlueprintable)
class NOMADS_V1_API ANomadsLooseResource : public ANomadsResource
{
	GENERATED_BODY()

public:
	ANomadsLooseResource();

	/**
	 * Call between SpawnActorDeferred and FinishSpawning. Art = the mesh from DA_NomadsCamp (pivot at its bottom), or null.
	 * PileLook and PileScale = the stored pile's mesh and size, used while there is no art. Both null = a coloured placeholder.
	 */
	void Init(ENomadsResourceType Type, int32 Count, UStaticMesh* Art, UStaticMesh* PileLook, const FVector& PileScale);

	/** For the map record: the stored pile's mesh and size it was made with (null = none). */
	UStaticMesh* GetPileLook() const { return PileMesh; }
	FVector GetPileScale() const { return PileSize; }

	/** More of the same, dropped on the same spot. */
	void AddUnits(int32 Count);

private:
	UPROPERTY() TObjectPtr<UStaticMesh> PileMesh;
	FVector PileSize = FVector::OneVector;
};
