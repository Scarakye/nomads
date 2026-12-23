#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NomadsStatusTypes.h"
#include "NomadsStatusComponent.generated.h"

class ANomadsStatusArea;
class ANomadsUnit;

/** Fires when the whole-percent value of an effect changes (e.g. Wet 12 -> 13). Fires at most once per percent step. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FNomadsStatusChangedSignature, ENomadsStatusEffect, Effect, float, NewAmount, float, OldAmount);
/** Fires when an effect starts (goes from off to on). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNomadsStatusStartedSignature, ENomadsStatusEffect, Effect, float, Amount);
/** Fires when an effect ends (falls back to 0). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNomadsStatusEndedSignature, ENomadsStatusEffect, Effect);

/**
 * Status effects of one nomad (Hungry, Thirsty, Cold, Hot, Wet, Poisoned, Burned, Insane), each 0..100 %.
 * Added to ANomadsUnit as a default component ("Status"). Labels and numbers only: it changes no behaviour.
 * Exposure comes from ANomadsStatusArea volumes, from FNomadsStatusModifier on resources / points of interest the nomad
 * works at, from task exposures (unit states), or from ReportExposure(). Design + events: Notes/nomad-status.md.
 */
UCLASS(ClassGroup = "Nomads", meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadsStatusComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNomadsStatusComponent();

	// --- Read ---

	/** 0..100. */
	UFUNCTION(BlueprintPure, Category = "Status")
	float GetAmount(ENomadsStatusEffect Effect) const;

	/** True when the effect is on (amount at or above MinShownAmount). */
	UFUNCTION(BlueprintPure, Category = "Status")
	bool HasEffect(ENomadsStatusEffect Effect) const;

	/** Display name of an effect, e.g. "Wet". */
	UFUNCTION(BlueprintPure, Category = "Status")
	static FString GetEffectName(ENomadsStatusEffect Effect);

	/** One line per shown effect, e.g. "Wet 34%\nHungry 12%" (empty if none). The unit puts this in its debug text. */
	UFUNCTION(BlueprintPure, Category = "Status")
	FString GetStatusText() const;

	/** Number of shown effects. */
	UFUNCTION(BlueprintPure, Category = "Status")
	int32 GetShownEffectCount() const;

	/**
	 * How fast this nomad gets hungry or thirsty compared to the normal speed (1 = normal; always 1 for other effects).
	 * The ONE place for it: traits, knowledge and personality plug in here later (MS2 T12).
	 */
	UFUNCTION(BlueprintPure, Category = "Status")
	float GetNeedSpeed(ENomadsStatusEffect Effect) const;

	// --- Change (cures, items, other systems) ---

	/** Adds (or with a negative value removes) percent, kept between 0 and 100. Starts or ends the effect as needed. */
	UFUNCTION(BlueprintCallable, Category = "Status")
	void AddAmount(ENomadsStatusEffect Effect, float Delta);

	UFUNCTION(BlueprintCallable, Category = "Status")
	void SetAmount(ENomadsStatusEffect Effect, float NewAmount);

	/**
	 * Marks the nomad as exposed to Effect for this frame (call every frame while exposed).
	 * TimeMultiplier speeds up time elapsed; BonusChance is added to the start chance. Several reports in one frame combine
	 * (multipliers multiply, bonuses add). Areas and modifiers use their own path; this is for other systems.
	 */
	UFUNCTION(BlueprintCallable, Category = "Status")
	void ReportExposure(ENomadsStatusEffect Effect, float TimeMultiplier = 1.0f, float BonusChance = 0.0f);

	// --- Areas (called by ANomadsStatusArea) ---

	void NotifyAreaEntered(ANomadsStatusArea* Area);
	void NotifyAreaExited(ANomadsStatusArea* Area);

	/** Cheat: while frozen, no effect rises, builds, rolls or decays (and the unit's stamina stops moving too). Runtime flag only. */
	UFUNCTION(BlueprintCallable, Category = "Status")
	void SetFrozen(bool bNewFrozen) { bFrozen = bNewFrozen; }

	UFUNCTION(BlueprintPure, Category = "Status")
	bool IsFrozen() const { return bFrozen; }

	/** Native event: the shown text changed (the unit refreshes its label). */
	FSimpleMulticastDelegate OnDisplayChanged;

	// --- Events other features can listen to (Blueprint-assignable) ---

	UPROPERTY(BlueprintAssignable, Category = "Status")
	FNomadsStatusChangedSignature OnStatusChanged;

	UPROPERTY(BlueprintAssignable, Category = "Status")
	FNomadsStatusStartedSignature OnStatusStarted;

	UPROPERTY(BlueprintAssignable, Category = "Status")
	FNomadsStatusEndedSignature OnStatusEnded;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Tuning (edit on BP_NomadsUnit -> Status) ---

	/** Per-effect tuning. Filled with dummy defaults in code; edit freely. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status")
	TMap<ENomadsStatusEffect, FNomadsStatusEffectConfig> EffectConfigs;

	/** How much nomads differ in getting hungry and thirsty: each one's own speeds are 1 plus or minus this (0.15 = 15 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status", meta = (ClampMin = 0, ClampMax = 0.9))
	float NeedSpeedVariation = 0.15f;

	/** This nomad's own hunger speed (rolled at BeginPlay, then fixed). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Status")
	float HungerSpeed = 1.0f;

	/** This nomad's own thirst speed. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Status")
	float ThirstSpeed = 1.0f;

	/** Units states that expose the nomad to an effect (e.g. Gathering -> Hungry). Empty by default. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status")
	TArray<FNomadsStatusTaskExposure> TaskExposures;

	/** Effects below this percent are not shown in the debug text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status", meta = (ClampMin = 0, ClampMax = 100))
	float MinShownAmount = 1.0f;

	/** Log every start / end / roll to LogNomads (for testing). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Status")
	bool bLogEvents = false;

	/** Live values per effect (read-only, for watching while playing). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Status")
	TMap<ENomadsStatusEffect, FNomadsStatusEffectState> States;

private:
	/** One frame's exposure to one effect. */
	struct FExposure
	{
		bool bExposed = false;
		float TimeMultiplier = 1.0f;
		float BonusChance = 0.0f;
	};

	bool bFrozen = false;
	TArray<TWeakObjectPtr<ANomadsStatusArea>> InAreas;
	TMap<ENomadsStatusEffect, FExposure> PendingReports;

	const FNomadsStatusEffectConfig& GetConfig(ENomadsStatusEffect Effect) const;
	FNomadsStatusEffectState& GetState(ENomadsStatusEffect Effect);
	static void AddExposure(TMap<ENomadsStatusEffect, FExposure>& Map, ENomadsStatusEffect Effect, float TimeMultiplier, float BonusChance);

	void GatherExposure(TMap<ENomadsStatusEffect, FExposure>& OutExposure) const;
	void UpdateEffect(ENomadsStatusEffect Effect, const FExposure& Exposure, float DeltaTime);
	/** Clamps, starts/ends the effect and announces whole-percent changes. */
	void ApplyAmount(ENomadsStatusEffect Effect, float NewAmount);
	void StartEffect(ENomadsStatusEffect Effect, float AtAmount);

	void FillDefaultConfigs();
};
