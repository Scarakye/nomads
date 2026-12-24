#include "NomadGenSession.h"
#include "NomadGeneticsConfig.h"
#include "NomadGeneticsGenerator.h"
#include "Math/RandomStream.h"

#if WITH_EDITOR
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogNomadGenTool, Log, All);

namespace
{
	FName PickMorphId(const TMap<FName, float>& Weights, const TArray<FName>& Eligible, FRandomStream& Stream, FName Fallback)
	{
		TArray<FName> Ids;
		for (const FName Id : Eligible)
		{
			const float Weight = Weights.FindRef(Id);
			if (FMath::IsFinite(Weight) && Weight > 0.0f)
			{
				Ids.AddUnique(Id);
			}
		}
		Ids.Sort(FNameLexicalLess());
		double Total = 0.0;
		for (const FName Id : Ids)
		{
			Total += Weights.FindRef(Id);
		}
		if (Ids.IsEmpty())
		{
			return Fallback;
		}
		double Roll = Stream.GetFraction() * Total;
		for (const FName Id : Ids)
		{
			Roll -= Weights.FindRef(Id);
			if (Roll < 0.0)
			{
				return Id;
			}
		}
		return Ids.Last();
	}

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
	MorphLookup = LoadObject<UNomadBipedLookup>(nullptr, NomadBiped::LookupPath);
	TakeSnapshot();
	Morph = GetDefaultMorph();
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
		FRandomStream MorphStream;
		MorphStream.GenerateNewSeed();
		const uint32 HeadSetSeed = static_cast<uint32>(MorphStream.GetInitialSeed()) ^ NomadBiped::HeadSetSeedDomain;
		RollMorph(MorphStream);
		if (MorphLookup)
		{
			FRandomStream HeadSetStream(static_cast<int32>(HeadSetSeed));
			MorphLookup->RollHeadSet(Genes, HeadSetStream);
		}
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
		// Fixed morph domain. Never consume from the established body-gene stream.
		FRandomStream MorphStream(static_cast<int32>(static_cast<uint32>(Seed) ^ 0x4D4F5250u));
		RollMorph(MorphStream);
		if (MorphLookup)
		{
			FRandomStream HeadSetStream(static_cast<int32>(static_cast<uint32>(Seed) ^ NomadBiped::HeadSetSeedDomain));
			MorphLookup->RollHeadSet(Genes, HeadSetStream);
		}
		OnGenesChanged.Broadcast();
	}
}

void UNomadGenSession::RandomiseAll()
{
	RandomiseName();
	RandomiseGenes();
}

TArray<FName> UNomadGenSession::GetHeadSetOptions() const
{
	TArray<FName> Options;
	if (NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head) != INDEX_NONE)
	{
		Options.Add(NAME_None); // Legacy is always a manual choice on an existing head.
		if (MorphLookup)
		{
			Options.Append(MorphLookup->GetHeadSetOptions(Genes));
		}
	}
	return Options;
}

FString UNomadGenSession::GetHeadSetStatus() const
{
	const int32 Index = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
	if (Index == INDEX_NONE)
	{
		return TEXT("Choose a head first");
	}
	const FName Id = Genes[Index].HeadAccessoryId;
	if (Id.IsNone() || Id == FName(TEXT("Legacy")))
	{
		return TEXT("Legacy");
	}
	USkeletalMesh* Clean = nullptr;
	USkeletalMesh* Set = nullptr;
	return MorphLookup && MorphLookup->ResolveHeadSet(Genes, Id, Clean, Set)
		? Id.ToString() : FString::Printf(TEXT("%s (showing Legacy)"), *Id.ToString());
}

bool UNomadGenSession::SetHeadSet(FName Id)
{
	const int32 Index = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
	if (Index == INDEX_NONE || !GetHeadSetOptions().Contains(Id))
	{
		return false;
	}
	Genes[Index].HeadAccessoryId = Id;
	OnGenesChanged.Broadcast();
	return true;
}

const UNomadMorphLibrary* UNomadGenSession::GetMorphLibrary() const
{
	return MorphLookup ? MorphLookup->MorphLibrary.Get() : nullptr;
}

TArray<FName> UNomadGenSession::GetMorphOptions(bool bPalette) const
{
	TArray<FName> Options = { NAME_None };
	if (const UNomadMorphLibrary* Library = GetMorphLibrary())
	{
		if (bPalette)
		{
			for (const FNomadMorphPalette& Palette : Library->Palettes)
			{
				Options.AddUnique(Palette.Id);
			}
		}
		else
		{
			for (const FNomadMorphMarking& Marking : Library->Markings)
			{
				if (Marking.Id != Library->PlainMarkingId)
				{
					Options.AddUnique(Marking.Id);
				}
			}
		}
	}
	return Options;
}

