#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AITypes.h"
#include "GameplayTagContainer.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsPace.h"
#include "NomadsCheats.h"
#include "NomadsUnit.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UTexture2D;
class UStateTree;
class UStateTreeAIComponent;
class ANomadsResourcePatch;
class ANomadsSite;
class UNomadsSearchComponent;
class UNomadGeneticsComponent;
class UNomadBipedAppearanceComponent;
class UNomadsStatusComponent;
class UNomadKnowledgeComponent;
class UNomadsSurvivalComponent;
class UNomadsActivityLogComponent;
class UNomadsMemoryComponent;
class UAnimSequence;
class ANomadsTimeWeather;
struct FPathFollowingResult;

/** Kinds of player order. Lets a unit that ran out of stamina queue the order and start it again later (Notes/nomad-behaviour.md, Batch 2). */
UENUM(BlueprintType)
enum class ENomadsOrderKind : uint8
{
	None,    // acting on its own
	Move,    // walk to a point
	Gather,  // gather a resource (ordered gather job)
	Consume, // eat / drink at a stockpile
	Meet,    // walk to another nomad and trade
	Deliver, // carry the hauling bag to a stockpile (batch 3)
	Rescue,  // bring water / plants to a collapsed nomad (MS1 T4)
	Leave,   // pack and walk to the map edge (MS3 T22)
	Build    // build or feed a designated site (MS4 T12, T13). Keep new kinds at the end.
};

/** First tag of every action (user, 2026-12-23): who started it. */
UENUM(BlueprintType)
enum class ENomadsActionSource : uint8
{
	Autonomous, // the nomad's own doing, also a meal, rest or delivery it has to fit in before an order
	Ordered     // the very thing the player asked for
};

/** Second tag of every action (user, 2026-12-23): why. A nomad can only get bored of Enrichment and Forced. */
UENUM(BlueprintType)
enum class ENomadsActionKind : uint8
{
	Survival,   // it must, to meet a direct urgent need: never boring
	Enrichment, // neither a need nor an order behind it
	Forced      // because of a player's order
};

/** What a nomad is doing in a rescue (MS2 T4). Set by the StateTree task "Unit: Rescue"; None outside it. */
UENUM(BlueprintType)
enum class ENomadsRescueStage : uint8
{
	None,
	OnTheWay, // walking there, maybe past a stockpile first
	Helping,  // handing over (RescueSeconds)
	Waiting,  // nothing to give, but someone else is bringing something
	Calling   // nothing to give and nobody on the way: calls, others within CallRange hear it
};

/** What a nomad ordered to a full resource does instead (MS3 T14). */
enum class ENomadsNoRoom : uint8 { Wait, Watch, OwnChoice };

/** One step of the haul slowdown: up to this bag fullness the unit walks at this share of its normal speed (Notes/nomad-behaviour.md, Batch 3). */
USTRUCT(BlueprintType)
struct FNomadsHaulSpeedBand
{
	GENERATED_BODY()

	FNomadsHaulSpeedBand() = default;
	FNomadsHaulSpeedBand(float InUpToFullness, float InSpeedMultiplier) : UpToFullness(InUpToFullness), SpeedMultiplier(InSpeedMultiplier) {}

