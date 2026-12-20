#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AITypes.h"
#include "GameplayTagContainer.h"
#include "NomadsResource.h"
#include "NomadsUnit.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;
class UStateTree;
class UStateTreeAIComponent;
class ANomadsResourcePatch;
class UNomadGeneticsComponent;
class UNomadsStatusComponent;
class UNomadKnowledgeComponent;
struct FPathFollowingResult;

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

	/** True when stamina is at or below TiredFraction of MaxStamina. */
	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	bool IsTired() const;

	/** Adds (or with a negative value removes) stamina, kept between 0 and MaxStamina. */
	UFUNCTION(BlueprintCallable, Category = "Unit|Stamina")
	void AddStamina(float Amount);

	UFUNCTION(BlueprintPure, Category = "Unit|Stamina")
	float GetStaminaRegenPerSecond() const { return StaminaRegenPerSecond; }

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
	void ClearGatherTarget() { GatherTarget = nullptr; bHasStandPoint = false; }

	/** Spot by the resource this unit has claimed, so other nomads pick a different one. */
	void SetStandPoint(const FVector& Point) { StandPoint = Point; bHasStandPoint = true; }
	void ClearStandPoint() { bHasStandPoint = false; }
	bool GetStandPoint(FVector& OutPoint) const { OutPoint = StandPoint; return bHasStandPoint; }

	/** Nearest resource with units left within Radius (cm) of the unit, or null. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	ANomadsResource* FindNearestResource(float Radius) const;

	/** True if the unit is close enough to the resource to gather from it. */
	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	bool IsInGatherReach(const ANomadsResource* Resource) const;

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
	float GetGatherSecondsPerUnit() const { return GatherSecondsPerUnit; }

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetGatherStaminaDrainPerSecond() const { return GatherStaminaDrainPerSecond; }

	UFUNCTION(BlueprintPure, Category = "Unit|Gathering")
	float GetResourceSightRadius() const { return ResourceSightRadius; }

	/** This nomad's genetic traits (see Notes/nomad-genetics.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Genetics")
	UNomadGeneticsComponent* GetGenetics() const { return Genetics; }

	UFUNCTION(BlueprintPure, Category = "Unit|Knowledge")
	UNomadKnowledgeComponent* GetKnowledge() const { return Knowledge; }

	/** This nomad's status effects: Hungry, Wet, Burned... (see Notes/nomad-status.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Status")
	UNomadsStatusComponent* GetStatus() const { return Status; }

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

	/** What this nomad has learned (tags + % experience), see Notes/nomad-knowledge.md. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Knowledge")
	TObjectPtr<UNomadKnowledgeComponent> Knowledge;

	/** Status effects (percent 0..100), shown in the debug text above the head. Tuning lives on the component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Status")
	TObjectPtr<UNomadsStatusComponent> Status;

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
	float StaminaDrainPerSecond = 10.0f;

	/** Stamina gained per second in a Rest task. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0))
	float StaminaRegenPerSecond = 25.0f;

	/** Tired when stamina is at or below this share of MaxStamina (0.25 = 25 %). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Stamina", meta = (ClampMin = 0, ClampMax = 1))
	float TiredFraction = 0.25f;

	// --- Gathering ---

	/** Seconds to gather 1 unit from a resource. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0.05, Units = "s"))
	float GatherSecondsPerUnit = 1.0f;

	/** Stamina lost per second while gathering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0))
	float GatherStaminaDrainPerSecond = 5.0f;

	/** A wandering unit gathers resources it sees within this distance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0, Units = "cm"))
	float ResourceSightRadius = 500.0f;

	/** Max gap (cm) between the unit's capsule and the resource's edge to gather from it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 0, Units = "cm"))
	float GatherReach = 60.0f;

	/** Most units the unit can carry, all types together. Full = walks to a resource patch to drop off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unit|Gathering", meta = (ClampMin = 1))
	int32 CarryCapacity = 10;

	/** Units carried per resource type (total limited by CarryCapacity). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Gathering")
	TMap<ENomadsResourceType, int32> Carried;

	/** Current gather job. Cleared by a move order or when the resource runs out. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Unit|Gathering")
	TWeakObjectPtr<ANomadsResource> GatherTarget;

	FVector StandPoint = FVector::ZeroVector;
	bool bHasStandPoint = false;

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
	void FaceLabelsToCamera();
	void PlaceLabels();

	/** The unit's StateTree component if its tree is running, else null. */
	UStateTreeAIComponent* GetRunningBrain() const;

	void FitPlaceholderToCapsule();
	void ApplyColor(UStaticMeshComponent* Visual, const FLinearColor& Color);
	void HandleMoveFinished(FAIRequestID RequestID, const FPathFollowingResult& Result);
};