FString UNomadGenSession::GetMorphLabel(bool bPalette, FName Id) const
{
	if (Id.IsNone())
	{
		return bPalette ? TEXT("Original") : TEXT("Plain");
	}
	if (const UNomadMorphLibrary* Library = GetMorphLibrary())
	{
		if (bPalette)
		{
			if (const FNomadMorphPalette* Palette = Library->FindPalette(Id))
			{
				return Palette->Label.IsEmpty() ? Id.ToString() : Palette->Label;
			}
		}
		else if (const FNomadMorphMarking* Marking = Library->FindMarking(Id))
		{
			return Marking->Label.IsEmpty() ? Id.ToString() : Marking->Label;
		}
	}
	return Id.ToString();
}

bool UNomadGenSession::HasMorphIds(FName PaletteId, FName MarkingId) const
{
	const UNomadMorphLibrary* Library = GetMorphLibrary();
	return (PaletteId.IsNone() || (Library && Library->FindPalette(PaletteId)))
		&& (MarkingId.IsNone() || (Library && Library->FindMarking(MarkingId)));
}

FNomadMorphAppearance UNomadGenSession::GetDefaultMorph() const
{
	FNomadMorphAppearance Result;
	if (Config && HasMorphIds(Config->DefaultMorphPalette, Config->DefaultMorphMarking))
	{
		Result.PaletteId = Config->DefaultMorphPalette;
		Result.MarkingId = Config->DefaultMorphPalette.IsNone() ? NAME_None : Config->DefaultMorphMarking;
	}
	return Result;
}

bool UNomadGenSession::SetPreviewMorph(FName PaletteId, FName MarkingId)
{
	if (!HasMorphIds(PaletteId, MarkingId))
	{
		return false;
	}
	Morph.PaletteId = PaletteId;
	Morph.MarkingId = PaletteId.IsNone() ? NAME_None : MarkingId;
	OnGenesChanged.Broadcast();
	return true;
}

bool UNomadGenSession::SetDefaultMorph(FName PaletteId, FName MarkingId)
{
	if (!Config || !HasMorphIds(PaletteId, MarkingId))
	{
		return false;
	}
	Config->DefaultMorphPalette = PaletteId;
	Config->DefaultMorphMarking = PaletteId.IsNone() ? NAME_None : MarkingId;
	return true;
}

float UNomadGenSession::GetMorphWeight(bool bPalette, FName Id) const
{
	return Config ? (bPalette ? Config->MorphPaletteWeights : Config->MorphMarkingWeights).FindRef(Id) : 0.0f;
}

bool UNomadGenSession::SetMorphWeight(bool bPalette, FName Id, float Weight)
{
	if (!Config || !GetMorphOptions(bPalette).Contains(Id) || !FMath::IsFinite(Weight) || Weight < 0.0f)
	{
		return false;
	}
	TMap<FName, float>& Weights = bPalette ? Config->MorphPaletteWeights : Config->MorphMarkingWeights;
	if (Weight == 0.0f)
	{
		Weights.Remove(Id);
	}
	else
	{
		Weights.Add(Id, Weight);
	}
	return true;
}

