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
	Entry.Id = ++LastId;
	while (Entries.Num() > MaxEntries)
	{
		Entries.RemoveAt(0);
	}
	++Version;
}

UNomadsActivityLogComponent::FEntry* UNomadsActivityLogComponent::FindEntry(int32 Id)
{
	return Entries.FindByPredicate([Id](const FEntry& Entry) { return Entry.Id == Id; });
}

void UNomadsActivityLogComponent::LogAction(const FGameplayTag& State, const FString& Text, const FString& Tail, bool bNewAction)
{
	if (const FOpenLine* Open = OpenLines.Find(State))
	{
		const int32 Id = Open->Id;
		const FEntry* Old = FindEntry(Id);
		// Same action: rewritten as the newest line. A new one replaces it: an old "Heading to ..." (or a meal's
		// "...: heading to ...") has no result coming.
		if (!bNewAction || (Old && (Old->Text.StartsWith(TEXT("Heading to ")) || Old->Text.Contains(TEXT(": heading to ")))))
		{
			Entries.RemoveAll([Id](const FEntry& Entry) { return Entry.Id == Id; });
		}
	}
	AddEntry(Text);
	OpenLines.Add(State, FOpenLine{ LastId, Tail, bNewAction });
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

	// "Unit.State.Gathering" -> "Gathering"
	FString Name = OldState.IsValid() ? OldState.GetTagName().ToString() : FString();
	Name.Split(TEXT("."), nullptr, &Name, ESearchCase::IgnoreCase, ESearchDir::FromEnd);

	const int32 CarriedDelta = CarriedTotalNow - CarriedAtStateStart;
	FString Gathered;
	if (Name == TEXT("Gathering") && CarriedDelta > 0)
	{
		const FString& TypeName = !GatherTypeAtStateStart.IsEmpty() ? GatherTypeAtStateStart : GatherTypeName;
		Gathered = FString::Printf(TEXT("Gathered %d %s in %.1f s"), CarriedDelta, TypeName.IsEmpty() ? TEXT("resource(s)") : *TypeName, Seconds);
	}

	// An action that ends with nothing to show (tired, re-ordered...) says that, not the "Heading to ..." it started with.
	// Common for gathering: one unit takes longer than one spell of work (QA T12 round 1).
	FString NoResult;
	if (Name == TEXT("Gathering") && CarriedDelta <= 0)
	{
		const FString& TypeName = !GatherTypeAtStateStart.IsEmpty() ? GatherTypeAtStateStart : GatherTypeName;
		NoResult = TypeName.IsEmpty() ? FString::Printf(TEXT("Worked for %.1f s"), Seconds)
			: FString::Printf(TEXT("No %s yet after %.1f s"), *TypeName, Seconds);
	}
	else if (Name == TEXT("Resting"))
	{
		// Only used when there is no "Rested to ..." line: the rest was interrupted (rescue, night, an order).
		NoResult = FString::Printf(TEXT("Rest cut short after %.1f s"), Seconds);
	}
	else if (Name == TEXT("Delivering"))
	{
		NoResult = FString::Printf(TEXT("Stopped on the way to the stockpile after %.1f s"), Seconds);
	}

	// The action already has its line: complete that one instead of adding a second.
	FOpenLine Open;
	FEntry* Entry = OldState.IsValid() && OpenLines.RemoveAndCopyValue(OldState, Open) ? FindEntry(Open.Id) : nullptr;
	// An order given while already working: what was gathered gets its own line, the order stays readable.
	if (Entry && !Gathered.IsEmpty() && Open.bNewAction)
	{
		Entry = nullptr;
	}
	if (Entry)
	{
		if (!Gathered.IsEmpty())
		{
			// A failure line (tail " after") keeps its reason behind the result.
			Entry->Text = Open.Tail == TEXT(" after") ? Gathered + TEXT(". ") + Entry->Text : Gathered;
		}
		else if (!NoResult.IsEmpty() && Entry->Text.StartsWith(TEXT("Heading to ")))
		{
			Entry->Text = NoResult;
		}
		// The other walks that ended short: a meeting ("Heading to Reed ...") and a meal ("Thirsty 60%: heading to ...").
		// (Not Wandering: "Getting dark: heading to the light" is also its line when it arrives.)
		else if ((Name == TEXT("Meeting") && Entry->Text.StartsWith(TEXT("Heading to ")))
			|| (Name == TEXT("Consuming") && Entry->Text.Contains(TEXT(": heading to "))))
		{
			Entry->Text = Entry->Text.Replace(TEXT("Heading to "), TEXT("Stopped on the way to "), ESearchCase::CaseSensitive)
				.Replace(TEXT(": heading to "), TEXT(": stopped on the way to "), ESearchCase::CaseSensitive)
				+ FString::Printf(TEXT(" after %.1f s"), Seconds);
		}
		// A result line (tail " in") always gets its time, also when it took no time at all.
		else if (!Open.Tail.IsEmpty() && (Seconds >= MinLoggedSeconds || Open.Tail == TEXT(" in")))
		{
			Entry->Text += FString::Printf(TEXT("%s %.1f s"), *Open.Tail, Seconds);
		}
		++Version;
	}
	else if (OldState.IsValid() && Seconds >= MinLoggedSeconds)
	{
		if (Gathered.IsEmpty() && (Name == TEXT("Gathering") || Name == TEXT("Resting")))
		{
			Gathered = NoResult;
		}
		AddEntry(Gathered.IsEmpty() ? FString::Printf(TEXT("%s for %.1f s"), *Name, Seconds) : Gathered);
	}

	StateStartTime = Now;
	CarriedAtStateStart = CarriedTotalNow;
	GatherTypeAtStateStart = GatherTypeName;
}
