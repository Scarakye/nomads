#include "NomadGenSession.h"
#include "NomadGeneticsConfig.h"
#include "NomadGeneticsGenerator.h"

#if WITH_EDITOR
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogNomadGenTool, Log, All);

namespace
{
	const TCHAR* DefaultConfigPath = TEXT("/Game/Nomads/Data/DA_NomadGenetics.DA_NomadGenetics");

	FString PartName(ENomadBodyPart Part)
	{
		return StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Part)).ToString();
	}
}

bool UNomadGenSession::Initialize(UNomadGeneticsConfig* InConfig)
{
	Config = InConfig ? InConfig : LoadObject<UNomadGeneticsConfig>(nullptr, DefaultConfigPath);
	if (!Config)
	{
		UE_LOG(LogNomadGenTool, Warning, TEXT("Could not load %s"), DefaultConfigPath);
		return false;
	}
	TakeSnapshot();
	Genes.Reset();
	NomadName.Reset();
	OnGenesChanged.Broadcast();
	OnProbabilitiesReloaded.Broadcast();
	return true;
}

// --- The nomad ---

void UNomadGenSession::RandomiseName()
{
	NomadName = NomadGeneticsGenerator::GenerateName();
}

void UNomadGenSession::RandomiseGenes()
{
	if (Config)
	{
		NomadGeneticsGenerator::GenerateGenes(*Config, Genes);
		OnGenesChanged.Broadcast();
	}
}

void UNomadGenSession::RandomiseGenesSeeded(int32 Seed)
{
	if (Config)
	{
		FRandomStream Stream(Seed);
		FNomadGenerationHooks Hooks;
		Hooks.Random = &Stream;
		NomadGeneticsGenerator::GenerateGenes(*Config, Genes, Hooks);
		OnGenesChanged.Broadcast();
	}
}

void UNomadGenSession::RandomiseAll()
{
	RandomiseName();
	RandomiseGenes();
}

void UNomadGenSession::ClearGenes()
{
	Genes.Reset();
	OnGenesChanged.Broadcast();
}

bool UNomadGenSession::TryPickTrait(ENomadBodyPart Part, int32 SlotIndex, FName TraitId, FString& OutReason)
{
	OutReason.Reset();
	if (!Config || SlotIndex < 0 || SlotIndex >= GetSlotCount(Part))
	{
		OutReason = TEXT("That slot does not exist.");
		return false;
	}
	const bool bMandatory = SlotIndex < GetMandatoryCount(Part);
	FText Reason;
	if (!NomadGeneticsGenerator::CanPlaceTrait(*Config, Genes, Part, SlotIndex, bMandatory, TraitId, Reason))
	{
		OutReason = Reason.ToString();
		return false;
	}

	Genes.RemoveAll([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == SlotIndex; });
	FNomadGene Gene;
	Gene.BodyPart = Part;
	Gene.SlotIndex = SlotIndex;
	Gene.TraitId = TraitId;
	Gene.bMandatory = bMandatory;
	Genes.Add(Gene);
	// Keep the same order the generator produces: body part, then slot.
	Genes.Sort([](const FNomadGene& A, const FNomadGene& B)
	{
		return A.BodyPart != B.BodyPart ? A.BodyPart < B.BodyPart : A.SlotIndex < B.SlotIndex;
	});
	OnGenesChanged.Broadcast();
	return true;
}

void UNomadGenSession::ClearSlot(ENomadBodyPart Part, int32 SlotIndex)
{
	if (Genes.RemoveAll([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == SlotIndex; }) > 0)
	{
		OnGenesChanged.Broadcast();
	}
}

// --- Reading ---

int32 UNomadGenSession::GetSlotCount(ENomadBodyPart Part) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? FMath::Max(0, Rules->SlotCount) : 0;
}

int32 UNomadGenSession::GetMandatoryCount(ENomadBodyPart Part) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? FMath::Clamp(Rules->MandatorySlots, 0, GetSlotCount(Part)) : 0;
}

float UNomadGenSession::GetBonusChancePercent(ENomadBodyPart Part, int32 BonusSlot) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? UNomadGeneticsConfig::GetBonusChancePercent(*Rules, BonusSlot) : 0.0f;
}