void UNomadGenSession::RollMorph(FRandomStream& Stream)
{
	Morph = GetDefaultMorph();
	const UNomadMorphLibrary* Library = GetMorphLibrary();
	if (!Config || !Library)
	{
		return;
	}

	Morph.PaletteId = PickMorphId(Config->MorphPaletteWeights, GetMorphOptions(true), Stream, Morph.PaletteId);
	if (Morph.PaletteId.IsNone())
	{
		Morph.MarkingId = NAME_None;
		return;
	}

	TArray<FNomadBipedChoice> Choices;
	TArray<FString> Missing;
	NomadBiped::Resolve(Genes, MorphLookup.Get(), Choices, Missing);
	TArray<FName> Eligible = { NAME_None };
	for (const FNomadMorphMarking& Marking : Library->Markings)
	{
		if (!Marking.Mask || Marking.AtlasId != Library->AtlasId || Marking.Id == Library->PlainMarkingId)
		{
			continue;
		}
		const bool bSupported = !Choices.ContainsByPredicate([Library, &Marking](const FNomadBipedChoice& Choice)
		{
			if (!Choice.Mesh)
			{
				return false;
			}
			const FNomadMorphMeshProfile* Profile = Library->FindProfile(Choice.Part, Choice.TraitId);
			return !Profile || !Profile->SupportedMarkings.Contains(Marking.Id);
		});
		if (bSupported)
		{
			Eligible.AddUnique(Marking.Id);
		}
	}
	Morph.MarkingId = PickMorphId(Config->MorphMarkingWeights, Eligible, Stream,
		Eligible.Contains(Morph.MarkingId) ? Morph.MarkingId : NAME_None);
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
	if (Part == ENomadBodyPart::HeadAccessory)
	{
		if (SetHeadSet(TraitId == FName(TEXT("Legacy")) ? NAME_None : TraitId))
		{
			return true;
		}
		OutReason = TEXT("Choose a head and a compatible set first.");
		return false;
	}
	const bool bDefault = SlotIndex < GetDefaultCount(Part);
	FText Reason;
	if (!NomadGeneticsGenerator::CanPlaceTrait(*Config, Genes, Part, SlotIndex, bDefault, TraitId, Reason))
	{
		OutReason = Reason.ToString();
		return false;
	}

	const FNomadGene* Previous = Genes.FindByPredicate([&](const FNomadGene& G)
	{
		return G.BodyPart == Part && G.SlotIndex == SlotIndex;
	});
	const FName RequestedSet = Previous ? Previous->HeadAccessoryId : NAME_None;
	Genes.RemoveAll([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == SlotIndex; });
	FNomadGene Gene;
	Gene.HeadAccessoryId = RequestedSet;
	Gene.BodyPart = Part;
	Gene.SlotIndex = SlotIndex;
	Gene.TraitId = TraitId;
	Gene.bDefault = bDefault;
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
	if (Part == ENomadBodyPart::HeadAccessory && SlotIndex == 0)
	{
		SetHeadSet(NAME_None); // Legacy keeps the original head. Bare is an explicit choice.
		return;
	}
	if (Genes.RemoveAll([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == SlotIndex; }) > 0)
	{
		OnGenesChanged.Broadcast();
	}
}

// --- Reading ---

int32 UNomadGenSession::GetSlotCount(ENomadBodyPart Part) const
{
	if (Part == ENomadBodyPart::HeadAccessory)
	{
		// A biped has one set fitted to its primary head. The dummy config lacks a torso.
		return Config && Config->FindRules(ENomadBodyPart::Head) && Config->FindRules(ENomadBodyPart::Torso) ? 1 : 0;
	}
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? FMath::Max(0, Rules->SlotCount) : 0;
}

int32 UNomadGenSession::GetDefaultCount(ENomadBodyPart Part) const
{
	if (Part == ENomadBodyPart::HeadAccessory)
	{
		return GetSlotCount(Part);
	}
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? FMath::Clamp(Rules->DefaultSlots, 0, GetSlotCount(Part)) : 0;
}

float UNomadGenSession::GetExtraChancePercent(ENomadBodyPart Part, int32 ExtraSlot) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	return Rules ? UNomadGeneticsConfig::GetExtraChancePercent(*Rules, ExtraSlot) : 0.0f;
}

TArray<FNomadGenSlotView> UNomadGenSession::GetSlotViews() const
{
	TArray<FNomadGenSlotView> Result;
	if (!Config)
	{
		return Result;
	}
	// Default parts first, then Extra parts (Torso is appended last in the enum but belongs to Default).
	for (const ENomadPartGroup Group : { ENomadPartGroup::Default, ENomadPartGroup::Extra })
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		if (GetPartGroup(Part) != Group)
		{
			continue;
		}
		const int32 Default = GetDefaultCount(Part);
		for (int32 Slot = 0; Slot < GetSlotCount(Part); ++Slot)
		{
			FNomadGenSlotView View;
			View.BodyPart = Part;
			View.SlotIndex = Slot;
			View.bDefault = Slot < Default;
			View.FillChancePercent = View.bDefault ? 100.0f : GetExtraChancePercent(Part, Slot - Default);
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
		if (Part == ENomadBodyPart::Head && GetSlotCount(ENomadBodyPart::HeadAccessory))
		{
			FNomadGenSlotView& Set = Result.AddDefaulted_GetRef();
			Set.BodyPart = ENomadBodyPart::HeadAccessory;
			Set.bDefault = true;
			const int32 Head = NomadBiped::FindPrimaryGeneIndex(Genes, Part);
			if (Head != INDEX_NONE)
			{
				Set.bFilled = true;
				Set.TraitId = Genes[Head].HeadAccessoryId;
				if (Set.TraitId.IsNone())
				{
					Set.TraitId = FName(TEXT("Legacy"));
				}
			}
		}
	}
	return Result;
}

