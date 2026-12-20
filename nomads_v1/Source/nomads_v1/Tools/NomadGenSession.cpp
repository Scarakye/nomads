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

FNomadBodyPartRules* UNomadGenSession::FindRulesMutable(ENomadBodyPart Part) const
{
	return Config ? const_cast<FNomadBodyPartRules*>(Config->FindRules(Part)) : nullptr;
}

// --- Slot counts, per-slot chances, trait table ---

bool UNomadGenSession::SetSlotCounts(ENomadBodyPart Part, int32 TotalSlots, int32 MandatorySlots)
{
	FNomadBodyPartRules* Rules = FindRulesMutable(Part);
	if (!Rules)
	{
		return false;
	}
	Config->Modify();
	Rules->SlotCount = FMath::Max(0, TotalSlots);
	Rules->MandatorySlots = FMath::Clamp(MandatorySlots, 0, Rules->SlotCount);
	// Keep the nomad in step: drop genes in slots that no longer exist, refresh their mandatory flag.
	Genes.RemoveAll([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex >= Rules->SlotCount; });
	for (FNomadGene& G : Genes)
	{
		if (G.BodyPart == Part)
		{
			G.bMandatory = G.SlotIndex < Rules->MandatorySlots;
		}
	}
	OnGenesChanged.Broadcast();
	return true;
}

bool UNomadGenSession::SetBonusSlotChance(ENomadBodyPart Part, int32 BonusSlot, float ChancePercent)
{
	FNomadBodyPartRules* Rules = FindRulesMutable(Part);
	if (!Rules || BonusSlot < 0)
	{
		return false;
	}
	// Expand the tiers to one value per bonus slot, change one, then merge equal neighbours back into tiers.
	// The last tier keeps applying to every slot above it, so the game's roll code needs no change.
	int32 Highest = FMath::Max(BonusSlot, FMath::Max(0, Rules->SlotCount - Rules->MandatorySlots - 1));
	for (const FNomadBonusChanceTier& Tier : Rules->BonusChanceTiers)
	{
		Highest = FMath::Max(Highest, Tier.FromBonusSlot);
	}
	TArray<float> PerSlot;
	for (int32 i = 0; i <= Highest; ++i)
	{
		PerSlot.Add(UNomadGeneticsConfig::GetBonusChancePercent(*Rules, i));
	}
	PerSlot[BonusSlot] = FMath::Clamp(ChancePercent, 0.0f, 100.0f);

	Config->Modify();
	Rules->BonusChanceTiers.Reset();
	for (int32 i = 0; i < PerSlot.Num(); ++i)
	{
		if (i == 0 || !FMath::IsNearlyEqual(PerSlot[i], PerSlot[i - 1]))
		{
			FNomadBonusChanceTier Tier;
			Tier.FromBonusSlot = i;
			Tier.ChancePercent = PerSlot[i];
			Rules->BonusChanceTiers.Add(Tier);
		}
	}
	return true;
}

TArray<FNomadGenTraitRow> UNomadGenSession::GetTraitRows(int32 PartFilter, int32 KindFilter) const
{
	TArray<FNomadGenTraitRow> Rows;
	if (!Config)
	{
		return Rows;
	}
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		if (PartFilter >= 0 && static_cast<int32>(Part) != PartFilter)
		{
			continue;
		}
		const FNomadBodyPartRules* Rules = Config->FindRules(Part);
		if (!Rules)
		{
			continue;
		}
		for (const FNomadTraitPoolEntry& Entry : Rules->Pool)
		{
			const FNomadTraitDef* Def = Config->FindTrait(Entry.TraitId);
			const ENomadTraitKind Kind = Def ? Def->Kind : ENomadTraitKind::Exclusive;
			if (KindFilter >= 0 && static_cast<int32>(Kind) != KindFilter)
			{
				continue;
			}
			FNomadGenTraitRow Row;
			Row.TraitId = Entry.TraitId;
			Row.DisplayName = Config->GetTraitDisplayName(Entry.TraitId).ToString();
			Row.Kind = Kind;
			Row.BodyPart = Part;
			Row.Weight = Entry.Weight;
			Rows.Add(Row);
		}
	}
	return Rows;
}

bool UNomadGenSession::SetTraitDisplayName(FName TraitId, const FString& NewName)
{
	FNomadTraitDef* Def = Config ? const_cast<FNomadTraitDef*>(Config->FindTrait(TraitId)) : nullptr;
	if (!Def)
	{
		return false;
	}
	Config->Modify();
	Def->DisplayName = FText::FromString(NewName);
	OnGenesChanged.Broadcast(); // slot list shows names
	return true;
}

bool UNomadGenSession::SetTraitKind(FName TraitId, ENomadTraitKind NewKind)
{
	FNomadTraitDef* Def = Config ? const_cast<FNomadTraitDef*>(Config->FindTrait(TraitId)) : nullptr;
	if (!Def)
	{
		return false;
	}
	Config->Modify();
	Def->Kind = NewKind;
	OnGenesChanged.Broadcast();
	return true;
}

