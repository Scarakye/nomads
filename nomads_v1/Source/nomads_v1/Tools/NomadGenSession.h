#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "NomadGeneticsTypes.h"
#include "NomadGenSession.generated.h"

class UNomadGeneticsConfig;

/** One slot as the tool shows it. */
USTRUCT(BlueprintType)
struct FNomadGenSlotView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Slot") ENomadBodyPart BodyPart = ENomadBodyPart::Head;
	UPROPERTY(BlueprintReadOnly, Category = "Slot") int32 SlotIndex = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Slot") bool bMandatory = false;
	UPROPERTY(BlueprintReadOnly, Category = "Slot") bool bFilled = false;
	UPROPERTY(BlueprintReadOnly, Category = "Slot") FName TraitId;
	UPROPERTY(BlueprintReadOnly, Category = "Slot") ENomadTraitKind Kind = ENomadTraitKind::Exclusive;
	/** Chance (percent) this slot fills on a random roll. 100 for mandatory slots. */
	UPROPERTY(BlueprintReadOnly, Category = "Slot") float FillChancePercent = 100.0f;
};

/** One trait in a slot's pool, with whether it may be picked right now. */
USTRUCT(BlueprintType)
struct FNomadGenPoolView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Pool") FName TraitId;
	UPROPERTY(BlueprintReadOnly, Category = "Pool") FString DisplayName;
	UPROPERTY(BlueprintReadOnly, Category = "Pool") ENomadTraitKind Kind = ENomadTraitKind::Exclusive;
	UPROPERTY(BlueprintReadOnly, Category = "Pool") float Weight = 1.0f;
	UPROPERTY(BlueprintReadOnly, Category = "Pool") bool bSelected = false;
	UPROPERTY(BlueprintReadOnly, Category = "Pool") bool bAllowed = true;
	/** Why it is blocked (empty if allowed). */
	UPROPERTY(BlueprintReadOnly, Category = "Pool") FString BlockedReason;
};

/**
 * The state behind the nomad generation tool: one nomad being designed (name + genes) plus editing of the real
 * genetics config. All rules come from NomadGeneticsGenerator, the same code the game uses.
 * No Editor-only code except Save, so it is also callable from Python:
 *   s = unreal.new_object(unreal.NomadGenSession); s.initialize(None); s.randomise_all(); print(s.genes)
 * Notes/nomad-gen-tool.md has the full recipe.
 */
UCLASS(BlueprintType)
class NOMADS_V1_API UNomadGenSession : public UObject
{
	GENERATED_BODY()

public:
	/** Loads the config (null = /Game/Nomads/Data/DA_NomadGenetics) and remembers its saved chances. Starts with an empty nomad. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	bool Initialize(UNomadGeneticsConfig* InConfig);

	UFUNCTION(BlueprintPure, Category = "NomadGen")
	UNomadGeneticsConfig* GetConfig() const { return Config; }

	// --- The nomad ---

	UPROPERTY(BlueprintReadWrite, Category = "NomadGen")
	FString NomadName;

	/** Filled slots. Read-only from outside: change them through the functions below. */
	UPROPERTY(BlueprintReadOnly, Category = "NomadGen")
	TArray<FNomadGene> Genes;

	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void RandomiseName();

	/** Rolls a whole new set of genes with the game's code and chances. Name is untouched. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void RandomiseGenes();

	/** Random name + random genes. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void RandomiseAll();

	/** Same as RandomiseGenes but with a fixed seed, so a test can repeat exactly. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void RandomiseGenesSeeded(int32 Seed);

	/** Empties every slot (name untouched). */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void ClearGenes();

	/** Manual pick. Returns false and the reason if the rules block it. Replaces what was in the slot. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	bool TryPickTrait(ENomadBodyPart Part, int32 SlotIndex, FName TraitId, FString& OutReason);

	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void ClearSlot(ENomadBodyPart Part, int32 SlotIndex);

	// --- Reading (what the window draws) ---

	/** Every slot that exists, in body-part order, filled or empty. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	TArray<FNomadGenSlotView> GetSlotViews() const;

	/** The full pool of one slot, each trait flagged allowed/blocked for a manual pick. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	TArray<FNomadGenPoolView> GetPoolViews(ENomadBodyPart Part, int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "NomadGen")
	int32 GetSlotCount(ENomadBodyPart Part) const;

	UFUNCTION(BlueprintPure, Category = "NomadGen")
	int32 GetMandatoryCount(ENomadBodyPart Part) const;

	/** Configured fill chance (percent) of a bonus slot (0 = first after the mandatory ones). */
	UFUNCTION(BlueprintPure, Category = "NomadGen")
	float GetBonusChancePercent(ENomadBodyPart Part, int32 BonusSlot) const;

	/** Checks the current nomad against every rule a real generated nomad obeys. Empty array = valid. For tests. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	TArray<FString> ValidateNomad() const;

	/** Human-readable one-liner per body part ("Head: 1 Cat, 2 +Spiky"). For logs and tests. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	TArray<FString> DescribeNomad() const;

	// --- Probabilities (edit the real config asset in memory; Save writes it) ---

	UFUNCTION(BlueprintPure, Category = "NomadGen")
	int32 GetTierCount(ENomadBodyPart Part) const;

	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	bool GetTier(ENomadBodyPart Part, int32 TierIndex, int32& OutFromBonusSlot, float& OutChancePercent) const;

	/** Edits one tier of the config. Returns false if the tier does not exist. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	bool SetTier(ENomadBodyPart Part, int32 TierIndex, int32 FromBonusSlot, float ChancePercent);

	/** True if the chances differ from what was last loaded/saved. */
	UFUNCTION(BlueprintPure, Category = "NomadGen")
	bool HasUnsavedChanges() const;

	/** Puts the chances back to the last saved values. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	void ResetToSaved();

	/** Writes the config asset to disk (Editor only). The game uses the new chances from then on. */
	UFUNCTION(BlueprintCallable, Category = "NomadGen")
	bool SaveConfig();

	/** Fired when the nomad (name excluded) changes. The window redraws slots and pool. */
	DECLARE_MULTICAST_DELEGATE(FOnNomadGenChanged);
	FOnNomadGenChanged OnGenesChanged;
	/** Fired when chances are reset or reloaded (the probability panel redraws). */
	FOnNomadGenChanged OnProbabilitiesReloaded;

private:
	UPROPERTY(Transient)
	TObjectPtr<UNomadGeneticsConfig> Config;

	/** Copy of the config's body parts at the last load/save: the "saved" state for Reset and the unsaved marker. */
	UPROPERTY(Transient)
	TArray<FNomadBodyPartRules> SavedBodyParts;

	static bool SameTiers(const TArray<FNomadBodyPartRules>& A, const TArray<FNomadBodyPartRules>& B);
	void TakeSnapshot();
};
