#include "Knowledge/NomadsKnowledgeComponent.h"
#include "Knowledge/NomadsKnowledgeTags.h"
#include "EngineUtils.h"
#include "NomadsGameplayTags.h"
#include "NomadsUnit.h"
#include "NomadsResource.h"
#include "Status/NomadsStatusComponent.h"

// The resource a nomad is working right now: state Gathering, has a target and is within reach of it (walking there
// doesn't count). Null if not working. (Name kept unique: unity builds merge .cpp files.)
static const ANomadsResource* KnowledgeWorkedResource(const ANomadsUnit& Unit)
{
	if (Unit.GetUnitState() != NomadsTags::Unit_State_Gathering || !Unit.HasGatherTarget())
	{
		return nullptr;
	}
	const ANomadsResource* Target = Unit.GetGatherTarget();
	return Unit.IsInGatherReach(Target) ? Target : nullptr;
}

UNomadKnowledgeComponent::UNomadKnowledgeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Learning is slow (1 % per minute), so 5 updates a second are plenty. Bigger steps keep the float sums exact near
	// 100 % and make the watch/share scans cheap. The engine passes the real time since the last update as DeltaTime.
	// Tunable per Blueprint: Details > Component Tick > Tick Interval (secs).
	PrimaryComponentTick.TickInterval = 0.2f;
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

float UNomadKnowledgeComponent::GetExperiencePerSecond(FGameplayTag Tag) const
{
	const FNomadKnowledgeRule* Rule = Rules.Find(Tag);
	return Rule ? Rule->ExperiencePerSecond : DefaultExperiencePerSecond;
}

float UNomadKnowledgeComponent::AddExperienceTime(FGameplayTag Tag, float Seconds)
{
	if (Seconds <= 0.0f)
	{
		return GetExperience(Tag);
	}
	return AddExperienceAmount(Tag, GetExperiencePerSecond(Tag) * Seconds);
}

float UNomadKnowledgeComponent::AddExperienceAmount(FGameplayTag Tag, float Amount)
{
	if (!Tag.IsValid() || Amount < 0.0f)
	{
		return GetExperience(Tag);
	}

	FNomadKnowledgeEntry* Entry = Entries.FindByPredicate([&Tag](const FNomadKnowledgeEntry& E) { return E.Tag == Tag; });
	const bool bNew = (Entry == nullptr);
	if (bNew)
	{
		Entry = &Entries.AddDefaulted_GetRef();
		Entry->Tag = Tag;
	}

	const float Before = Entry->Experience;
	Entry->Experience = FMath::Clamp(Entry->Experience + Amount, 0.0f, 100.0f);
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
	// Rounded down, so the list never shows more than the nomad has (100 % only when really full).
	const int32 Decimals = FMath::Clamp(DisplayDecimals, 0, 3);
	const float Step = FMath::Pow(10.0f, static_cast<float>(Decimals));
	for (const FNomadKnowledgeEntry& Entry : Entries)
	{
		const float Shown = FMath::FloorToFloat(Entry.Experience * Step) / Step;
		OutLines.Add(FString::Printf(TEXT("%s %.*f%%"), *GetDisplayName(Entry.Tag), Decimals, Shown));
	}
}

FText UNomadKnowledgeComponent::GetSidePanelTitle() const
{
	return NSLOCTEXT("Nomads", "KnowledgeTitle", "Knowledge");
}

FString UNomadKnowledgeComponent::GetActivityTag(FGameplayTag Tag) const
{
	if (TaskTag.IsValid() && Tag == TaskTag)
	{
		return bTaskShared ? TEXT("[Doing] (Bonus: Shared)") : TEXT("[Doing]");
	}
	if (WatchTag.IsValid() && Tag == WatchTag)
	{
		return TEXT("[Watching]");
	}
	return ActiveStatusTags.Contains(Tag) ? TEXT("[Affected]") : FString();
}

