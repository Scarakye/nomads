#pragma once

#include "CoreMinimal.h"
#include "Misc/EnumRange.h"
#include "NomadGeneticsTypes.generated.h"

/** Where on the body a gene sits. Each part has its own slots, rules and trait pool. */
UENUM(BlueprintType)
enum class ENomadBodyPart : uint8
{
	Head       UMETA(DisplayName = "Head"),
	LeftArm    UMETA(DisplayName = "Left Arm"),
	RightArm   UMETA(DisplayName = "Right Arm"),
	LeftLeg    UMETA(DisplayName = "Left Leg"),
	RightLeg   UMETA(DisplayName = "Right Leg"),
	Tail       UMETA(DisplayName = "Tail"),
	Wings      UMETA(DisplayName = "Wings"),
	Passives   UMETA(DisplayName = "Passives"),
	ExtraLimbs UMETA(DisplayName = "Extra Limbs"),
	/** Appended last so saved values of the others stay valid. Default part (see GetPartGroup). */
	Torso      UMETA(DisplayName = "Torso"),
	// Render/profile key only. Deliberately outside the gameplay gene iteration range.
	HeadAccessory UMETA(DisplayName = "Ears / horns"),
};
ENUM_RANGE_BY_FIRST_AND_LAST(ENomadBodyPart, ENomadBodyPart::Head, ENomadBodyPart::Torso);

/** Default parts every nomad has (Head + 4 limbs); Extra parts are optional additions. Fixed in code, not in the asset. */
UENUM(BlueprintType)
enum class ENomadPartGroup : uint8
{
	Default UMETA(DisplayName = "Default"),
	Extra   UMETA(DisplayName = "Extra"),
};

inline ENomadPartGroup GetPartGroup(ENomadBodyPart Part)
{
	switch (Part)
	{
	case ENomadBodyPart::Head:
	case ENomadBodyPart::LeftArm:
	case ENomadBodyPart::RightArm:
	case ENomadBodyPart::LeftLeg:
	case ENomadBodyPart::RightLeg:
	case ENomadBodyPart::Torso:
		return ENomadPartGroup::Default;
	default:
		return ENomadPartGroup::Extra;
	}
}

/** Exclusive: a body part holds at most ONE of these (cat head OR dog head). Additive: any number (spiky, furry). */
UENUM(BlueprintType)
enum class ENomadTraitKind : uint8
{
	Exclusive,
	Additive,
};

/** One trait in the library. The Id is what pools and genes refer to, and must be unique. */
USTRUCT(BlueprintType)
struct FNomadTraitDef
{
	GENERATED_BODY()

	/** Unique name used by pools and saved genes, e.g. "Cat" or "Spiky". Renaming breaks pools that use it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FName Id;

	/** Text shown to the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	ENomadTraitKind Kind = ENomadTraitKind::Exclusive;
};

/** A trait a body part may roll, with how likely it is compared with the others in the same pool. */
USTRUCT(BlueprintType)
struct FNomadTraitPoolEntry
{
	GENERATED_BODY()

	/** Must match an Id in the config's trait library. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (GetOptions = "GetTraitIdOptions"))
	FName TraitId;

	/** Relative odds inside this pool (2 = twice as likely as 1). 0 = never rolled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pool", meta = (ClampMin = 0))
	float Weight = 1.0f;
};

/**
 * Chance for extra slots from FromExtraSlot upwards, until the next tier starts.
 * Extra slots are counted from 0 after the default ones.
 * Example: {0, 100}, {3, 50} = extra slots 0-2 always fill, 3 and up fill half the time.
 */
USTRUCT(BlueprintType)
struct FNomadExtraChanceTier
{
	GENERATED_BODY()

	/** First extra slot (0 = the first slot after the default ones) this chance applies to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (ClampMin = 0))
	int32 FromExtraSlot = 0;

	/** Odds that each extra slot in this tier is filled, in percent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chance", meta = (ClampMin = 0, ClampMax = 100, Units = "Percent"))
	float ChancePercent = 100.0f;
};

/** Slot counts, extra chances and trait pool of one body part. */
USTRUCT(BlueprintType)
struct FNomadBodyPartRules
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body Part")
	ENomadBodyPart BodyPart = ENomadBodyPart::Head;

	/** Total slots (default + extra). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body Part", meta = (ClampMin = 0))
	int32 SlotCount = 1;

	/** The first slots are always filled at spawn (with an exclusive trait if the pool has one). The rest are extra slots. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body Part", meta = (ClampMin = 0))
	int32 DefaultSlots = 0;

	/** Fill chances for the extra slots. No tiers = extra slots never fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body Part")
	TArray<FNomadExtraChanceTier> ExtraChanceTiers;

	/** Traits this body part can roll. A trait may be in several pools. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body Part")
	TArray<FNomadTraitPoolEntry> Pool;
};

/** One filled slot on a nomad: "Head, slot 2 = Spiky". */
USTRUCT(BlueprintType)
struct FNomadGene
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gene")
	ENomadBodyPart BodyPart = ENomadBodyPart::Head;

	/** 0-based slot on the body part. Slots below DefaultSlots are default. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gene")
	int32 SlotIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gene")
	FName TraitId;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gene")
	bool bDefault = false;

	/** Appearance choice on the primary head gene. None is Legacy for existing data. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gene")
	FName HeadAccessoryId;
};
