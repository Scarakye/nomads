#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsSurvivalComponent.generated.h"

class ANomadsUnit;
class ANomadsResourcePatch;

/** Where a needy nomad gets its water / food from. Chosen by ChooseAction(). */
UENUM(BlueprintType)
enum class ENomadsSurvivalSource : uint8
{
	None,
	OwnSupply,   // its personal supply: use it on the spot
	Stockpile,   // walk to a resource patch and use what is stored there
	Carrier,     // ask a nearby nomad that carries some
	Resource     // walk to a Water / Plants resource and drink / eat straight from it (1 unit per sip / bite)
};

/**
 * Eating and drinking for one nomad (Thirsty <- Water, Hungry <- Plants). Added to ANomadsUnit as the default component
 * "Survival". Holds the nomad's PERSONAL SUPPLY (separate from the hauling bag), all tuning, and the give / request logic.
 * The StateTree task "Unit: Survive" walks and waits; this class decides what to do. Design + test list: Notes/nomad-survival.md.
 */
UCLASS(ClassGroup = "Nomads", meta = (BlueprintSpawnableComponent))
class NOMADS_V1_API UNomadsSurvivalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNomadsSurvivalComponent();

	// --- Which resource feeds which need (only Water and Plants are survival supplies) ---

	static bool IsSupplyType(ENomadsResourceType Type) { return Type == ENomadsResourceType::Water || Type == ENomadsResourceType::Plants; }

	/** 0..100: Thirsty for Water, Hungry for Plants (0 for other types). */
	UFUNCTION(BlueprintPure, Category = "Survival")
	float GetNeedAmount(ENomadsResourceType Type) const;

	// --- Personal supply ---

	UFUNCTION(BlueprintPure, Category = "Survival")
	int32 GetSupply(ENomadsResourceType Type) const;

	UFUNCTION(BlueprintPure, Category = "Survival")
	int32 GetSupplyTotal() const;

	UFUNCTION(BlueprintPure, Category = "Survival")
	int32 GetMaxSupply() const { return MaxSupplyPerType; }

	/** Adds supply up to MaxSupplyPerType. Returns how many were added. */
	UFUNCTION(BlueprintCallable, Category = "Survival")
	int32 AddSupply(ENomadsResourceType Type, int32 Count);

	/** Text lines for the HUD / labels, e.g. "Water 2/2\nPlants 1/2" (types at 0 are skipped; empty if nothing held). */
	UFUNCTION(BlueprintPure, Category = "Survival")
	FString GetSupplyText() const;

	/** What the nomad is doing about its needs right now, e.g. "drinking", "asking Nomad 3 for Water" (empty if nothing). */
	UFUNCTION(BlueprintPure, Category = "Survival")
	FString GetActivityText() const;

	// --- Using up ---

	/** Uses ONE unit from the personal supply: supply -1, the matching need drops by RestorePerUnit. False if none held. */
	UFUNCTION(BlueprintCallable, Category = "Survival")
	bool ConsumeFromSupply(ENomadsResourceType Type);

	/** Lowers the matching need by RestorePerUnit (the unit itself came from elsewhere, e.g. the stockpile). */
	void ApplyRestore(ENomadsResourceType Type);

	/** True while the need is still worth satisfying (at or above StopBelow). */
	bool NeedsMore(ENomadsResourceType Type) const { return GetNeedAmount(Type) >= StopBelow; }

	// --- Collapse and rescue (MS1 T4) ---

	/** Thirsty or Hungry is at CollapseThreshold. */
	bool IsAtCollapse() const;

	/**
	 * What could THIS nomad bring Target? Water first: from its supply or bag (OutPatch null), else from a stockpile.
	 * False = nothing to bring. OutResource: a plant or water to grab one unit from (MS3 T3).
	 * OutDistance (cm): the straight way there, past the source if there is one. OnlyType: ask about that one only.
	 */
	bool FindRescueSupply(const ANomadsUnit* Target, ENomadsResourceType& OutType, ANomadsResourcePatch*& OutPatch,
		ANomadsResource** OutResource = nullptr, float* OutDistance = nullptr,
		const ENomadsResourceType* OnlyType = nullptr) const;

	/** Starts handing one unit to this nomad, needed or not (the Give cheat). False = it has nothing to give, or they have no room. */
	bool GiveNow(ANomadsUnit* To);

	/** Forgets a running retry cooldown (the Eat and Drink cheats). */
	void ClearCooldown() { CooldownUntil = 0.0; }

	/** Gives one unit from the supply straight into Target's need. */
	bool GiveRescueUnit(ANomadsUnit* Target, ENomadsResourceType Type);

	/** The need is high enough to act on (at or above ActThreshold). Never for a collapsed or dead nomad. */
	bool IsNeedy(ENomadsResourceType Type) const;

	/** It knows where to get this type: own supply, a stockpile, a resource it remembers, or a carrier close by. */
	bool HasKnownSource(ENomadsResourceType Type) const;
	float GetUrgentThreshold() const { return UrgentThreshold; }

	float GetCollapseThreshold() const { return CollapseThreshold; }
	float GetCollapseSecondsToDeath() const { return CollapseSecondsToDeath; }
	float GetRescueRange() const { return RescueRange; }
	float GetCallRange() const { return CallRange; }
	float GetRescueSeconds() const { return RescueSeconds; }
	float GetWaitDistance() const { return RescueWaitDistance; }
	float GetGiveSeconds() const { return GiveSeconds; }
	float GetRetryCooldown() const { return RetryCooldown; }

	// --- Choosing what to do (used by the StateTree condition and task) ---

	/**
	 * The one decision for a needy nomad: for the needier of Water / Plants (needs at or above ActThreshold) pick a source:
	 *   1) own supply  2) the nearer of a stockpile within StockpileSeekRadius that has that type, or a Water / Plants
	 *   resource within ResourceSeekRadius (drink / eat straight from it)  3) a carrier within HelpRadius.
	 * If the first type has no source, the other type is tried. Returns false when there is nothing to do (also while on cooldown).
	 */
	bool ChooseAction(ENomadsResourceType& OutType, ENomadsSurvivalSource& OutSource, ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier,
		ANomadsResource*& OutResource, bool bUrgentOnly = false) const;

	/** True when Thirsty or Hungry is at or above UrgentThreshold (the level that interrupts gathering and hauling). */
	bool IsUrgent() const;

	/** Moves Water / Plants from the hauling bag into the personal supply, as far as the supply has room. Called when the bag gains units. */
	void MoveBagToSupply();

	// --- Activity log hooks (the unit's ActivityLog gets one line each) ---
	void NotifyStarted(ENomadsResourceType Type, ENomadsSurvivalSource Source);
	/** One unit eaten / drunk from Source (a gift counts as own supply: it lands there first). */
	void NotifyUsed(ENomadsResourceType Type, ENomadsSurvivalSource Source);

	/** Player order "use the stockpile": the type is the higher need among types the patch holds. Returns false if nothing fits. */
	bool ChooseOrderedAction(ANomadsResourcePatch* Patch, ENomadsResourceType& OutType) const;

	/** Order storage: set by ANomadsUnit::ConsumeAtPatch, taken (and cleared) by the "Unit: Survive" task. */
	void SetOrderedPatch(ANomadsResourcePatch* Patch, bool bAfterDelivery = false) { OrderedPatch = Patch; bOrderedAfterDelivery = bAfterDelivery; }
	ANomadsResourcePatch* TakeOrderedPatch(bool& bOutAfterDelivery);

	/**
	 * The meal after an ordered delivery: the needier of Water / Plants at or above ActThreshold, from the stockpile if it
	 * has some, else like any other need (own supply, nearest other stockpile or Water / Plants resource, a carrier; MS2 T3).
	 * False = no need is that high, or nothing to satisfy it with.
	 */
	bool ChooseMealAfterDelivery(ANomadsResourcePatch* Patch, ENomadsResourceType& OutType, ENomadsSurvivalSource& OutSource,
		ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier, ANomadsResource*& OutResource) const;

	/** After a failed attempt: no new autonomous attempts for RetryCooldown seconds (stops the tree flapping). */
	void StartCooldown();
	bool IsOnCooldown() const;

	// --- The stockpile pick-up decision ---

	/**
	 * THE one place that decides "should this nomad take supplies from the stockpile now?". Called once per visit.
	 * Placeholder rule: a random roll against PickUpChance. Replace the body (or override in Blueprint) with real conditions later.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Survival")
	bool ShouldPickUpSupplies(ANomadsResourcePatch* Patch, ENomadsResourceType Type) const;

	/** Called after a stockpile visit: for Water and Plants, if ShouldPickUpSupplies says yes, take up to the free room.
	 *  Shown with the unit's Take animation: a task that wants to see it out waits while the unit IsPlayingAction. */
	void TryPickUpSupplies(ANomadsResourcePatch* Patch);

	// --- Giving and requesting (carrier <-> needy nomad) ---

	/** A needy nomad asks THIS nomad for a unit. True = accepted (a gift starts); false = declined or busy. */
	bool ReceiveRequest(ANomadsUnit* Requester, ENomadsResourceType Type);

	/** Needy side: ask Carrier for one unit of Type. Shows "asking X for Water". True if accepted. */
	bool RequestFrom(ANomadsUnit* Carrier, ENomadsResourceType Type);

	/** Ordered meeting: for Water and Plants, whichever of the two is needy gets one unit from the other if it can
	 *  spare it (a normal gift). Logs the result on both nomads. True if any gift started. */
	bool MeetWith(ANomadsUnit* Other);

	/** Set / clear the text shown under "what it is doing" (the unit redraws its label). */
	void SetActivity(const FString& Text);

	/** Native event: supplies or activity text changed (the unit refreshes its labels). */
	FSimpleMulticastDelegate OnDisplayChanged;

	/** Seconds one unit takes to eat or drink. Read by the task. */
	float GetUseSeconds() const { return UseSeconds; }
	float GetRequestTimeout() const { return RequestTimeout; }
	float GetStopBelow() const { return StopBelow; }

	/** Can hand one unit of Type to someone: holds 2+, or holds 1 and is not itself needy for it. */
	bool CanSpare(ENomadsResourceType Type) const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Tuning (placeholders; edit on BP_NomadsUnit -> Survival) ---

	/** Percent removed from Thirsty / Hungry by ONE unit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival", meta = (ClampMin = 0, ClampMax = 100))
	float RestorePerUnit = 75.0f;

	/** A nomad acts on its own when Thirsty / Hungry reaches this percent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival", meta = (ClampMin = 0, ClampMax = 100))
	float ActThreshold = 75.0f;

	/** At or above this percent Thirsty / Hungry interrupts gathering and hauling (condition "Unit: Has Survival Need" with Urgent Only on). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival", meta = (ClampMin = 0, ClampMax = 100))
	float UrgentThreshold = 80.0f;

	/** It keeps eating / drinking until the need is below this percent (or the supply / stockpile runs out). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival", meta = (ClampMin = 0, ClampMax = 100))
	float StopBelow = 30.0f;

	/** Seconds one unit takes to eat or drink. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival", meta = (ClampMin = 0.05, Units = "s"))
	float UseSeconds = 1.0f;

	/** Most units of each type (Water, Plants) in the personal supply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Supply", meta = (ClampMin = 0))
	int32 MaxSupplyPerType = 2;

	/** NOT USED any more (nomads always fill their supply). Kept so values set in Blueprints are not lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Supply", meta = (ClampMin = 0, ClampMax = 1))
	float PickUpChance = 0.5f;

	/** A needy nomad goes to a stockpile only if it is within this distance (cm); otherwise it asks a carrier.
	 *  100 m: was 15 m, and nomads at the plants (60 m from the only lake) never drank and died (MS1 T4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Help", meta = (ClampMin = 0, Units = "cm"))
	float StockpileSeekRadius = 10000.0f;

	/** A needy nomad drinks / eats straight from a Water / Plants resource within this distance (cm) of its edge, when it is nearer than a stockpile. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Help", meta = (ClampMin = 0, Units = "cm"))
	float ResourceSeekRadius = 10000.0f;

	/** "Nearby" for giving and requesting (cm). 500 = 5 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Help", meta = (ClampMin = 0, Units = "cm"))
	float HelpRadius = 500.0f;

	/** Seconds a gift takes to hand over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Help", meta = (ClampMin = 0.05, Units = "s"))
	float GiveSeconds = 1.0f;

	/** How often a carrier looks around for a needy nomad to help (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Help", meta = (ClampMin = 0.1, Units = "s"))
	float GiveCheckInterval = 1.0f;

	/** How long a needy nomad waits for the gift after asking (seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Help", meta = (ClampMin = 0.1, Units = "s"))
	float RequestTimeout = 4.0f;

	/** After a failed attempt (nothing found, declined, timed out) the nomad waits this long before trying again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival", meta = (ClampMin = 0, Units = "s"))
	float RetryCooldown = 5.0f;

	/** A nomad collapses when Thirsty or Hungry reaches this percent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Collapse", meta = (ClampMin = 1, ClampMax = 100))
	float CollapseThreshold = 100.0f;

	/** A collapsed nomad dies after this long without help. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Collapse", meta = (ClampMin = 1, Units = "s"))
	float CollapseSecondsToDeath = 180.0f;

	/** Only for a map without fog of war: how far a nomad sees a collapsed one. With fog it is the nomad's own sight (15 m, 4 m in the dark). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Collapse", meta = (ClampMin = 0, Units = "cm"))
	float RescueRange = 1500.0f;

	/** A nomad calling for help is heard this far. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Collapse", meta = (ClampMin = 0, Units = "cm"))
	float CallRange = 4000.0f;

	/** Seconds the hand-over to a collapsed nomad takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Collapse", meta = (ClampMin = 0.05, Units = "s"))
	float RescueSeconds = 10.0f;

	/** A nomad with nothing to give waits with this gap to the collapsed one (leaves room for the helper). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival|Collapse", meta = (ClampMin = 0, Units = "cm"))
	float RescueWaitDistance = 200.0f;

	/** Log pick-ups, gifts and requests to LogNomads (for testing). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Survival")
	bool bLogEvents = false;

	/** Personal supply per type (read-only, for watching while playing). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Survival")
	TMap<ENomadsResourceType, int32> Supplies;

private:
	ANomadsUnit* GetUnit() const;
	/** One line into the unit's activity log (no-op if there is none). */
	void LogEvent(const FString& Text) const;

	/** The current meal's one log line (MS1 T12): how it started ("Thirsty 60%") and the units used so far. */
	FString MealIntro;
	int32 UnitsThisMeal = 0;
	/** Nearest stockpile holding Type within Radius of its edge, or null. OutGap = distance (cm) to its edge. */
	ANomadsResourcePatch* FindStockpileWith(ENomadsResourceType Type, float Radius, float& OutGap, bool bLitOnly = false, bool bZoneOnly = false) const;
	/** Nearest Water / Plants resource of Type (not a work site) within Radius of its edge, or null. OutGap = distance (cm) to its edge. */
	ANomadsResource* FindResourceWith(ENomadsResourceType Type, float Radius, float& OutGap, bool bLitOnly = false, bool bZoneOnly = false) const;
	ANomadsUnit* FindCarrierFor(ENomadsResourceType Type) const;
	bool ChooseSourceFor(ENomadsResourceType Type, ENomadsSurvivalSource& OutSource, ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier,
		ANomadsResource*& OutResource) const;
	void BeginGive(ANomadsUnit* Target, ENomadsResourceType Type);
	void LookForNeedyNomad();

	TWeakObjectPtr<ANomadsResourcePatch> OrderedPatch;
	bool bOrderedAfterDelivery = false;

	FString ActivityText;
	/** Set when giving: whom, what, and how long until the hand-over. */
	TWeakObjectPtr<ANomadsUnit> GiveTarget;
	ENomadsResourceType GiveType = ENomadsResourceType::Water;
	float GiveTimeLeft = 0.0f;
	float GiveCheckTimer = 0.0f;
	double CooldownUntil = 0.0;
};