TArray<FNomadGenSlotView> UNomadGenSession::GetSlotViews() const
{
	TArray<FNomadGenSlotView> Result;
	if (!Config)
	{
		return Result;
	}
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		const int32 Mandatory = GetMandatoryCount(Part);
		for (int32 Slot = 0; Slot < GetSlotCount(Part); ++Slot)
		{
			FNomadGenSlotView View;
			View.BodyPart = Part;
			View.SlotIndex = Slot;
			View.bMandatory = Slot < Mandatory;
			View.FillChancePercent = View.bMandatory ? 100.0f : GetBonusChancePercent(Part, Slot - Mandatory);
			if (const FNomadGene* Gene = Genes.FindByPredicate([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == Slot; }))
			{
				View.bFilled = true;
				View.TraitId = Gene->TraitId;
				if (const FNomadTraitDef* Def = Config->FindTrait(Gene->TraitId))
				{
					View.Kind = Def->Kind;
				}
			}
			Result.Add(View);
		}
	}
	return Result;
}

TArray<FNomadGenPoolView> UNomadGenSession::GetPoolViews(ENomadBodyPart Part, int32 SlotIndex) const
{
	TArray<FNomadGenPoolView> Result;
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	if (!Rules)
	{
		return Result;
	}
	const bool bMandatory = SlotIndex < GetMandatoryCount(Part);
	const FNomadGene* Current = Genes.FindByPredicate([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == SlotIndex; });

	for (const FNomadTraitPoolEntry& Entry : Rules->Pool)
	{
		FNomadGenPoolView View;
		View.TraitId = Entry.TraitId;
		View.DisplayName = Config->GetTraitDisplayName(Entry.TraitId).ToString();
		View.Weight = Entry.Weight;
		if (const FNomadTraitDef* Def = Config->FindTrait(Entry.TraitId))
		{
			View.Kind = Def->Kind;
		}
		View.bSelected = Current && Current->TraitId == Entry.TraitId;
		FText Reason;
		View.bAllowed = NomadGeneticsGenerator::CanPlaceTrait(*Config, Genes, Part, SlotIndex, bMandatory, Entry.TraitId, Reason);
		View.BlockedReason = View.bAllowed ? FString() : Reason.ToString();
		Result.Add(View);
	}
	return Result;
}

TArray<FString> UNomadGenSession::ValidateNomad() const
{
	TArray<FString> Problems;
	if (!Config)
	{
		Problems.Add(TEXT("No config loaded."));
		return Problems;
	}

	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		const FNomadBodyPartRules* Rules = Config->FindRules(Part);
		const int32 Mandatory = GetMandatoryCount(Part);
		TSet<FName> Seen;
		TSet<int32> Slots;
		int32 ExclusiveCount = 0;

		for (const FNomadGene& Gene : Genes)
		{
			if (Gene.BodyPart != Part)
			{
				continue;
			}
			const FString Where = FString::Printf(TEXT("%s slot %d"), *PartName(Part), Gene.SlotIndex + 1);
			if (!Rules)
			{
				Problems.Add(Where + TEXT(": body part has no rules."));
				continue;
			}
			if (Gene.SlotIndex < 0 || Gene.SlotIndex >= GetSlotCount(Part))
			{
				Problems.Add(Where + TEXT(": slot does not exist."));
			}
			if (Slots.Contains(Gene.SlotIndex))
			{
				Problems.Add(Where + TEXT(": slot used twice."));
			}
			Slots.Add(Gene.SlotIndex);
			if (Gene.bMandatory != (Gene.SlotIndex < Mandatory))
			{
				Problems.Add(Where + TEXT(": mandatory flag is wrong."));
			}
			if (Seen.Contains(Gene.TraitId))
			{
				Problems.Add(Where + FString::Printf(TEXT(": duplicate trait %s."), *Gene.TraitId.ToString()));
			}
			Seen.Add(Gene.TraitId);
			if (!Rules->Pool.ContainsByPredicate([&](const FNomadTraitPoolEntry& E) { return E.TraitId == Gene.TraitId; }))
			{
				Problems.Add(Where + FString::Printf(TEXT(": %s is not in the pool."), *Gene.TraitId.ToString()));
			}
			const FNomadTraitDef* Def = Config->FindTrait(Gene.TraitId);
			if (!Def)
			{
				Problems.Add(Where + TEXT(": trait not in the library."));
			}
			else if (Def->Kind == ENomadTraitKind::Exclusive)
			{
				++ExclusiveCount;
			}
		}
		if (ExclusiveCount > 1)
		{
			Problems.Add(FString::Printf(TEXT("%s: %d exclusive traits (max 1)."), *PartName(Part), ExclusiveCount));
		}
		if (Rules)
		{
			// A mandatory slot may only be empty if the pool had nothing left to give.
			for (int32 Slot = 0; Slot < Mandatory; ++Slot)
			{
				const bool bFilled = Genes.ContainsByPredicate([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == Slot; });
				if (!bFilled && Rules->Pool.Num() > Slot)
				{
					Problems.Add(FString::Printf(TEXT("%s slot %d: mandatory slot is empty."), *PartName(Part), Slot + 1));
				}
			}
		}
	}
	return Problems;
}

