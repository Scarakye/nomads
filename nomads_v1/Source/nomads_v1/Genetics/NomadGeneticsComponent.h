#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NomadGeneticsTypes.h"
#include "NomadsSidePanelSource.h"
#include "NomadGeneticsComponent.generated.h"

class UNomadGeneticsConfig;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNomadGenesGenerated);

/**
 * A nomad's genetic traits. Lives on ANomadsUnit (GetGenetics()).
 * At BeginPlay it fills every mandatory slot, then rolls the bonus slots using the chances in the config asset.
 * Labels only for now: traits have no gameplay effect yet.
 * Also shows itself in the left-edge panel of selected nomads (INomadsSidePanelSource, section order 100).
 * Design and hooks: Notes/nomad-genetics.md.
 */
UCLASS(ClassGroup = (Nomads), meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadGeneticsComponent : public UActorComponent, public INomadsSidePanelSource
{
	GENERATED_BODY()

public:
	UNomadGeneticsComponent();

	/** Rolls a fresh set of genes (replaces the current ones). Runs automatically at BeginPlay. */
	UFUNCTION(BlueprintCallable, Category = "Genetics")
	void GenerateGenes();

	/** Every filled slot, in body-part order. */
	UFUNCTION(BlueprintPure, Category = "Genetics")
	const TArray<FNomadGene>& GetGenes() const { return Genes; }

	/** Trait Ids on one body part, in slot order. */
	UFUNCTION(BlueprintPure, Category = "Genetics")
	TArray<FName> GetTraitIdsOn(ENomadBodyPart Part) const;

	/** True if the nomad has this trait on any body part. */
	UFUNCTION(BlueprintPure, Category = "Genetics")
	bool HasTrait(FName TraitId) const;

	// --- Extension points: future modifiers (items, events, buffs) change slots and chances HERE, not in GenerateGenes ---

	UFUNCTION(BlueprintPure, Category = "Genetics")
	int32 GetSlotCount(ENomadBodyPart Part) const;

	UFUNCTION(BlueprintPure, Category = "Genetics")
	int32 GetMandatorySlotCount(ENomadBodyPart Part) const;

	/** Fill chance (percent) of a bonus slot (0 = first slot after the mandatory ones). */
	UFUNCTION(BlueprintPure, Category = "Genetics")
	float GetBonusChancePercent(ENomadBodyPart Part, int32 BonusSlot) const;

	/** The data in use: the assigned Config, or a built-in dummy set if none is assigned. */
	const UNomadGeneticsConfig* GetConfig() const;

	/** Called after GenerateGenes finished. */
	UPROPERTY(BlueprintAssignable, Category = "Genetics")
	FOnNomadGenesGenerated OnGenesGenerated;

	// INomadsSidePanelSource
	virtual FText GetSidePanelTitle() const override;
	virtual int32 GetSidePanelOrder() const override { return 100; }
	virtual void GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const override;

protected:
	virtual void BeginPlay() override;

	/** The genetics data (trait library, slots, chances, pools). Empty = built-in dummy data. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Genetics")
	TObjectPtr<UNomadGeneticsConfig> Config;

	/** Roll genes when the game starts. Turn off to call GenerateGenes yourself (e.g. when nomads are born). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Genetics")
	bool bGenerateOnBeginPlay = true;

	/** The nomad's genes. Read-only: filled by GenerateGenes. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Genetics")
	TArray<FNomadGene> Genes;

private:
	/** Used when Config is empty. Created on first use. */
	UPROPERTY(Transient)
	mutable TObjectPtr<UNomadGeneticsConfig> FallbackConfig;

	/** Picks a trait for one slot, or NAME_None if nothing fits. */
	FName PickTrait(const FNomadBodyPartRules& Rules, const UNomadGeneticsConfig& Cfg, const TSet<FName>& Used, bool bHasExclusive, bool bMandatory) const;
};
