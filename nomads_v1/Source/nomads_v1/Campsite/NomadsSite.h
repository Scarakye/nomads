#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NomadsResource.h" // ENomadsResourceType
#include "NomadsSite.generated.h"

class ANomadsUnit;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ENomadsSiteKind : uint8
{
	Campfire,
	Stockpile
};

/**
 * A campfire or stockpile the player designated: one actor from the click until its removal (MS4 T2, T12, T13).
 * While unfinished it shows a see-through copy of the mesh. Finishing it spawns the real Blueprint (GetFinishedActor).
 * Campfires and stockpiles that are placed in a level (the Gym) have no site.
 *
 * Two code files, one writer each (Notes/milestones/M4-campsite.md, "Lanes"):
 *   NomadsSiteLook.cpp  (Build menu lane)       creating, finding, finishing, removing, the look
 *   NomadsSite.cpp      (Search and sites lane) materials, work, fuel, who works there
 */
UCLASS(NotBlueprintable)
class NOMADS_V1_API ANomadsSite : public AActor
{
	GENERATED_BODY()

public:
	ANomadsSite();

	// --- Creating, finding, finishing (NomadsSiteLook.cpp) ---

	/** A new unfinished site on the ground at Location. Null = it could not be made. */
	UFUNCTION(BlueprintCallable, Category = "Campsite", meta = (WorldContext = "WorldContext"))
	static ANomadsSite* Designate(const UObject* WorldContext, ENomadsSiteKind SiteKind, FVector Location);

	/** The site of an actor: the site itself, its finished fire or stockpile, or a pile on it. Null = none. */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	static ANomadsSite* FindFor(const AActor* Actor);

	UFUNCTION(BlueprintPure, Category = "Campsite")
	ENomadsSiteKind GetKind() const { return Kind; }

	UFUNCTION(BlueprintPure, Category = "Campsite")
	bool IsFinished() const { return bFinished; }

	/** The real campfire or stockpile. Null while unfinished. */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	AActor* GetFinishedActor() const { return FinishedActor.Get(); }

	/** Radius (cm) the site takes up on the ground (not the zone circle around it). */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	float GetFootprintRadius() const;

	/** Spawns the real campfire or stockpile and hides the see-through copy. Does nothing when already finished. */
	UFUNCTION(BlueprintCallable, Category = "Campsite")
	void Finish();

	/** Takes the site away, finished or not (T15). */
	UFUNCTION(BlueprintCallable, Category = "Campsite")
	void Remove();

	// --- Materials, work, fuel (NomadsSite.cpp) ---

	/** Units of this type the site still wants: to be built, or (a finished campfire) to burn tomorrow. */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	int32 GetMissing(ENomadsResourceType Type) const;

	/** Hands over up to Count units. Returns how many the site took. */
	UFUNCTION(BlueprintCallable, Category = "Campsite")
	int32 Deliver(ENomadsResourceType Type, int32 Count);

	/** Seconds of building work by one nomad (game time). Finishes the site when the work is done. */
	UFUNCTION(BlueprintCallable, Category = "Campsite")
	void AddWork(float Seconds);

	/** Building work done, 0..1. */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	float GetProgress() const;

	/** A finished campfire with fuel. */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	bool IsBurning() const;

	/** Fuel left, in days of burning (1 = one unit of wood). 0 = the fire is out. */
	UFUNCTION(BlueprintPure, Category = "Campsite")
	float GetFuel() const;

	UFUNCTION(BlueprintCallable, Category = "Campsite")
	void SetFuel(float Days);

	// --- Who works there (NomadsSite.cpp) ---

	/** bByPlayer always joins an unfinished site, raising the maximum if it is full. False = this site has nothing to do. */
	UFUNCTION(BlueprintCallable, Category = "Campsite")
	bool AddNomad(ANomadsUnit* Unit, bool bByPlayer);

	UFUNCTION(BlueprintCallable, Category = "Campsite")
	void RemoveNomad(ANomadsUnit* Unit);

	UFUNCTION(BlueprintPure, Category = "Campsite")
	TArray<ANomadsUnit*> GetNomads() const;

	UFUNCTION(BlueprintPure, Category = "Campsite")
	int32 GetNomadCount() const;

	UFUNCTION(BlueprintPure, Category = "Campsite")
	int32 GetMaxNomads() const;

	UFUNCTION(BlueprintCallable, Category = "Campsite")
	void SetMaxNomads(int32 Count);

	virtual void Tick(float DeltaSeconds) override;

protected:
	// In NomadsSiteLook.cpp: the site joins and leaves the campsite's list here.
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** The see-through copy of the campfire or stockpile, while unfinished. */
	UPROPERTY(VisibleAnywhere, Category = "Campsite")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleInstanceOnly, Category = "Campsite")
	ENomadsSiteKind Kind = ENomadsSiteKind::Campfire;

	UPROPERTY(VisibleInstanceOnly, Category = "Campsite")
	bool bFinished = false;

	TWeakObjectPtr<AActor> FinishedActor;

	// State of the building logic (NomadsSite.cpp).
	TMap<ENomadsResourceType, int32> Delivered;
	float WorkSeconds = 0.0f;
	float Fuel = 0.0f;
	int32 MaxNomads = 3;
	TArray<TWeakObjectPtr<ANomadsUnit>> Nomads;
};
