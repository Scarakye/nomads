#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Misc/EnumRange.h"
#include "NomadsStatusTypes.generated.h"

/** Every status effect a nomad can have. "Tired" is not here: it already exists as stamina on ANomadsUnit. */
UENUM(BlueprintType)
enum class ENomadsStatusEffect : uint8
{
	Hungry,
	Thirsty,
	Cold,
	Hot,
	Wet,
	Poisoned,
	Burned,
	Insane
};
// Lets C++ loop over every effect: for (ENomadsStatusEffect E : TEnumRange<ENomadsStatusEffect>()). Keep Last up to date.
ENUM_RANGE_BY_FIRST_AND_LAST(ENomadsStatusEffect, ENomadsStatusEffect::Hungry, ENomadsStatusEffect::Insane);

/**
 * Tuning for ONE effect. Lives in UNomadsStatusComponent::EffectConfigs (edit it on BP_NomadsUnit -> Status component).
 * How an effect works: exposure (an area, a task, a point of interest) fills an exposure timer. When the timer reaches
 * ExposureSecondsToTrigger the game rolls (BaseStartChance + bonus). A win starts the effect at StartAmount %; from then
 * on the amount builds by BuildPerSecond while the nomad stays exposed. Not exposed: it decays (if bDecays) or stays.
 */
USTRUCT(BlueprintType)
struct FNomadsStatusEffectConfig
{
	GENERATED_BODY()

	/** On: the amount falls back by DecayPerSecond while the nomad is not exposed (e.g. Wet drying). Off: it stays until cured. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	bool bDecays = false;

	/** Percent lost per second while not exposed (only if bDecays). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0, EditCondition = "bDecays"))
	float DecayPerSecond = 2.0f;

	/** Percent gained per second all the time, with no cause needed (Hungry, Thirsty). 0 = off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0))
	float PassiveRisePerSecond = 0.0f;

	/** Seconds of exposure (at time multiplier 1) before the start roll happens. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0, Units = "s"))
	float ExposureSecondsToTrigger = 5.0f;

	/** Odds (0..1) that the effect starts at each roll, before bonuses from points of interest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0, ClampMax = 1))
	float BaseStartChance = 0.5f;

	/** Amount (percent) the effect starts at when the roll succeeds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0, ClampMax = 100))
	float StartAmount = 5.0f;

	/** Percent gained per second while the effect is active and the nomad stays exposed (scaled by the time multiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0))
	float BuildPerSecond = 5.0f;

	/** How fast the exposure timer drains (seconds per second) once the nomad leaves, so brief visits don't add up forever. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0))
	float ExposureCooldownPerSecond = 2.0f;
};

/** Live numbers for one effect on one nomad (visible in the Details panel while playing). */
USTRUCT(BlueprintType)
struct FNomadsStatusEffectState
{
	GENERATED_BODY()

	/** 0..100 percent. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Status")
	float Amount = 0.0f;

	/** Seconds of exposure collected towards the next start roll. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Status")
	float ExposureTime = 0.0f;

	/** True once the effect has started (and until it falls back to 0). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Status")
	bool bActive = false;

	/** Whole percent last announced through OnStatusChanged. */
	int32 AnnouncedPercent = 0;
};

/**
 * A modifier a resource or point of interest carries. While a nomad works at it (Gathering state, within reach):
 * - if the nomad is already exposed to Effect (e.g. standing in that area): the roll odds get BonusChance added
 *   and exposure time runs TimeMultiplier times faster (the build speed too);
 * - otherwise, if bExposesOnItsOwn: working at it counts as exposure to Effect by itself.
 */
USTRUCT(BlueprintType)
struct FNomadsStatusModifier
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	ENomadsStatusEffect Effect = ENomadsStatusEffect::Poisoned;

	/** Added to the start chance (0.25 = +25 percentage points). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0, ClampMax = 1))
	float BonusChance = 0.25f;

	/** Multiplies time elapsed towards the effect (2 = twice as fast). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0))
	float TimeMultiplier = 2.0f;

	/** Working here exposes the nomad to Effect even outside any area. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	bool bExposesOnItsOwn = false;
};

/** A task (unit state) that exposes the nomad to an effect while the nomad is in that state. */
USTRUCT(BlueprintType)
struct FNomadsStatusTaskExposure
{
	GENERATED_BODY()

	/** e.g. Unit.State.Gathering. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (Categories = "Unit.State"))
	FGameplayTag UnitState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status")
	ENomadsStatusEffect Effect = ENomadsStatusEffect::Hungry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0, ClampMax = 1))
	float BonusChance = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Status", meta = (ClampMin = 0))
	float TimeMultiplier = 1.0f;
};
