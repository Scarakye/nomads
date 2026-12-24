#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NomadsWorldTypes.h"
#include "NomadsWorldData.generated.h"

class ANomadsEnvProp;
class ANomadsMapStatusArea;
class ANomadsResource;
class ANomadsResourcePatch;
class UMaterialInterface;
class UStaticMesh;

/**
 * Everything the generated maps are made of, plus the journey's settings. One asset: DA_NomadsWorld.
 * Direct links on purpose: whatever is set here is in the packaged game. An empty slot is left out of the map, without an error.
 */
UCLASS(BlueprintType)
class NOMADS_V1_API UNomadsWorldData : public UDataAsset
{
	GENERATED_BODY()

public:
	UNomadsWorldData();

	// --- Ground ---

	/** Box of the ground. Any size and pivot: it is stretched to fit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ground") TObjectPtr<UStaticMesh> CubeMesh;
	/** One tier high, two cells long. Stretched to fit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ground") TObjectPtr<UStaticMesh> RampMesh;
	/** The direction in which the unturned ramp mesh climbs, as a yaw. SM_Ramp climbs towards its own -Y. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ground", meta = (Units = "deg")) float RampMeshUpYaw = -90.0f;
	/**
	 * On every top surface and ramp. Gets GroundMask (one linear texture per map, 1 m per pixel: R forest, G dirt, neither = grass,
	 * B nearness to water: 1 at the shore, 0 at Shore Width), MapMin and MapSize (cm).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ground") TObjectPtr<UMaterialInterface> GroundMaterial;
	/** On the box below each top. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ground") TObjectPtr<UMaterialInterface> CliffMaterial;
	/** How far from the water the B channel of the mask reaches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ground", meta = (ClampMin = 1, Units = "cm")) float ShoreWidth = 400.0f;

	// --- Things. Lists go from small to large. ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TArray<TSubclassOf<ANomadsResource>> TreeClasses;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TArray<TSubclassOf<ANomadsResource>> PlantClasses;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TArray<TSubclassOf<ANomadsResource>> RockClasses;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TSubclassOf<ANomadsResource> WaterClass;
	/** Spots on banks are chosen even while this is empty, so filling it changes nothing else on a map. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TSubclassOf<ANomadsResource> ReedsClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TSubclassOf<ANomadsEnvProp> CampfireClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TSubclassOf<ANomadsResourcePatch> StockpileClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Things") TSubclassOf<ANomadsMapStatusArea> StatusAreaClass;

	/** How many hills, ponds, trees and so on a map gets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amounts", meta = (ShowOnlyInnerProperties)) FNomadsMapAmounts Amounts;

	// --- While the tribe is away (T23). Shares per day on the game clock: 1 = all of it. ---

	/** Of the full amount: plants, reeds and ponds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Away", meta = (ClampMin = 0)) float PlantsGrowPerDay = 1.0f;
	/** Of the full amount. A tree that was used up grows back too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Away", meta = (ClampMin = 0)) float TreesGrowPerDay = 0.1f;
	/** Of the plants still in the stockpile. Water, wood and rock keep. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Away", meta = (ClampMin = 0, ClampMax = 1)) float PlantsSpoilPerDay = 0.1f;

	// --- Remains of a dead nomad (T23). Placed on the body's ground point and turned like it. ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remains") TObjectPtr<UStaticMesh> SkeletonMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remains") TObjectPtr<UStaticMesh> DustMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remains", meta = (ClampMin = 0)) float DaysToSkeleton = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Remains", meta = (ClampMin = 0)) float DaysToDust = 6.0f;

	// --- Journey ---

	/** Maps to the north, maps to the east. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey") FIntPoint WorldSize = FIntPoint(3, 3);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey") FIntPoint StartMap = FIntPoint(1, 1);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey") ENomadsPackMode PackMode = ENomadsPackMode::AsMuchAsPossible;
	/** Room between two nomads at the edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey", meta = (ClampMin = 60, Units = "cm")) float LeaveSpacing = 150.0f;
	/** This close to its own spot counts as "at the edge". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey", meta = (ClampMin = 50, Units = "cm")) float LeaveReach = 200.0f;
	/** Walking to its spot this long without getting closer: the nomad is put there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey", meta = (ClampMin = 5, Units = "s")) float StuckSeconds = 60.0f;
	/** Real time between the phase ChangingMap and the old map's removal, for the screen to go black. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey", meta = (ClampMin = 0, Units = "s")) float BlackoutSeconds = 0.5f;
	/** NavMesh still not done after this (real time): the game goes on anyway, with an error in the log. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Journey", meta = (ClampMin = 1, Units = "s")) float NavTimeoutSeconds = 20.0f;
};
