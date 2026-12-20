#pragma once

#include "CoreMinimal.h"
#include "NomadGeneticsTypes.h"

class UNomadGeneticsConfig;

/**
 * Optional overrides for the numbers the generator reads from the config.
 * UNomadGeneticsComponent fills these with its own getters (the extension points for future modifiers),
 * so the game and the generation tool always run the very same code.
 */
struct FNomadGenerationHooks
{
	TFunction<int32(ENomadBodyPart)> GetSlotCount;
	TFunction<int32(ENomadBodyPart)> GetMandatorySlotCount;
	TFunction<float(ENomadBodyPart, int32)> GetBonusChancePercent;

	/** Optional seeded random stream (repeatable tests). Null = FMath::FRand like the game. */
	FRandomStream* Random = nullptr;
};

/** The pure genetics rules: no actors, no components. Used by the game (component) and the editor tool. */
namespace NomadGeneticsGenerator
{
	/** Rolls a full set of genes: mandatory slots first, then bonus slots by their chances. */
	NOMADS_V1_API void GenerateGenes(const UNomadGeneticsConfig& Config, TArray<FNomadGene>& OutGenes, const FNomadGenerationHooks& Hooks = FNomadGenerationHooks());

	/** Weighted random pick of a trait for one slot, or NAME_None if nothing fits. */
	NOMADS_V1_API FName PickTrait(const FNomadBodyPartRules& Rules, const UNomadGeneticsConfig& Config, const TSet<FName>& Used, bool bHasExclusive, bool bMandatory, FRandomStream* Random = nullptr);

	/**
	 * Could this trait be placed in this slot of a nomad that has Genes? (Used by manual picking.)
	 * Rules: trait must be in the body part's pool; no duplicate on the part; max one exclusive per part;
	 * a mandatory slot must hold an exclusive trait if the pool has one. The slot's own current gene is ignored.
	 */
	NOMADS_V1_API bool CanPlaceTrait(const UNomadGeneticsConfig& Config, const TArray<FNomadGene>& Genes, ENomadBodyPart Part, int32 SlotIndex, bool bMandatory, FName TraitId, FText& OutReason);

	/** Placeholder syllable name ("Korvani"). THE one name generator: swap it here when real names exist. */
	NOMADS_V1_API FString GenerateName(FRandomStream* Random = nullptr);
}
