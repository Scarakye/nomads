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

	/** The nearest resource of this type the nomad knows of, in that area. Null = it knows of none.
	 *  Except: one to leave out, e.g. a resource it just failed to reach. */
	ANomadsResource* FindKnown(ENomadsResourceType Type, ENomadsSearchArea Area = ENomadsSearchArea::Anywhere,
		const AActor* Except = nullptr) const;

	/** A job (building, a fire) lacks this type and the nomad knows none: search for it. Clear it when the job ends. */
	void SetJobWant(ENomadsResourceType Type) { JobWant = Type; }
	void ClearJobWant() { JobWant.Reset(); }

	/** The nomad should be exploring now: a need or a job wants a type it knows no source of, and it is not waiting to retry. */
	bool ShouldSearch() const;

	/** What it is searching for (a need comes before a job). False = nothing. */
	bool GetWanted(ENomadsResourceType& OutType) const;

	/** The next place to walk to: reachable ground it has not seen, ahead of it if possible. False = none left anywhere.
	 *  For a need that is not urgent, only ground inside the campsite zone counts.
	 *  A call checks only a few paths. When they all fail and cells remain, it returns true with the nomad's own spot. */
	bool GetExploreGoal(FVector& OutGoal);

	bool HasSeen(const FVector& Point) const { return SeenCells.Contains(ToCell(Point)); }
	/** Ticks a place off without seeing it (it could not be walked to). */
	void MarkSeen(const FVector& Point) { SeenCells.Add(ToCell(Point)); }

	/** The Search task reports its start and its end. bGaveUp: nothing found, so wait (and say so in the log). */
	void BeginSearch();
	void EndSearch(bool bGaveUp);

	/** A search that found nothing for this long is given up. */
	float GetMaxSearchSeconds() const;

	/** Forgets which ground was seen (a new map). */
	void ForgetGround();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** What a need or the job wants and no source is known of, whether or not it may search right now. */
	bool GetNeedWanted(ENomadsResourceType& OutType) const;
	bool IsBlocked(ENomadsResourceType Type) const;
	float GetCellSize() const;
	FIntPoint ToCell(const FVector& Point) const;

	/** A search that was given up: no new one before Until. A search kept inside the zone doesn't block an urgent one. */
	struct FGiveUp
	{
		double Until = 0.0;
		bool bZoneOnly = false;
	};

	TSet<FIntPoint> SeenCells;
	/** Unseen cells found to have no way there, during this search. Not "seen": the next search tries them again. */
	TSet<FIntPoint> NoWayCells;
	TOptional<ENomadsResourceType> JobWant;
	TMap<ENomadsResourceType, FGiveUp> GivenUp;
	ENomadsResourceType SearchingFor = ENomadsResourceType::Water;
	bool bSearching = false;
	bool bZoneOnly = false;
};
