#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NomadsActivityLogComponent.generated.h"

/**
 * Keeps the last MaxEntries things that happened to ONE nomad ("Gathered 3 in 4.2 s", "Asked Nomad 2 for Water").
 * Added to ANomadsUnit as the default component "ActivityLog". Two ways in:
 *   - state changes: ANomadsUnit::SetUnitState calls OnStateChanged, which writes "what it just finished + how long".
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
	};

	TArray<FEntry> Entries; // oldest first
	int32 Version = 0;
	double StateStartTime = 0.0;
	int32 CarriedAtStateStart = 0;
	FString GatherTypeAtStateStart; // the gather job's type when the state began (the job may be gone at the end)
};