TArray<FNomadGenPoolView> UNomadGenSession::GetPoolViews(ENomadBodyPart Part, int32 SlotIndex) const
{
	TArray<FNomadGenPoolView> Result;
	if (Part == ENomadBodyPart::HeadAccessory)
	{
		const int32 Head = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
		if (Head != INDEX_NONE && SlotIndex == 0 && GetSlotCount(Part))
		{
			const FName CurrentSet = Genes[Head].HeadAccessoryId;
			for (FName Id : GetHeadSetOptions())
			{
				FNomadGenPoolView& Set = Result.AddDefaulted_GetRef();
				Set.TraitId = Id.IsNone() ? FName(TEXT("Legacy")) : Id;
				Set.DisplayName = Set.TraitId.ToString();
				Set.Weight = Id.IsNone() ? 0.0f : 1.0f;
				Set.bSelected = CurrentSet == Id || CurrentSet == Set.TraitId;
			}
		}
		return Result;
	}
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	if (!Rules)
	{
		return Result;
	}
	const bool bDefault = SlotIndex < GetDefaultCount(Part);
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
		View.bAllowed = NomadGeneticsGenerator::CanPlaceTrait(*Config, Genes, Part, SlotIndex, bDefault, Entry.TraitId, Reason);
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
		const int32 Default = GetDefaultCount(Part);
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
			if (Gene.bDefault != (Gene.SlotIndex < Default))
			{
				Problems.Add(Where + TEXT(": default flag is wrong."));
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
			// A default slot may only be empty if the pool had nothing left to give.
			for (int32 Slot = 0; Slot < Default; ++Slot)
			{
				const bool bFilled = Genes.ContainsByPredicate([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex == Slot; });
				if (!bFilled && Rules->Pool.Num() > Slot)
				{
					Problems.Add(FString::Printf(TEXT("%s slot %d: default slot is empty."), *PartName(Part), Slot + 1));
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
	return Rules ? Rules->ExtraChanceTiers.Num() : 0;
}

bool UNomadGenSession::GetTier(ENomadBodyPart Part, int32 TierIndex, int32& OutFromExtraSlot, float& OutChancePercent) const
{
	const FNomadBodyPartRules* Rules = Config ? Config->FindRules(Part) : nullptr;
	if (!Rules || !Rules->ExtraChanceTiers.IsValidIndex(TierIndex))
	{
		return false;
	}
	OutFromExtraSlot = Rules->ExtraChanceTiers[TierIndex].FromExtraSlot;
	OutChancePercent = Rules->ExtraChanceTiers[TierIndex].ChancePercent;
	return true;
}

bool UNomadGenSession::SetTier(ENomadBodyPart Part, int32 TierIndex, int32 FromExtraSlot, float ChancePercent)
{
	FNomadBodyPartRules* Rules = Config ? const_cast<FNomadBodyPartRules*>(Config->FindRules(Part)) : nullptr;
	if (!Rules || !Rules->ExtraChanceTiers.IsValidIndex(TierIndex))
	{
		return false;
	}
#if WITH_EDITOR
	Config->Modify();
#endif
	Rules->ExtraChanceTiers[TierIndex].FromExtraSlot = FMath::Max(0, FromExtraSlot);
	Rules->ExtraChanceTiers[TierIndex].ChancePercent = FMath::Clamp(ChancePercent, 0.0f, 100.0f);
	return true;
}

FNomadBodyPartRules* UNomadGenSession::FindRulesMutable(ENomadBodyPart Part) const
{
	return Config ? const_cast<FNomadBodyPartRules*>(Config->FindRules(Part)) : nullptr;
}

// --- Slot counts, per-slot chances, trait table ---

bool UNomadGenSession::SetSlotCounts(ENomadBodyPart Part, int32 TotalSlots, int32 DefaultSlots)
{
	if (Part == ENomadBodyPart::HeadAccessory)
	{
		return false;
	}
	FNomadBodyPartRules* Rules = FindRulesMutable(Part);
	if (!Rules)
	{
		return false;
	}
	Config->Modify();
	Rules->SlotCount = FMath::Max(0, TotalSlots);
	Rules->DefaultSlots = FMath::Clamp(DefaultSlots, 0, Rules->SlotCount);
	// Keep the nomad in step: drop genes in slots that no longer exist, refresh their default flag.
	Genes.RemoveAll([&](const FNomadGene& G) { return G.BodyPart == Part && G.SlotIndex >= Rules->SlotCount; });
	for (FNomadGene& G : Genes)
	{
		if (G.BodyPart == Part)
		{
			G.bDefault = G.SlotIndex < Rules->DefaultSlots;
		}
	}
	OnGenesChanged.Broadcast();
	return true;
}

bool UNomadGenSession::SetExtraSlotChance(ENomadBodyPart Part, int32 ExtraSlot, float ChancePercent)
{
	FNomadBodyPartRules* Rules = FindRulesMutable(Part);
	if (!Rules || ExtraSlot < 0)
	{
		return false;
	}
	// Expand the tiers to one value per extra slot, change one, then merge equal neighbours back into tiers.
	// The last tier keeps applying to every slot above it, so the game's roll code needs no change.
	int32 Highest = FMath::Max(ExtraSlot, FMath::Max(0, Rules->SlotCount - Rules->DefaultSlots - 1));
	for (const FNomadExtraChanceTier& Tier : Rules->ExtraChanceTiers)
	{
		Highest = FMath::Max(Highest, Tier.FromExtraSlot);
	}
	TArray<float> PerSlot;
	for (int32 i = 0; i <= Highest; ++i)
	{
		PerSlot.Add(UNomadGeneticsConfig::GetExtraChancePercent(*Rules, i));
	}
	PerSlot[ExtraSlot] = FMath::Clamp(ChancePercent, 0.0f, 100.0f);

	Config->Modify();
	Rules->ExtraChanceTiers.Reset();
	for (int32 i = 0; i < PerSlot.Num(); ++i)
	{
		if (i == 0 || !FMath::IsNearlyEqual(PerSlot[i], PerSlot[i - 1]))
		{
			FNomadExtraChanceTier Tier;
			Tier.FromExtraSlot = i;
			Tier.ChancePercent = PerSlot[i];
			Rules->ExtraChanceTiers.Add(Tier);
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
		if (RA.BodyPart != RB.BodyPart || RA.SlotCount != RB.SlotCount || RA.DefaultSlots != RB.DefaultSlots
			|| RA.ExtraChanceTiers.Num() != RB.ExtraChanceTiers.Num() || RA.Pool.Num() != RB.Pool.Num())
		{
			return false;
		}
		for (int32 t = 0; t < RA.ExtraChanceTiers.Num(); ++t)
		{
			if (RA.ExtraChanceTiers[t].FromExtraSlot != RB.ExtraChanceTiers[t].FromExtraSlot
				|| !FMath::IsNearlyEqual(RA.ExtraChanceTiers[t].ChancePercent, RB.ExtraChanceTiers[t].ChancePercent))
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
	return Config && (!SameRules(Config->BodyParts, SavedBodyParts) || !SameTraits(Config->Traits, SavedTraits)
		|| !Config->MorphPaletteWeights.OrderIndependentCompareEqual(SavedMorphPaletteWeights)
		|| !Config->MorphMarkingWeights.OrderIndependentCompareEqual(SavedMorphMarkingWeights)
		|| Config->DefaultMorphPalette != SavedDefaultMorph.PaletteId
		|| Config->DefaultMorphMarking != SavedDefaultMorph.MarkingId);
}

void UNomadGenSession::TakeSnapshot()
{
	SavedBodyParts = Config ? Config->BodyParts : TArray<FNomadBodyPartRules>();
	SavedTraits = Config ? Config->Traits : TArray<FNomadTraitDef>();
	SavedMorphPaletteWeights = Config ? Config->MorphPaletteWeights : TMap<FName, float>();
	SavedMorphMarkingWeights = Config ? Config->MorphMarkingWeights : TMap<FName, float>();
	SavedDefaultMorph.PaletteId = Config ? Config->DefaultMorphPalette : NAME_None;
	SavedDefaultMorph.MarkingId = Config ? Config->DefaultMorphMarking : NAME_None;
}

void UNomadGenSession::ResetToSaved()
{
	if (!Config)
	{
		return;
	}
	Config->BodyParts = SavedBodyParts;
	Config->Traits = SavedTraits;
	Config->MorphPaletteWeights = SavedMorphPaletteWeights;
	Config->MorphMarkingWeights = SavedMorphMarkingWeights;
	Config->DefaultMorphPalette = SavedDefaultMorph.PaletteId;
	Config->DefaultMorphMarking = SavedDefaultMorph.MarkingId;
	if (!HasMorphIds(Morph.PaletteId, Morph.MarkingId))
	{
		Morph = GetDefaultMorph();
	}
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
