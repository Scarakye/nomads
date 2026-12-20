#include "NomadGeneticsComponent.h"
#include "NomadGeneticsConfig.h"

DEFINE_LOG_CATEGORY_STATIC(LogNomadGenetics, Log, All);

UNomadGeneticsComponent::UNomadGeneticsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNomadGeneticsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bGenerateOnBeginPlay)
	{
		GenerateGenes();
	}
}

const UNomadGeneticsConfig* UNomadGeneticsComponent::GetConfig() const
{
	if (Config)
	{
		return Config;
	}
	if (!FallbackConfig)
	{
		// The config's constructor fills in the dummy animal data.
		FallbackConfig = NewObject<UNomadGeneticsConfig>(const_cast<UNomadGeneticsComponent*>(this), NAME_None, RF_Transient);
	}
	return FallbackConfig;
}

int32 UNomadGeneticsComponent::GetSlotCount(ENomadBodyPart Part) const
{
	const FNomadBodyPartRules* Rules = GetConfig()->FindRules(Part);
	return Rules ? FMath::Max(0, Rules->SlotCount) : 0;
}

int32 UNomadGeneticsComponent::GetMandatorySlotCount(ENomadBodyPart Part) const
{
	const FNomadBodyPartRules* Rules = GetConfig()->FindRules(Part);
	return Rules ? FMath::Clamp(Rules->MandatorySlots, 0, GetSlotCount(Part)) : 0;
}

float UNomadGeneticsComponent::GetBonusChancePercent(ENomadBodyPart Part, int32 BonusSlot) const
{
	const FNomadBodyPartRules* Rules = GetConfig()->FindRules(Part);
	return Rules ? UNomadGeneticsConfig::GetBonusChancePercent(*Rules, BonusSlot) : 0.0f;
}

void UNomadGeneticsComponent::GenerateGenes()
{
	Genes.Reset();
	const UNomadGeneticsConfig& Cfg = *GetConfig();

	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		const FNomadBodyPartRules* Rules = Cfg.FindRules(Part);
		if (!Rules)
		{
			continue;
		}

		const int32 SlotCount = GetSlotCount(Part);
		const int32 Mandatory = GetMandatorySlotCount(Part);
		TSet<FName> Used;          // a trait never appears twice on one body part
		bool bHasExclusive = false; // at most one exclusive trait per body part

		for (int32 Slot = 0; Slot < SlotCount; ++Slot)
		{
			const bool bMandatory = Slot < Mandatory;
			if (!bMandatory)
			{
				// Bonus slot: roll against its tier's chance. FRand is [0,1), so 100 % always fills and 0 % never does.
				if (FMath::FRand() * 100.0f >= GetBonusChancePercent(Part, Slot - Mandatory))
				{
					continue;
				}
			}

			const FName Picked = PickTrait(*Rules, Cfg, Used, bHasExclusive, bMandatory);
			if (Picked.IsNone())
			{
				continue; // pool ran dry: slot stays empty
			}

			Used.Add(Picked);
			const FNomadTraitDef* Def = Cfg.FindTrait(Picked);
			bHasExclusive |= Def && Def->Kind == ENomadTraitKind::Exclusive;

			FNomadGene Gene;
			Gene.BodyPart = Part;
			Gene.SlotIndex = Slot;
			Gene.TraitId = Picked;
			Gene.bMandatory = bMandatory;
			Genes.Add(Gene);
		}
	}

	OnGenesGenerated.Broadcast();
}

FName UNomadGeneticsComponent::PickTrait(const FNomadBodyPartRules& Rules, const UNomadGeneticsConfig& Cfg, const TSet<FName>& Used, bool bHasExclusive, bool bMandatory) const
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
		const FNomadTraitDef* Def = Cfg.FindTrait(Entry.TraitId);
		if (!Def)
		{
			UE_LOG(LogNomadGenetics, Warning, TEXT("Pool entry '%s' is not in the trait library."), *Entry.TraitId.ToString());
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

	// A mandatory slot gets an exclusive trait whenever the pool has one (the nomad's "main" look for that part).
	if (bMandatory && bAnyExclusive)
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
	float Roll = FMath::FRand() * TotalWeight;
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

TArray<FName> UNomadGeneticsComponent::GetTraitIdsOn(ENomadBodyPart Part) const
{
	TArray<FName> Result;
	for (const FNomadGene& Gene : Genes)
	{
		if (Gene.BodyPart == Part)
		{
			Result.Add(Gene.TraitId);
		}
	}
	return Result;
}

bool UNomadGeneticsComponent::HasTrait(FName TraitId) const
{
	return Genes.ContainsByPredicate([TraitId](const FNomadGene& Gene) { return Gene.TraitId == TraitId; });
}

// ---------------------------------------------------------------------------
// Left-edge panel
// ---------------------------------------------------------------------------

FText UNomadGeneticsComponent::GetSidePanelTitle() const
{
	return FText::FromString(TEXT("Genetics"));
}

void UNomadGeneticsComponent::GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const
{
	// One line per body part that has genes: "Head: 1 Cat, 2 +Spiky". Number = slot used, "+" = additive trait.
	const UNomadGeneticsConfig& Cfg = *GetConfig();
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		FString Line;
		for (const FNomadGene& Gene : Genes)
		{
			if (Gene.BodyPart != Part)
			{
				continue;
			}
			const FNomadTraitDef* Def = Cfg.FindTrait(Gene.TraitId);
			const bool bAdditive = Def && Def->Kind == ENomadTraitKind::Additive;
			if (!Line.IsEmpty())
			{
				Line += TEXT(", ");
			}
			Line += FString::Printf(TEXT("%d %s%s"), Gene.SlotIndex + 1, bAdditive ? TEXT("+") : TEXT(""), *Cfg.GetTraitDisplayName(Gene.TraitId).ToString());
		}
		if (!Line.IsEmpty())
		{
			FNomadsPanelLine Out;
			Out.Text = FString::Printf(TEXT("%s: %s"), *StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Part)).ToString(), *Line);
			OutLines.Add(Out);
		}
	}
	if (OutLines.IsEmpty())
	{
		OutLines.Add({ TEXT("(no genes)"), FColor(160, 160, 160) });
	}
}
