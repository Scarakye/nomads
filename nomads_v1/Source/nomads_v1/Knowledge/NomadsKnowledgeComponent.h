#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "SidePanel/NomadsSidePanelSource.h"
#include "NomadsKnowledgeComponent.generated.h"

class ANomadsUnit;
class ANomadsResource;

/** One thing a nomad has learned: a tag and how far along it is (0-100 %). */
USTRUCT(BlueprintType)
struct FNomadKnowledgeEntry
{
	GENERATED_BODY()

	/** Which knowledge (Knowledge.Gather.Plants, Knowledge.Status.Burned...). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Knowledge")
	FGameplayTag Tag;

	/** Experience in percent, 0-100. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Knowledge")
	float Experience = 0.0f;
};

/** Per-knowledge tuning. Knowledge with no rule uses the component's defaults. */
USTRUCT(BlueprintType)
struct FNomadKnowledgeRule
{
	GENERATED_BODY()

	/** Experience (percent) gained per second spent on this activity (1/60 = 1 % per 60 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0))
	float ExperiencePerSecond = 1.0f / 60.0f;

	/** Name shown in the list. Empty = made from the tag's last part (Knowledge.Gather.Plants -> "Gather Plants"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge")
	FText DisplayName;
};

/** A knowledge entry gained its first experience (bNew) or grew. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNomadKnowledgeChanged, FGameplayTag, Tag, float, NewExperience, bool, bNew);

/**
 * What one nomad has learned by doing things. Each knowledge tag (Knowledge.*) is created the first time the nomad
 * spends time on it, and grows by ExperiencePerSecond every second spent, capped at 100 %. Labels/numbers only: no effects yet.
 *
 * Sources (all checked by this component itself; nothing to call):
 *  - Own task: working a resource or work site (state Gathering + within reach of its target).
 *    x SharedWorkExpMultiplier while at least one other nomad works the same resource actor.
 *  - Watching (batch 3): a nomad in the Watching state (it chose to watch; ANomadsUnit::GetWatchTarget) gains
 *    WatchExpFraction of that worker's gain, on the worker's tag, while within WatchRange and the worker is working.
 *  - Status effects (and Tired) for as long as the nomad has them.
 * Other systems can add time with AddExperienceTime(Tag, Seconds). Tags are free: any tag under Knowledge.* works.
 *
 * Design: Notes/nomad-knowledge.md (section "Batch 2" for watching and the shared boost).
 */
UCLASS(ClassGroup = (Nomads), meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadKnowledgeComponent : public UActorComponent, public INomadsSidePanelSource
{
	GENERATED_BODY()

public:
	UNomadKnowledgeComponent();

	/**
	 * Adds Seconds of practice to a knowledge tag, creating it on first use. Gain = Seconds * ExperiencePerSecond of its rule.
	 * Returns the new experience (0-100).
	 */
	UFUNCTION(BlueprintCallable, Category = "Knowledge")
	float AddExperienceTime(FGameplayTag Tag, float Seconds);

	/** Experience (0-100) of a tag; 0 if the nomad has never touched it. */
	UFUNCTION(BlueprintPure, Category = "Knowledge")
	float GetExperience(FGameplayTag Tag) const;

	UFUNCTION(BlueprintPure, Category = "Knowledge")
	bool HasKnowledge(FGameplayTag Tag) const { return FindEntry(Tag) != nullptr; }

	/** Everything learned so far, in the order it was first learned. */
	UFUNCTION(BlueprintPure, Category = "Knowledge")
	const TArray<FNomadKnowledgeEntry>& GetKnowledge() const { return Entries; }

	/** Display name of a tag (rule's DisplayName, or built from the tag). */
	UFUNCTION(BlueprintPure, Category = "Knowledge")
	FString GetDisplayName(FGameplayTag Tag) const;

	/** One line per knowledge entry, e.g. "Gather Plants 14%". Used by the left-edge list. */
	UFUNCTION(BlueprintCallable, Category = "Knowledge")
	void BuildDisplayLines(TArray<FString>& OutLines) const;

	// --- INomadsSidePanelSource: section "Knowledge" in the left-edge panel, below Genetics (order 200) ---
	virtual FText GetSidePanelTitle() const override;
	virtual int32 GetSidePanelOrder() const override { return 100; } // shown before Genetics (200)
	virtual void GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const override;

	/** Fires when an entry is created or grows. */
	UPROPERTY(BlueprintAssignable, Category = "Knowledge")
	FNomadKnowledgeChanged OnKnowledgeChanged;

	/**
	 * Experience gain per second for knowledge with no rule, from own tasks and status effects
	 * (percent per second; 1/60 = 1 % per 60 s, so 100 minutes to reach 100 %).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0))
	float DefaultExperiencePerSecond = 1.0f / 60.0f;

	/** Watching: learning stops while the watched nomad is further than this (cm). Starting to watch: the unit's WatchStartRange. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0, Units = "cm"))
	float WatchRange = 500.0f;

	/** Watching: share of the worker's experience gain that the watcher gets (0.2 = 20 %; 0 = no learning by watching). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0))
	float WatchExpFraction = 0.2f;

	/** Experience multiplier for each nomad while 2 or more nomads work the same resource (flat: a third adds nothing). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0))
	float SharedWorkExpMultiplier = 1.1f;

	/** Knowledge-panel colour of an entry that is growing right now ([Doing], [Watching], [Affected]). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge")
	FColor ActiveLineColor = FColor(110, 230, 110);

	/** Decimal places in the knowledge list (1 = "Gather Plants 0.4%"; 0 = whole numbers). Rounded down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0, ClampMax = 3))
	int32 DisplayDecimals = 1;

	/** Tuning per knowledge tag. Add a row to change one entry's speed or name; others use the default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge")
	TMap<FGameplayTag, FNomadKnowledgeRule> Rules;

	/**
	 * Turn off to stop learning from own tasks (gathering, work sites), e.g. for units that don't gather.
	 * Such a unit also can't be watched and doesn't count for the shared boost.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge")
	bool bLearnFromGathering = true;

	/** Turn off to stop learning from status effects (and tiredness) the nomad has. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge")
	bool bLearnFromStatusEffects = true;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Knowledge")
	TArray<FNomadKnowledgeEntry> Entries;

	// --- Live state, shown in the Details panel during PIE. Other nomads read TaskTag / TaskExpPerSecond / WorkedResource. ---

	/** Knowledge this nomad is earning from its own task right now (empty = not working). */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Knowledge")
	FGameplayTag TaskTag;

	/** Experience per second this nomad is earning from its own task right now (includes the shared boost). */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Knowledge")
	float TaskExpPerSecond = 0.0f;

	/** The working nomad this one is learning from by watching (empty = none). */
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Knowledge")
	TWeakObjectPtr<ANomadsUnit> WatchedWorker;

	/** Resource this nomad is working right now (null = not working). Used for the shared boost. */
	TWeakObjectPtr<const ANomadsResource> WorkedResource;

	/** True while TaskExpPerSecond includes the shared boost (panel: "[Doing] (Bonus: Shared)"). */
	bool bTaskShared = false;

	/** Knowledge gained by watching right now (empty = none). */
	FGameplayTag WatchTag;

	/** Status-effect knowledge growing right now (panel: "[Affected]"). */
	TArray<FGameplayTag> ActiveStatusTags;

	/** "[Doing]", "[Doing] (Bonus: Shared)", "[Watching]", "[Affected]" or empty for an entry. */
	FString GetActivityTag(FGameplayTag Tag) const;

	const FNomadKnowledgeEntry* FindEntry(FGameplayTag Tag) const;

	/** Experience per second of a tag for this nomad: its rule, else DefaultExperiencePerSecond. */
	float GetExperiencePerSecond(FGameplayTag Tag) const;

	/** Adds experience (percent) to a tag directly, creating it on first use. Returns the new experience (0-100). */
	float AddExperienceAmount(FGameplayTag Tag, float Amount);

	/** Own task: gathering / work site, with the shared boost. Updates TaskTag, TaskExpPerSecond and WorkedResource. */
	void LearnFromOwnTask(const ANomadsUnit& Unit, float DeltaTime);

	/** Watching: in the Watching state, learns from the unit's watch target while it works within WatchRange. */
	void LearnFromWatching(const ANomadsUnit& Unit, float DeltaTime);

	/** Status effects (and Tired) the nomad has right now. */
	void LearnFromStatusEffects(const ANomadsUnit& Unit, float DeltaTime);
};
