#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SidePanel/NomadsSidePanelSource.h"
#include "UObject/ObjectKey.h"
#include "NomadsMemoryComponent.generated.h"

/** Something on the map worth remembering, with its outline seen from above. */
struct FNomadsPointOfInterest
{
	AActor* Actor = nullptr;
	FBox2D Bounds = FBox2D(ForceInit);
};

/** One thing a nomad remembers: what, where, when, and how much was left. */
USTRUCT(BlueprintType)
struct FNomadsMemory
{
	GENERATED_BODY()

	/** "Tree", "Stockpile", "Wet area"... (GetPointName) */
	UPROPERTY(BlueprintReadOnly, Category = "Memory")
	FString Name;

	/** Centre of the thing, seen from above (height is not remembered). */
	UPROPERTY(BlueprintReadOnly, Category = "Memory")
	FVector2D Location = FVector2D::ZeroVector;

	/** Units left when last seen. -1 = not something that runs out. */
	UPROPERTY(BlueprintReadOnly, Category = "Memory")
	int32 Amount = -1;

	/** Game time (seconds) of the last look. */
	UPROPERTY(BlueprintReadOnly, Category = "Memory")
	double LastSeen = 0.0;

	/** The nomad is looking at it right now. */
	UPROPERTY(BlueprintReadOnly, Category = "Memory")
	bool bInView = false;

	FBox2D Bounds = FBox2D(ForceInit);
	double FirstSeen = 0.0;
};

/**
 * What ONE nomad remembers seeing itself: resources, work sites, stockpiles, campfires and status areas.
 * Default component "Memory" of ANomadsUnit. ANomadsDiscovery (the fog of war) calls Look() with the nomad's vision circle.
 * New things are written to the activity log; the HUD's Memories tab lists everything (INomadsSidePanelSource).
 * Nothing acts on memories yet, except that remembered places stay visible in the fog. Notes: Notes/discovery-memory.md.
 */
UCLASS(ClassGroup = "Nomads", meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadsMemoryComponent : public UActorComponent, public INomadsSidePanelSource
{
	GENERATED_BODY()

public:
	UNomadsMemoryComponent();

	/** Everything remembered, last seen first. */
	UFUNCTION(BlueprintCallable, Category = "Memory")
	TArray<FNomadsMemory> GetMemories() const;

	UFUNCTION(BlueprintPure, Category = "Memory")
	bool Remembers(const AActor* Actor) const;

	/** Wipes the memory (death; also handy for tests). Things in view are remembered again at the next look. */
	UFUNCTION(BlueprintCallable, Category = "Memory")
	void ForgetEverything();

	/** For tests: remembers everything that stands on the map now. */
	UFUNCTION(BlueprintCallable, Category = "Memory")
	void RememberEverything();

	/** For a map change (MS3 T23): hands over everything remembered of the old map and starts empty. */
	TMap<TObjectKey<AActor>, FNomadsMemory> TakeMemories();
	/** Puts memories of this map back, tied to the things that stand there now. No log lines: nothing here is new. */
	void RestoreMemories(TMap<TObjectKey<AActor>, FNomadsMemory>&& Known);

	/**
	 * One look around: adds or updates every point within Radius of Eye (flat distance to its edge), and forgets
	 * remembered things that are gone if their place is in view.
	 */
	void Look(const FVector2D& Eye, float Radius, TConstArrayView<FNomadsPointOfInterest> Points);

	const TMap<TObjectKey<AActor>, FNomadsMemory>& GetMemoryMap() const { return Memories; }

	/** Everything on the map that nomads can remember. Add new kinds here and in GetPointName. */
	static void FindPointsOfInterest(UWorld& World, TArray<FNomadsPointOfInterest>& OutPoints);

	/** What the player calls a thing on the map: "Tree", "Rock", "Grass", "Stockpile"... The Memories tab makes one line per name. */
	static FString GetPointName(const AActor& Actor);

	/** Outline of an actor seen from above: its visible meshes, or its position if it has none. */
	static FBox2D GetBoundsFromAbove(const AActor& Actor);

	// --- INomadsSidePanelSource: the Memories tab ---
	virtual FText GetSidePanelTitle() const override;
	virtual int32 GetSidePanelOrder() const override { return 50; }
	virtual void GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const override;

protected:
	/** At least this long between two "Remembers ..." log lines. Things seen in between share the next line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = 0, Units = "s"))
	float LogPauseSeconds = 5.0f;

private:
	void LogNewMemories(double Now);

	/** The key survives the actor, so a remembered thing can turn out to be gone. */
	TMap<TObjectKey<AActor>, FNomadsMemory> Memories;
	TArray<FString> NamesToLog;
	double LastLogTime = -1.0; // below 0 = nothing logged yet
};
