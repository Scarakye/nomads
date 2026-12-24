#pragma once

#include "CoreMinimal.h"
#include "NomadsResource.h"
#include "NomadsWorldTypes.generated.h"

/**
 * Shared words of the journey (MS3 T20 to T25). Notes: Notes/world-maps.md.
 * Directions follow the ground's axes: north = +X, east = +Y.
 * A map's place in the world is an IntPoint the same way: X counts north, Y counts east. (0, 0) = south-west corner.
 */
UENUM(BlueprintType)
enum class ENomadsMapEdge : uint8
{
	North,
	East,
	South,
	West
};

UENUM(BlueprintType)
enum class ENomadsJourneyPhase : uint8
{
	/** The first map is being built. */
	Loading,
	OnMap,
	/** Ordered to leave: somebody still has to pack. */
	Packing,
	/** Everyone alive has packed and walks to the edge. */
	Walking,
	/** From the black screen until OnMapReady. */
	ChangingMap,
	/** Everyone is dead. */
	Over
};

/** How much a nomad packs before it leaves. The player decides this later. */
UENUM(BlueprintType)
enum class ENomadsPackMode : uint8
{
	AsMuchAsPossible,
	SupplyOnly
};

/** How much the generator puts on a map: from Min to Max, rolled per map. Fewer when there is no room. Changing any of these changes every map. */
USTRUCT(BlueprintType)
struct FNomadsMapAmounts
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval Hills = FInt32Interval(1, 2);
	/** At least one, whatever stands here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval Ponds = FInt32Interval(2, 3);
	/** Places with an effect: Wet, Cold, Hot, Poisoned. At most 4. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval StatusAreas = FInt32Interval(1, 2);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval Groves = FInt32Interval(2, 3);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval TreesPerGrove = FInt32Interval(4, 6);
	/** The first patch is close to the camp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval PlantPatches = FInt32Interval(3, 4);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval PlantsPerPatch = FInt32Interval(3, 4);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval Rocks = FInt32Interval(3, 5);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts") FInt32Interval ReedSpots = FInt32Interval(2, 4);
};

/** What the world map shows of one map. */
USTRUCT(BlueprintType)
struct FNomadsMapInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Journey") bool bVisited = false;
	UPROPERTY(BlueprintReadOnly, Category = "Journey") bool bCurrent = false;
	/** The tribe can be sent there right now. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") bool bCanTravel = false;
	/** Why not, for the player. Empty if it can. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") FText WhyNot;
	/** The edge the tribe walks to. Only for a straight neighbour of the current map. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") ENomadsMapEdge Edge = ENomadsMapEdge::North;
	/** Days since the tribe left it. 0 = never visited, or there now. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") float DaysAway = 0.0f;
};

USTRUCT(BlueprintType)
struct FNomadsJourneyNomad
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Journey") FText Name;
	UPROPERTY(BlueprintReadOnly, Category = "Journey") bool bDead = false;
	/** "Died of thirst". Empty while alive. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") FText Cause;
	/** Counts like Days: 0 = the first day, -1 = alive. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") int32 DeathDay = -1;
};

/** The numbers of the game over screen. */
USTRUCT(BlueprintType)
struct FNomadsJourneyStats
{
	GENERATED_BODY()

	/** Whole days on the game clock since the start. Stops at the last death. */
	UPROPERTY(BlueprintReadOnly, Category = "Journey") int32 Days = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Journey") int32 MapsVisited = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Journey") TMap<ENomadsResourceType, int32> Gathered;
	UPROPERTY(BlueprintReadOnly, Category = "Journey") TArray<FNomadsJourneyNomad> Nomads;
};
