#pragma once

#include "CoreMinimal.h"
#include "Campsite/NomadsPaintedArea.h"
#include "Campsite/NomadsSite.h"
#include "Subsystems/WorldSubsystem.h"
#include "NomadsCampsite.generated.h"

class AHUD;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FNomadsZoneChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNomadsSiteEvent, ANomadsSite*, Site);

/**
 * The campsite of the current map (MS4 T4): the designated sites and the zone they and the painted ground make.
 * Gym and journey. Only sites designated by the player count: fires and stockpiles that stand in a level make no zone.
 * Notes: Notes/campsite-zone.md.
 */
UCLASS()
class NOMADS_V1_API UNomadsCampsite : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Campsite", meta = (WorldContext = "WorldContext"))
	static UNomadsCampsite* Get(const UObject* WorldContext);

	// ---- The zone ----

	UFUNCTION(BlueprintPure, Category = "Campsite") bool HasZone() const;
	/** In a site's circle or on painted ground. No zone = true everywhere, so callers need no special case. Cheap: no NavMesh search. */
	UFUNCTION(BlueprintPure, Category = "Campsite") bool IsInside(const FVector& Point) const;
	/** Any part of the actor counts, so a pond is inside when its shore is. */
	UFUNCTION(BlueprintPure, Category = "Campsite") bool IsActorInside(const AActor* Actor) const;
	/** The way back in. No zone, or already inside = From. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") FVector GetClosestPointInside(const FVector& From) const;
	/** A reachable point in the zone, at most MaxDistance from Near. False = none found, or no zone. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") bool FindRandomPointInside(const FVector& Near, float MaxDistance, FVector& OutPoint) const;
	/** T5. Never touches the circles. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") void PaintZone(const FVector& Point, float Radius, bool bErase);

	// ---- The edge ----

	/** True while the Build menu is open. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") void SetZoneShown(bool bShown);
	/** Pairs of points on the ground. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") void GetZoneEdge(TArray<FVector>& OutLines) const;
	/** For ANomadsHUD::DrawHUD, every frame. Draws nothing while the zone is hidden. */
	void DrawZoneEdge(AHUD& HUD) const;

	// ---- Sites ----

	/** ANomadsSite calls this from BeginPlay, with its kind and place already set. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") void AddSite(ANomadsSite* Site);
	/** ANomadsSite calls this from EndPlay. Only takes it off the list: also right when the map is unloaded. */
	void ForgetSite(ANomadsSite* Site);
	/** T15, what ANomadsSite::Remove calls. Destroys the site, finished or not. Its circle leaves the zone, a stockpile's contents stay as loose resources. */
	UFUNCTION(BlueprintCallable, Category = "Campsite") void RemoveSite(ANomadsSite* Site);
	/** ANomadsSite calls this from Finish(). */
	void NotifySiteFinished(ANomadsSite* Site);
	UFUNCTION(BlueprintPure, Category = "Campsite") TArray<ANomadsSite*> GetSites() const;
	UFUNCTION(BlueprintCallable, Category = "Campsite") ANomadsSite* FindNearestSite(const FVector& From, ENomadsSiteKind Kind, bool bFinished) const;

	// ---- Loose resources ----

	/** Seconds to pick up one unit. 0 = not a loose resource: it takes the usual time. */
	UFUNCTION(BlueprintPure, Category = "Campsite") float GetPickUpSecondsPerUnit(const AActor* Resource) const;

	UPROPERTY(BlueprintAssignable, Category = "Campsite") FNomadsZoneChanged OnZoneChanged;
	UPROPERTY(BlueprintAssignable, Category = "Campsite") FNomadsSiteEvent OnSiteAdded;
	UPROPERTY(BlueprintAssignable, Category = "Campsite") FNomadsSiteEvent OnSiteFinished;
	UPROPERTY(BlueprintAssignable, Category = "Campsite") FNomadsSiteEvent OnSiteRemoved;

	// ---- Cheats, for tests ----

	/** A site without the player or the builders. bFinished = it stands at once (a fire burns, a stockpile stores). */
	UFUNCTION(BlueprintCallable, Category = "Campsite|Cheat") ANomadsSite* CheatPlaceSite(ENomadsSiteKind Kind, const FVector& Location, bool bFinished);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UPROPERTY() TArray<TObjectPtr<ANomadsSite>> Sites;
	FNomadsPaintedArea Painted;
	bool bZoneShown = false;
};
