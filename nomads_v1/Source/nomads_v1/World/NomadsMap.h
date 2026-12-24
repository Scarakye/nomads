#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsMapLayout.h"
#include "UObject/ObjectKey.h"
#include "NomadsMap.generated.h"

class ANomadsResourcePatch;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNomadsWorldData;
class UStaticMesh;
class UTexture2D;

/**
 * One generated map, really built: ground, ramps, walls around the edge and ponds, and the resources, campfire, stockpile
 * and status areas standing on it. Destroying it takes everything along, so changing map = destroy this, spawn the next.
 */
UCLASS(NotBlueprintable, Transient)
class NOMADS_V1_API ANomadsMap : public AActor
{
	GENERATED_BODY()

public:
	ANomadsMap();

	void Build(const FNomadsMapLayout& NewLayout, const UNomadsWorldData& Data);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	const FNomadsMapLayout& GetLayout() const { return Layout; }
	ANomadsResourcePatch* GetStockpile() const { return Stockpile.Get(); }
	/** The actor of a thing in the layout, by its number. Null = gone, or its slot in DA_NomadsWorld is empty. */
	AActor* GetThing(int32 Index) const;
	/** The number of a thing, also after it has been used up. -1 = not from the layout. */
	int32 FindThing(const TObjectKey<AActor>& Key) const { return ThingKeys.IndexOfByKey(Key); }

	/** Highest ground of this map (cm). */
	float GetTopHeight() const;

private:
	void BuildGround(const UNomadsWorldData& Data);
	void BuildMask(const UNomadsWorldData& Data);
	void SpawnThings(const UNomadsWorldData& Data);
	AActor* SpawnThing(const FNomadsMapThing& Thing, UClass* Class);

	/** A mesh stretched and turned (steps of 90 degrees) so that it fills Target exactly. */
	void AddMesh(UStaticMesh* Mesh, const FBox& Target, float Yaw, UMaterialInterface* Material);
	/** An invisible box nomads can't walk through and that cuts a hole in the NavMesh. The mouse doesn't notice it. */
	void AddBlocker(const FBox& Target);

	FNomadsMapLayout Layout;

	UPROPERTY() TObjectPtr<UTexture2D> GroundMask;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GroundMID;

	/** Same order as Layout.Things. */
	TArray<TWeakObjectPtr<AActor>> Things;
	TArray<TObjectKey<AActor>> ThingKeys;
	TWeakObjectPtr<ANomadsResourcePatch> Stockpile;
};
