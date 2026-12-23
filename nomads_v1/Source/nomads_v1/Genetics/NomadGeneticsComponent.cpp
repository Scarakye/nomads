#include "NomadGeneticsComponent.h"
#include "NomadGeneticsConfig.h"
#include "NomadGeneticsGenerator.h"
#include "Appearance/NomadBipedAppearanceComponent.h"
#include "Appearance/NomadBipedLookup.h"
#include "Math/RandomStream.h"
#include "Misc/Guid.h"
#include "RTS/NomadsUnit.h"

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

int32 UNomadGeneticsComponent::GetDefaultSlotCount(ENomadBodyPart Part) const
{
	const FNomadBodyPartRules* Rules = GetConfig()->FindRules(Part);
	return Rules ? FMath::Clamp(Rules->DefaultSlots, 0, GetSlotCount(Part)) : 0;
}

float UNomadGeneticsComponent::GetExtraChancePercent(ENomadBodyPart Part, int32 ExtraSlot) const
{
	const FNomadBodyPartRules* Rules = GetConfig()->FindRules(Part);
	return Rules ? UNomadGeneticsConfig::GetExtraChancePercent(*Rules, ExtraSlot) : 0.0f;
}

void UNomadGeneticsComponent::GenerateGenes()
{
	// The rules live in NomadGeneticsGenerator (shared with the editor generation tool). Our own getters are passed in,
	// so future modifiers that change slot counts and chances here still apply.
	FNomadGenerationHooks Hooks;
	Hooks.GetSlotCount = [this](ENomadBodyPart Part) { return GetSlotCount(Part); };
	Hooks.GetDefaultSlotCount = [this](ENomadBodyPart Part) { return GetDefaultSlotCount(Part); };
	Hooks.GetExtraChancePercent = [this](ENomadBodyPart Part, int32 ExtraSlot) { return GetExtraChancePercent(Part, ExtraSlot); };

	NomadGeneticsGenerator::GenerateGenes(*GetConfig(), Genes, Hooks);

	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	const UNomadBipedAppearanceComponent* Appearance = Unit ? Unit->GetAppearance() : nullptr;
	const UNomadBipedLookup* Lookup = Appearance ? Appearance->GetBipedLookup() : nullptr;
	if (Lookup && !Lookup->HeadSets.IsEmpty())
	{
		// Seed independently of the global body RNG, including on subsequent rolls.
		FRandomStream HeadSetStream(static_cast<int32>(FGuid::NewGuid().A ^ NomadBiped::HeadSetSeedDomain));
		Lookup->RollHeadSet(Genes, HeadSetStream);
	}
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
	// Default parts first, then Extra parts, each group under a small heading (heading only if the group has genes).
	for (const ENomadPartGroup Group : { ENomadPartGroup::Default, ENomadPartGroup::Extra })
	{
	bool bHeadingAdded = false;
	for (const ENomadBodyPart Part : TEnumRange<ENomadBodyPart>())
	{
		if (GetPartGroup(Part) != Group)
		{
			continue;
		}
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
			if (!bHeadingAdded)
			{
				bHeadingAdded = true;
				OutLines.Add({ Group == ENomadPartGroup::Default ? TEXT("-- Default --") : TEXT("-- Extra --"), FColor(160, 160, 160) });
			}
			FNomadsPanelLine Out;
			Out.Text = FString::Printf(TEXT("%s: %s"), *StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Part)).ToString(), *Line);
			OutLines.Add(Out);
		}
	}
	}
	if (OutLines.IsEmpty())
	{
		OutLines.Add({ TEXT("(no genes)"), FColor(160, 160, 160) });
	}
}
