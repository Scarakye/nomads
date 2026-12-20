#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "SidePanel/NomadsSidePanelSource.h"
#include "NomadsKnowledgeComponent.generated.h"

class ANomadsUnit;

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

	/** Experience (percent) gained per second spent on this activity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0))
	float ExperiencePerSecond = 2.0f;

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
 * Sources of time:
 *  - Gathering: this component watches the unit itself (state Gathering + within reach of its target). Nothing to call.
 *  - Anything else (points of interest, status effects): call AddExperienceTime(Tag, Seconds) each frame the activity lasts,
 *    or use the helpers on a status/area system. Tags are free: any tag under Knowledge.* works.
 *
 * Design: Notes/nomad-knowledge.md.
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

	/** Experience gain per second for knowledge with no rule (percent per second; 2 = 50 s to reach 100 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge", meta = (ClampMin = 0))
	float DefaultExperiencePerSecond = 2.0f;

	/** Tuning per knowledge tag. Add a row to change one entry's speed or name; others use the default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knowledge")
	TMap<FGameplayTag, FNomadKnowledgeRule> Rules;

	/** Turn off to stop watching the unit's gathering (e.g. for units that don't gather). */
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

	const FNomadKnowledgeEntry* FindEntry(FGameplayTag Tag) const;
};
