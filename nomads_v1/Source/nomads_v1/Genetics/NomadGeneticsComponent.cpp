#include "NomadGeneticsComponent.h"
#include "NomadGeneticsConfig.h"
#include "NomadGeneticsGenerator.h"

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
	// The rules live in NomadGeneticsGenerator (shared with the editor generation tool). Our own getters are passed in,
	// so future modifiers that change slot counts and chances here still apply.
	FNomadGenerationHooks Hooks;
	Hooks.GetSlotCount = [this](ENomadBodyPart Part) { return GetSlotCount(Part); };
	Hooks.GetMandatorySlotCount = [this](ENomadBodyPart Part) { return GetMandatorySlotCount(Part); };
	Hooks.GetBonusChancePercent = [this](ENomadBodyPart Part, int32 BonusSlot) { return GetBonusChancePercent(Part, BonusSlot); };

	NomadGeneticsGenerator::GenerateGenes(*GetConfig(), Genes, Hooks);

	OnGenesGenerated.Broadcast();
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
