#include "Knowledge/NomadsKnowledgeComponent.h"
#include "Knowledge/NomadsKnowledgeTags.h"
#include "NomadsGameplayTags.h"
#include "NomadsUnit.h"
#include "NomadsResource.h"
#include "Status/NomadsStatusComponent.h"

UNomadKnowledgeComponent::UNomadKnowledgeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

const FNomadKnowledgeEntry* UNomadKnowledgeComponent::FindEntry(FGameplayTag Tag) const
{
	return Entries.FindByPredicate([&Tag](const FNomadKnowledgeEntry& E) { return E.Tag == Tag; });
}

float UNomadKnowledgeComponent::GetExperience(FGameplayTag Tag) const
{
	const FNomadKnowledgeEntry* Entry = FindEntry(Tag);
	return Entry ? Entry->Experience : 0.0f;
}

float UNomadKnowledgeComponent::AddExperienceTime(FGameplayTag Tag, float Seconds)
{
	if (!Tag.IsValid() || Seconds <= 0.0f)
	{
		return GetExperience(Tag);
	}

	const FNomadKnowledgeRule* Rule = Rules.Find(Tag);
	const float PerSecond = Rule ? Rule->ExperiencePerSecond : DefaultExperiencePerSecond;

	FNomadKnowledgeEntry* Entry = Entries.FindByPredicate([&Tag](const FNomadKnowledgeEntry& E) { return E.Tag == Tag; });
	const bool bNew = (Entry == nullptr);
	if (bNew)
	{
		Entry = &Entries.AddDefaulted_GetRef();
		Entry->Tag = Tag;
	}

	const float Before = Entry->Experience;
	Entry->Experience = FMath::Clamp(Entry->Experience + PerSecond * Seconds, 0.0f, 100.0f);
	if (bNew || Entry->Experience != Before)
	{
		OnKnowledgeChanged.Broadcast(Tag, Entry->Experience, bNew);
	}
	return Entry->Experience;
}

FString UNomadKnowledgeComponent::GetDisplayName(FGameplayTag Tag) const
{
	if (const FNomadKnowledgeRule* Rule = Rules.Find(Tag))
	{
		if (!Rule->DisplayName.IsEmpty())
		{
			return Rule->DisplayName.ToString();
		}
	}
	// "Knowledge.Gather.Plants" -> "Gather Plants" (drop the first part, join the rest with spaces).
	TArray<FString> Parts;
	Tag.ToString().ParseIntoArray(Parts, TEXT("."));
	if (Parts.Num() > 1)
	{
		Parts.RemoveAt(0);
	}
	return FString::Join(Parts, TEXT(" "));
}

void UNomadKnowledgeComponent::BuildDisplayLines(TArray<FString>& OutLines) const
{
	for (const FNomadKnowledgeEntry& Entry : Entries)
	{
		OutLines.Add(FString::Printf(TEXT("%s %d%%"), *GetDisplayName(Entry.Tag), FMath::FloorToInt(Entry.Experience)));
	}
}

FText UNomadKnowledgeComponent::GetSidePanelTitle() const
{
	return NSLOCTEXT("Nomads", "KnowledgeTitle", "Knowledge");
}

void UNomadKnowledgeComponent::GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const
{
	TArray<FString> Lines;
	BuildDisplayLines(Lines);
	for (const FString& Line : Lines)
	{
		OutLines.Add({Line, FColor::White});
	}
}

void UNomadKnowledgeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	if (!Unit)
	{
		return;
	}

	// Gathering counts only while the nomad is actually working at the resource (not while walking to it).
	if (bLearnFromGathering && Unit->GetUnitState() == NomadsTags::Unit_State_Gathering && Unit->HasGatherTarget()
		&& Unit->IsInGatherReach(Unit->GetGatherTarget()))
	{
		const ANomadsResource* Target = Unit->GetGatherTarget();
		AddExperienceTime(Target->IsWorkSite() ? NomadsKnowledgeTags::Poi_WorkSite
			: NomadsKnowledgeTags::ForResourceType(Target->GetResourceType()), DeltaTime);
	}

	// A status effect counts for as long as the nomad has it (Tired = stamina low, from the unit itself).
	if (bLearnFromStatusEffects)
	{
		if (Unit->IsTired())
		{
			AddExperienceTime(NomadsKnowledgeTags::Status_Tired, DeltaTime);
		}
		if (const UNomadsStatusComponent* Status = Unit->FindComponentByClass<UNomadsStatusComponent>())
		{
			for (ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
			{
				if (Status->HasEffect(Effect))
				{
					AddExperienceTime(NomadsKnowledgeTags::ForStatusEffect(Effect), DeltaTime);
				}
			}
		}
	}
}
