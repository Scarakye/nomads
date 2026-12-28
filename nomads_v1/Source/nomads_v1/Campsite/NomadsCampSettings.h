#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Resources/NomadsResource.h"
#include "NomadsCampSettings.generated.h"

class ANomadsResourcePatch;
class UMaterialInterface;
class UStaticMesh;
enum class ENomadsSiteKind : uint8;

/**
 * Every number and art slot of the campsite, for all MS4 lanes. One asset: DA_NomadsCamp, held by the game mode.
 * Read it with UNomadsCampSettings::Get, which never returns null: without the asset you get the numbers written here.
 * An empty art slot keeps the placeholder. Direct links on purpose: whatever is set here is in the packaged game.
 * Notes: Notes/campsite-zone.md.
 */
UCLASS(BlueprintType)
class NOMADS_V1_API UNomadsCampSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Never null. */
	static const UNomadsCampSettings* Get(const UObject* WorldContext);

	/** How many nomads answer a new site of this kind. The player can change it per site. */
	int32 GetDefaultMaxNomads(ENomadsSiteKind Kind) const;

	// --- Zone and start (World) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zone", meta = (ClampMin = 100, Units = "cm")) float SiteRadius = 1500.0f;
	/** A new journey starts at most this far from the middle of the region. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start", meta = (ClampMin = 100, Units = "cm")) float StartFromMiddle = 2000.0f;
	/** Picking up what a removed stockpile left behind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loose Resources", meta = (ClampMin = 0, Units = "s")) float PickUpSecondsPerUnit = 5.0f;

	// --- Designating and painting (Build menu) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sites") TSubclassOf<AActor> CampfireClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sites") TSubclassOf<ANomadsResourcePatch> StockpileClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sites", meta = (ClampMin = 1)) int32 CampfireMaxNomads = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sites", meta = (ClampMin = 1)) int32 StockpileMaxNomads = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build Tool", meta = (ClampMin = 10, Units = "cm")) float BrushRadius = 400.0f;
	/** The most the ground may differ in height under a new site. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Build Tool", meta = (ClampMin = 0, Units = "cm")) float MaxHeightDifference = 30.0f;

	// --- Building and fuel (Behaviour, Search and sites) ---

	/** One nomad's work for a campfire. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building", meta = (ClampMin = 0, Units = "s")) float CampfireWorkSeconds = 30.0f;
	/** One nomad's work per storage slot of a stockpile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building", meta = (ClampMin = 0, Units = "s")) float StockpileWorkSecondsPerSlot = 30.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building", meta = (ClampMin = 0)) int32 CampfireRockCost = 1;
	/** Covers the first day of burning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Building", meta = (ClampMin = 0)) int32 CampfireWoodCost = 2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fuel", meta = (ClampMin = 0)) int32 WoodPerDay = 1;

	// --- Evenings and cold (Behaviour) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evenings", meta = (ClampMin = 1)) int32 PlacesPerFire = 8;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evenings", meta = (ClampMin = 0, Units = "cm")) float PlaceDistance = 250.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cold", meta = (ClampMin = 0, Units = "cm")) float WarmRadius = 400.0f;
	/** How many times faster Cold falls near a burning fire. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cold", meta = (ClampMin = 1)) float WarmFactor = 3.0f;
	/** By day, a free nomad this cold goes to the fire. Lower values are gone before it arrives. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cold", meta = (ClampMin = 1, ClampMax = 100, Units = "%")) float WarmUpFrom = 40.0f;
	/** ... when the fire is at most this far away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cold", meta = (ClampMin = 0, Units = "cm")) float WarmUpReach = 3000.0f;

	// --- Searching (Search and sites) ---

	/** Size of the squares a nomad remembers having seen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = 100, Units = "cm")) float ExploreCellSize = 400.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = 1, Units = "s")) float SearchGiveUpSeconds = 300.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = 0, Units = "s")) float SearchRetrySeconds = 120.0f;

	// --- Art. Empty = the placeholder. ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TObjectPtr<UStaticMesh> CampfireLowMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TObjectPtr<UStaticMesh> CampfireOutMesh;
	/** What lies on the ground after a stockpile is removed, per resource type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TMap<ENomadsResourceType, TObjectPtr<UStaticMesh>> LooseMeshes;
	/** Building stages, first to last. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TArray<TObjectPtr<UStaticMesh>> CampfireStageMeshes;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TArray<TObjectPtr<UStaticMesh>> StockpileStageMeshes;
	/** Placement preview and marked site. Parameters: Color, Opacity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TObjectPtr<UMaterialInterface> GhostMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Art") TObjectPtr<UMaterialInterface> ZoneEdgeMaterial;
};