void UNomadKnowledgeComponent::GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const
{
	// Same lines as BuildDisplayLines (same order); entries growing right now are green with what affects them.
	TArray<FString> Lines;
	BuildDisplayLines(Lines);
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FString Activity = Entries.IsValidIndex(Index) ? GetActivityTag(Entries[Index].Tag) : FString();
		if (Activity.IsEmpty())
		{
			OutLines.Add({Lines[Index], FColor::White});
		}
		else
		{
			OutLines.Add({Lines[Index] + TEXT(" ") + Activity, ActiveLineColor});
		}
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

	// Own task first: it also refreshes what other nomads read about this one (task, rate, resource).
	LearnFromOwnTask(*Unit, DeltaTime);
	LearnFromWatching(*Unit, DeltaTime);
	if (bLearnFromStatusEffects)
	{
		LearnFromStatusEffects(*Unit, DeltaTime);
	}
}

void UNomadKnowledgeComponent::LearnFromOwnTask(const ANomadsUnit& Unit, float DeltaTime)
{
	const ANomadsResource* Resource = bLearnFromGathering ? KnowledgeWorkedResource(Unit) : nullptr;
	WorkedResource = Resource;
	TaskTag = FGameplayTag();
	TaskExpPerSecond = 0.0f;
	bTaskShared = false;
	if (!Resource)
	{
		return;
	}

	TaskTag = Resource->IsWorkSite() ? NomadsKnowledgeTags::Poi_WorkSite
		: NomadsKnowledgeTags::ForResourceType(Resource->GetResourceType());

	// Working together: any other nomad working the same resource boosts this one (flat, however many join).
	bool bShared = false;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It && !bShared; ++It)
	{
		const UNomadKnowledgeComponent* Other = (*It != &Unit) ? It->GetKnowledge() : nullptr;
		bShared = Other && Other->WorkedResource == WorkedResource;
	}

	bTaskShared = bShared && SharedWorkExpMultiplier != 1.0f;
	TaskExpPerSecond = GetExperiencePerSecond(TaskTag) * (bShared ? SharedWorkExpMultiplier : 1.0f);
	AddExperienceAmount(TaskTag, TaskExpPerSecond * DeltaTime);
}

void UNomadKnowledgeComponent::LearnFromWatching(const ANomadsUnit& Unit, float DeltaTime)
{
	WatchedWorker.Reset();
	WatchTag = FGameplayTag();
	// Batch 3: only a nomad that CHOSE to watch (state Watching) learns, from the nomad it watches.
	const ANomadsUnit* Worker = Unit.GetWatchTarget();
	if (WatchExpFraction <= 0.0f || Unit.GetUnitState() != NomadsTags::Unit_State_Watching || !Worker)
	{
		return;
	}
	const UNomadKnowledgeComponent* Other = Worker->GetKnowledge();
	if (!Other || !Other->TaskTag.IsValid() || Other->TaskExpPerSecond <= 0.0f
		|| FVector::DistSquared(Unit.GetActorLocation(), Worker->GetActorLocation()) > FMath::Square(static_cast<double>(WatchRange)))
	{
		return; // the worker is resting / delivering between bouts, or too far: nothing to learn this moment
	}
	WatchedWorker = const_cast<ANomadsUnit*>(Worker);
	WatchTag = Other->TaskTag;
	// A share of what the worker earns per second (incl. its shared boost), on the worker's knowledge.
	AddExperienceAmount(Other->TaskTag, WatchExpFraction * Other->TaskExpPerSecond * DeltaTime);
}

void UNomadKnowledgeComponent::LearnFromStatusEffects(const ANomadsUnit& Unit, float DeltaTime)
{
	// A status effect counts for as long as the nomad has it (Tired = stamina low, from the unit itself).
	ActiveStatusTags.Reset();
	if (Unit.IsTired())
	{
		AddExperienceTime(NomadsKnowledgeTags::Status_Tired, DeltaTime);
		ActiveStatusTags.Add(NomadsKnowledgeTags::Status_Tired);
	}
	if (const UNomadsStatusComponent* Status = Unit.FindComponentByClass<UNomadsStatusComponent>())
	{
		for (ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
		{
			if (Status->HasEffect(Effect))
			{
				AddExperienceTime(NomadsKnowledgeTags::ForStatusEffect(Effect), DeltaTime);
				ActiveStatusTags.Add(NomadsKnowledgeTags::ForStatusEffect(Effect));
			}
		}
	}
}
