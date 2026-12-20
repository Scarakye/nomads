#include "NomadsActivityLogComponent.h"
#include "Engine/World.h"

UNomadsActivityLogComponent::UNomadsActivityLogComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UNomadsActivityLogComponent::AddEntry(const FString& Text)
{
	FEntry& Entry = Entries.AddDefaulted_GetRef();
	Entry.Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	Entry.Text = Text;
	while (Entries.Num() > MaxEntries)
	{
		Entries.RemoveAt(0);
	}
	++Version;
}

TArray<FString> UNomadsActivityLogComponent::GetLines() const
{
	TArray<FString> Lines;
	for (int32 i = Entries.Num() - 1; i >= 0; --i)
	{
		const int32 Total = FMath::FloorToInt(Entries[i].Time);
		Lines.Add(FString::Printf(TEXT("[%d:%02d] %s"), Total / 60, Total % 60, *Entries[i].Text));
	}
	return Lines;
}

void UNomadsActivityLogComponent::OnStateChanged(const FGameplayTag& NewState, const FGameplayTag& OldState, int32 CarriedTotalNow, const FString& GatherTypeName)
{
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const float Seconds = static_cast<float>(Now - StateStartTime);

	if (OldState.IsValid() && Seconds >= MinLoggedSeconds)
	{
		// "Unit.State.Gathering" -> "Gathering"
		FString Name = OldState.GetTagName().ToString();
		Name.Split(TEXT("."), nullptr, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd);

		const int32 CarriedDelta = CarriedTotalNow - CarriedAtStateStart;
		if (Name == TEXT("Gathering") && CarriedDelta > 0)
		{
			const FString& TypeName = !GatherTypeAtStateStart.IsEmpty() ? GatherTypeAtStateStart : GatherTypeName;
			AddEntry(FString::Printf(TEXT("Gathered %d %s in %.1f s"), CarriedDelta, TypeName.IsEmpty() ? TEXT("resource(s)") : *TypeName, Seconds));
		}
		else
		{
			AddEntry(FString::Printf(TEXT("%s for %.1f s"), *Name, Seconds));
		}
	}

	StateStartTime = Now;
	CarriedAtStateStart = CarriedTotalNow;
	GatherTypeAtStateStart = GatherTypeName;
}
