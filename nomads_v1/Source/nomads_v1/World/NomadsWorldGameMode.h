#pragma once

#include "CoreMinimal.h"
#include "NomadsGameMode.h"
#include "NomadsWorldGameMode.generated.h"

class UNomadsWorldData;

/**
 * Game mode of Lvl_World: like the Gym's, but the map is generated first and the tribe is spawned at its camp.
 * Use the Blueprint child BP_NomadsWorldGameMode: it holds the link to DA_NomadsWorld.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsWorldGameMode : public ANomadsGameMode
{
	GENERATED_BODY()

public:
	ANomadsWorldGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	/** The journey calls this when the first map can be walked on. */
	void SpawnTribeAt(const FVector& Camp);

protected:
	virtual void StartTribe() override;

	/** DA_NomadsWorld. */
	UPROPERTY(EditAnywhere, Category = "Journey")
	TObjectPtr<UNomadsWorldData> WorldData;

	/** 0 = a new random world every journey. Any other number = always that world. "?Seed=5" in the level's address wins. */
	UPROPERTY(EditAnywhere, Category = "Journey")
	int32 FixedWorldSeed = 0;
};
