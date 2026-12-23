#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NomadsActivityLogComponent.generated.h"

/**
 * Keeps the last MaxEntries things that happened to ONE nomad ("Gathered 3 in 4.2 s", "Asked Nomad 2 for Water").
 * Added to ANomadsUnit as the default component "ActivityLog". Two ways in:
 *   - state changes: ANomadsUnit::SetUnitState calls OnStateChanged, which writes "what it just finished + how long",
 *     or adds that to the action's own line if there is one (LogAction): never two lines for one action.
 *   - one-off events: any system calls AddEntry(Text) (survival: asked, gave, picked up, ate, drank...).
 * Shown by the HUD's activity log panel (reads GetLines). Notes: Notes/nomad-behaviour.md.
 */
UCLASS(ClassGroup = "Nomads", meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadsActivityLogComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNomadsActivityLogComponent();

	/** Adds one line (oldest line drops off when full). Stamped with the game time. */
	UFUNCTION(BlueprintCallable, Category = "Activity Log")
	void AddEntry(const FString& Text);

	/**
	 * One action = one line (MS1 T12). Writes Text as State's open line: rewrites that line (and moves it to the top),
	 * or adds it (bNewAction: always adds). When the unit leaves State, Tail and the time are added to it
	 * ("Rested to 100% by resting for 12.0 s") instead of a second "Resting for 12.0 s" line. Empty Tail: nothing added.
	 */
	void LogAction(const FGameplayTag& State, const FString& Text, const FString& Tail, bool bNewAction = false);

	bool HasOpenLine(const FGameplayTag& State) const { return OpenLines.Contains(State); }

	/** State's open line stays as written: it gets no time (an order that waits for a rest). */
	void CloseLine(const FGameplayTag& State) { OpenLines.Remove(State); }

	/** Lines, newest FIRST, each "[m:ss] text". */
	UFUNCTION(BlueprintPure, Category = "Activity Log")
	TArray<FString> GetLines() const;

	/** Bumps when a line is added: the panel redraws only when this changes. */
	int32 GetVersion() const { return Version; }

	/** Called by ANomadsUnit::SetUnitState. Logs the state that just ended, with its duration (and units gathered,
	 *  named by GatherTypeName, e.g. "Gathered 3 Water in 4.2 s"). */
	void OnStateChanged(const FGameplayTag& NewState, const FGameplayTag& OldState, int32 CarriedTotalNow, const FString& GatherTypeName);

protected:
	/** Most lines kept. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activity Log", meta = (ClampMin = 1))
	int32 MaxEntries = 40;

	/** States that lasted less than this (seconds) are not logged (stops the log filling with flicker). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activity Log", meta = (ClampMin = 0, Units = "s"))
	float MinLoggedSeconds = 0.5f;

private:
	struct FEntry
	{
		double Time = 0.0;
		FString Text;
		int32 Id = 0;
	};

	/** A line still waiting for its state to end. */
	struct FOpenLine
	{
		int32 Id = 0;
		FString Tail;
		bool bNewAction = false; // still the line that announced the action (an order): no result has rewritten it
	};

	FEntry* FindEntry(int32 Id);

	TArray<FEntry> Entries; // oldest first
	TMap<FGameplayTag, FOpenLine> OpenLines;
	int32 LastId = 0;
	int32 Version = 0;
	double StateStartTime = 0.0;
	int32 CarriedAtStateStart = 0;
	FString GatherTypeAtStateStart; // the gather job's type when the state began (the job may be gone at the end)
};