	/** Highest bag fullness (0..1) this band covers. Bands are read in list order; the first that covers the fullness wins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haul", meta = (ClampMin = 0, ClampMax = 1))
	float UpToFullness = 1.0f;

	/** Walk speed in this band, as a share of the normal speed (1 = no slowdown). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haul", meta = (ClampMin = 0.05, ClampMax = 1))
	float SpeedMultiplier = 1.0f;
};

/**
 * Placeholder unit for the gym.
 * It never reads input: the RTS player controller selects it and gives it move orders,
 * and its AI controller (Detour Crowd) walks it along the NavMesh.
 * Use the Blueprint child BP_NomadsUnit for values and look; size metrics in Notes/unit-control-plan.md.
 *
 * Behaviour comes from a StateTree (UnitStateTree) run by the AI controller. This class is the shared base for every
 * unit type (nomads, animals, raiders, caravans): each type is a child with its own tree. See Notes/unit-state-system-plan.md.
 */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsUnit : public ACharacter
{
	GENERATED_BODY()

public:
	ANomadsUnit();

	/** Shows or hides the selection ring, then calls OnSelectedChanged. */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void SetSelected(bool bNewSelected);

	UFUNCTION(BlueprintPure, Category = "Unit")
	bool IsSelected() const { return bSelected; }

	/**
	 * Player order: walk to a point (snapped to the NavMesh). Calls OnMoveOrdered.
	 * With a StateTree running, this stores the goal and sends the event Unit.Order.Move; the tree's Moving state walks.
	 * Without one, the unit walks straight away.
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit")
	void MoveToLocation(const FVector& Goal);

	/**
	 * Player order: gather this resource. Sets it as the unit's gather job and sends the event Unit.Order.Gather;
	 * the tree's Gathering state walks there and gathers. Calls OnGatherOrdered.
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit|Gathering")
	void GatherResource(ANomadsResource* Resource);

	/** Where the last player order asked the unit to go. */
	UFUNCTION(BlueprintPure, Category = "Unit")
	FVector GetOrderGoal() const { return OrderGoal; }

	// --- State (set by the StateTree task "Unit: Set State") ---

	/** Changes the unit's current state tag, updates the label and calls OnUnitStateChanged. */
	UFUNCTION(BlueprintCallable, Category = "Unit|State")
	void SetUnitState(FGameplayTag NewState);

	UFUNCTION(BlueprintPure, Category = "Unit|State")
	FGameplayTag GetUnitState() const { return UnitState; }

	/** The StateTree this unit type runs. Read by the AI controller when it takes control. */
	UStateTree* GetUnitStateTree() const { return UnitStateTree; }

	// --- Stamina ---

	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	float GetStamina() const { return Stamina; }

	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	float GetMaxStamina() const { return MaxStamina; }

	/** True when stamina is at or below TiredFraction of MaxStamina. Label only ("(tired)"); WantsToRest decides resting. */
	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	bool IsTired() const;

	/** True from the moment stamina runs out (0) until it is back above ExhaustedUntilFraction. The rest itself goes on. */
	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	bool IsExhausted() const { return bExhausted; }

	/**
	 * True when the unit should switch to resting: it is exhausted, or stamina is at or below RestBelowFraction while it is
	 * not carrying out a player order. Always false while it already rests. Read by the StateTree condition "Unit: Should Rest".
	 */
	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	bool WantsToRest() const;

	/** The player order the unit is carrying out now (None = acting on its own). */
	UFUNCTION(BlueprintPure, Category = "Unit|Orders")
	ENomadsOrderKind GetActiveOrder() const;

	/** The order waiting for stamina to reach ResumeOrderFraction (None if nothing waits). */
	UFUNCTION(BlueprintPure, Category = "Unit|Orders")
	ENomadsOrderKind GetQueuedOrder() const { return QueuedOrderKind; }

	/**
	 * Adds (or with a negative value removes) stamina, kept between 0 and MaxStamina.
	 * Ignored while the Status cheat "Freeze status" is on, unless bIgnoreFreeze (the Min/Max stamina cheats).
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit|Stamina")
	void AddStamina(float Amount, bool bIgnoreFreeze = false);

	// --- Cheat: hold still (HUD cheat panel; see Notes/hud-features.md) ---

	/** Held = the StateTree is stopped, so the nomad does no auto-moves (wander, eat, drink, auto-gather). Any player order releases it. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Cheats")
	void SetHeldStill(bool bHeld, bool bLog = true);

	UFUNCTION(BlueprintPure, Category = "Unit|Cheats")
	bool IsHeldStill() const { return bHeldStill; }

	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	float GetStaminaRegenPerSecond() const { return StaminaRegenPerSecond * GetRate(ENomadsRate::Rest); }
	/** Stamina at which the current rest stops: the waiting order's target, else the autonomous target (GetRestTargetFraction). */
	float GetRestUntilStamina() const;

	/**
	 * Share of MaxStamina a rest goes up to before doing ForOrder (None = acting on its own):
	 * Move / Meet / Consume / Deliver -> ResumeOrderFraction (50 %), Gather -> ResumeGatherOrderFraction (100 %),
	 * None -> RestUntilFraction (100 %). The ONE place to add a per-nomad modifier later (personality, age...).
	 */
	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	float GetRestTargetFraction(ENomadsOrderKind ForOrder) const;

	/** Rest-pose animation (sit) for the biped while resting; null if none is set or the asset is missing (= keep standing). */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	UAnimSequence* GetRestingAnimation() const;

	/** True while the unit rests standing still: Appearance shows GetRestingAnimation (held on its last frame) then. */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	bool IsSittingToRest() const;

	/** Looping grab-with-hands animation for gathering; null if none is set or the asset is missing (= as before). */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	UAnimSequence* GetGatherAnimation() const;

	/** True while the unit really gathers: standing in reach of a resource (not a work site), not walking there or delivering. */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	bool IsGatheringInPlace() const;

	/** Collapse animation; null if none is set or the asset is missing. */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	UAnimSequence* GetCollapsedAnimation() const;

	/**
	 * The animation for what the nomad does while standing still or lying down (MS2); null = just stand. The ONE place that
	 * picks it. bOutLoop: true = repeats, false = plays once and holds its last frame.
	 */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	UAnimSequence* GetPoseAnimation(bool& bOutLoop) const;

	/** Walk to use instead of the normal one (heavy load, tired); null = the normal walk. */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	UAnimSequence* GetWalkAnimation() const;

	// --- Actions shown once, in place: putting down, taking, handing over, standing up (MS2 T23 to T25) ---

	/** True while one plays. Its length is the clip's own. No clip set = never true, so nothing waits. */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	bool IsPlayingAction() const { return ActionAnim != nullptr; }

	/** True while it stands up or hands something over. Orders are taken at once, but the walk only starts when it is done. */
	UFUNCTION(BlueprintPure, Category = "Unit|Animation")
	bool AreFeetHeld() const { return bFeetHeld; }

	/** Takes something from a stockpile: turns to the pile. Cut short by walking off or by another state. */
	void PlayTake(const FVector& PileLocation);

	/** Hands something to another nomad: stops for it. Not while sitting, or busy with a rescue or another action. */
	void PlayGive(const ANomadsUnit* To);

	/** Turns to a point at once. */
	void FaceTowards(const FVector& Location);

	/** Set by "Unit: Rest" while it walks to the spot where it will sit down. */
	void SetWalkingToRest(bool bNow) { bWalkingToRest = bNow; }

	/** Set by "Unit: Survive" while it really eats or drinks (not on the way there). */
	void SetConsuming(bool bNow) { bConsuming = bNow; }

	// --- Each nomad's own pace (MS3 T5) ---

	/** This nomad's own multiplier (1 = the base value). Traits, knowledge and personality plug in here later. */
	UFUNCTION(BlueprintPure, Category = "Unit|Pace")
	float GetRate(ENomadsRate Rate) const;

	/** Rolls the rates and the start stamina and needs again. 0 = all rates 1, full stamina, no hunger or thirst. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Pace")
	void SetPaceVariation(float Variation);

	// --- Cheats for actions and states (MS3 T6) ---

	/** Runs the real action, first giving it what it needs. False = not possible now. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Cheats")
	bool DoCheat(ENomadsCheat Cheat);

	// --- Moving the tribe (MS3 T22; Notes/world-maps.md) ---

	/** Called once per living nomad when the tribe is told to leave. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Journey")
	void BeginJourney();

	/** Packed and at the edge. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Journey")
	bool IsReadyToLeave() const;

	/** Packed and walking to its spot right now (not resting, eating, packing, helping, on an order or down). */
	UFUNCTION(BlueprintCallable, Category = "Unit|Journey")
	bool IsWalkingToLeave() const;

	/** false = the move was cancelled. true = it arrived on the next map. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Journey")
	void EndJourney(bool bArrived);

	bool IsLeaving() const { return bLeaving; }
	bool HasPacked() const { return bPacked; }
	void SetPacked() { bPacked = true; }
	/** Done with this stockpile (packed there, or no way to it). With several it goes on to the next (MS4 T8). */
	void NotePackedAt(const ANomadsResourcePatch* Patch);
	bool HasPackedAt(const ANomadsResourcePatch* Patch) const;
	bool HasPackedAnywhere() const { return PackedAt.Num() > 0; }
	/** Should it (go back to) leaving now? Read by the StateTree condition "Unit: Should Leave". */
	bool ShouldLeave() const;

	// --- Building and feeding sites (MS4 T12, T13; code in NomadsUnitSites.cpp; Notes/campsite-behaviour.md) ---
	// The site job lasts like bLeaving: rests, meals and rescues come in between, then "Unit: Should Build" takes it up again.

	/** Takes on this site's job. Only ANomadsSite::AddNomad calls it. False = it can't now (down, moving with the tribe; not by the player: busy). */
	bool JoinSite(ANomadsSite* Site, bool bByPlayer);
	/** Gives the job up. What it carries stays in the bag. Tells the site. */
	void LeaveSite();

	/** The site this nomad builds or feeds; null = none. */
	UFUNCTION(BlueprintPure, Category = "Unit|Site")
	ANomadsSite* GetSite() const { return SiteJob.Get(); }

	/** The player added it by right-click: it stays until the site needs nothing more, also with nothing to do right now. */
	UFUNCTION(BlueprintPure, Category = "Unit|Site")
	bool IsSiteJobFromPlayer() const { return bSiteJobByPlayer; }

	/** May this site pick it by itself? Not on a player's order, resting from 0 %, urgent, rescuing, bored or leaving. */
	bool CanBePickedForSite(const ANomadsSite* Site) const;

	/** Fills the site's free places with the nearest free nomads. The site calls it about once a second. */
	static void PickNomadsForSite(ANomadsSite* Site);

	/** Should it (go back to) building now? Read by the StateTree condition "Unit: Should Build". */
	UFUNCTION(BlueprintPure, Category = "Unit|Site")
	bool ShouldBuild() const;

	/** Units of this type it is getting for its site, so that two nomads don't fetch the same one. */
	int32 GetSiteClaim(ENomadsResourceType Type) const { return Type == SiteClaimType ? SiteClaimCount : 0; }
	void SetSiteClaim(ENomadsResourceType Type, int32 Count) { SiteClaimType = Type; SiteClaimCount = Count; }
	void ClearSiteClaim() { SiteClaimCount = 0; }

	/** Units the site still lacks and nobody else is getting or carrying. */
	int32 GetUnclaimedForSite(const ANomadsSite* Site, ENomadsResourceType Type) const;

	/** Its gather job is for the site: it stops as soon as it has what is needed. */
	UFUNCTION(BlueprintPure, Category = "Unit|Site")
	bool IsGatheringForSite() const;
	void SetGatheringForSite(bool bNow) { bGatheringForSite = bNow; }
	/** Gathering for its site, and what it carries (or what others bring) is enough: stop. */
	bool IsSiteNeedCovered() const;
	/** The nearest one it knows for its site: inside the zone first. Leaves out one it just could not get to. */
	ANomadsResource* FindForSite(ENomadsResourceType Type) const;
	/** No site picks it for so long (it could not get there, or nobody knows where the material is). */
	void DelaySiteWork(float Seconds);

	/** "campfire" or "stockpile", for log lines. */
	static const TCHAR* GetSiteName(const ANomadsSite* Site);
	/** Walks to a free place beside the site. Invalid = no way. */
	FAIRequestID StartMoveToSite(const ANomadsSite* Site, float StandGap);
	/** Walks onto the near part of a stockpile. AimFraction = share of its radius from the centre. */
	FAIRequestID StartMoveToPatch(const ANomadsResourcePatch* Patch, float AimFraction);
	/** Where a full bag goes: a site that needs something in it, else the stockpile. An ordered delivery always goes to the stockpile. */
	const AActor* ChooseDropOffTarget() const;

	/** The nearest site that lacks something in this nomad's bag (a campfire comes before every stockpile), or null. */
	ANomadsSite* FindSiteForBag() const;
	/** Hands over what the site takes; the rest stays in the bag. Returns how many units. */
	int32 DropOffAtSite(ANomadsSite* Site);
	/** The job ended with material still in the bag and there is somewhere to take it. */
	bool ShouldDeliverSiteRemainder() const;
	bool IsInSiteReach(const ANomadsSite* Site) const;

	/** Set by "Unit: Build" while it really works at the site (building animation). */
	void SetWorkingOnSite(bool bNow) { bWorkingOnSite = bNow; }
	UFUNCTION(BlueprintPure, Category = "Unit|Site")
	bool IsWorkingOnSite() const { return bWorkingOnSite; }

	// --- Living inside the campsite zone (MS4 T6; code in NomadsUnitSites.cpp) ---

	/** Acting on its own while there is a zone. */
	UFUNCTION(BlueprintPure, Category = "Unit|Zone")
	bool MustStayInZone() const;

	/** May it choose this by itself? Always, unless it must stay in the zone and the target is outside. */
	bool MayChooseTarget(const AActor* Target) const;

	/** Outside without a reason: walk back in. Read by the StateTree condition "Unit: Should Return To Zone". */
	UFUNCTION(BlueprintPure, Category = "Unit|Zone")
	bool ShouldReturnToZone() const;
	/** There is a zone and it stands outside. */
	bool IsOutsideZone() const;
	void BeginZoneWalk();
	void EndZoneWalk();

	// --- At the campfire (MS4 T7, T9, T10; code in NomadsUnitSites.cpp) ---

	/** Free, and it is night or it is cold: go and sit by a burning fire. Read by "Unit: Should Go To Fire". */
	UFUNCTION(BlueprintPure, Category = "Unit|Fire")
	bool ShouldGoToFire() const;

	/** Claims a free place around the nearest burning fire with room; all taken = as close as it can. False = no fire. */
	bool ClaimFirePlace(FVector& OutPlace, FVector& OutFire);
	void ClearFirePlace() { FireSite = nullptr; FirePlace = INDEX_NONE; }
	/** The fire it has claimed a place at still burns. */
	bool IsFireBurning() const;
	/** Could not get to its place: no new try for this long. */
	void DelayFire(float Seconds);
	/** The place at this fire it has claimed; INDEX_NONE = none there. */
	int32 GetFirePlace(const ANomadsSite* Fire) const { return FireSite.Get() == Fire ? FirePlace : INDEX_NONE; }

	/** At its place at night: tired enough to fall asleep, or still sleeping after recovering (T10). */
	bool WantsToSleep(bool bNight) const;

	// --- A full resource (MS3 T14) ---

	/** Rolls what to do when every place at its resource is taken, by the three weights. */
	ENomadsNoRoom ChooseNoRoom() const;
	float GetNoRoomRetrySeconds() const { return NoRoomRetrySeconds; }
	/** It found every place at this resource taken: left out of its own choices for NoRoomAvoidSeconds (orders still work). */
	void NoteNoRoom(const ANomadsResource* Resource);

	// --- Collapse, rescue and death (MS1 T4) ---

	/** Lying helpless (a need at 100 %) but still alive: ignores orders until another nomad gives it water / plants. */
	UFUNCTION(BlueprintPure, Category = "Unit|State")
	bool IsCollapsed() const { return bCollapsed && !bDead; }

	/** Died while collapsed. The body stays in the world; it is no longer a nomad in any other way. */
	UFUNCTION(BlueprintPure, Category = "Unit|State")
	bool IsDead() const { return bDead; }

	/** Collapsed or dead. */
	bool IsDown() const { return bCollapsed || bDead; }

	/** Seconds left before a collapsed nomad dies; -1 = not collapsed. */
	UFUNCTION(BlueprintPure, Category = "Unit|State")
	float GetSecondsUntilDeath() const;

	/** A unit of water / plants arrived: the death timer starts over (matters while the other need is still at 100 %). */
	void ResetCollapseTimer() { CollapsedSeconds = 0.0f; }

	/** Order: help a collapsed nomad. Keeps the gather job. Nothing to bring = it waits next to it and calls for help. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Orders")
	void RescueNomad(ANomadsUnit* Target);

	ANomadsUnit* GetRescueTarget() const { return RescueTarget.Get(); }

	/** True while this nomad is helping Target in any way (walking, handing over, waiting, calling). */
	bool IsRescuing(const ANomadsUnit* Target) const;

	UFUNCTION(BlueprintPure, Category = "Unit|State")
	ENomadsRescueStage GetRescueStage() const { return RescueStage; }

	/** True while it waits beside a collapsed nomad and calls. Others within CallRange hear it. */
	UFUNCTION(BlueprintPure, Category = "Unit|State")
	bool IsCallingForHelp() const { return RescueStage == ENomadsRescueStage::Calling; }

	/** Set by "Unit: Rescue". bBringing = it has, or is fetching, what the collapsed nomad needs. */
	void SetRescueStage(ENomadsRescueStage Stage, bool bBringing) { RescueStage = Stage; bBringingHelp = bBringing; }

	/**
	 * Once per second: has a collapsed nomad picked this one (PickHelpers)? Then it goes, whatever it was doing:
	 * a player order is paused and starts again afterwards. Read by "Unit: Should Rescue".
	 */
	bool TryChooseRescueTarget();

	/** For a collapsed nomad (MS3 T3): who was picked to bring this, and who calls. Null = nobody. */
	ANomadsUnit* GetRescueBringer(ENomadsResourceType Type) const { return (Type == ENomadsResourceType::Water ? WaterBringer : PlantsBringer).Get(); }
	ANomadsUnit* GetRescueCaller() const { return RescueCaller.Get(); }

	/** A rescue failed: don't choose another one for the Survival component's RetryCooldown. */
	void DelayRescue();

	/** A rescuer that knows no source looks for one (MS4 T16). False for a while after a search that found nothing. */
	bool MaySearchForRescue() const;
	void NoteRescueSearchFailed();

	/** A helper could not reach this stockpile / plant / water while fetching for this collapsed nomad. */
	void MarkRescueSourceFailed(const AActor* Source) { FailedRescueSources.AddUnique(Source); }
	/** Such a source is only chosen when there is no other. Forgotten at the next collapse. */
	bool HasRescueSourceFailed(const AActor* Source) const { return FailedRescueSources.Contains(Source); }

	// --- Night light (MS1 T5: bodies are stubs until build 2) ---

	/** Acting on its own, it is dark and the map has a light. */
	UFUNCTION(BlueprintPure, Category = "Unit|Night")
	bool MustStayInLight() const;

	UFUNCTION(BlueprintPure, Category = "Unit|Night")
	bool ShouldGoToLight() const;

	/** Is the nearest part of Target inside the light closest to it? */
	bool IsTargetLit(const AActor* Target) const;

	/** It has a gather job it may work on now (at night: the resource, or with a full bag the stockpile, is lit). */
	bool CanDoGatherJob() const;

	/** The light closest to the nomad. False = no light on the map. */
	bool FindLightToGoTo(FVector& OutLocation, float& OutRadius) const;

	float GetLightRoamFraction() const { return LightRoamFraction; }

	void BeginLightWalk();
	void EndLightWalk();

	/** A walk is over: still going to the light and still in the dark = there is no way there (say it once a night). */
	void NoteLightWalkEnded() { bNoWayToLight |= bGoingToLight && !IsTargetLit(this); }
	bool HasNoWayToLight() const { return bNoWayToLight; }

	// --- Action tags (user, 2026-12-23): worked out from the current state each time, never stored ---

	UFUNCTION(BlueprintPure, Category = "Unit|Action")
	ENomadsActionSource GetActionSource() const;

	UFUNCTION(BlueprintPure, Category = "Unit|Action")
	ENomadsActionKind GetActionKind() const;

	// --- Boredom and personal space (MS1 T6) ---

	/**
	 * Boredom for actions without units: move / meet / deliver orders, watching, work sites. One hidden roll per action.
	 * State and Order say which action it is, ExpectedSeconds how long it should take (the moment falls inside it).
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit|Boredom")
	void RollActionBoredom(FGameplayTag State, ENomadsOrderKind Order, float ExpectedSeconds);

	/** Seconds of that action left until it gets boring (-1 = it won't). */
	UFUNCTION(BlueprintPure, Category = "Unit|Boredom")
	float GetSecondsUntilActionBored() const { return ActionBoredIn; }

	/** Called by the action's StateTree task each tick. True = it just dropped the action (logged): end the task. */
	bool GetsBoredOfAction(float DeltaSeconds);


	/** Decides for a new job (or a new bag) whether, and after how many units, this nomad gets bored of it. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Boredom")
	void RollBoredom();

	/** 0 = it won't get bored of this job. */
	UFUNCTION(BlueprintPure, Category = "Unit|Boredom")
	int32 GetUnitsUntilBored() const { return UnitsUntilBored; }

	/** Called after each gathered unit. True = it just got bored and dropped the job. */
	bool GetsBoredNow();

	/** True while a part load is being delivered because of boredom. */
	bool IsBoredDelivery() const { return bBoredDelivery; }

	/** True while a bored nomad takes no job by itself. */
	bool IsBoredPause() const;

	/**
	 * Does this rest happen near someone (RestNearChance, MS2 T11)? Then: a nomad it can see, and a free spot next to them.
	 * Null = no: nobody in sight that it can still walk to, no room there, or it doesn't feel like it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit|Boredom")
	ANomadsUnit* PickRestCompanion(FVector& OutSpot) const;

	/** A spot further from other nomads to rest at, if it wants one now. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Boredom")
	bool PickSpaceSpot(FVector& OutSpot);

	// --- Gathering ---

	/** The resource this unit is working on (its "gather job"), or null. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	ANomadsResource* GetGatherTarget() const { return GatherTarget.Get(); }

	/** True if the unit has a gather job and the resource still exists with units left. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	bool HasGatherTarget() const;

	/** Sets the gather job without an order event (used by StateTree tasks, e.g. a wanderer spotting a resource). */
	UFUNCTION(BlueprintCallable, Category = "Unit|Gathering")
	void SetGatherTarget(ANomadsResource* Resource);

	UFUNCTION(BlueprintCallable, Category = "Unit|Gathering")
	void ClearGatherTarget() { GatherTarget = nullptr; bGatheringForSite = false; bHasStandPoint = false; GatherProgress = 0.0f; UnitsUntilBored = 0; bBoredDelivers = false; }

	/** Seconds worked towards the next unit of the current gather job. Kept through rests and meals; reset when the job changes. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetGatherProgress() const { return GatherProgress; }

	/** Set by the StateTree task "Unit: Harvest" as it works. */
	void SetGatherProgress(float Seconds) { GatherProgress = FMath::Max(0.0f, Seconds); }

	/**
	 * The resource (or point of interest) the unit is working at right now: Gathering state and within reach of its gather
	 * job. Null while walking there, delivering, resting, eating... (for knowledge: watching and shared work).
	 */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	ANomadsResource* GetWorkingResource() const;

	/** Spot by the resource this unit has claimed, so other nomads pick a different one. */
	void SetStandPoint(const FVector& Point) { StandPoint = Point; bHasStandPoint = true; }
	void ClearStandPoint() { bHasStandPoint = false; }
	bool GetStandPoint(FVector& OutPoint) const { OutPoint = StandPoint; return bHasStandPoint; }

	/** Nearest resource with units left within Radius (cm) of the unit, or null. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	ANomadsResource* FindNearestResource(float Radius) const;

	/** Gap (cm) between the unit's capsule and the resource's real edge, measured flat. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetGapTo(const ANomadsResource* Resource) const;

	/** True if the unit is close enough to the resource to gather from it: within GatherReach of its edge. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	bool IsInGatherReach(const ANomadsResource* Resource) const;

	/** True when the current gather job came from a player order (false: the nomad chose it while wandering). */
	bool IsGatherJobOrdered() const { return bGatherJobOrdered; }

	// --- Meeting (player order: go to another nomad and trade water / plants) ---

	/** Order: walk to Target; on arrival both check whether either needs something the other can spare. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Orders")
	void MeetNomad(ANomadsUnit* Target);

	UFUNCTION(BlueprintPure, Category = "Unit|Orders")
	ANomadsUnit* GetMeetTarget() const { return MeetTarget.Get(); }

	void ClearMeetTarget() { MeetTarget = nullptr; }

	// --- Delivery order (player: RMB on a stockpile with a bag to deliver; batch 3) ---

	/**
	 * Player order: carry the hauling bag to this stockpile and drop it off. Stockpile = an ANomadsResourcePatch or one of
	 * its piles (the pile's owner patch is used); null / anything else = the nearest stockpile with room. Empty bag: only logs.
	 * The gather job (if any) is kept: after the delivery the nomad goes back to it. StateTree event Unit.Order.Deliver.
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit|Orders")
	void OrderDeliverToStockpile(AActor* Stockpile);

	/** True from a delivery order until the Drop Off task ends (read by "Unit: Is Carry Full", so Deliver runs with a part load). */
	UFUNCTION(BlueprintPure, Category = "Unit|Orders")
	bool IsDeliveryOrdered() const { return bDeliveryOrdered; }

	/** Leaving Deliver ends one trip. A new order or job also cancels any leftover site delivery. */
	void EndDeliveryTrip(bool bFailed);
	void ClearDeliveryOrder() { EndDeliveryTrip(false); bSiteRemainder = false; SiteDeliveryRetryTime = 0.0f; }

	/**
	 * Called by "Unit: Drop Off" after an ORDERED delivery: if a need is high enough and there is something to satisfy it,
	 * sends Unit.Order.Consume so the nomad eats / drinks and then goes back to its gather job (kept). False = nothing to do.
	 */
	bool StartMealAfterDelivery(ANomadsResourcePatch* Patch);

	/** Stockpile to deliver to: the ordered one while a delivery order runs (if it still has room), else the nearest with room. */
	ANomadsResourcePatch* ChooseDropOffPatch() const;

	// --- Watching (idle / wandering nomad watches a gathering nomad; batch 3) ---

	/**
	 * Rolls whether this idle / wandering nomad starts watching a gathering nomad within WatchStartRange. At most one roll
	 * per WatchDecisionInterval, chance WatchChance. On success the target is stored (GetWatchTarget) and true is returned.
	 * Read by the StateTree condition "Unit: Wants To Watch".
	 */
	bool TryChooseWatchTarget();

	/** The gathering nomad this one is watching (null = not watching). */
	UFUNCTION(BlueprintPure, Category = "Unit|Watching")
	ANomadsUnit* GetWatchTarget() const { return WatchTarget.Get(); }

	void ClearWatchTarget() { WatchTarget = nullptr; }

	/** A random watch length between WatchMinSeconds and WatchMaxSeconds (per-nomad modifiers can go here later). */
	float RollWatchSeconds() const;

	/** Watching ends when the watched nomad is further than this (cm). */
	float GetWatchKeepRange() const { return WatchStartRange * 1.5f; }

	// --- Activity log ---

	/** One line into this nomad's activity log, also printed to LogNomads (Output Log) with the nomad's name. */
	void AddLogEntry(const FString& Text) const;

	/** A log line that belongs to the action of a state (MS1 T12): see UNomadsActivityLogComponent::LogAction. */
	void LogAction(const FGameplayTag& State, const FString& Text, const TCHAR* Tail, bool bNewAction = false) const;

	/** Adds carried units of a type, up to CarryCapacity in total. Returns how many were added. Calls OnCarriedChanged. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Gathering")
	int32 AddCarried(ENomadsResourceType Type, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	int32 GetCarriedAmount(ENomadsResourceType Type) const;

	/** All carried units, every type together. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	int32 GetCarriedTotal() const;

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	int32 GetCarryCapacity() const { return CarryCapacity; }

	/** True when the carried total has reached CarryCapacity. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	bool IsCarryFull() const;

	// --- Drop-off ---

	/** Nearest resource patch with room for something this unit carries (any patch if carrying nothing), or null. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	ANomadsResourcePatch* FindNearestPatch() const;

	/** True if the unit stands on (or touches) the patch. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	bool IsInDropOffReach(const ANomadsResourcePatch* Patch) const;

	/** Deposits what fits into the patch; anything that doesn't fit stays in the bag. Returns how many units were dropped. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Gathering")
	int32 DropOffAll(ANomadsResourcePatch* Patch);

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetGatherSecondsPerUnit() const { return GatherSecondsPerUnit / GetRate(ENomadsRate::Gather); }
	/** For this resource: a loose one is only picked up (MS4 T15), the others take the usual time. */
	float GetSecondsPerUnitOf(const ANomadsResource* Resource) const;

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetGatherStaminaDrainPerSecond() const { return GatherStaminaDrainPerSecond * GetRate(ENomadsRate::StaminaDrain); }

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetResourceSightRadius() const { return ResourceSightRadius; }

	/** This nomad's genetic traits (see Notes/nomad-genetics.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Genetics")
	UNomadGeneticsComponent* GetGenetics() const { return Genetics; }

	/** The seven-part biped body built from the genes (inactive unless its Lookup is set). Notes/biped.md. */
	UFUNCTION(BlueprintPure, Category = "Unit|Appearance")
	UNomadBipedAppearanceComponent* GetAppearance() const { return Appearance; }

	/** Shows or hides the cylinder and nose placeholder (the biped appearance hides them). Capsule, ring and labels are not affected. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Appearance")
	void SetPlaceholderBodyVisible(bool bVisible);

	UFUNCTION(BlueprintPure, Category = "Unit|Knowledge")
	UNomadKnowledgeComponent* GetKnowledge() const { return Knowledge; }

	/** This nomad's status effects: Hungry, Wet, Burned... (see Notes/nomad-status.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Status")
	UNomadsStatusComponent* GetStatus() const { return Status; }

	/** Eating / drinking and the personal supply (see Notes/nomad-survival.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Survival")
	UNomadsSurvivalComponent* GetSurvival() const { return Survival; }

	/** The last 20 things that happened to this nomad (shown in the log panel while selected). */
	UFUNCTION(BlueprintPure, Category = "Unit|Log")
	UNomadsActivityLogComponent* GetActivityLog() const { return ActivityLog; }

	/** The places and resources this nomad has seen itself (see Notes/discovery-memory.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Memory")
	UNomadsMemoryComponent* GetMemory() const { return Memory; }

	/** Finds what nobody has discovered yet (Notes/campsite-search.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Search")
	UNomadsSearchComponent* GetSearch() const { return Search; }

	/**
	 * Player order: eat / drink at this stockpile (the needier of Water -> Thirsty, Plants -> Hungry).
	 * Stores the patch and sends the event Unit.Order.Consume; the tree's Surviving state walks there and uses it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Unit|Survival")
	void ConsumeAtPatch(ANomadsResourcePatch* Patch);

	// --- Inventory text for the HUD status widget (hauled load + personal supply) ---

	/** The hauling bag, one line per type, e.g. "Rock: 3". Empty if nothing is carried. */
	UFUNCTION(BlueprintPure, Category = "Unit|Inventory")
	FString GetHauledText() const;

	/** The personal supply, e.g. "Water 2/2\nPlants 1/2". Empty if nothing is held. */
	UFUNCTION(BlueprintPure, Category = "Unit|Inventory")
	FString GetSupplyText() const;

	/** Both together with headings: "Hauling: Rock: 3 | Supply: Water 2/2, Plants 1/2". Never empty ("Nothing"). */
	UFUNCTION(BlueprintPure, Category = "Unit|Inventory")
	FString GetInventoryText() const;

	// --- Identity (read by the HUD; the name generation tool will replace the placeholders) ---

	/** Display name: a random word from NameWords, or the one set by hand ("Nomad N" if there is neither). The HUD always reads this getter. */
	UFUNCTION(BlueprintPure, Category = "Unit|Identity")
	FText GetNomadName() const;

	UFUNCTION(BlueprintCallable, Category = "Unit|Identity")
	void SetNomadName(const FText& NewName) { NomadName = NewName; }

	/** 1, 2, 3... in spawn order (placeholder numbering, also the list order in the Nomads list). */
	UFUNCTION(BlueprintPure, Category = "Unit|Identity")
	int32 GetNomadNumber() const { return NomadNumber; }

	/** Portrait picture, or null (the HUD then shows GetPortraitColor as a square). */
	UFUNCTION(BlueprintPure, Category = "Unit|Identity")
	UTexture2D* GetPortraitTexture() const { return PortraitTexture; }

	/** Placeholder portrait colour: PortraitColor if its alpha is above 0, else a colour made from the nomad's number. */
	UFUNCTION(BlueprintPure, Category = "Unit|Identity")
	FLinearColor GetPortraitColor() const;

	/** Current task as short text for the HUD: "Idle", "Resting", "Gathering (tired)"... */
	UFUNCTION(BlueprintPure, Category = "Unit|State")
	FText GetTaskText() const;

	// --- Movement helpers for StateTree tasks (C++ only) ---

	/** Starts walking to Goal without counting as a player order. Returns the move's id (invalid if it failed). */
	FAIRequestID StartMove(const FVector& Goal);

	/** Stops the current move, if any. */
	void StopMove();

	/** True once the move with this id has ended; bOutSucceeded says whether it reached the goal. */
	bool HasMoveFinished(FAIRequestID MoveId, bool& bOutSucceeded) const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void Tick(float DeltaSeconds) override;

	// --- Blueprint hooks (implement in BP_NomadsUnit) ---

	/** Selection turned on or off. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit")
	void OnSelectedChanged(bool bNowSelected);

	/** A move order was accepted; Goal is where the unit will try to go. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit")
	void OnMoveOrdered(FVector Goal);

	/** The current move ended. bReachedGoal is false if it was blocked, cancelled or replaced by a new order. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit")
	void OnMoveFinished(bool bReachedGoal);

	/** The unit's state changed (e.g. Unit.State.Idle -> Unit.State.Wandering). Use it for icons, colours, animation. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit|State")
	void OnUnitStateChanged(FGameplayTag NewState, FGameplayTag OldState);

	/** A gather order was accepted. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit|Gathering")
	void OnGatherOrdered(ANomadsResource* Resource);

	/** Carried amount of a type changed. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit|Gathering")
	void OnCarriedChanged(ENomadsResourceType Type, int32 NewAmount);

	// --- Components ---

	/** Placeholder body: a cylinder sized to the capsule. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Small block on the front so you can see which way the unit faces. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> NoseMesh;

	/** Flat disc under the feet, visible only while selected. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UStaticMeshComponent> SelectionRing;

	/** Debug text above the head showing the current state. Turns to face the camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UTextRenderComponent> StateLabel;

	/** Text above the state label listing carried resources, e.g. "Rock: 3". Turns to face the camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit")
	TObjectPtr<UTextRenderComponent> CarryLabel;

	/** Genetic traits: slots per body part, rolled at BeginPlay. Values live on the component (Config asset). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Genetics")
	TObjectPtr<UNomadGeneticsComponent> Genetics;

	/** Biped body from the genes. Set its Lookup on BP_NomadsUnit to turn it on. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Appearance")
	TObjectPtr<UNomadBipedAppearanceComponent> Appearance;

	/** What this nomad has learned (tags + % experience), see Notes/nomad-knowledge.md. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Knowledge")
	TObjectPtr<UNomadKnowledgeComponent> Knowledge;

	/** Status effects (percent 0..100), shown in the debug text above the head. Tuning lives on the component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Status")
	TObjectPtr<UNomadsStatusComponent> Status;

	/** Eating, drinking, personal supply, giving and requesting. Tuning lives on the component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Survival")
	TObjectPtr<UNomadsSurvivalComponent> Survival;

	/** What happened to this nomad, newest first (see Notes/nomad-behaviour.md). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Log")
	TObjectPtr<UNomadsActivityLogComponent> ActivityLog;

	/** What this nomad remembers seeing (Notes/discovery-memory.md). Filled by ANomadsDiscovery. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Memory")
	TObjectPtr<UNomadsMemoryComponent> Memory;

	/** Exploring for something it knows no source of (MS4 T14, T16). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Search")
	TObjectPtr<UNomadsSearchComponent> Search;

	/** Nature words the names are picked from at level start, no two nomads alike (MS1 T13). Empty the list for "Nomad N". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Identity")
	TArray<FString> NameWords;

	/** Set a name here (or with SetNomadName) to keep it instead of a random one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit|Identity")
	FText NomadName;

	/** Optional portrait picture (the generation tool fills this later). Empty = coloured square. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit|Identity")
	TObjectPtr<UTexture2D> PortraitTexture;

	/** Placeholder portrait colour. Alpha 0 = pick one automatically from the nomad's number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Unit|Identity")
	FLinearColor PortraitColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.0f);

	/** Set at BeginPlay: one more than the highest number already in the level. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Identity")
	int32 NomadNumber = 0;

	/** Height (cm) of one text line in the debug label; the carry label sits that far higher per extra line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|State", meta = (ClampMin = 1, Units = "cm"))
	float LabelLineHeight = 26.0f;

	// --- Behaviour ---

	/** The StateTree for this unit type (schema: StateTree AI Component). Empty = no autonomous behaviour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Behaviour")
	TObjectPtr<UStateTree> UnitStateTree;

	/** Current state tag. Read-only here; the StateTree sets it. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|State")
	FGameplayTag UnitState;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|State")
	bool bShowStateLabel = true;

	/** Label height above the top of the capsule (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|State", meta = (Units = "cm"))
	float StateLabelOffset = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|State")
	FColor StateLabelColor = FColor::White;

	// --- Stamina (drains while walking, refills in a Rest state) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 1))
	float MaxStamina = 100.0f;

	/** Current stamina. Starts full. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Stamina")
	float Stamina = 100.0f;

	/** Stamina lost per second while walking (any reason, orders included). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0))
	float StaminaDrainPerSecond = 0.4f;

	/** Stamina gained per second in a Rest task (1.25 with MaxStamina 100 = empty to full in 80 s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0))
	float StaminaRegenPerSecond = 1.25f;

	/**
	 * Tired at or below this share of MaxStamina (0.25 = 25 %): label "(tired)", and a nomad acting on its own goes to rest.
	 * Never interrupts a player order (only 0 stamina = exhausted does). An order given to a tired nomad acting on its own waits for a rest first.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0, ClampMax = 1))
	float TiredFraction = 0.25f;

	/** "(exhausted)" ends above this share of MaxStamina and turns into "(tired)"; the rest goes on as long as before (MS3 T1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0, ClampMax = 1))
	float ExhaustedUntilFraction = 0.05f;

	// --- Pace (MS3 T5) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Pace")
	FNomadsPaceSettings Pace;

	// --- A full resource (MS3 T14) ---

	/** Weights for what a nomad does when there is no free place: wait there, ... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering|No Room", meta = (ClampMin = 0))
	float NoRoomWaitWeight = 1.0f;

	/** ... watch someone working there, ... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering|No Room", meta = (ClampMin = 0))
	float NoRoomWatchWeight = 2.0f;

	/** ... or do something of its own choice (this one drops the job). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering|No Room", meta = (ClampMin = 0))
	float NoRoomOwnWeight = 1.0f;

	/** While waiting or watching, look for a free place this often. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering|No Room", meta = (ClampMin = 0.5, Units = "s"))
	float NoRoomRetrySeconds = 5.0f;

	/** After finding a resource full, it doesn't pick that one by itself for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering|No Room", meta = (ClampMin = 0, Units = "s"))
	float NoRoomAvoidSeconds = 30.0f;

	/** UNUSED since batch 3 (tired = TiredFraction now decides resting). Kept so saved values aren't lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Unused", meta = (ClampMin = 0, ClampMax = 1))
	float RestBelowFraction = 0.10f;

	/**
	 * Rest target before a MOVE-type order (move, meet, eat / drink at a stockpile, deliver): an order that has to wait
	 * (exhausted, or given to a tired nomad acting on its own) starts when stamina is back to this share of MaxStamina.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0.01, ClampMax = 1, DisplayName = "Rest Until After Order: Move"))
	float ResumeOrderFraction = 0.5f;

	/** Rest target before a GATHER order that has to wait (exhausted, or given to a tired nomad acting on its own). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0.01, ClampMax = 1, DisplayName = "Rest Until After Order: Gather"))
	float ResumeGatherOrderFraction = 1.0f;

	/** Rest target with no player order waiting (the nomad then decides on its own). Kept 1 % above TiredFraction, else it would loop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0, ClampMax = 1, DisplayName = "Rest Until (Autonomous)"))
	float RestUntilFraction = 1.0f;

	/** Optional sit-down animation (played once on the biped torso, last frame held) while resting. Empty = keep standing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> RestingAnimation;

	/** Optional looping animation on the biped while gathering in reach of a resource. Empty = as before (standing). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> GatherAnimation;

	/** Optional looping animation while building at a site (MS4 T12). Empty = the gather animation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> BuildAnimation;

	/** Optional sleeping pose at the campfire (MS4 T10; played once, last frame held). Empty = sitting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> SleepAnimation;

	/** Collapsed and in trouble (loops). Empty = the resting animation, held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> CollapsedAnimation;

	/** Dead (played once, last frame held). Empty = the collapsed animation, held. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> DeadAnimation;

	/** Helping a collapsed nomad (loops for RescueSeconds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> RescueAnimation;

	/** Waiting beside a collapsed nomad and calling others (loops). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> CallForHelpAnimation;

	/** Putting the load down at a stockpile (once, facing the pile). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> DropOffAnimation;

	/** Taking supplies from a stockpile (once, facing the pile). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> TakeAnimation;

	/** Eating or drinking (loops). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> ConsumeAnimation;

	/** Standing around bored (loops). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> BoredAnimation;

	/** Handing something to another nomad (once). It stands still for it. Best as long as Survival > Give Seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> GiveAnimation;

	/** Walk with a heavy load (loops), from LoadedWalkFullness on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> LoadedWalkAnimation;

	/** Walk while tired (loops). A heavy load comes first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> TiredWalkAnimation;

	/** Standing up after a rescue (once). It can't walk until it is done. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> GetUpAnimation;

	/** Standing up after a rest (once). It can't walk until it is done. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation")
	TSoftObjectPtr<UAnimSequence> StandUpAnimation;

	/** The bag is a heavy load from this fullness on (0.5 = half full, where the haul slowdown starts to show). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Animation", meta = (ClampMin = 0, ClampMax = 1))
	float LoadedWalkFullness = 0.5f;

	// --- Night light (MS1 T5) ---

	/** A nomad strolling at night stays within this share of the lit radius. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Night", meta = (ClampMin = 0.1, ClampMax = 1))
	float LightRoamFraction = 0.8f;

	// --- Boredom and personal space (MS1 T6) ---

	/** Chance per gather job to get bored and wander off before the bag is full. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, ClampMax = 1))
	float WanderOffChance = 0.125f;

	/** Chance per gather job to get bored and deliver a partly filled bag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, ClampMax = 1))
	float DeliverPartChance = 0.125f;

	/** Chance to move away from others before resting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, ClampMax = 1))
	float SpaceBeforeRestChance = 0.25f;

	/** Chance to sit down near a nomad it can see, facing them, when it rests by its own choice (MS2 T11). Asked before the one above. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, ClampMax = 1))
	float RestNearChance = 0.3f;

	/** How far from that nomad it sits down (middle to middle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 80, Units = "cm"))
	float RestNearDistance = 180.0f;

	/** After getting bored it takes no job by itself for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, Units = "s"))
	float BoredPauseSeconds = 60.0f;

	/** Another nomad this close can make it want space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, Units = "cm"))
	float SpaceMinDistance = 500.0f;

	/** Furthest it walks to find space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, Units = "cm"))
	float SpaceMaxDistance = 1000.0f;

	/** Chance per move / meet / deliver order, watching spell or work-site job that it gets boring (MS1 T6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, ClampMax = 1))
	float OtherBoredChance = 0.05f;

	/** For work sites (no natural end): it gets bored within this much working time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 1, Units = "s"))
	float OtherBoredSeconds = 30.0f;

	/** How much nomads differ: each one's factor is 1 plus or minus this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Boredom", meta = (ClampMin = 0, ClampMax = 1))
	float PersonalityVariation = 0.5f;

	/** This nomad's own multiplier on the boredom chances (rolled at BeginPlay, not shown in the game). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Boredom")
	float BoredomFactor = 1.0f;

	/** This nomad's own multiplier on the personal space chance. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Boredom")
	float SpaceFactor = 1.0f;

	// --- Watching (batch 3; learning from it: Knowledge component) ---

	/** An idle / wandering nomad may start watching a gathering nomad this close (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Watching", meta = (ClampMin = 0, Units = "cm"))
	float WatchStartRange = 500.0f;

	/** Chance per decision (0..1) that it chooses to watch when a gathering nomad is in range. 0 = never watches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Watching", meta = (ClampMin = 0, ClampMax = 1))
	float WatchChance = 0.3f;

	/** Seconds between two watch decisions (so the chance isn't rolled every frame). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Watching", meta = (ClampMin = 0.1, Units = "s"))
	float WatchDecisionInterval = 5.0f;

	/** Shortest watch (s); the length is random between min and max. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Watching", meta = (ClampMin = 0, Units = "s"))
	float WatchMinSeconds = 60.0f;

	/** Longest watch (s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Watching", meta = (ClampMin = 0, Units = "s"))
	float WatchMaxSeconds = 180.0f;

	// --- Gathering ---

	/** Seconds of work to gather 1 unit from a resource. Work done is kept through rests and meals (GetGatherProgress). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0.05, Units = "s"))
	float GatherSecondsPerUnit = 180.0f;

	/** Stamina lost per second while gathering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0))
	float GatherStaminaDrainPerSecond = 0.4f;

	/** A wandering unit gathers resources it sees within this distance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0, Units = "cm"))
	float ResourceSightRadius = 500.0f;

	/** Max gap (cm) between the unit's capsule and the resource's edge to gather from it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0, Units = "cm"))
	float GatherReach = 60.0f;

	/** UNUSED since MS2 T2 (only the real gap to the edge counts, else a shrinking rock leaves the nomad behind). Kept so saved values aren't lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Unused", meta = (ClampMin = 0, Units = "cm"))
	float StandSpotTolerance = 30.0f;

	/** Most units the unit can carry, all types together. Full = walks to a resource patch to drop off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 1))
	int32 CarryCapacity = 3;

	/** Units carried per resource type (total limited by CarryCapacity). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Gathering")
	TMap<ENomadsResourceType, int32> Carried;

	/** Current gather job. Cleared by a move order or when the resource runs out. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Gathering")
	TWeakObjectPtr<ANomadsResource> GatherTarget;

	FVector StandPoint = FVector::ZeroVector;
	bool bHasStandPoint = false;
	bool bGatherJobOrdered = false;

	/** Seconds worked towards the next unit of the gather job (see GetGatherProgress). */
	float GatherProgress = 0.0f;

	TWeakObjectPtr<ANomadsUnit> MeetTarget;

	// --- Tuning ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look")
	FLinearColor BodyColor = FLinearColor(0.85f, 0.75f, 0.55f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look")
	FLinearColor SelectionColor = FLinearColor(0.1f, 1.0f, 0.2f);

	/** Selection ring width compared to the body (1 = same as the capsule). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look", meta = (ClampMin = 1))
	float SelectionRingScale = 1.4f;

	/** If on, the placeholder meshes are resized to match the capsule. Turn off when using a real mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Look")
	bool bFitPlaceholderToCapsule = true;

	/** How close (cm) the unit must get to its goal to count as arrived. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Movement", meta = (ClampMin = 0, Units = "cm"))
	float AcceptanceRadius = 10.0f;

	/** UNUSED since batch 3 (replaced by HaulSpeedBands). Kept so saved values aren't lost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Unused", meta = (ClampMin = 0.05, ClampMax = 1))
	float MinHaulSpeedFraction = 0.25f;

	/**
	 * Haul slowdown in steps by how full the hauling bag is (carried / CarryCapacity; the personal supply doesn't count).
	 * Read in order: the first band whose Up To Fullness covers the bag sets the speed (share of Character Movement > Max Walk Speed).
	 * Default: up to 20 % full = 1.0, 50 % = 0.85, 80 % = 0.6, 100 % = 0.3. Empty list = no slowdown.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Movement")
	TArray<FNomadsHaulSpeedBand> HaulSpeedBands = {FNomadsHaulSpeedBand(0.2f, 1.0f), FNomadsHaulSpeedBand(0.5f, 0.85f), FNomadsHaulSpeedBand(0.8f, 0.6f), FNomadsHaulSpeedBand(1.0f, 0.3f)};

private:
	bool bSelected = false;

	/** Lines in the state label (status effects + state); the carry label is placed above them. */
	int32 StateLabelLines = 1;

	FVector OrderGoal = FVector::ZeroVector;

	/** Id and result of the last move that ended (filled from the path follower). */
	FAIRequestID LastFinishedMoveId;
	bool bLastMoveSucceeded = false;

	void UpdateStateLabel();
	void UpdateCarryLabel();
	/** The Survival component's supply or activity text changed: redraw both labels. */
	void OnSurvivalDisplayChanged();
	void FaceLabelsToCamera();
	void PlaceLabels();

	bool bHeldStill = false;

	/** Called first by every player order: ends a "hold still" (restarts the StateTree) so the order's event is heard. */
	void ReleaseHold(bool bLog = true);

	// --- Exhaustion and the queued order (Batch 2) ---

	bool bExhausted = false;
	/** The rest under way (or due) began at 0 stamina. Outlasts bExhausted, which ends early (MS3 T1). */
	bool bRestFromExhaustion = false;
	/** The most recent player order being carried out. Move / Meet / Consume end when the unit leaves that order's state; Gather lasts as long as the ordered job. */
	ENomadsOrderKind ActiveOrderKind = ENomadsOrderKind::None;
	/** Order waiting for stamina to reach ResumeOrderFraction. Its data stays where every order keeps it (OrderGoal, GatherTarget, MeetTarget, OrderPatch). */
	ENomadsOrderKind QueuedOrderKind = ENomadsOrderKind::None;
	/** Stockpile of the last eat / drink order (to start it again). */
	TWeakObjectPtr<ANomadsResourcePatch> OrderPatch;
	/** True while a queued order is being started again (its log line says "Resuming order" instead of "Ordered"). */
	bool bResumingOrder = false;

	/** Stamina hit 0: queue the order in progress; the tree's "Unit: Should Rest" transitions send the unit to Resting. */
	void BecomeExhausted();
	/** Stamina is back to the rest target (GetRestUntilStamina): start the queued order. */
	void StartQueuedOrder();
	/**
	 * Must the unit rest before this order? Yes when exhausted, or tired while it was acting on its own (bWasAutonomous),
	 * and stamina is below the order's rest target. Then Kind is remembered as the queued order (latest wins) and true is
	 * returned; the caller starts nothing. Needs a running tree (something has to rest it).
	 */
	bool QueueIfMustRest(ENomadsOrderKind Kind, bool bWasAutonomous);

	// --- Delivery order and watching (batch 3) ---

	bool bDeliveryOrdered = false;
	/** True while the eat / drink "order" is really the meal after a delivery: resuming it must keep the gather job. */
	bool bMealAfterDelivery = false;
	TWeakObjectPtr<ANomadsResourcePatch> DeliverPatch;
	TWeakObjectPtr<ANomadsUnit> WatchTarget;
	/** World time of the next allowed watch roll. */
	float NextWatchDecisionTime = 0.0f;
	/** Starts a queued order again through its normal order function. */
	void ResumeOrder(ENomadsOrderKind Kind);
	/** "move", "gather Wood", "eat / drink at the stockpile", "meet Nomad 3". */
	FString DescribeOrder(ENomadsOrderKind Kind) const;
	/** First word of an order's log line: "Ordered", or "Resuming order" when a queued order starts again. */
	const TCHAR* OrderLogPrefix() const { return bResumingOrder ? TEXT("Resuming order") : TEXT("Ordered"); }

	// --- Haul slowdown (Batch 2) ---

	/** Character Movement's Max Walk Speed at BeginPlay (the Blueprint's value): the empty-bag speed. */
	float BaseWalkSpeed = 0.0f;
	/** Its walking speed with the present load. Max Walk Speed is the same, or 0 while the feet are held. */
	float WalkSpeed = 1.0f;
	/** Sets the walking speed from how full the hauling bag is (HaulSpeedBands). */
	void UpdateHaulSpeed();

	/** The unit's StateTree component if its tree is running, else null. */
	UStateTreeAIComponent* GetRunningBrain() const;
	/** (Re)starts the StateTree after "hold still" or a collapse stopped it. */
	void StartBrain();

	// --- Collapse and rescue (MS1 T4) ---

	bool bCollapsed = false;
	bool bDead = false;
	float CollapsedSeconds = 0.0f;
	float NextRescueCheckTime = 0.0f;
	float RescueRetryTime = 0.0f;
	float RescueSearchRetryTime = 0.0f;
	TWeakObjectPtr<ANomadsUnit> RescueTarget;

	// --- Noticing and helping (MS2 T4) ---

	ENomadsRescueStage RescueStage = ENomadsRescueStage::None;
	bool bBringingHelp = false;
	/** Player order paused by a rescue; ResumeSuspendedOrder starts it again. A gather job is never put here: it is simply kept. */
	ENomadsOrderKind SuspendedOrderKind = ENomadsOrderKind::None;
	/** The player called it away from waiting beside this one: left alone while that order runs, unless it now has something to give. */
	TWeakObjectPtr<ANomadsUnit> LeftBehind;

	/** The nearest collapsed nomad that has picked this one, or null. OutHow says how it noticed ("saw it", "heard Ash call"). */
	ANomadsUnit* FindRescueTarget(FString& OutHow) const;
	void SuspendOrder();
	void ResumeSuspendedOrder();

	bool bConsuming = false;
	bool bWalkingToRest = false;
	/** Sleeping is part of the campfire task. Neither state should restart it or seek a second rest. */
	bool IsAtFire() const;

	// --- Actions shown once (MS2 T23 to T25) ---

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ActionAnim;
	float ActionTimeLeft = 0.0f;
	bool bFeetHeld = false;
	/** Hands something over in the middle of its work: turns back to it afterwards. */
	bool bTurnBackAfterAction = false;
	FRotator RotationBeforeAction = FRotator::ZeroRotator;

	/** bHoldFeet: no walking until it is over. False: walking off or changing state cuts it. */
	void PlayAction(const TSoftObjectPtr<UAnimSequence>& Anim, bool bHoldFeet);
	void EndAction();
	/** Ends an action that may be cut; one with the feet held plays on. */
	void CutAction();

	// --- Pace (MS3 T5) ---

	float Rates[static_cast<int32>(ENomadsRate::Count)] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
	void RollPace(float Variation);

	// --- Helpers, picked by the collapsed nomad (MS3 T3) ---

	TWeakObjectPtr<ANomadsUnit> WaterBringer;
	TWeakObjectPtr<ANomadsUnit> PlantsBringer;
	TWeakObjectPtr<ANomadsUnit> RescueCaller;
	float NextHelperPickTime = 0.0f;
	/** Set on a helper by the collapsed nomad that picked it: how it noticed ("saw it"), for its log. */
	FString PickedHow;
	/** Once a second while collapsed. */
	void PickHelpers();
	bool CanSetOutToRescue() const;
	/** Is someone handing something over right now? The time to die stands still then. */
	bool IsBeingHandedTo() const;

	// --- Moving the tribe (MS3 T22) ---

	bool bLeaving = false;
	bool bPacked = false;
	TArray<TWeakObjectPtr<const ANomadsResourcePatch>> PackedAt;
	TArray<TWeakObjectPtr<const AActor>> FailedRescueSources;
	TWeakObjectPtr<const ANomadsResource> NoRoomResource;
	float NoRoomUntil = 0.0f;
	/** The order it was waiting on (a rest) when a rescue paused it: it goes back to waiting (MS3 T1). */
	bool bSuspendedWasWaiting = false;

	// --- Building and feeding sites (MS4 T12, T13) ---

	TWeakObjectPtr<ANomadsSite> SiteJob;
	bool bSiteJobByPlayer = false;
	bool bSiteRemainder = false;
	float SiteDeliveryRetryTime = 0.0f;
	bool bGatheringForSite = false;
	bool bWorkingOnSite = false;
	ENomadsResourceType SiteClaimType = ENomadsResourceType::Wood;
	int32 SiteClaimCount = 0;
	float SiteRetryTime = 0.0f;

	// --- The zone and the campfire (MS4 T6, T7) ---

	bool bGoingToZone = false;
	/** No new walk back before this time (the last one did not get there). */
	float ZoneRetryTime = 0.0f;
	TWeakObjectPtr<ANomadsSite> FireSite;
	int32 FirePlace = INDEX_NONE;
	float FireRetryTime = 0.0f;

	/** Stops the tree and the walk and forgets every order and job (bag, supply and a journey stay). StartBrain() goes on. */
	void DropEverything();

	void UpdateCollapse(float DeltaSeconds);
	void Collapse();
	void GetUp();
	/** CheatCause: the words for a death nothing else caused; null = thirst or hunger. */
	void Die(const TCHAR* CheatCause = nullptr);
	/** First line of every order: a collapsed or dead nomad ignores it. */
	bool RefuseOrderIfDown() const;

	// --- Night light (MS1 T5) ---

	mutable TWeakObjectPtr<ANomadsTimeWeather> TimeWeather;
	bool bGoingToLight = false;
	float LightRetryTime = 0.0f;
	bool bNoWayToLight = false;
	ANomadsTimeWeather* GetTimeWeather() const;

	// --- Boredom (MS1 T6) ---

	int32 UnitsUntilBored = 0;
	bool bBoredDelivers = false;
	bool bBoredDelivery = false;
	float BoredUntil = 0.0f;
	float ActionBoredIn = -1.0f;
	FGameplayTag ActionBoredState;
	ENomadsOrderKind ActionBoredOrder = ENomadsOrderKind::None;

	/** The one place that tags the current action. */
	void GetActionTags(ENomadsActionSource& OutSource, ENomadsActionKind& OutKind) const;

	void FitPlaceholderToCapsule();
	void ApplyColor(UStaticMeshComponent* Visual, const FLinearColor& Color);
	void HandleMoveFinished(FAIRequestID RequestID, const FPathFollowingResult& Result);
};