TArray<FString> UNomadGenSession::DescribeNomad() const
{
	TArray<FString> Lines;
	if (!Config)
	{
		return Lines;
	}
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		FString Line;
		for (const FNomadGene& Gene : Genes)
		{
			if (Gene.BodyPart != Part)
			{
				continue;
			}
			const FNomadTraitDef* Def = Config->FindTrait(Gene.TraitId);
			const bool bAdditive = Def && Def->Kind == ENomadTraitKind::Additive;
			Line += FString::Printf(TEXT("%s%d %s%s"), Line.IsEmpty() ? TEXT("") : TEXT(", "), Gene.SlotIndex + 1, bAdditive ? TEXT("+") : TEXT(""), *Gene.TraitId.ToString());
		}
		if (!Line.IsEmpty())
		{
			Lines.Add(PartName(Part) + TEXT(": ") + Line);
		}
	}
	return Lines;
}

// --- Probabilities ---

int32 UNomadGenSession::GetTierCount(ENomadBodyPart Part) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? Rules->BonusChanceTiers.Num() : 0;
}

bool UNomadGenSession::GetTier(ENomadBodyPart Part, int32 TierIndex, int32& OutFromBonusSlot, float& OutChancePercent) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	if (!Rules || !Rules->BonusChanceTiers.IsValidIndex(TierIndex))
	{
		return false;
	}
	OutFromBonusSlot = Rules->BonusChanceTiers[TierIndex].FromBonusSlot;
	OutChancePercent = Rules->BonusChanceTiers[TierIndex].ChancePercent;
	return true;
}

bool UNomadGenSession::SetTier(ENomadBodyPart Part, int32 TierIndex, int32 FromBonusSlot, float ChancePercent)
{
	FNomadBodyPartRules* Rules = Config ? const_cast<FNomadBodyPartRules*>(Config->FindRules(Part)) : nullptr;
	if (!Rules || !Rules->BonusChanceTiers.IsValidIndex(TierIndex))
	{
		return false;
	}
#if WITH_EDITOR
	Config->Modify();
#endif
	Rules->BonusChanceTiers[TierIndex].FromBonusSlot = FMath::Max(0, FromBonusSlot);
	Rules->BonusChanceTiers[TierIndex].ChancePercent = FMath::Clamp(ChancePercent, 0.0f, 100.0f);
	return true;
}

bool UNomadGenSession::SameTiers(const TArray<FNomadBodyPartRules>& A, const TArray<FNomadBodyPartRules>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}
	for (int32 i = 0; i < A.Num(); ++i)
	{
		const TArray<FNomadBonusChanceTier>& TA = A[i].BonusChanceTiers;
		const TArray<FNomadBonusChanceTier>& TB = B[i].BonusChanceTiers;
		if (TA.Num() != TB.Num())
		{
			return false;
		}
		for (int32 t = 0; t < TA.Num(); ++t)
		{
			if (TA[t].FromBonusSlot != TB[t].FromBonusSlot || !FMath::IsNearlyEqual(TA[t].ChancePercent, TB[t].ChancePercent))
			{
				return false;
			}
		}
	}
	return true;
}

bool UNomadGenSession::HasUnsavedChanges() const
{
	return Config && !SameTiers(Config->BodyParts, SavedBodyParts);
}

void UNomadGenSession::TakeSnapshot()
{
	SavedBodyParts = Config ? Config->BodyParts : TArray<FNomadBodyPartRules>();
}

void UNomadGenSession::ResetToSaved()
{
	if (!Config)
	{
		return;
	}
	// Only the chances are editable in this tool, so only they are restored (slots/pools stay as they are).
	for (const FNomadBodyPartRules& Saved : SavedBodyParts)
	{
		if (FNomadBodyPartRules* Rules = const_cast<FNomadBodyPartRules*>(Config->FindRules(Saved.BodyPart)))
		{
			Rules->BonusChanceTiers = Saved.BonusChanceTiers;
		}
	}
	OnProbabilitiesReloaded.Broadcast();
	OnGenesChanged.Broadcast(); // slot rows show fill chances
}

bool UNomadGenSession::SaveConfig()
{
#if WITH_EDITOR
	if (!Config)
	{
		return false;
	}
	UPackage* Package = Config->GetOutermost();
	Package->MarkPackageDirty();
	const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	const bool bOk = UPackage::SavePackage(Package, Config, *File, Args);
	if (bOk)
	{
		TakeSnapshot();
	}
	UE_LOG(LogNomadGenTool, Log, TEXT("Saved %s: %s"), *File, bOk ? TEXT("ok") : TEXT("FAILED"));
	return bOk;
#else
	return false;
#endif
}
