#include "NomadGeneticsGenerator.h"
#include "NomadGeneticsConfig.h"

DEFINE_LOG_CATEGORY_STATIC(LogNomadGenerator, Log, All);

namespace
{
	float Rand01(FRandomStream* Random)
	{
		return Random ? Random->FRand() : FMath::FRand();
	}
}

void NomadGeneticsGenerator::GenerateGenes(const UNomadGeneticsConfig& Config, TArray<FNomadGene>& OutGenes, const FNomadGenerationHooks& Hooks)
{
	OutGenes.Reset();

	// Numbers come from the hooks if given (the component's extension points), else straight from the config.
	auto SlotCountOf = [&](ENomadBodyPart Part, const FNomadBodyPartRules& Rules)
	{
		return Hooks.GetSlotCount ? Hooks.GetSlotCount(Part) : FMath::Max(0, Rules.SlotCount);
	};
	auto DefaultOf = [&](ENomadBodyPart Part, const FNomadBodyPartRules& Rules, int32 SlotCount)
	{
		return Hooks.GetDefaultSlotCount ? Hooks.GetDefaultSlotCount(Part) : FMath::Clamp(Rules.DefaultSlots, 0, SlotCount);
	};
	auto ChanceOf = [&](ENomadBodyPart Part, const FNomadBodyPartRules& Rules, int32 ExtraSlot)
	{
		return Hooks.GetExtraChancePercent ? Hooks.GetExtraChancePercent(Part, ExtraSlot) : UNomadGeneticsConfig::GetExtraChancePercent(Rules, ExtraSlot);
	};

	// Wings precede Torso in the serialized enum. Isolate their draws so adding a wing
	// rule or changing its chance never shifts the seeded torso (or subsequent rolls).
	FRandomStream WingStream;
	if (Hooks.Random)
	{
		WingStream.Initialize(static_cast<int32>(static_cast<uint32>(Hooks.Random->GetCurrentSeed()) ^ 0x57313601u));
	}
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		const FNomadBodyPartRules* Rules = Config.FindRules(Part);
		if (!Rules)
		{
			continue;
		}

		FRandomStream* Random = Part == ENomadBodyPart::Wings && Hooks.Random ? &WingStream : Hooks.Random;
		const int32 SlotCount = SlotCountOf(Part, *Rules);
		const int32 Default = DefaultOf(Part, *Rules, SlotCount);
		TSet<FName> Used;           // a trait never appears twice on one body part
		bool bHasExclusive = false; // at most one exclusive trait per body part

		for (int32 Slot = 0; Slot < SlotCount; ++Slot)
		{
			const bool bDefault = Slot < Default;
			if (!bDefault)
			{
				// Extra slot: roll against its tier's chance. FRand is [0,1), so 100 % always fills and 0 % never does.
				if (Rand01(Random) * 100.0f >= ChanceOf(Part, *Rules, Slot - Default))
				{
					continue;
				}
			}

			const FName Picked = PickTrait(*Rules, Config, Used, bHasExclusive, bDefault, Random);
			if (Picked.IsNone())
			{
				continue; // pool ran dry: slot stays empty
			}

			Used.Add(Picked);
			const FNomadTraitDef* Def = Config.FindTrait(Picked);
			bHasExclusive |= Def && Def->Kind == ENomadTraitKind::Exclusive;

			FNomadGene Gene;
			Gene.BodyPart = Part;
			Gene.SlotIndex = Slot;
			Gene.TraitId = Picked;
			Gene.bDefault = bDefault;
			OutGenes.Add(Gene);
		}
	}
}

FName NomadGeneticsGenerator::PickTrait(const FNomadBodyPartRules& Rules, const UNomadGeneticsConfig& Config, const TSet<FName>& Used, bool bHasExclusive, bool bDefault, FRandomStream* Random)
{
	struct FCandidate { FName Id; float Weight; bool bExclusive; };
	TArray<FCandidate> Candidates;
	bool bAnyExclusive = false;

	for (const FNomadTraitPoolEntry& Entry : Rules.Pool)
	{
		if (Entry.Weight <= 0.0f || Used.Contains(Entry.TraitId))
		{
			continue;
		}
		const FNomadTraitDef* Def = Config.FindTrait(Entry.TraitId);
		if (!Def)
		{
			UE_LOG(LogNomadGenerator, Warning, TEXT("Pool entry '%s' is not in the trait library."), *Entry.TraitId.ToString());
			continue;
		}
		const bool bExclusive = Def->Kind == ENomadTraitKind::Exclusive;
		if (bExclusive && bHasExclusive)
		{
			continue; // this body part already has its one exclusive trait
		}
		Candidates.Add({ Entry.TraitId, Entry.Weight, bExclusive });
		bAnyExclusive |= bExclusive;
	}

	// A default slot gets an exclusive trait whenever the pool has one (the nomad's "main" look for that part).
	if (bDefault && bAnyExclusive)
	{
		Candidates.RemoveAll([](const FCandidate& C) { return !C.bExclusive; });
	}

	float TotalWeight = 0.0f;
	for (const FCandidate& C : Candidates)
	{
		TotalWeight += C.Weight;
	}
	if (TotalWeight <= 0.0f)
	{
		return NAME_None;
	}

	// Weighted random pick.
	float Roll = Rand01(Random) * TotalWeight;
	for (const FCandidate& C : Candidates)
	{
		Roll -= C.Weight;
		if (Roll < 0.0f)
		{
			return C.Id;
		}
	}
	return Candidates.Last().Id;
}

