#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NomadsResource.h"
#include "NomadsSearchComponent.generated.h"

/** Which part of the region FindKnown looks in. Without a campsite zone everything counts as inside. */
enum class ENomadsSearchArea : uint8
{
	Anywhere,
	InsideZone,
	OutsideZone
};

/**
 * Searching for resources nobody has discovered yet, for one nomad (MS4 T14, T16). Added to ANomadsUnit as the default
 * component "Search". "Known" = the nomad's Memory component remembers it (what it sees is in there too).
 * Explores ground it has not seen yet until something it wants turns up. Notes: Notes/campsite-search.md.
 */
UCLASS(ClassGroup = "Nomads", meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadsSearchComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNomadsSearchComponent();

	/** The nearest resource of this type the nomad knows of, in that area. Null = it knows of none. */
	ANomadsResource* FindKnown(ENomadsResourceType Type, ENomadsSearchArea Area = ENomadsSearchArea::Anywhere) const;

	/** A job (building, a fire) lacks this type and the nomad knows none: search for it. Clear it when the job ends. */
	void SetJobWant(ENomadsResourceType Type) { JobWant = Type; }
	void ClearJobWant() { JobWant.Reset(); }

	/** The nomad should be exploring now: a need or a job wants a type it knows no source of, and it is not waiting to retry. */
	bool ShouldSearch() const;

	/** What it is searching for (a need comes before a job). False = nothing. */
	bool GetWanted(ENomadsResourceType& OutType) const;

	/** The next place to walk to: the nearest reachable ground it has not seen. False = none left. */
	bool GetExploreGoal(FVector& OutGoal);

	/** The Search task reports its start and its end. bGaveUp: nothing found, so wait RetrySeconds (and say so in the log). */
	void BeginSearch();
	void EndSearch(bool bGaveUp);

	/** A search that found nothing for this long is given up. */
	float GetMaxSearchSeconds() const { return MaxSearchSeconds; }

	/** Forgets which ground was seen (a new map). */
	void ForgetGround() { SeenCells.Reset(); }

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Tuning (placeholders; edit on BP_NomadsUnit -> Search) ---

	/** Side of one square of "ground I have seen". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = 100, Units = "cm"))
	float CellSize = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = 1, Units = "s"))
	float MaxSearchSeconds = 300.0f;

	/** After giving up, no new search for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Search", meta = (ClampMin = 0, Units = "s"))
	float RetrySeconds = 120.0f;

private:
	TSet<FIntPoint> SeenCells;
	TOptional<ENomadsResourceType> JobWant;
	double RetryAt = 0.0;
};
