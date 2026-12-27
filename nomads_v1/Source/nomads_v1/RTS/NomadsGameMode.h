#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NomadsGameMode.generated.h"

class ANomadsUnit;
class UNomadsCampSettings;

/**
 * RTS game mode for the gym: camera pawn + RTS controller + HUD,
 * and it spawns a block of test units next to the PlayerStart.
 * Set it per level in World Settings > GameMode Override (Lvl_Gym only for now).
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANomadsGameMode();
	virtual void StartPlay() override;

	/** DA_NomadsCamp, or null. Read it through UNomadsCampSettings::Get. */
	const UNomadsCampSettings* GetCampSettings() const { return CampSettings; }

protected:
	/** Puts the tribe on the map at the start. A journey (ANomadsWorldGameMode) builds its map first. */
	virtual void StartTribe();

	/** Spawns Count nomads in a square block around Centre, feet on the NavMesh. Returns how many there are. */
	int32 SpawnNomads(int32 Count, const FVector& Centre);

	void RandomiseMorphs();

	UPROPERTY(EditAnywhere, Category = "Test Units")
	TSubclassOf<ANomadsUnit> TestUnitClass;

	/** How many units to spawn at the start. 0 = none (place them by hand instead). */
	UPROPERTY(EditAnywhere, Category = "Test Units", meta = (ClampMin = 0, ClampMax = 100))
	int32 NumTestUnits = 12;

	/** Distance between spawned units. */
	UPROPERTY(EditAnywhere, Category = "Test Units", meta = (ClampMin = 60, Units = "cm"))
	float TestUnitSpacing = 120.0f;

	/** Where the block of units is centred, relative to the PlayerStart. */
	UPROPERTY(EditAnywhere, Category = "Test Units")
	FVector TestUnitOffset = FVector(400.0f, 0.0f, 0.0f);

	/** How far (cm) from each spawn point to search for walkable NavMesh. Z is up/down. */
	UPROPERTY(EditAnywhere, Category = "Test Units")
	FVector SpawnNavSnapExtent = FVector(200.0f, 200.0f, 500.0f);

	/**
	 * On map start every nomad (spawned here or placed by hand) gets a random palette + marking from the existing morph
	 * library (DA_NomadMorphs). No inheritance rules. OFF = every nomad keeps its Original look.
	 * Chances: Gen Tool morph pools in DA_NomadGenetics (equal chances while they are empty). Notes/morph-pilot.md.
	 */
	UPROPERTY(EditAnywhere, Category = "Random Morphs")
	bool bRandomMorphsOnStart = true;

	/** 0 = a new random mix every play (the seed used is logged). Any other number = the same mix every play. */
	UPROPERTY(EditAnywhere, Category = "Random Morphs")
	int32 MorphSeed = 0;

	/** DA_NomadsCamp: every number and art slot of the campsite. */
	UPROPERTY(EditAnywhere, Category = "Campsite")
	TObjectPtr<UNomadsCampSettings> CampSettings;
};
