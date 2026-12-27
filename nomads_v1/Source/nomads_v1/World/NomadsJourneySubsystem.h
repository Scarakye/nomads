#pragma once

#include "CoreMinimal.h"
#include "Memory/NomadsMemoryComponent.h"
#include "NomadsWorldTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "NomadsJourneySubsystem.generated.h"

class ANomadsMap;
class UStaticMesh;
enum class ENomadsSiteKind : uint8;
class ANomadsResourcePatch;
class ANomadsTimeWeather;
class ANomadsUnit;
class ANomadsWorldGameMode;
class AStaticMeshActor;
class UNomadsWorldData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNomadsJourneyPhaseChanged, ENomadsJourneyPhase, OldPhase, ENomadsJourneyPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNomadsMapReady, FIntPoint, Map);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNomadsTribeDied);

/**
 * The journey: which world, which map, where the tribe is going, and what happened so far (MS3 T20 to T25).
 * It belongs to the level: opening Lvl_World again is a new journey with nothing left over from the last one.
 * Changing map happens inside the level: black screen, old ground gone, new ground, NavMesh, screen back. The nomads are never
 * destroyed, so everything they are and carry stays by itself. Notes: Notes/world-maps.md.
 */
UCLASS()
class NOMADS_V1_API UNomadsJourneySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null in the menu. In the Gym it exists, but IsJourney() is false. */
	UFUNCTION(BlueprintPure, Category = "Journey", meta = (WorldContext = "WorldContext"))
	static UNomadsJourneySubsystem* Get(const UObject* WorldContext);

	/** Opens Lvl_World with a new world. Seed 0 = random. */
	UFUNCTION(BlueprintCallable, Category = "Journey", meta = (WorldContext = "WorldContext"))
	static void StartJourney(const UObject* WorldContext, int32 Seed = 0);

	/** Opens Lvl_Menu. The journey ends. */
	UFUNCTION(BlueprintCallable, Category = "Journey", meta = (WorldContext = "WorldContext"))
	static void ReturnToMenu(const UObject* WorldContext);

	UFUNCTION(BlueprintPure, Category = "Journey") bool IsJourney() const { return bJourney; }
	/** OnMap in the Gym. */
	UFUNCTION(BlueprintPure, Category = "Journey") ENomadsJourneyPhase GetPhase() const { return Phase; }
	UFUNCTION(BlueprintPure, Category = "Journey") int32 GetWorldSeed() const { return WorldSeed; }
	/** X = maps to the north, Y = maps to the east. (0, 0) is the south-west corner. */
	UFUNCTION(BlueprintPure, Category = "Journey") FIntPoint GetWorldSize() const;
	UFUNCTION(BlueprintPure, Category = "Journey") FIntPoint GetCurrentMap() const { return CurrentMap; }
	UFUNCTION(BlueprintCallable, Category = "Journey") FNomadsMapInfo GetMapInfo(FIntPoint Map) const;

	/** Sends the tribe to a neighbouring map: everyone packs and walks to that edge. False = refused, OutWhyNot says why. */
	UFUNCTION(BlueprintCallable, Category = "Journey") bool RequestTravel(FIntPoint Map, FText& OutWhyNot);
	/** Possible until the map changes. */
	UFUNCTION(BlueprintCallable, Category = "Journey") bool CancelTravel();
	/** "Packing 4/6". Ready = packed and at the edge. */
	UFUNCTION(BlueprintCallable, Category = "Journey") void GetReadyCount(int32& OutReady, int32& OutAlive) const;
	/** Where the tribe going to TravelTarget goes. Only while packing, walking or changing map. */
	UFUNCTION(BlueprintPure, Category = "Journey") FIntPoint GetTravelTarget() const { return TravelTarget; }

	/** Where the tribe arrived on this map (first map: the camp). For the camera, from OnMapReady on. */
	UFUNCTION(BlueprintPure, Category = "Journey") FVector GetArrivalPoint() const { return ArrivalPoint; }
	/** False = a dead nomad whose body lies on another map. */
	UFUNCTION(BlueprintPure, Category = "Journey") bool IsOnThisMap(const ANomadsUnit* Nomad) const;
	UFUNCTION(BlueprintCallable, Category = "Journey") FNomadsJourneyStats GetStats() const;
	/** All the ground, 128 x 96 m on every map. Lowest Z = the ground at the edge, highest Z = the highest ground. */
	UFUNCTION(BlueprintPure, Category = "Journey") FBox GetMapBounds() const;

	UPROPERTY(BlueprintAssignable, Category = "Journey") FNomadsJourneyPhaseChanged OnPhaseChanged;
	/** The map can be played: NavMesh done, everyone in place. Always comes, also when something went wrong. */
	UPROPERTY(BlueprintAssignable, Category = "Journey") FNomadsMapReady OnMapReady;
	UPROPERTY(BlueprintAssignable, Category = "Journey") FNomadsTribeDied OnTribeDied;

	// ---- For the nomads (ANomadsUnit) ----

	/** The stockpile of this map, or null. */
	UFUNCTION(BlueprintPure, Category = "Journey|Nomads") ANomadsResourcePatch* GetStockpile() const;
	/** This nomad's own spot at the edge, on the NavMesh. */
	UFUNCTION(BlueprintPure, Category = "Journey|Nomads") FVector GetLeaveSpot(const ANomadsUnit* Nomad) const;
	UFUNCTION(BlueprintPure, Category = "Journey|Nomads") bool IsAtLeaveEdge(const ANomadsUnit* Nomad) const;
	UFUNCTION(BlueprintPure, Category = "Journey|Nomads") ENomadsPackMode GetPackMode() const;
	/** Units that went into a bag. Does nothing in the Gym. */
	void NotifyGathered(ENomadsResourceType Type, int32 Count);
	/** Call it after the nomad counts as dead. Does nothing in the Gym. */
	void NotifyDied(ANomadsUnit* Nomad, const FText& Cause);

	// ---- Cheats, for tests ----

	/** Straight to any map of the world, without packing or walking. */
	UFUNCTION(BlueprintCallable, Category = "Journey|Cheat") bool CheatGoToMap(FIntPoint Map);
	/** Starts over in the world of this seed, on map (0, 0), with the same nomads. */
	UFUNCTION(BlueprintCallable, Category = "Journey|Cheat") bool CheatNewWorld(int32 Seed);
	/** Works out all maps of Count worlds as plain data and checks them. Builds nothing. */
	UFUNCTION(BlueprintCallable, Category = "Journey|Cheat") void CheckLayouts(int32 FirstSeed, int32 Count, int32& OutMaps, TArray<FString>& OutProblems) const;
	/** Middle of the place where the tribe leaves through this edge. */
	UFUNCTION(BlueprintCallable, Category = "Journey|Cheat") FVector GetGatePoint(ENomadsMapEdge Edge) const;
	/** Real seconds the last map change took, black screen included, and how much of it the NavMesh needed. */
	UFUNCTION(BlueprintCallable, Category = "Journey|Cheat") void GetLastChangeSeconds(float& OutTotal, float& OutNavMesh) const;

	// ---- For ANomadsWorldGameMode ----

	/** As early as possible, so that everybody else sees a journey that is loading. */
	void Prepare(const UNomadsWorldData* NewData, int32 Seed);
	/** Builds the first map. The tribe is spawned when its NavMesh is done. */
	void Begin();

	// UTickableWorldSubsystem
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UNomadsJourneySubsystem, STATGROUP_Tickables); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** The steps of a map change, one after the other. */
	enum class EChangeStep : uint8 { None, Blackout, Settle, NavMesh };

	/** What a nomad's walk to the edge looks like, to notice a stuck one. */
	struct FWalk
	{
		float Closest = TNumericLimits<float>::Max();
		float Seconds = 0.0f;
	};

	/** A finished campfire or stockpile the tribe left behind (T8). Unfinished sites are not kept. */
	struct FSiteRecord
	{
		ENomadsSiteKind Kind;
		FVector Location = FVector::ZeroVector;
		TMap<ENomadsResourceType, int32> Stock;
	};
	/** A heap left on the ground. */
	struct FLooseRecord
	{
		ENomadsResourceType Type;
		int32 Amount = 0;
		FVector Location = FVector::ZeroVector;
		TWeakObjectPtr<UStaticMesh> PileLook;
		FVector PileScale = FVector::OneVector;
	};

	/** One visited map, as the tribe left it. Things go by their number in the layout: the actors themselves are gone. */
	struct FMapRecord
	{
		/** On the game clock. */
		double LeftOnDay = 0.0;
		/** Units left per thing. 0 = used up, -1 = not a resource. Empty = nobody has left this map yet. */
		TArray<int32> Amounts;
		/** Per thing: the part of a unit (below 1) that has grown but doesn't show yet. Kept from visit to visit, so many short absences add up. */
		TArray<float> Owed;
		TArray<FSiteRecord> Sites;
		TArray<FLooseRecord> Loose;
		/** Per stockpile or heap of plants, by its place: the part of a unit that has spoiled but is still counted. */
		TMap<FIntPoint, float> SpoilOwed;
		TMap<TObjectKey<ANomadsUnit>, TMap<int32, FNomadsMemory>> Memories;
	};

	struct FDeath
	{
		FText Name;
		int32 Number = 0;
		FText Cause;
		int32 Day = 0;
		/** The exact moment, for the decay. */
		double DiedOn = 0.0;
		FIntPoint Map = FIntPoint::ZeroValue;
		TWeakObjectPtr<ANomadsUnit> Body;
		FVector Ground = FVector::ZeroVector;
		float Yaw = 0.0f;
		/** The skeleton or dust that is shown instead of the body. */
		TWeakObjectPtr<AStaticMeshActor> Remains;
	};

	void SetPhase(ENomadsJourneyPhase NewPhase);
	bool CanTravel(FIntPoint Map, FText& OutWhyNot) const;
	bool FindEdgeTo(FIntPoint Map, ENomadsMapEdge& OutEdge) const;
	void GiveLeaveSpots(ENomadsMapEdge Edge);
	void UpdateLeaving(float DeltaTime);

	void BeginChange(FIntPoint Map);
	void UpdateChange();
	void SwapMap();
	void BuildMap(FIntPoint Map);
	/** Writes down the current map before it goes away. Takes the nomads' memories of it. */
	void SaveMap();
	/** Puts the current map back to how it was left, plus what the days away have changed. */
	void RestoreMap();
	/** Campfires, stockpiles and heaps. Needs the NavMesh, so it runs when the map change finishes. */
	void RestoreCamp();
	/** Gives the nomads back what they knew about these things; Things[i] is thing number First + i. */
	void RestoreMemoriesOf(const FMapRecord& Record, int32 First, const TArray<AActor*>& Things);
	/** What is left of stored or heaped plants after DaysAway. */
	int32 SpoilPlants(int32 Count, const FVector& Place, FMapRecord& Record, double DaysAway) const;
	/** Bodies on this map: as they are, then a skeleton, then dust. The ones on other maps are hidden. */
	void UpdateBodies();
	void FinishChange(bool bNavMeshDone);

	/** Places for Count nomads: rows of six across Inward, the first row at Front, the next ones further in. */
	TArray<FVector> MakeRows(const FVector& Front, const FVector& Inward, int32 Count) const;
	bool FindGround(const FVector& Around, FVector& OutGround) const;
	void PutNomad(ANomadsUnit& Nomad, const FVector& Ground, float Yaw) const;
	/** In the order of their numbers. */
	TArray<ANomadsUnit*> GetNomads(bool bAliveOnly) const;
	double GetDay() const;
	ANomadsWorldGameMode* GetGameMode() const;

	UPROPERTY() TObjectPtr<const UNomadsWorldData> Data;
	UPROPERTY() TObjectPtr<ANomadsMap> MapActor;

	bool bJourney = false;
	int32 WorldSeed = 0;
	/** The seed for CheatNewWorld's map change. 0 = stay in this world. */
	int32 NextWorldSeed = 0;
	ENomadsJourneyPhase Phase = ENomadsJourneyPhase::OnMap;
	FIntPoint CurrentMap = FIntPoint::ZeroValue;
	FIntPoint TravelTarget = FIntPoint::ZeroValue;
	FVector ArrivalPoint = FVector::ZeroVector;
	TMap<FIntPoint, FMapRecord> Records;

	// Leaving
	TMap<TObjectKey<ANomadsUnit>, FVector> LeaveSpots;
	TMap<TObjectKey<ANomadsUnit>, FWalk> Walks;
	float SecondsSinceCheck = 0.0f;
	float SecondsSinceBodies = 0.0f;

	// Changing map. Times are real time: the game speed doesn't matter.
	EChangeStep Step = EChangeStep::None;
	double StepStarted = 0.0;
	double ChangeStarted = 0.0;
	int32 FramesLeft = 0;
	bool bFirstMap = false;
	float LastChangeSeconds = 0.0f;
	float LastNavMeshSeconds = 0.0f;

	// What happened
	TMap<ENomadsResourceType, int32> Gathered;
	TMap<TObjectKey<ANomadsUnit>, FDeath> Deaths;
	/** The day of the last death. Below 0 = somebody is alive. */
	double EndDay = -1.0;
};