bool UNomadGenSession::SetPoolWeight(ENomadBodyPart Part, FName TraitId, float NewWeight)
{
	FNomadBodyPartRules* Rules = FindRulesMutable(Part);
	FNomadTraitPoolEntry* Entry = Rules ? Rules->Pool.FindByPredicate([&](const FNomadTraitPoolEntry& E) { return E.TraitId == TraitId; }) : nullptr;
	if (!Entry)
	{
		return false;
	}
	Config->Modify();
	Entry->Weight = FMath::Max(0.0f, NewWeight);
	OnGenesChanged.Broadcast(); // pool panel shows weights
	return true;
}

bool UNomadGenSession::MovePoolEntry(ENomadBodyPart FromPart, FName TraitId, ENomadBodyPart ToPart, FString& OutReason)
{
	OutReason.Reset();
	if (FromPart == ToPart)
	{
		return true;
	}
	FNomadBodyPartRules* From = FindRulesMutable(FromPart);
	FNomadBodyPartRules* To = FindRulesMutable(ToPart);
	const int32 Index = From ? From->Pool.IndexOfByPredicate([&](const FNomadTraitPoolEntry& E) { return E.TraitId == TraitId; }) : INDEX_NONE;
	if (Index == INDEX_NONE || !To)
	{
		OutReason = TEXT("Entry or target body part not found.");
		return false;
	}
	if (To->Pool.ContainsByPredicate([&](const FNomadTraitPoolEntry& E) { return E.TraitId == TraitId; }))
	{
		OutReason = FString::Printf(TEXT("%s is already in the %s pool."), *TraitId.ToString(), *PartName(ToPart));
		return false;
	}
	Config->Modify();
	To->Pool.Add(From->Pool[Index]);
	From->Pool.RemoveAt(Index);
	OnGenesChanged.Broadcast();
	return true;
}

bool UNomadGenSession::SameRules(const TArray<FNomadBodyPartRules>& A, const TArray<FNomadBodyPartRules>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}
	for (int32 i = 0; i < A.Num(); ++i)
	{
		const FNomadBodyPartRules& RA = A[i];
		const FNomadBodyPartRules& RB = B[i];
		if (RA.BodyPart != RB.BodyPart || RA.SlotCount != RB.SlotCount || RA.MandatorySlots != RB.MandatorySlots
			|| RA.BonusChanceTiers.Num() != RB.BonusChanceTiers.Num() || RA.Pool.Num() != RB.Pool.Num())
		{
			return false;
		}
		for (int32 t = 0; t < RA.BonusChanceTiers.Num(); ++t)
		{
			if (RA.BonusChanceTiers[t].FromBonusSlot != RB.BonusChanceTiers[t].FromBonusSlot
				|| !FMath::IsNearlyEqual(RA.BonusChanceTiers[t].ChancePercent, RB.BonusChanceTiers[t].ChancePercent))
			{
				return false;
			}
		}
		for (int32 e = 0; e < RA.Pool.Num(); ++e)
		{
			if (RA.Pool[e].TraitId != RB.Pool[e].TraitId || !FMath::IsNearlyEqual(RA.Pool[e].Weight, RB.Pool[e].Weight))
			{
				return false;
			}
		}
	}
	return true;
}

bool UNomadGenSession::SameTraits(const TArray<FNomadTraitDef>& A, const TArray<FNomadTraitDef>& B)
{
	if (A.Num() != B.Num())
	{
		return false;
	}
	for (int32 i = 0; i < A.Num(); ++i)
	{
		if (A[i].Id != B[i].Id || A[i].Kind != B[i].Kind || !A[i].DisplayName.EqualTo(B[i].DisplayName))
		{
			return false;
		}
	}
	return true;
}

bool UNomadGenSession::HasUnsavedChanges() const
{
	return Config && (!SameRules(Config->BodyParts, SavedBodyParts) || !SameTraits(Config->Traits, SavedTraits));
}

void UNomadGenSession::TakeSnapshot()
{
	SavedBodyParts = Config ? Config->BodyParts : TArray<FNomadBodyPartRules>();
	SavedTraits = Config ? Config->Traits : TArray<FNomadTraitDef>();
}

void UNomadGenSession::ResetToSaved()
{
	if (!Config)
	{
		return;
	}
	Config->BodyParts = SavedBodyParts;
	Config->Traits = SavedTraits;
	// Drop genes in slots that no longer exist after the reset.
	Genes.RemoveAll([&](const FNomadGene& G) { return G.SlotIndex >= GetSlotCount(G.BodyPart); });
	OnProbabilitiesReloaded.Broadcast();
	OnGenesChanged.Broadcast();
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