bool NomadGeneticsGenerator::CanPlaceTrait(const UNomadGeneticsConfig& Config, const TArray<FNomadGene>& Genes, ENomadBodyPart Part, int32 SlotIndex, bool bDefault, FName TraitId, FText& OutReason)
{
	const FNomadBodyPartRules* Rules = Config.FindRules(Part);
	const FNomadTraitDef* Def = Config.FindTrait(TraitId);
	if (!Rules || !Def)
	{
		OutReason = FText::FromString(TEXT("Unknown body part or trait."));
		return false;
	}
	if (!Rules->Pool.ContainsByPredicate([TraitId](const FNomadTraitPoolEntry& E) { return E.TraitId == TraitId; }))
	{
		OutReason = FText::FromString(TEXT("Not in this body part's pool."));
		return false;
	}

	for (const FNomadGene& Gene : Genes)
	{
		if (Gene.BodyPart != Part || Gene.SlotIndex == SlotIndex)
		{
			continue; // other body parts, and the slot being replaced, do not count
		}
		if (Gene.TraitId == TraitId)
		{
			OutReason = FText::FromString(FString::Printf(TEXT("Duplicate: %s is already on this body part (slot %d)."), *TraitId.ToString(), Gene.SlotIndex + 1));
			return false;
		}
		const FNomadTraitDef* Other = Config.FindTrait(Gene.TraitId);
		if (Def->Kind == ENomadTraitKind::Exclusive && Other && Other->Kind == ENomadTraitKind::Exclusive)
		{
			OutReason = FText::FromString(FString::Printf(TEXT("Only one exclusive trait per body part: %s is already in slot %d."), *Gene.TraitId.ToString(), Gene.SlotIndex + 1));
			return false;
		}
	}

	if (bDefault && Def->Kind == ENomadTraitKind::Additive)
	{
		for (const FNomadTraitPoolEntry& Entry : Rules->Pool)
		{
			const FNomadTraitDef* PoolDef = Config.FindTrait(Entry.TraitId);
			if (Entry.Weight > 0.0f && PoolDef && PoolDef->Kind == ENomadTraitKind::Exclusive)
			{
				OutReason = FText::FromString(TEXT("A default slot must hold an exclusive trait (this pool has some)."));
				return false;
			}
		}
	}
	return true;
}

FString NomadGeneticsGenerator::GenerateName(FRandomStream* Random)
{
	// Placeholder: 2-3 consonant+vowel syllables, optional ending consonant. Replace here when real names exist.
	static const TCHAR* Onsets[] = { TEXT("k"), TEXT("t"), TEXT("m"), TEXT("r"), TEXT("s"), TEXT("v"), TEXT("n"), TEXT("d"), TEXT("z"), TEXT("br"), TEXT("kr"), TEXT("sh") };
	static const TCHAR* Vowels[] = { TEXT("a"), TEXT("e"), TEXT("i"), TEXT("o"), TEXT("u"), TEXT("ai"), TEXT("ou") };
	static const TCHAR* Codas[] = { TEXT(""), TEXT(""), TEXT("n"), TEXT("r"), TEXT("l"), TEXT("k") };

	auto RandIndex = [Random](int32 Count) { return FMath::Clamp(static_cast<int32>(Rand01(Random) * Count), 0, Count - 1); };

	FString Name;
	const int32 Syllables = 2 + RandIndex(2);
	for (int32 i = 0; i < Syllables; ++i)
	{
		Name += Onsets[RandIndex(UE_ARRAY_COUNT(Onsets))];
		Name += Vowels[RandIndex(UE_ARRAY_COUNT(Vowels))];
	}
	Name += Codas[RandIndex(UE_ARRAY_COUNT(Codas))];
	return Name.Left(1).ToUpper() + Name.Mid(1);
}
