#pragma once

#include "CoreMinimal.h"
#include "NomadsPace.generated.h"

/** The things every nomad does at its own speed (MS3 T5). ANomadsUnit::GetRate is the one place that answers. */
UENUM(BlueprintType)
enum class ENomadsRate : uint8
{
	Walk,         // walking speed
	Gather,       // gathering speed (higher = fewer seconds per unit)
	StaminaDrain, // stamina lost while walking or working
	Rest,         // stamina gained while resting
	Hunger,       // how fast it gets hungry
	Thirst,       // how fast it gets thirsty
	Count UMETA(Hidden)
};

/** How much nomads differ. Edit on BP_NomadsUnit -> Unit|Pace. */
USTRUCT(BlueprintType)
struct FNomadsPaceSettings
{
	GENERATED_BODY()

	/** Each nomad's own rates are 1 plus or minus up to this (0.2 = 20 %). 0 = all equal, and everyone starts full and fed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = 0, ClampMax = 0.9))
	float Variation = 0.2f;

	/** Lowest share of full stamina a nomad can start with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = 0, ClampMax = 1))
	float StartStaminaMin = 0.6f;

	/** Highest Hungry / Thirsty percent a nomad can start with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pace", meta = (ClampMin = 0, ClampMax = 90))
	float StartNeedMax = 40.0f;
};
