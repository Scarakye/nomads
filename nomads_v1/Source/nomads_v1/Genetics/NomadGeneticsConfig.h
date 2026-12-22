#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NomadGeneticsTypes.h"
#include "NomadGeneticsConfig.generated.h"

/**
 * All the editable genetics data in one asset: the trait library, plus slot counts, extra chances and trait pool
 * for each body part. A new asset starts filled with dummy animal traits (see PopulateDummyData).
 * Create one: Content Browser > Miscellaneous > Data Asset > NomadGeneticsConfig. Assign it on the nomad's Genetics component.
 */
UCLASS(BlueprintType)
class NOMADS_V1_API UNomadGeneticsConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UNomadGeneticsConfig();

	/** Every trait that exists. Pools refer to these by Id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Genetics")
	TArray<FNomadTraitDef> Traits;

	/** One entry per body part: slots, extra chances, pool. A body part with no entry gets no genes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Genetics")
	TArray<FNomadBodyPartRules> BodyParts;

	/** Empty pools keep the legacy Original appearance. None in the marking pool means Plain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	TMap<FName, float> MorphPaletteWeights;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	TMap<FName, float> MorphMarkingWeights;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	FName DefaultMorphPalette;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	FName DefaultMorphMarking;

	const FNomadTraitDef* FindTrait(FName Id) const;
	const FNomadBodyPartRules* FindRules(ENomadBodyPart Part) const;

	/** Display name of a trait, or its Id if it has none. */
	FText GetTraitDisplayName(FName Id) const;

	/** Fill chance (percent) of a extra slot: the tier with the highest FromExtraSlot that is <= ExtraSlot. 0 if none. */
	static float GetExtraChancePercent(const FNomadBodyPartRules& Rules, int32 ExtraSlot);

	/** Replaces everything with the dummy animal data (cat, dog, reptile...). Placeholder until the real list exists. */
	UFUNCTION(CallInEditor, Category = "Genetics")
	void PopulateDummyData();

	/**
	 * Biped proof data: traits Cat/Dog/Rabbit (exclusive, equal weight); Head, Torso, both arms, both legs and Tail each
	 * get ONE guaranteed slot with that pool. No other body part has rules. Used by the gen tool and the map test units.
	 */
	UFUNCTION(CallInEditor, Category = "Genetics")
	void PopulateProofData();

	/** Trait Ids for the dropdown in pool entries. */
	UFUNCTION()
	TArray<FName> GetTraitIdOptions() const;
};
