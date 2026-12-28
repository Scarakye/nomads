#include "NomadsUnit.h"
#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "nomads_v1.h"
#include "NomadsUnitAIController.h"
#include "NavigationSystem.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "NomadsGameplayTags.h"
#include "NomadsResourcePatch.h"
#include "NomadGeneticsComponent.h"
#include "Appearance/NomadBipedAppearanceComponent.h"
#include "Status/NomadsStatusComponent.h"
#include "Knowledge/NomadsKnowledgeComponent.h"
#include "Survival/NomadsSurvivalComponent.h"
#include "Log/NomadsActivityLogComponent.h"
#include "Memory/NomadsMemoryComponent.h"
#include "Search/NomadsSearchComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Navigation/PathFollowingComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Animation/AnimSequence.h"
#include "NomadsRTSController.h"
#include "Environment/NomadsTimeWeather.h"
#include "Discovery/NomadsDiscovery.h"
#include "World/NomadsJourneySubsystem.h"
#include "Campsite/NomadsSite.h"

ANomadsUnit::ANomadsUnit()
{
	NameWords = {
		TEXT("Reed"), TEXT("Ember"), TEXT("Ash"), TEXT("Birch"), TEXT("Brook"), TEXT("Clay"), TEXT("Cliff"), TEXT("Cloud"),
		TEXT("Dawn"), TEXT("Dew"), TEXT("Elm"), TEXT("Fern"), TEXT("Finch"), TEXT("Flint"), TEXT("Frost"), TEXT("Gale"),
		TEXT("Hazel"), TEXT("Heron"), TEXT("Ivy"), TEXT("Juniper"), TEXT("Lark"), TEXT("Moss"), TEXT("Oak"), TEXT("Otter"),
		TEXT("Pebble"), TEXT("Pine"), TEXT("Rain"), TEXT("Raven"), TEXT("Ridge"), TEXT("River"), TEXT("Rowan"), TEXT("Sage"),
		TEXT("Sorrel"), TEXT("Sparrow"), TEXT("Thorn"), TEXT("Willow"), TEXT("Wren"), TEXT("Yarrow") };

	// --- Size: default capsule. Change it in BP_NomadsUnit; the placeholder meshes follow it. ---
	// Metrics source of truth: Notes/unit-control-plan.md (radius 30, height 180).
	GetCapsuleComponent()->InitCapsuleSize(30.0f, 90.0f);
	// Clicks trace on the Visibility channel to find the ground; units must not block them.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// --- Control: spawned or placed units get our crowd AI controller automatically ---
	AIControllerClass = ANomadsUnitAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	// --- Movement ---
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;       // face where we walk
	Move->RotationRate = FRotator(0.0f, 720.0f, 0.0f);
	Move->MaxWalkSpeed = 400.0f;
	Move->MaxAcceleration = 1500.0f;
	Move->BrakingDecelerationWalking = 1500.0f;
	Move->bUseRVOAvoidance = false;               // Detour Crowd does avoidance; never run both

	// --- Placeholder visuals (engine basic shapes are 100 uu, pivot at centre) ---
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	auto SetupVisual = [this](UStaticMeshComponent* Visual, UStaticMesh* Asset)
	{
		Visual->SetupAttachment(GetCapsuleComponent());
		Visual->SetStaticMesh(Asset);
		Visual->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Visual->SetCanEverAffectNavigation(false);
	};

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	SetupVisual(BodyMesh, CylinderMesh.Object);

	NoseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NoseMesh"));
	SetupVisual(NoseMesh, CubeMesh.Object);

	SelectionRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SelectionRing"));
	SetupVisual(SelectionRing, CylinderMesh.Object);
	SelectionRing->SetCastShadow(false);
	SelectionRing->SetVisibility(false);

	// --- State label (debug text above the head) ---
	StateLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StateLabel"));
	StateLabel->SetupAttachment(GetCapsuleComponent());
	StateLabel->SetHorizontalAlignment(EHTA_Center);
	StateLabel->SetVerticalAlignment(EVRTA_TextBottom);
	StateLabel->SetWorldSize(24.0f);
	StateLabel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	StateLabel->SetCastShadow(false);
	StateLabel->SetText(FText::GetEmpty());

	// --- Carry label (what the unit holds), drawn above the state label ---
	CarryLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("CarryLabel"));
	CarryLabel->SetupAttachment(GetCapsuleComponent());
	CarryLabel->SetHorizontalAlignment(EHTA_Center);
	CarryLabel->SetVerticalAlignment(EVRTA_TextBottom);
	CarryLabel->SetWorldSize(20.0f);
	CarryLabel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	CarryLabel->SetCastShadow(false);
	CarryLabel->SetText(FText::GetEmpty());

	// --- Genetic traits (own component; rolls its genes at BeginPlay) ---
	Genetics = CreateDefaultSubobject<UNomadGeneticsComponent>(TEXT("Genetics"));

	// --- Biped appearance (own component; does nothing until its Lookup is set on the Blueprint) ---
	Appearance = CreateDefaultSubobject<UNomadBipedAppearanceComponent>(TEXT("Appearance"));

	// --- Status effects (own component; its text is added to the state label) ---
	Status = CreateDefaultSubobject<UNomadsStatusComponent>(TEXT("Status"));

	// --- Knowledge (own component; learns from gathering and status effects) ---
	Knowledge = CreateDefaultSubobject<UNomadKnowledgeComponent>(TEXT("Knowledge"));

	// --- Survival (own component; eating, drinking, personal supply, giving and requesting) ---
	Survival = CreateDefaultSubobject<UNomadsSurvivalComponent>(TEXT("Survival"));
	ActivityLog = CreateDefaultSubobject<UNomadsActivityLogComponent>(TEXT("ActivityLog"));
	Memory = CreateDefaultSubobject<UNomadsMemoryComponent>(TEXT("Memory"));
	Search = CreateDefaultSubobject<UNomadsSearchComponent>(TEXT("Search"));

	FitPlaceholderToCapsule();
}

void ANomadsUnit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Runs whenever the unit is placed, spawned or edited, so Blueprint capsule changes show at once.
	FitPlaceholderToCapsule();
}

void ANomadsUnit::FitPlaceholderToCapsule()
{
	if (!bFitPlaceholderToCapsule)
	{
		return;
	}
	// Engine basic shapes are 100 uu across with the pivot in the centre.
	const float Radius = GetCapsuleComponent()->GetUnscaledCapsuleRadius();
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();

	BodyMesh->SetRelativeScale3D(FVector(Radius * 2.0f / 100.0f, Radius * 2.0f / 100.0f, HalfHeight * 2.0f / 100.0f));

	NoseMesh->SetRelativeLocation(FVector(Radius, 0.0f, HalfHeight * 0.5f));
	NoseMesh->SetRelativeScale3D(FVector(Radius / 120.0f, Radius / 150.0f, Radius / 150.0f));

	const float RingScale = Radius * 2.0f * SelectionRingScale / 100.0f;
	SelectionRing->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfHeight + 2.0f));
	SelectionRing->SetRelativeScale3D(FVector(RingScale, RingScale, 0.02f));

	PlaceLabels();
}

void ANomadsUnit::SetPlaceholderBodyVisible(bool bVisible)
{
	BodyMesh->SetVisibility(bVisible);
	NoseMesh->SetVisibility(bVisible);
}

void ANomadsUnit::PlaceLabels()
{
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	StateLabel->SetRelativeLocation(FVector(0.0f, 0.0f, HalfHeight + StateLabelOffset));
	// Bottom-aligned, so extra lines (more resource types) grow upwards. The state label grows upwards too
	// (status effects, "next:" line), so the carry label sits one line height higher per extra line.
	const float ExtraLines = FMath::Max(0, StateLabelLines - 1);
	CarryLabel->SetRelativeLocation(FVector(0.0f, 0.0f, HalfHeight + StateLabelOffset + 30.0f + ExtraLines * LabelLineHeight));
}

void ANomadsUnit::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Listen for "move finished" from the AI's path follower, to fire OnMoveFinished.
	if (AAIController* AI = Cast<AAIController>(NewController))
	{
		if (UPathFollowingComponent* PathFollowing = AI->GetPathFollowingComponent())
		{
			PathFollowing->OnRequestFinished.AddUObject(this, &ANomadsUnit::HandleMoveFinished);
		}
	}
}

void ANomadsUnit::HandleMoveFinished(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	// Remember which move ended and how, so StateTree tasks waiting on that move can finish.
	LastFinishedMoveId = RequestID;
	bLastMoveSucceeded = Result.IsSuccess();
	OnMoveFinished(Result.IsSuccess());
}

void ANomadsUnit::BeginPlay()
{
	Super::BeginPlay();

	// Placeholder numbering: one above the highest number already taken in this level.
	int32 HighestNumber = 0;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		if (*It != this)
		{
			HighestNumber = FMath::Max(HighestNumber, It->NomadNumber);
		}
	}
	NomadNumber = HighestNumber + 1;

	// A name for this run: a nature word no other nomad has (MS1 T13). A name set by hand stays.
	if (NomadName.IsEmpty())
	{
		TArray<FString> Free = NameWords;
		for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
		{
			Free.Remove(It->NomadName.ToString());
		}
		if (!Free.IsEmpty())
		{
			NomadName = FText::FromString(Free[FMath::RandRange(0, Free.Num() - 1)]);
		}
	}

	ApplyColor(BodyMesh, BodyColor);
	ApplyColor(NoseMesh, BodyColor * 0.4f);
	ApplyColor(SelectionRing, SelectionColor);

	Stamina = MaxStamina;
	// Hidden personality (MS1 T6): not shown in the game, visible in the Details panel while playing.
	BoredomFactor = 1.0f + FMath::FRandRange(-PersonalityVariation, PersonalityVariation);
	SpaceFactor = 1.0f + FMath::FRandRange(-PersonalityVariation, PersonalityVariation);
	// The Blueprint's walk speed is the empty-bag speed; a full bag slows it to MinHaulSpeedFraction.
	BaseWalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	UpdateHaulSpeed();
	if (Status)
	{
		// Redraw the debug text whenever a status effect's whole percent changes.
		Status->OnDisplayChanged.AddUObject(this, &ANomadsUnit::UpdateStateLabel);
	}
	if (Survival)
	{
		// Redraw the labels when the personal supply or the "asking / giving / drinking" text changes.
		Survival->OnDisplayChanged.AddUObject(this, &ANomadsUnit::OnSurvivalDisplayChanged);
	}
	StateLabel->SetTextRenderColor(StateLabelColor);
	StateLabel->SetVisibility(bShowStateLabel);
	UpdateStateLabel();
	CarryLabel->SetTextRenderColor(FColor(255, 220, 120));
	CarryLabel->SetVisibility(bShowStateLabel);
	PlaceLabels();
	UpdateCarryLabel();
	RollPace(Pace.Variation); // own rates, start stamina and needs (MS3 T5); Status has begun play by now
}

void ANomadsUnit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateCollapse(DeltaSeconds);
	if (bDead)
	{
		return;
	}

	// Walking tires the unit. "Walking" = moving along the ground faster than a shuffle.
	if (StaminaDrainPerSecond > 0.0f && GetVelocity().Size2D() > 10.0f)
	{
		AddStamina(-StaminaDrainPerSecond * GetRate(ENomadsRate::StaminaDrain) * DeltaSeconds);
	}

	if (ActionAnim && (ActionTimeLeft -= DeltaSeconds) <= 0.0f)
	{
		EndAction();
	}
	ResumeSuspendedOrder();

	// BoredUntil: positive = "(bored)" shows. Negative = no word any more, the pause may still run (IsBoredPause).
	// The word goes when the pause is over (a bored delivery: not before it arrives), or with a new order (ReleaseHold).
	if (BoredUntil > 0.0f && !bBoredDelivery && GetWorld()->GetTimeSeconds() >= BoredUntil)
	{
		BoredUntil = -BoredUntil;
		UpdateStateLabel();
	}

	// "No way to the light" holds until day: the next night it is said again.
	if (bNoWayToLight && !(GetTimeWeather() && GetTimeWeather()->IsDark()))
	{
		bNoWayToLight = false;
	}

	// The "next:" line can change mid-rest (e.g. another nomad empties the resource), so keep it current.
	if (bShowStateLabel && UnitState == NomadsTags::Unit_State_Resting)
	{
		UpdateStateLabel();
	}

	if (bShowStateLabel)
	{
		FaceLabelsToCamera();
	}
}

void ANomadsUnit::FaceLabelsToCamera()
{
	// Text render components are flat: turn the text so it faces the player's camera.
	if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FVector CameraLocation = Camera->GetCameraLocation();
		StateLabel->SetWorldRotation((CameraLocation - StateLabel->GetComponentLocation()).Rotation());
		CarryLabel->SetWorldRotation((CameraLocation - CarryLabel->GetComponentLocation()).Rotation());
	}
}

void ANomadsUnit::UpdateCarryLabel()
{
	// One line per type the unit holds, in enum order: "Wood: 5", "Rock: 2".
	FString Text;
	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		const int32 Count = GetCarriedAmount(Type);
		if (Count > 0)
		{
			if (!Text.IsEmpty())
			{
				Text += TEXT("\n");
			}
			Text += FString::Printf(TEXT("%s: %d"), *ANomadsResource::GetResourceTypeName(Type), Count);
		}
	}
	if (IsCarryFull())
	{
		Text += TEXT("\n(full)");
	}
	// Personal supply (water / plants kept for eating and drinking) under the hauled load.
	const FString SupplyText = GetSupplyText();
	if (!SupplyText.IsEmpty())
	{
		Text += (Text.IsEmpty() ? TEXT("") : TEXT("\n")) + SupplyText;
	}
	CarryLabel->SetText(FText::FromString(Text));
}

void ANomadsUnit::OnSurvivalDisplayChanged()
{
	UpdateStateLabel();
	UpdateCarryLabel();
}

void ANomadsUnit::ConsumeAtPatch(ANomadsResourcePatch* Patch)
{
	if (RefuseOrderIfDown() || !IsValid(Patch) || !Survival)
	{
		return;
	}
	// A full bag unloads by itself the moment a nomad stands on the pile, so a "deliver" click can find the bag empty
	// while the load is still going down. It still means deliver (MS1 T3): a meal if one is due, then back to the job.
	if (!bResumingOrder && UnitState == NomadsTags::Unit_State_Delivering && HasGatherTarget() && GetCarriedTotal() == 0
		&& IsInDropOffReach(Patch))
	{
		ClearMeetTarget();
		SuspendedOrderKind = QueuedOrderKind = ENomadsOrderKind::None;
		DeliverPatch = Patch;
		bDeliveryOrdered = true; // the Drop Off task reads this when the load is down
		ActiveOrderKind = ENomadsOrderKind::Deliver;
		LogAction(NomadsTags::Unit_State_Delivering, FString::Printf(TEXT("%s: deliver to the stockpile (already unloading)"), OrderLogPrefix()),
			TEXT(", took"), true);
		return;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	ReleaseHold();
	if (!bResumingOrder)
	{
		LeaveSite(); // the player wants something else
	}
	OrderPatch = Patch;
	bMealAfterDelivery = false;
	ClearGatherTarget(); // eating / drinking replaces any gather job
	ClearMeetTarget();
	ClearDeliveryOrder();
	LogAction(NomadsTags::Unit_State_Consuming, FString::Printf(TEXT("%s: eat / drink at the stockpile (%.0f m away)"), OrderLogPrefix(),
		FVector::Dist2D(GetActorLocation(), Patch->GetActorLocation()) / 100.0f), TEXT(", took"), true);
	if (QueueIfMustRest(ENomadsOrderKind::Consume, bWasAutonomous))
	{
		return; // starts when rested to the order's rest target
	}
	Survival->SetOrderedPatch(Patch);
	ActiveOrderKind = ENomadsOrderKind::Consume;

	// Like the other orders: with a StateTree running it becomes an event the root reacts to (interrupts anything).
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Consume);
	}
	else
	{
		StartMove(Patch->GetActorLocation()); // no tree: just walk there
	}
}

namespace
{
	/** "6 Water, 4 Plants": the hauling bag with types, for log lines (same helper in NomadsUnitStateTreeNodes.cpp). */
	FString UnitBagSummary(const ANomadsUnit* Unit)
	{
		FString Text;
		for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
		{
			const int32 Count = Unit->GetCarriedAmount(Type);
			if (Count > 0)
			{
				Text += FString::Printf(TEXT("%s%d %s"), Text.IsEmpty() ? TEXT("") : TEXT(", "), Count, *ANomadsResource::GetResourceTypeName(Type));
			}
		}
		return Text;
	}

	/** The state a move / meet / eat order runs in. None for gather orders: they last as long as the ordered job. */
	FGameplayTag StateForOrder(ENomadsOrderKind Kind)
	{
		switch (Kind)
		{
		case ENomadsOrderKind::Move:    return NomadsTags::Unit_State_Moving;
		case ENomadsOrderKind::Meet:    return NomadsTags::Unit_State_Meeting;
		case ENomadsOrderKind::Consume: return NomadsTags::Unit_State_Consuming;
		case ENomadsOrderKind::Deliver: return NomadsTags::Unit_State_Delivering;
		case ENomadsOrderKind::Rescue:  return NomadsTags::Unit_State_Rescuing;
		case ENomadsOrderKind::Leave:   return NomadsTags::Unit_State_Leaving;
		case ENomadsOrderKind::Build:   return NomadsTags::Unit_State_Building;
		default:                        return FGameplayTag();
		}
	}
}

FString ANomadsUnit::GetHauledText() const
{
	FString Text;
	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		const int32 Count = GetCarriedAmount(Type);
		if (Count > 0)
		{
			Text += FString::Printf(TEXT("%s%s: %d"), Text.IsEmpty() ? TEXT("") : TEXT("\n"), *ANomadsResource::GetResourceTypeName(Type), Count);
		}
	}
	return Text;
}

FString ANomadsUnit::GetSupplyText() const
{
	return Survival ? Survival->GetSupplyText() : FString();
}

FString ANomadsUnit::GetInventoryText() const
{
	const FString Hauled = GetHauledText().Replace(TEXT("\n"), TEXT(", "));
	const FString Supply = GetSupplyText().Replace(TEXT("\n"), TEXT(", "));
	return FString::Printf(TEXT("Hauling: %s | Supply: %s"),
		Hauled.IsEmpty() ? TEXT("nothing") : *Hauled, Supply.IsEmpty() ? TEXT("nothing") : *Supply);
}

// ---------------------------------------------------------------------------
// Gathering
// ---------------------------------------------------------------------------

void ANomadsUnit::GatherResource(ANomadsResource* Resource)
{
	if (RefuseOrderIfDown() || !IsValid(Resource) || Resource->IsDepleted())
	{
		return;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	ReleaseHold();
	bGatheringForSite = false; // before LeaveSite: ordered to the very same resource, the work done stays
	if (!bResumingOrder)
	{
		LeaveSite(); // the player wants something else
	}
	if (Resource != GatherTarget.Get())
	{
		// A new job starts from scratch; the same job keeps its work.
		// The stand spot belongs to the OLD resource: drop it, else IsInGatherReach would count "standing on my spot"
		// as in reach of the new one and the nomad would "gather" it from where it stands (batch-3 bug, item 5).
		GatherProgress = 0.0f;
		bHasStandPoint = false;
	}
	GatherTarget = Resource;
	bGatherJobOrdered = true;
	if (!bResumingOrder) // an order that waited for a rest keeps its roll
	{
		RollBoredom();
	}
	ClearMeetTarget();
	ClearDeliveryOrder();
	// A full bag is delivered first (ST_Nomad Gathering > Deliver), then the nomad walks on to this target.
	const FString DeliverNote = IsCarryFull() ? FString::Printf(TEXT(", delivering %s first"), *UnitBagSummary(this)) : FString();
	LogAction(NomadsTags::Unit_State_Gathering, FString::Printf(TEXT("%s: gather %s (%.0f m away)%s"), OrderLogPrefix(),
		*ANomadsResource::GetResourceTypeName(Resource->GetResourceType()),
		FVector::Dist2D(GetActorLocation(), Resource->GetClosestPointTo(GetActorLocation())) / 100.0f, *DeliverNote), TEXT(" for"), true);

	if (!QueueIfMustRest(ENomadsOrderKind::Gather, bWasAutonomous))
	{
		ActiveOrderKind = ENomadsOrderKind::Gather;
		// Like a move order: with a StateTree running, the order becomes an event the root reacts to.
		if (UStateTreeAIComponent* Brain = GetRunningBrain())
		{
			Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Gather);
		}
		else
		{
			StartMove(Resource->GetActorLocation()); // no tree: just walk there
		}
	}
	OnGatherOrdered(Resource);
}

bool ANomadsUnit::HasGatherTarget() const
{
	const ANomadsResource* Resource = GatherTarget.Get();
	return IsValid(Resource) && !Resource->IsDepleted();
}

void ANomadsUnit::SetGatherTarget(ANomadsResource* Resource)
{
	const bool bNewJob = Resource != GatherTarget.Get();
	if (bNewJob)
	{
		GatherProgress = 0.0f; // a new job starts from scratch
		bHasStandPoint = false; // the old resource's spot (see GatherResource)
	}
	GatherTarget = Resource;
	bGatheringForSite = false;
	bGatherJobOrdered = false; // chosen by the nomad itself (e.g. spotted while wandering)
	if (bNewJob && Resource)
	{
		if (!GetSite() && !ShouldDeliverSiteRemainder())
		{
			bSiteRemainder = false; // a new gathering job replaces an unavailable delivery
		}
		RollBoredom();
	}
}

ANomadsResource* ANomadsUnit::GetWorkingResource() const
{
	// Same rule as knowledge and status effects use for "working": Gathering state and in reach (walking there doesn't count).
	ANomadsResource* Resource = GatherTarget.Get();
	return UnitState == NomadsTags::Unit_State_Gathering && HasGatherTarget() && IsInGatherReach(Resource) ? Resource : nullptr;
}

void ANomadsUnit::MeetNomad(ANomadsUnit* Target)
{
	if (RefuseOrderIfDown() || !IsValid(Target) || Target == this || Target->IsDead())
	{
		return;
	}
	if (Target->IsCollapsed())
	{
		RescueNomad(Target); // the same right-click on a collapsed nomad means "help it"
		return;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	ReleaseHold();
	if (!bResumingOrder)
	{
		LeaveSite(); // the player wants something else
	}
	MeetTarget = Target;
	ClearGatherTarget(); // an order replaces any gather job
	ClearDeliveryOrder();
	LogAction(NomadsTags::Unit_State_Meeting, FString::Printf(TEXT("%s: meet %s (%.0f m away)"), OrderLogPrefix(),
		*Target->GetNomadName().ToString(), FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) / 100.0f), TEXT(", took"), true);
	if (!bResumingOrder)
	{
		RollActionBoredom(NomadsTags::Unit_State_Meeting, ENomadsOrderKind::Meet,
			static_cast<float>(FVector::Dist2D(GetActorLocation(), Target->GetActorLocation())) / WalkSpeed);
	}
	if (QueueIfMustRest(ENomadsOrderKind::Meet, bWasAutonomous))
	{
		return; // starts when rested to the order's rest target
	}
	ActiveOrderKind = ENomadsOrderKind::Meet;

	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Meet);
	}
	else
	{
		StartMove(Target->GetActorLocation()); // no tree: just walk there
	}
}

void ANomadsUnit::OrderDeliverToStockpile(AActor* Stockpile)
{
	if (RefuseOrderIfDown())
	{
		return;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	// A pile belongs to its patch (the patch spawns it as its owner).
	ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Stockpile);
	if (!Patch && Stockpile)
	{
		Patch = Cast<ANomadsResourcePatch>(Stockpile->GetOwner());
	}
	if (GetCarriedTotal() == 0)
	{
		AddLogEntry(TEXT("Ordered: deliver, but the bag is empty"));
		return;
	}
	ReleaseHold();
	if (!bResumingOrder)
	{
		LeaveSite(); // the player wants something else
	}
	ClearMeetTarget();
	bSiteRemainder = false; // the player's delivery replaces the site trip, even if it must wait for rest
	DeliverPatch = Patch;
	// The gather job is kept: Deliver > Succeeded + Has Gather Job -> Approach, so it goes back to work afterwards.
	LogAction(NomadsTags::Unit_State_Delivering, FString::Printf(TEXT("%s: deliver %s to the stockpile%s"), OrderLogPrefix(), *UnitBagSummary(this),
		Patch ? *FString::Printf(TEXT(" (%.0f m away)"), FVector::Dist2D(GetActorLocation(), Patch->GetActorLocation()) / 100.0f) : TEXT(" (nearest)")),
		TEXT(", took"), true);
	if (!bResumingOrder)
	{
		const ANomadsResourcePatch* Goal = Patch ? Patch : ChooseDropOffPatch();
		RollActionBoredom(NomadsTags::Unit_State_Delivering, ENomadsOrderKind::Deliver,
			Goal ? static_cast<float>(FVector::Dist2D(GetActorLocation(), Goal->GetActorLocation())) / WalkSpeed : 0.0f);
	}
	if (QueueIfMustRest(ENomadsOrderKind::Deliver, bWasAutonomous))
	{
		return; // starts when rested to the order's rest target
	}
	bDeliveryOrdered = true; // "Unit: Is Carry Full" now passes, so the Deliver state runs with a part load
	ActiveOrderKind = ENomadsOrderKind::Deliver;
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Deliver);
	}
	else if (ANomadsResourcePatch* Target = ChooseDropOffPatch())
	{
		StartMove(Target->GetActorLocation()); // no tree: just walk there
	}
}

bool ANomadsUnit::StartMealAfterDelivery(ANomadsResourcePatch* Patch)
{
	UStateTreeAIComponent* Brain = GetRunningBrain();
	ENomadsResourceType Type;
	ENomadsSurvivalSource Source;
	ANomadsResourcePatch* SourcePatch = nullptr;
	ANomadsUnit* Carrier = nullptr;
	ANomadsResource* Resource = nullptr;
	if (!Brain || !Survival || !Survival->ChooseMealAfterDelivery(Patch, Type, Source, SourcePatch, Carrier, Resource))
	{
		return false;
	}
	bDeliveryOrdered = false; // the delivery is done
	bMealAfterDelivery = true;
	OrderPatch = Patch;
	// Still part of the player's order, so being tired doesn't interrupt the meal (only 0 stamina does).
	ActiveOrderKind = ENomadsOrderKind::Consume;
	Survival->SetOrderedPatch(Patch, true);
	Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Consume);
	return true;
}

void ANomadsUnit::EndDeliveryTrip(bool bFailed)
{
	bDeliveryOrdered = false;
	bBoredDelivery = false;
	if (bFailed && bSiteRemainder && GetWorld())
	{
		// A failed walk needs a pause. A meal, rest or rescue can resume the trip immediately.
		SiteDeliveryRetryTime = GetWorld()->GetTimeSeconds() + NoRoomRetrySeconds;
	}
}

ANomadsResourcePatch* ANomadsUnit::ChooseDropOffPatch() const
{
	ANomadsResourcePatch* Ordered = DeliverPatch.Get();
	if (bDeliveryOrdered && IsValid(Ordered))
	{
		for (const TPair<ENomadsResourceType, int32>& Entry : Carried)
		{
			if (Entry.Value > 0 && Ordered->CanAccept(Entry.Key))
			{
				return Ordered; // the stockpile the player clicked, while it can take something in the bag
			}
		}
	}
	return FindNearestPatch();
}

bool ANomadsUnit::TryChooseWatchTarget()
{
	const UWorld* World = GetWorld();
	if (!World || WatchChance <= 0.0f)
	{
		return false;
	}
	const float Now = World->GetTimeSeconds();
	if (Now < NextWatchDecisionTime)
	{
		return false; // one decision per WatchDecisionInterval, not one per frame
	}
	NextWatchDecisionTime = Now + WatchDecisionInterval;

	// Nearest nomad working a resource right now (Gathering + in reach), within range.
	ANomadsUnit* Best = nullptr;
	double BestDistSq = FMath::Square(static_cast<double>(WatchStartRange));
	const bool bStayInLight = MustStayInLight();
	for (TActorIterator<ANomadsUnit> It(World); It; ++It)
	{
		// Never walks into the dark, or out of the campsite zone, to watch.
		if (*It == this || !It->GetWorkingResource() || (bStayInLight && !IsTargetLit(*It)) || !MayChooseTarget(*It))
		{
			continue;
		}
		const double DistSq = FVector::DistSquared(GetActorLocation(), It->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = *It;
		}
	}
	if (!Best || FMath::FRand() >= WatchChance)
	{
		return false;
	}
	WatchTarget = Best;
	return true;
}

void ANomadsUnit::NoteNoRoom(const ANomadsResource* Resource)
{
	NoRoomResource = Resource;
	NoRoomUntil = GetWorld()->GetTimeSeconds() + NoRoomAvoidSeconds;
}

// MS3 T14: a nomad ordered to a resource with every place taken. Traits and personality plug in here later.
ENomadsNoRoom ANomadsUnit::ChooseNoRoom() const
{
	const float Total = NoRoomWaitWeight + NoRoomWatchWeight + NoRoomOwnWeight;
	const float Roll = FMath::FRand() * Total;
	if (Total <= 0.0f || Roll < NoRoomWaitWeight)
	{
		return ENomadsNoRoom::Wait;
	}
	return Roll < NoRoomWaitWeight + NoRoomWatchWeight ? ENomadsNoRoom::Watch : ENomadsNoRoom::OwnChoice;
}

float ANomadsUnit::RollWatchSeconds() const
{
	// Per-nomad modifiers (personality, age) go here later.
	return FMath::FRandRange(FMath::Min(WatchMinSeconds, WatchMaxSeconds), FMath::Max(WatchMinSeconds, WatchMaxSeconds));
}

void ANomadsUnit::LogAction(const FGameplayTag& State, const FString& Text, const TCHAR* Tail, bool bNewAction) const
{
	if (ActivityLog)
	{
		ActivityLog->LogAction(State, Text, Tail, bNewAction);
	}
	UE_LOG(LogNomads, Log, TEXT("%s (%s): %s"), *GetNomadName().ToString(), *GetName(), *Text);
}

void ANomadsUnit::AddLogEntry(const FString& Text) const
{
	if (ActivityLog)
	{
		ActivityLog->AddEntry(Text);
	}
	UE_LOG(LogNomads, Log, TEXT("%s (%s): %s"), *GetNomadName().ToString(), *GetName(), *Text);
}

ANomadsResource* ANomadsUnit::FindNearestResource(float Radius) const
{
	ANomadsResource* Best = nullptr;
	float BestDistSq = FMath::Square(Radius);
	const FVector Here = GetActorLocation();
	// Fine for dozens of resources. With hundreds, switch to an overlap query or a spatial grid.
	const bool bStayInLight = MustStayInLight();
	for (TActorIterator<ANomadsResource> It(GetWorld()); It; ++It)
	{
		// Work sites (points of interest) are only worked on when ordered, unless they opt in to wanderers.
		if (IsValid(*It) && !It->IsDepleted() && !(It->IsWorkSite() && !It->DoWanderersWork()))
		{
			if (bStayInLight && !IsTargetLit(*It))
			{
				continue; // too dark to go there on its own
			}
			if (*It == NoRoomResource.Get() && GetWorld()->GetTimeSeconds() < NoRoomUntil)
			{
				continue; // it just found every place there taken (MS3 T14)
			}
			// Cheap early-out by rough size, then measure to the resource's real edge (so a lake is "seen" from its shore).
			if (FVector::Dist2D(Here, It->GetActorLocation()) - It->GetFootprintRadius() > Radius)
			{
				continue;
			}
			const float DistSq = FVector::DistSquared2D(Here, It->GetClosestPointTo(Here));
			if (DistSq <= BestDistSq && MayChooseTarget(*It)) // the zone check last: it is the expensive one
			{
				BestDistSq = DistSq;
				Best = *It;
			}
		}
	}
	return Best;
}

float ANomadsUnit::GetGapTo(const ANomadsResource* Resource) const
{
	if (!IsValid(Resource))
	{
		return TNumericLimits<float>::Max();
	}
	// Measured flat (ignores height, e.g. water below the shore).
	const FVector Here = GetActorLocation();
	return FVector::Dist2D(Here, Resource->GetClosestPointTo(Here)) - GetCapsuleComponent()->GetScaledCapsuleRadius();
}

bool ANomadsUnit::IsInGatherReach(const ANomadsResource* Resource) const
{
	// Only the real gap counts. "Standing on its claimed spot" used to count too, and a shrinking rock then left the nomad
	// gathering in empty space (MS2 T2).
	return IsValid(Resource) && GetGapTo(Resource) <= GatherReach;
}

int32 ANomadsUnit::AddCarried(ENomadsResourceType Type, int32 Count)
{
	// Positive counts are capped by the free space in the bag; negative counts remove (never below 0).
	int32& Held = Carried.FindOrAdd(Type);
	const int32 Added = Count > 0
		? FMath::Min(Count, FMath::Max(0, CarryCapacity - GetCarriedTotal()))
		: FMath::Max(Count, -Held);
	if (Added == 0)
	{
		return 0;
	}
	Held += Added;
	if (Added > 0 && GetSiteClaim(Type) > 0)
	{
		bSiteRemainder = true; // gathered or withdrawn for a site, even before the first handover
	}
	else if (Added < 0 && GetCarriedTotal() == 0)
	{
		bSiteRemainder = false;
	}
	UpdateCarryLabel();
	UpdateHaulSpeed();
	OnCarriedChanged(Type, Held);
	// Water / Plants gathered into the bag move straight into the personal supply while it has room.
	if (Added > 0 && Survival)
	{
		Survival->MoveBagToSupply();
	}
	return Added;
}

int32 ANomadsUnit::GetCarriedTotal() const
{
	int32 Total = 0;
	for (const TPair<ENomadsResourceType, int32>& Entry : Carried)
	{
		Total += Entry.Value;
	}
	return Total;
}

bool ANomadsUnit::IsCarryFull() const
{
	return GetCarriedTotal() >= CarryCapacity;
}

void ANomadsUnit::UpdateHaulSpeed()
{
	if (BaseWalkSpeed <= 0.0f)
	{
		return; // before BeginPlay: the Blueprint's speed isn't known yet
	}
	// Haul = share of the bag in use (0 empty .. 1 full). The first band that covers it sets the speed (steps, not a slope).
	const float Haul = CarryCapacity > 0 ? FMath::Clamp(static_cast<float>(GetCarriedTotal()) / CarryCapacity, 0.0f, 1.0f) : 0.0f;
	float Multiplier = 1.0f;
	for (const FNomadsHaulSpeedBand& Band : HaulSpeedBands)
	{
		Multiplier = Band.SpeedMultiplier; // the last band also covers anything above its limit (badly set list)
		if (Haul <= Band.UpToFullness + KINDA_SMALL_NUMBER)
		{
			break;
		}
	}
	// The crowd (Detour) reads the movement component's max speed every tick, so this is all it takes.
	// Feet held (standing up, handing over): speed 0, so a walk that has already begun waits by itself.
	WalkSpeed = FMath::Max(1.0f, BaseWalkSpeed * GetRate(ENomadsRate::Walk) * FMath::Clamp(Multiplier, 0.05f, 1.0f));
	GetCharacterMovement()->MaxWalkSpeed = bFeetHeld ? 0.0f : WalkSpeed;
}

ANomadsResourcePatch* ANomadsUnit::FindNearestPatch() const
{
	ANomadsResourcePatch* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (TActorIterator<ANomadsResourcePatch> It(GetWorld()); It; ++It)
	{
		// Skip patches whose slots can't take any type in the bag.
		bool bHasRoom = GetCarriedTotal() == 0;
		for (const TPair<ENomadsResourceType, int32>& Entry : Carried)
		{
			bHasRoom |= Entry.Value > 0 && It->CanAccept(Entry.Key);
		}
		if (!bHasRoom)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(GetActorLocation(), It->GetActorLocation());
		if (DistSq < BestDistSq && MayChooseTarget(*It)) // without an order it doesn't leave the zone to deliver (MS4 T6)
		{
			BestDistSq = DistSq;
			Best = *It;
		}
	}
	return Best;
}

bool ANomadsUnit::IsInDropOffReach(const ANomadsResourcePatch* Patch) const
{
	return IsValid(Patch)
		&& FVector::Dist2D(GetActorLocation(), Patch->GetActorLocation()) <= Patch->GetRadius() + GetCapsuleComponent()->GetScaledCapsuleRadius();
}

int32 ANomadsUnit::DropOffAll(ANomadsResourcePatch* Patch)
{
	if (!IsValid(Patch))
	{
		return 0;
	}
	int32 Dropped = 0;
	int32 MostDropped = 0;
	ENomadsResourceType MainType = ENomadsResourceType::Rock;
	FString Delivered; // "3 Wood, 2 Rock"
	for (TPair<ENomadsResourceType, int32>& Entry : Carried)
	{
		if (Entry.Value > 0)
		{
			const int32 Accepted = Patch->Deposit(Entry.Key, Entry.Value);
			if (Accepted > 0)
			{
				Dropped += Accepted;
				if (Accepted > MostDropped)
				{
					MostDropped = Accepted;
					MainType = Entry.Key;
				}
				Entry.Value -= Accepted;
				OnCarriedChanged(Entry.Key, Entry.Value);
				Delivered += FString::Printf(TEXT("%s%d %s"), Delivered.IsEmpty() ? TEXT("") : TEXT(", "), Accepted, *ANomadsResource::GetResourceTypeName(Entry.Key));
			}
		}
	}
	UpdateCarryLabel();
	UpdateHaulSpeed();
	FString Line = Delivered.IsEmpty() ? FString() : TEXT("Delivered ") + Delivered;
	if (GetCarriedTotal() == 0)
	{
		bSiteRemainder = false;
	}
	else
	{
		const FString Kept = FString::Printf(TEXT("stockpile full: kept %s in the bag"), *UnitBagSummary(this));
		Line += Line.IsEmpty() ? Kept : TEXT(" (") + Kept + TEXT(")");
	}
	if (!Line.IsEmpty())
	{
		LogAction(NomadsTags::Unit_State_Delivering, Line, TEXT(" in"));
	}
	if (Dropped > 0)
	{
		// The goods are down already, so whatever cuts the movement loses nothing.
		FaceTowards(Patch->GetPileLocation(MainType));
		PlayAction(DropOffAnimation, false);
	}
	if (Dropped > 0 && HasGatherTarget())
	{
		RollBoredom(); // the same job, a new bag
	}
	return Dropped;
}

int32 ANomadsUnit::GetCarriedAmount(ENomadsResourceType Type) const
{
	const int32* Held = Carried.Find(Type);
	return Held ? *Held : 0;
}

UStateTreeAIComponent* ANomadsUnit::GetRunningBrain() const
{
	if (const AAIController* AI = Cast<AAIController>(GetController()))
	{
		UStateTreeAIComponent* Brain = AI->FindComponentByClass<UStateTreeAIComponent>();
		if (Brain && Brain->IsRunning())
		{
			return Brain;
		}
	}
	return nullptr;
}

namespace
{
	/** " (tired)", " (exhausted)", " (bored)", or two together: " (tired, bored)". Empty when none applies. */
	FString MoodSuffix(bool bSpent, bool bWeary, bool bFedUp)
	{
		FString Words = bSpent ? TEXT("exhausted") : bWeary ? TEXT("tired") : TEXT("");
		if (bFedUp)
		{
			Words += Words.IsEmpty() ? TEXT("bored") : TEXT(", bored");
		}
		return Words.IsEmpty() ? Words : FString::Printf(TEXT(" (%s)"), *Words);
	}
}

void ANomadsUnit::UpdateStateLabel()
{
	// Show only the last part of the tag: "Unit.State.Wandering" -> "Wandering".
	FString Text;
	if (UnitState.IsValid())
	{
		UnitState.GetTagName().ToString().Split(TEXT("."), nullptr, &Text, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	}
	if (bShowStateLabel && !IsDown())
	{
		Text += MoodSuffix(bExhausted, IsTired(), BoredUntil > 0.0f);
	}
	// While resting, say what comes after: a queued order (starts at its rest target), else ST_Nomad's arrows out of Resting.
	if (UnitState == NomadsTags::Unit_State_Resting)
	{
		if (QueuedOrderKind != ENomadsOrderKind::None)
		{
			Text += FString::Printf(TEXT("\nnext: %s (at %.0f%%)"), *DescribeOrder(QueuedOrderKind), GetRestTargetFraction(QueuedOrderKind) * 100.0f);
		}
		else if (!HasGatherTarget())
		{
			Text += TEXT("\nnext: idle");
		}
		else if (IsCarryFull())
		{
			Text += TEXT("\nnext: deliver");
		}
		else
		{
			Text += FString::Printf(TEXT("\nnext: gather %s"), *ANomadsResource::GetResourceTypeName(GetGatherTarget()->GetResourceType()));
		}
	}
	// What it is doing about its needs: "drinking", "asking Nomad 3 for Water", "giving Plants to Nomad 2".
	if (Survival)
	{
		const FString Activity = Survival->GetActivityText();
		if (!Activity.IsEmpty())
		{
			Text += TEXT("\n") + Activity;
		}
	}
	// Status effects go above the state line: "Wet 34%", one per line.
	if (Status)
	{
		const FString StatusText = Status->GetStatusText();
		if (!StatusText.IsEmpty())
		{
			Text = StatusText + TEXT("\n") + Text;
		}
	}
	StateLabel->SetText(FText::FromString(Text));

	// Keep the carry label clear of the taller state label.
	int32 Lines = 1;
	for (const TCHAR Char : Text)
	{
		Lines += (Char == TEXT('\n')) ? 1 : 0;
	}
	if (Lines != StateLabelLines)
	{
		StateLabelLines = Lines;
		PlaceLabels();
	}
}

FText ANomadsUnit::GetNomadName() const
{
	if (!NomadName.IsEmpty())
	{
		return NomadName;
	}
	return FText::FromString(FString::Printf(TEXT("Nomad %d"), NomadNumber));
}

FLinearColor ANomadsUnit::GetPortraitColor() const
{
	if (PortraitColor.A > 0.0f)
	{
		return PortraitColor;
	}
	// Spread the hue with the golden ratio so neighbouring numbers look different.
	const float Hue = FMath::Frac(NomadNumber * 0.618034f) * 360.0f;
	return FLinearColor::MakeFromHSV8(static_cast<uint8>(Hue / 360.0f * 255.0f), 160, 220);
}

FText ANomadsUnit::GetTaskText() const
{
	FString Text = TEXT("Idle");
	if (UnitState.IsValid())
	{
		UnitState.GetTagName().ToString().Split(TEXT("."), nullptr, &Text, ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	}
	// Eating / drinking and helping: say which ("drinking", "helping Reed", "calling for help") instead of the state's name.
	if (Survival && (UnitState == NomadsTags::Unit_State_Consuming || UnitState == NomadsTags::Unit_State_Rescuing) && !Survival->GetActivityText().IsEmpty())
	{
		Text = Survival->GetActivityText();
	}
	if (UnitState == NomadsTags::Unit_State_Building && SiteJob.IsValid() && SiteJob->IsFinished())
	{
		Text = TEXT("Feeding the fire");
	}
	if (bHeldStill)
	{
		Text = TEXT("Held"); // cheat: hold still
	}
	if (!IsDown())
	{
		Text += MoodSuffix(bExhausted, IsTired(), BoredUntil > 0.0f);
	}
	if (!bDead && (bHeldStill || (Status && Status->IsFrozen())))
	{
		Text += TEXT(" [cheat]"); // any cheat toggle (hold still / freeze status) is ON
	}
	return FText::FromString(Text);
}

void ANomadsUnit::SetUnitState(FGameplayTag NewState)
{
	if (NewState == UnitState)
	{
		return;
	}
	const FGameplayTag OldState = UnitState;
	const bool bWasSitting = IsSittingToRest() && !RestingAnimation.IsNull();
	UnitState = NewState;
	CutAction(); // an order, a rescue, a need...: the movement at the stockpile stops here
	if (OldState == NomadsTags::Unit_State_Resting)
	{
		bRestFromExhaustion = false; // that rest is over
	}
	// Changing pose at the same fire does not start a stand-up action.
	if (bWasSitting && !IsDown() && (OldState == NomadsTags::Unit_State_Resting || !IsAtFire()))
	{
		PlayAction(StandUpAnimation, true); // whatever comes next waits until it stands
	}
	// A move / meet / eat-at-stockpile order lasts while its state does: leaving it (done, failed or replaced) ends the order.
	// (Running out of stamina queues the order first, see BecomeExhausted.)
	const FGameplayTag OrderState = StateForOrder(ActiveOrderKind);
	if (OrderState.IsValid() && OldState == OrderState)
	{
		// An ordered gather job outlives the other order (delivery, meal, rescue): it counts as ordered again.
		ActiveOrderKind = bGatherJobOrdered && HasGatherTarget() ? ENomadsOrderKind::Gather : ENomadsOrderKind::None;
	}
	if (ActivityLog)
	{
		const ANomadsResource* Job = GatherTarget.Get();
		ActivityLog->OnStateChanged(NewState, OldState, Job && !Job->IsWorkSite());
	}
	// Explains a nomad that stops on its way to work (it walks on once rested). Exhaustion writes its own line.
	if (NewState == NomadsTags::Unit_State_Resting && HasGatherTarget() && !bExhausted)
	{
		// Resting > On Completed + Has Gather Job -> Gathering, so the job (ordered or not) is kept.
		AddLogEntry(FString::Printf(TEXT("Too tired to work (stamina %.0f%%): resting first, then on to gather %s (%s)"),
			MaxStamina > 0.0f ? 100.0f * Stamina / MaxStamina : 0.0f,
			*ANomadsResource::GetResourceTypeName(GatherTarget->GetResourceType()),
			bGatherJobOrdered ? TEXT("ordered") : TEXT("own choice")));
	}
	UpdateStateLabel();
	OnUnitStateChanged(NewState, OldState);
}

bool ANomadsUnit::IsTired() const
{
	return Stamina <= MaxStamina * TiredFraction;
}

bool ANomadsUnit::WantsToRest() const
{
	if (UnitState == NomadsTags::Unit_State_Resting)
	{
		return false; // already resting (so the tree's root transition into Resting never fires twice)
	}
	// Out of stamina: rest whatever it does. An order waiting for a rest: rest. Tired: rest, unless it is busy with a
	// player order (tired never interrupts an order; only 0 stamina does).
	// Tiredness must not send a sleeper back to the fire every tick while it deals with the urgent need that woke it.
	const bool bUrgentNeed = (UnitState == NomadsTags::Unit_State_Consuming || UnitState == NomadsTags::Unit_State_Searching)
		&& Survival && Survival->IsUrgent();
	return bExhausted || QueuedOrderKind != ENomadsOrderKind::None
		|| (IsTired() && !bUrgentNeed && !bLeaving && GetActiveOrder() == ENomadsOrderKind::None && UnitState != NomadsTags::Unit_State_Rescuing
			&& !IsAtFire() // it rests there anyway (MS4 T7, T10)
			&& !bGoingToLight && !ShouldGoToLight() // at night it walks to the light first, then rests
			&& !ShouldGoToFire() && !ShouldReturnToZone() && !(bGoingToZone && IsOutsideZone())); // the same with the fire and the zone
}

float ANomadsUnit::GetRestTargetFraction(ENomadsOrderKind ForOrder) const
{
	// Per-nomad modifiers (personality, age, the player's standing orders...) go here later: one place for all rest targets.
	switch (ForOrder)
	{
	case ENomadsOrderKind::None:
		// Kept above Tired, else a rest would end while still tired and start again at once.
		return FMath::Clamp(RestUntilFraction, FMath::Min(TiredFraction + 0.01f, 1.0f), 1.0f);
	case ENomadsOrderKind::Gather:
		return FMath::Clamp(ResumeGatherOrderFraction, 0.01f, 1.0f);
	default: // move, meet, eat / drink at a stockpile, deliver
		return FMath::Clamp(ResumeOrderFraction, 0.01f, 1.0f);
	}
}

float ANomadsUnit::GetRestUntilStamina() const
{
	return MaxStamina * GetRestTargetFraction(QueuedOrderKind);
}

namespace
{
	/** Soft references: no hard dependency on the asset. Null when nothing is set or the asset is missing. */
	UAnimSequence* LoadAnim(const TSoftObjectPtr<UAnimSequence>& Anim)
	{
		return Anim.IsNull() ? nullptr : Anim.LoadSynchronous();
	}
}

UAnimSequence* ANomadsUnit::GetGatherAnimation() const
{
	return LoadAnim(GatherAnimation);
}

UAnimSequence* ANomadsUnit::GetCollapsedAnimation() const
{
	return CollapsedAnimation.IsNull() ? GetRestingAnimation() : LoadAnim(CollapsedAnimation);
}

UAnimSequence* ANomadsUnit::GetPoseAnimation(bool& bOutLoop) const
{
	// First match wins. An empty setting falls through to standing (or to the pose named here).
	bOutLoop = false;
	if (bDead)
	{
		return DeadAnimation.IsNull() ? GetCollapsedAnimation() : LoadAnim(DeadAnimation);
	}
	if (bCollapsed)
	{
		bOutLoop = !CollapsedAnimation.IsNull(); // the fallback is the sit-down animation: that one is held
		return GetCollapsedAnimation();
	}
	if (ActionAnim) // before sitting: it finishes getting up, then sits down again if it must
	{
		return ActionAnim;
	}
	if (IsSittingToRest())
	{
		if (UnitState == NomadsTags::Unit_State_Sleeping && !SleepAnimation.IsNull())
		{
			return LoadAnim(SleepAnimation);
		}
		return GetRestingAnimation();
	}
	bOutLoop = true;
	if (RescueStage == ENomadsRescueStage::Helping)
	{
		return LoadAnim(RescueAnimation);
	}
	if (RescueStage == ENomadsRescueStage::Calling)
	{
		return LoadAnim(CallForHelpAnimation);
	}
	if (IsGatheringInPlace())
	{
		return GetGatherAnimation();
	}
	if (bWorkingOnSite && !bHeldStill)
	{
		return BuildAnimation.IsNull() ? GetGatherAnimation() : LoadAnim(BuildAnimation);
	}
	if (bConsuming)
	{
		return LoadAnim(ConsumeAnimation);
	}
	if (BoredUntil > 0.0f && !bHeldStill && UnitState == NomadsTags::Unit_State_Idle)
	{
		return LoadAnim(BoredAnimation);
	}
	return nullptr;
}

UAnimSequence* ANomadsUnit::GetWalkAnimation() const
{
	if (!LoadedWalkAnimation.IsNull() && CarryCapacity > 0 && GetCarriedTotal() >= CarryCapacity * LoadedWalkFullness && GetCarriedTotal() > 0)
	{
		return LoadAnim(LoadedWalkAnimation);
	}
	return IsTired() ? LoadAnim(TiredWalkAnimation) : nullptr;
}

bool ANomadsUnit::IsGatheringInPlace() const
{
	// GetWorkingResource covers state, job and reach; the speed check leaves out the last steps of the walk there.
	const ANomadsResource* Resource = GetWorkingResource();
	return Resource && !Resource->IsWorkSite() && !bHeldStill && GetVelocity().Size2D() <= 10.0f;
}

UAnimSequence* ANomadsUnit::GetRestingAnimation() const
{
	return LoadAnim(RestingAnimation);
}

bool ANomadsUnit::IsSittingToRest() const
{
	return (UnitState == NomadsTags::Unit_State_Resting || IsAtFire())
		&& !bWalkingToRest && GetVelocity().Size2D() <= 10.0f;
}

void ANomadsUnit::FaceTowards(const FVector& Location)
{
	const FVector Direction = (Location - GetActorLocation()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
}

void ANomadsUnit::PlayAction(const TSoftObjectPtr<UAnimSequence>& Anim, bool bHoldFeet)
{
	UAnimSequence* Clip = LoadAnim(Anim);
	if (!Clip || IsDown())
	{
		return; // no clip: as before, nothing to wait for
	}
	EndAction();
	ActionAnim = Clip;
	ActionTimeLeft = Clip->GetPlayLength();
	bFeetHeld = bHoldFeet;
	GetCharacterMovement()->StopMovementImmediately();
	UpdateHaulSpeed();
}

void ANomadsUnit::EndAction()
{
	ActionAnim = nullptr;
	if (bFeetHeld)
	{
		bFeetHeld = false;
		UpdateHaulSpeed(); // walks on, also an order given meanwhile
	}
	if (bTurnBackAfterAction)
	{
		bTurnBackAfterAction = false;
		SetActorRotation(RotationBeforeAction);
	}
}

void ANomadsUnit::CutAction()
{
	if (ActionAnim && !bFeetHeld)
	{
		EndAction();
	}
}

void ANomadsUnit::PlayTake(const FVector& PileLocation)
{
	FaceTowards(PileLocation);
	PlayAction(TakeAnimation, false);
}

void ANomadsUnit::PlayGive(const ANomadsUnit* To)
{
	if (!To || GiveAnimation.IsNull() || IsPlayingAction() || IsSittingToRest() || RescueStage != ENomadsRescueStage::None)
	{
		return;
	}
	const bool bWorking = GetWorkingResource() != nullptr;
	const FRotator Before = GetActorRotation();
	FaceTowards(To->GetActorLocation());
	PlayAction(GiveAnimation, true);
	bTurnBackAfterAction = bWorking && IsPlayingAction();
	RotationBeforeAction = Before;
}

ENomadsOrderKind ANomadsUnit::GetActiveOrder() const
{
	// A gather order lasts as long as the ordered job (delivery trips and meals included). The others end in SetUnitState.
	if (ActiveOrderKind == ENomadsOrderKind::Gather)
	{
		if (bGatherJobOrdered && HasGatherTarget())
		{
			return ENomadsOrderKind::Gather;
		}
	}
	else if (ActiveOrderKind != ENomadsOrderKind::None)
	{
		return ActiveOrderKind;
	}
	// A site job lasts through everything in between (MS4 T12). While it waits for a rest it isn't being carried out.
	return SiteJob.IsValid() && QueuedOrderKind == ENomadsOrderKind::None ? ENomadsOrderKind::Build : ENomadsOrderKind::None;
}

void ANomadsUnit::BecomeExhausted()
{
	bExhausted = true;
	bRestFromExhaustion = true;
	// The order it was carrying out waits (its goal / target stays stored) and starts again at ResumeOrderFraction.
	// The StateTree sees WantsToRest() on its next tick and switches to Resting from any state.
	if (QueuedOrderKind == ENomadsOrderKind::None) // an order already waiting stays
	{
		QueuedOrderKind = GetActiveOrder();
	}
	if (QueuedOrderKind != ENomadsOrderKind::None)
	{
		AddLogEntry(FString::Printf(TEXT("Exhausted (stamina 0%%): stopped to rest, then %s at %.0f%%"),
			*DescribeOrder(QueuedOrderKind), GetRestTargetFraction(QueuedOrderKind) * 100.0f));
	}
	else
	{
		AddLogEntry(FString::Printf(TEXT("Exhausted (stamina 0%%): stopped to rest until %.0f%%"), GetRestTargetFraction(ENomadsOrderKind::None) * 100.0f));
	}
	UpdateStateLabel();
}

void ANomadsUnit::StartQueuedOrder()
{
	bExhausted = false;
	const ENomadsOrderKind Queued = QueuedOrderKind;
	QueuedOrderKind = ENomadsOrderKind::None;
	if (Queued != ENomadsOrderKind::None)
	{
		LogAction(NomadsTags::Unit_State_Resting, FString::Printf(TEXT("Rested to %.0f%%"), MaxStamina > 0.0f ? 100.0f * Stamina / MaxStamina : 0.0f),
			TEXT(" by resting for"));
		ResumeOrder(Queued); // its event interrupts Resting
	}
	// No queued order: the Rest task ends at the same target (RestUntilFraction).
	UpdateStateLabel();
}

bool ANomadsUnit::QueueIfMustRest(ENomadsOrderKind Kind, bool bWasAutonomous)
{
	if (!bResumingOrder)
	{
		SuspendedOrderKind = ENomadsOrderKind::None; // a new order replaces the one a rescue had paused
		if (UnitState == NomadsTags::Unit_State_Rescuing && Kind != ENomadsOrderKind::Rescue && GetRunningBrain())
		{
			if (bBringingHelp)
			{
				// A life comes first (MS2 T4): the new order starts when the rescue is over.
				if (Kind != ENomadsOrderKind::Gather) // a gather job is simply kept, the tree goes to it afterwards
				{
					SuspendedOrderKind = Kind;
				}
				else if (ActiveOrderKind != ENomadsOrderKind::Rescue)
				{
					ActiveOrderKind = ENomadsOrderKind::Gather;
				}
				if (ActivityLog)
				{
					ActivityLog->CloseLine(StateForOrder(Kind));
				}
				AddLogEntry(FString::Printf(TEXT("Helping first, then: %s"), *DescribeOrder(Kind)));
				return true;
			}
			LeftBehind = RescueTarget; // only waiting there: it obeys, and isn't drawn back while the order runs
		}
	}
	// A queued order that starts again has had its rest. Without a running tree nothing would rest the unit, so it just runs.
	if (bResumingOrder || !GetRunningBrain())
	{
		return false;
	}
	const float Target = GetRestTargetFraction(Kind);
	// Tired while acting on its own: rest first (feedback item 4). Not before a rescue (MS2 T4): only exhaustion delays that.
	// Also while it is already resting for an order: exhaustion ends early (MS3 T1), the wait doesn't.
	const bool bTiredOnOwn = (bWasAutonomous || QueuedOrderKind != ENomadsOrderKind::None) && IsTired() && Kind != ENomadsOrderKind::Rescue;
	if (!(bExhausted || bTiredOnOwn) || Stamina >= MaxStamina * Target)
	{
		// No rest needed (or already rested enough for THIS order, e.g. a move replacing a queued gather): go now.
		if (bExhausted || QueuedOrderKind != ENomadsOrderKind::None)
		{
			bExhausted = false;
			QueuedOrderKind = ENomadsOrderKind::None;
			UpdateStateLabel();
		}
		return false;
	}
	QueuedOrderKind = Kind; // the latest order wins
	if (ActivityLog)
	{
		ActivityLog->CloseLine(StateForOrder(Kind)); // not started: the order's line gets no time
	}
	ActiveOrderKind = ENomadsOrderKind::None; // not carrying it out yet (GetActiveOrder must not report it while resting)
	AddLogEntry(FString::Printf(TEXT("%s: %s waits until stamina is %.0f%%"), bExhausted ? TEXT("Exhausted") : TEXT("Tired"),
		*DescribeOrder(Kind), Target * 100.0f));
	UpdateStateLabel();
	return true;
}

void ANomadsUnit::ResumeOrder(ENomadsOrderKind Kind)
{
	// The order functions log "Resuming order: ..." while this is set, and send the order's event as usual.
	TGuardValue<bool> Resuming(bResumingOrder, true);
	switch (Kind)
	{
	case ENomadsOrderKind::Move:
		MoveToLocation(OrderGoal);
		break;
	case ENomadsOrderKind::Gather:
		if (HasGatherTarget())
		{
			GatherResource(GatherTarget.Get());
		}
		else
		{
			AddLogEntry(TEXT("Queued order dropped: the resource is gone"));
		}
		break;
	case ENomadsOrderKind::Consume:
		if (bMealAfterDelivery)
		{
			// Not the player's own eat order: the gather job stays. Nothing left to satisfy = nothing to resume.
			StartMealAfterDelivery(OrderPatch.Get());
		}
		else if (IsValid(OrderPatch.Get()))
		{
			ConsumeAtPatch(OrderPatch.Get());
		}
		else
		{
			AddLogEntry(TEXT("Queued order dropped: the stockpile is gone"));
		}
		break;
	case ENomadsOrderKind::Meet:
		if (IsValid(MeetTarget.Get()))
		{
			MeetNomad(MeetTarget.Get());
		}
		else
		{
			AddLogEntry(TEXT("Queued order dropped: the other nomad is gone"));
		}
		break;
	case ENomadsOrderKind::Deliver:
		if (GetCarriedTotal() > 0) // a rescue may have used up what was in the bag
		{
			OrderDeliverToStockpile(DeliverPatch.Get()); // null = nearest stockpile with room
		}
		break;
	case ENomadsOrderKind::Rescue:
		if (IsValid(RescueTarget.Get()) && RescueTarget->IsCollapsed())
		{
			RescueNomad(RescueTarget.Get());
		}
		else
		{
			AddLogEntry(TEXT("Queued order dropped: nobody left to rescue"));
		}
		break;
	case ENomadsOrderKind::Build:
		if (SiteJob.IsValid())
		{
			AddLogEntry(FString::Printf(TEXT("Resuming order: %s"), *DescribeOrder(Kind)));
			if (UStateTreeAIComponent* Brain = GetRunningBrain())
			{
				Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Build);
			}
		}
		break;
	default:
		break;
	}
}

FString ANomadsUnit::DescribeOrder(ENomadsOrderKind Kind) const
{
	switch (Kind)
	{
	case ENomadsOrderKind::Move:
		return TEXT("move");
	case ENomadsOrderKind::Gather:
		return HasGatherTarget() ? FString::Printf(TEXT("gather %s"), *ANomadsResource::GetResourceTypeName(GatherTarget->GetResourceType())) : FString(TEXT("gather"));
	case ENomadsOrderKind::Consume:
		return TEXT("eat / drink at the stockpile");
	case ENomadsOrderKind::Rescue:
		return RescueTarget.IsValid() ? FString::Printf(TEXT("rescue %s"), *RescueTarget->GetNomadName().ToString()) : FString(TEXT("rescue"));
	case ENomadsOrderKind::Meet:
		return IsValid(MeetTarget.Get()) ? FString::Printf(TEXT("meet %s"), *MeetTarget->GetNomadName().ToString()) : FString(TEXT("meet"));
	case ENomadsOrderKind::Deliver:
		return TEXT("deliver to the stockpile");
	case ENomadsOrderKind::Leave:
		return TEXT("leave");
	case ENomadsOrderKind::Build:
		return FString::Printf(TEXT("%s the %s"), SiteJob.IsValid() && SiteJob->IsFinished() ? TEXT("feed") : TEXT("build"), GetSiteName(SiteJob.Get()));
	default:
		return TEXT("nothing");
	}
}

void ANomadsUnit::SetHeldStill(bool bHeld, bool bLog)
{
	if (IsDown() || bHeld == bHeldStill)
	{
		return;
	}
	if (!bHeld)
	{
		ReleaseHold(bLog);
		return;
	}
	bHeldStill = true;
	LeaveSite();
	SuspendedOrderKind = ENomadsOrderKind::None;
	// Stop the brain (no more wandering / eating / auto-gather) and the walk in progress.
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->StopLogic(TEXT("Cheat: hold still"));
	}
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
	SetUnitState(NomadsTags::Unit_State_Idle);
	if (bLog)
	{
		AddLogEntry(TEXT("Cheat: held still"));
	}
}

void ANomadsUnit::ReleaseHold(bool bLog)
{
	// Every order passes here. "(bored)" stays on: it only ends with its time (MS3 T2).
	if (!bHeldStill)
	{
		return;
	}
	bHeldStill = false;
	// Restart the brain NOW: an order checks GetRunningBrain() next and sends its event to the fresh tree.
	StartBrain();
	if (bLog)
	{
		AddLogEntry(TEXT("Hold released"));
	}
	UpdateStateLabel();
}

void ANomadsUnit::AddStamina(float Amount, bool bIgnoreFreeze)
{
	if (!bIgnoreFreeze && Status && Status->IsFrozen())
	{
		return; // cheat: Freeze status
	}
	const bool bWasTired = IsTired();
	Stamina = FMath::Clamp(Stamina + Amount, 0.0f, MaxStamina);
	if (!bExhausted && Amount < 0.0f && Stamina <= 0.0f)
	{
		BecomeExhausted(); // ran out: stop and rest, whatever it was doing
	}
	else if (Amount > 0.0f)
	{
		if (bExhausted && Stamina > MaxStamina * ExhaustedUntilFraction)
		{
			bExhausted = false; // only tired now (MS3 T1); the rest goes on to its target
			UpdateStateLabel();
		}
		if (QueuedOrderKind != ENomadsOrderKind::None && Stamina >= GetRestUntilStamina())
		{
			StartQueuedOrder(); // rested to the target
		}
	}
	if (bWasTired != IsTired())
	{
		UpdateStateLabel();
	}
}

void ANomadsUnit::ApplyColor(UStaticMeshComponent* Visual, const FLinearColor& Color)
{
	// BasicShapeMaterial exposes a "Color" vector parameter.
	if (UMaterialInstanceDynamic* MID = Visual->CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void ANomadsUnit::SetSelected(bool bNewSelected)
{
	if (bSelected == bNewSelected)
	{
		return;
	}
	bSelected = bNewSelected;
	SelectionRing->SetVisibility(bSelected);
	OnSelectedChanged(bSelected);
}

void ANomadsUnit::MoveToLocation(const FVector& Goal)
{
	if (RefuseOrderIfDown())
	{
		return;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	ReleaseHold();
	if (!bResumingOrder)
	{
		LeaveSite(); // the player wants something else
	}
	OrderGoal = Goal;
	ClearGatherTarget(); // a move order replaces any gather job
	ClearMeetTarget();
	ClearDeliveryOrder();
	LogAction(NomadsTags::Unit_State_Moving, FString::Printf(TEXT("%s: move to target (%.0f m away)"), OrderLogPrefix(), FVector::Dist2D(GetActorLocation(), Goal) / 100.0f),
		TEXT(", took"), true);
	if (!bResumingOrder)
	{
		RollActionBoredom(NomadsTags::Unit_State_Moving, ENomadsOrderKind::Move,
			static_cast<float>(FVector::Dist2D(GetActorLocation(), Goal)) / WalkSpeed);
	}
	if (QueueIfMustRest(ENomadsOrderKind::Move, bWasAutonomous))
	{
		return; // starts when rested to the order's rest target
	}
	ActiveOrderKind = ENomadsOrderKind::Move;

	// With a StateTree running, the order becomes an event: the tree's root switches to the Moving state,
	// whatever the unit was doing (orders always win). The Moving state's task does the walking.
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Move);
		OnMoveOrdered(Goal);
		return;
	}

	// No StateTree: walk straight away (behaviour before the state system).
	if (StartMove(Goal).IsValid())
	{
		OnMoveOrdered(Goal);
	}
}

FAIRequestID ANomadsUnit::StartMove(const FVector& Goal)
{
	AAIController* AI = Cast<AAIController>(GetController());
	if (!AI)
	{
		return FAIRequestID::InvalidRequest;
	}

	FAIMoveRequest Request(Goal);
	Request.SetAcceptanceRadius(AcceptanceRadius);
	Request.SetUsePathfinding(true);
	Request.SetProjectGoalLocation(true);
	Request.SetAllowPartialPath(true);
	Request.SetCanStrafe(false);
	Request.SetReachTestIncludesAgentRadius(false);
	CutAction();

	const FPathFollowingRequestResult Result = AI->MoveTo(Request);
	if (Result.Code == EPathFollowingRequestResult::AlreadyAtGoal)
	{
		// No move was started, so no "finished" callback will come. Report it as finished and successful.
		LastFinishedMoveId = Result.MoveId;
		bLastMoveSucceeded = true;
	}
	return Result.Code == EPathFollowingRequestResult::Failed ? FAIRequestID::InvalidRequest : Result.MoveId;
}

void ANomadsUnit::StopMove()
{
	if (AAIController* AI = Cast<AAIController>(GetController()))
	{
		AI->StopMovement();
	}
}

bool ANomadsUnit::HasMoveFinished(FAIRequestID MoveId, bool& bOutSucceeded) const
{
	if (MoveId.IsValid() && MoveId == LastFinishedMoveId)
	{
		bOutSucceeded = bLastMoveSucceeded;
		return true;
	}
	return false;
}

void ANomadsUnit::StartBrain()
{
	if (const AAIController* AI = Cast<AAIController>(GetController()))
	{
		if (UStateTreeAIComponent* Brain = AI->FindComponentByClass<UStateTreeAIComponent>())
		{
			Brain->StartLogic();
		}
	}
}

// ---------------------------------------------------------------------------
// Collapse and death (MS1 T4)
// ---------------------------------------------------------------------------

void ANomadsUnit::UpdateCollapse(float DeltaSeconds)
{
	if (bDead || !Survival)
	{
		return;
	}
	if (!Survival->IsAtCollapse())
	{
		if (bCollapsed)
		{
			GetUp();
		}
		return;
	}
	if (!bCollapsed)
	{
		Collapse();
		return;
	}
	if (GetWorld()->GetTimeSeconds() >= NextHelperPickTime)
	{
		NextHelperPickTime = GetWorld()->GetTimeSeconds() + 1.0f;
		PickHelpers();
	}
	if (IsBeingHandedTo())
	{
		return; // the time to die stands still while someone hands over (MS3 T3)
	}
	if (Status && Status->IsFrozen())
	{
		return; // cheat: Freeze status also stops the death timer
	}
	CollapsedSeconds += DeltaSeconds;
	if (CollapsedSeconds >= Survival->GetCollapseSecondsToDeath())
	{
		Die();
	}
}

void ANomadsUnit::Collapse()
{
	FailedRescueSources.Reset();
	bCollapsed = true;
	WaterBringer = nullptr;
	PlantsBringer = nullptr;
	RescueCaller = nullptr;
	NextHelperPickTime = 0.0f;
	CollapsedSeconds = 0.0f;
	DropEverything(); // orders too. Bag and supply stay.
	SetUnitState(NomadsTags::Unit_State_Collapsed);

	const bool bThirst = Survival->GetNeedAmount(ENomadsResourceType::Water) >= Survival->GetCollapseThreshold();
	AddLogEntry(FString::Printf(TEXT("Collapsed: %s %.0f%%. Needs help within %.0f s"), bThirst ? TEXT("Thirsty") : TEXT("Hungry"),
		Survival->GetNeedAmount(bThirst ? ENomadsResourceType::Water : ENomadsResourceType::Plants), Survival->GetCollapseSecondsToDeath()));
}

void ANomadsUnit::DropEverything()
{
	bTurnBackAfterAction = false;
	EndAction();
	// Stop the brain first: its tasks clean up after themselves while the data they read is still there.
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->StopLogic(TEXT("Dropping everything"));
	}
	StopMove();
	bHeldStill = false;
	LeaveSite(); // someone else takes over
	ClearGatherTarget();
	bGatherJobOrdered = false;
	ClearMeetTarget();
	ClearDeliveryOrder();
	ClearWatchTarget();
	RescueTarget = nullptr;
	SetRescueStage(ENomadsRescueStage::None, false);
	SuspendedOrderKind = ENomadsOrderKind::None;
	LeftBehind = nullptr;
	ActiveOrderKind = ENomadsOrderKind::None;
	QueuedOrderKind = ENomadsOrderKind::None;
	bRestFromExhaustion = false;
	bMealAfterDelivery = false;
	ActionBoredIn = -1.0f;
	if (Survival)
	{
		Survival->SetOrderedPatch(nullptr);
	}
}

void ANomadsUnit::GetUp()
{
	bCollapsed = false;
	CollapsedSeconds = 0.0f;
	// A rescue already wrote the line ("Saved by ..."); leaving the state completes it.
	if (!ActivityLog || !ActivityLog->HasOpenLine(NomadsTags::Unit_State_Collapsed))
	{
		LogAction(NomadsTags::Unit_State_Collapsed, TEXT("Back on its feet"), TEXT(" after"));
	}
	SetUnitState(NomadsTags::Unit_State_Idle);
	PlayAction(GetUpAnimation, true);
	StartBrain(); // it can be given orders right away; the walk waits until it stands
}

void ANomadsUnit::Die(const TCHAR* CheatCause)
{
	const bool bThirst = Survival->GetNeedAmount(ENomadsResourceType::Water) >= Survival->GetCollapseThreshold();
	LeaveSite();
	bDead = true;
	bCollapsed = false;
	const FString Cause = CheatCause ? CheatCause : bThirst ? TEXT("Died of thirst") : TEXT("Died of hunger");
	if (CheatCause)
	{
		AddLogEntry(Cause);
	}
	else
	{
		LogAction(NomadsTags::Unit_State_Collapsed, Cause, TEXT(" after"), true);
	}
	SetUnitState(NomadsTags::Unit_State_Dead);

	// From here the body is only scenery: not selected, no labels, no walking, no collision, no brain or crowd agent.
	if (ANomadsRTSController* PlayerController = Cast<ANomadsRTSController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PlayerController->DropFromSelection(this);
	}
	StateLabel->SetVisibility(false);
	CarryLabel->SetVisibility(false);
	GetCharacterMovement()->DisableMovement();
	SetActorEnableCollision(false);
	DetachFromControllerPendingDestroy();
	// Appearance keeps ticking: it holds the pose.
	if (Status)
	{
		Status->SetComponentTickEnabled(false);
	}
	Survival->SetComponentTickEnabled(false);
	if (Knowledge)
	{
		Knowledge->SetComponentTickEnabled(false);
	}
	SetActorTickEnabled(false);
	if (UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this))
	{
		Journey->NotifyDied(this, FText::FromString(Cause));
	}

	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		if (!It->IsDead())
		{
			return;
		}
	}
	AddLogEntry(TEXT("The tribe has died out"));
}

float ANomadsUnit::GetSecondsUntilDeath() const
{
	return IsCollapsed() && Survival ? FMath::Max(0.0f, Survival->GetCollapseSecondsToDeath() - CollapsedSeconds) : -1.0f;
}

bool ANomadsUnit::RefuseOrderIfDown() const
{
	if (!IsDown())
	{
		return false;
	}
	if (!bDead)
	{
		AddLogEntry(TEXT("Order ignored: collapsed"));
	}
	return true;
}

// ---------------------------------------------------------------------------
// Rescue (MS1 T4, noticing and calling: MS2 T4)
// Every nomad that notices a collapsed one goes. With something to give it helps, else it waits close by and calls.
// ---------------------------------------------------------------------------

void ANomadsUnit::RescueNomad(ANomadsUnit* Target)
{
	if (RefuseOrderIfDown() || !IsValid(Target) || Target == this || !Target->IsCollapsed() || !Survival)
	{
		return;
	}
	if (IsRescuing(Target))
	{
		ActiveOrderKind = ENomadsOrderKind::Rescue; // already at it: carry on, now as an order
		return;
	}
	const bool bWasAutonomous = GetActiveOrder() == ENomadsOrderKind::None; // read before this order changes anything
	ReleaseHold();
	if (!bResumingOrder)
	{
		LeaveSite(); // the player wants something else
	}
	RescueTarget = Target;
	ClearMeetTarget();
	ClearDeliveryOrder(); // the gather job is kept: it goes back to it afterwards
	LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("%s: rescue %s (%.0f m away)"), OrderLogPrefix(), *Target->GetNomadName().ToString(),
		FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) / 100.0f), TEXT(", took"), true);
	if (QueueIfMustRest(ENomadsOrderKind::Rescue, bWasAutonomous))
	{
		return; // starts when rested to the order's rest target
	}
	ActiveOrderKind = ENomadsOrderKind::Rescue;
	if (UStateTreeAIComponent* Brain = GetRunningBrain())
	{
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Rescue);
	}
	else
	{
		StartMove(Target->GetActorLocation()); // no tree: just walk there
	}
}

bool ANomadsUnit::IsRescuing(const ANomadsUnit* Target) const
{
	return Target && RescueTarget.Get() == Target && UnitState == NomadsTags::Unit_State_Rescuing;
}

ANomadsUnit* ANomadsUnit::FindRescueTarget(FString& OutHow) const
{
	const UWorld* World = GetWorld();
	// Only when a collapsed nomad has picked it (PickHelpers), whatever it is doing, orders too.
	if (!World || !CanSetOutToRescue() || UnitState == NomadsTags::Unit_State_Rescuing)
	{
		return nullptr;
	}
	ANomadsUnit* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<ANomadsUnit> It(World); It; ++It)
	{
		const bool bPicked = It->IsCollapsed() && (It->WaterBringer.Get() == this || It->PlantsBringer.Get() == this || It->RescueCaller.Get() == this);
		const double Distance = FVector::Dist2D(GetActorLocation(), It->GetActorLocation());
		if (bPicked && Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = *It;
		}
	}
	if (Best)
	{
		OutHow = PickedHow;
	}
	return Best;
}

bool ANomadsUnit::CanSetOutToRescue() const
{
	// Not: down, held, out of stamina, or just gave up on a rescue.
	return GetWorld() && Survival && !IsDown() && !bHeldStill && !bExhausted && GetWorld()->GetTimeSeconds() >= RescueRetryTime;
}

// One place decides who helps (MS3 T3): the collapsed nomad picks one bringer per missing thing and at most one caller.
void ANomadsUnit::PickHelpers()
{
	UWorld* World = GetWorld();
	const ANomadsUnit* Calling = RescueCaller.Get();
	if (Calling && !(Calling->IsCallingForHelp() && Calling->IsRescuing(this)))
	{
		Calling = nullptr;
	}

	// Who knows about it: already helping, sees it (the fog's sight), hears the call, or the tribe is leaving.
	const ANomadsDiscovery* Fog = ANomadsDiscovery::Get(this);
	TArray<TPair<ANomadsUnit*, FString>> Candidates;
	for (TActorIterator<ANomadsUnit> It(World); It; ++It)
	{
		ANomadsUnit* Other = *It;
		if (Other == this || !Other->CanSetOutToRescue()
			|| (Other->UnitState == NomadsTags::Unit_State_Rescuing && Other->RescueTarget.Get() != this))
		{
			continue;
		}
		const float Sight = Fog ? Fog->GetVisionRadius(Other) : Other->Survival->GetRescueRange();
		if (Other->IsRescuing(this) || bLeaving || Other->bLeaving || FVector::Dist2D(GetActorLocation(), Other->GetActorLocation()) <= Sight)
		{
			Candidates.Emplace(Other, TEXT("saw it"));
		}
		else if (Calling && FVector::Dist2D(Calling->GetActorLocation(), Other->GetActorLocation()) <= Other->Survival->GetCallRange())
		{
			Candidates.Emplace(Other, FString::Printf(TEXT("heard %s call"), *Calling->GetNomadName().ToString()));
		}
	}

	bool bSomeoneMustFetch = false;
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		TWeakObjectPtr<ANomadsUnit>& Slot = Type == ENomadsResourceType::Water ? WaterBringer : PlantsBringer;
		const ANomadsUnit* OtherBringer = (Type == ENomadsResourceType::Water ? PlantsBringer : WaterBringer).Get();
		ANomadsUnit* Best = nullptr;
		FString BestHow;
		bool bBestFetches = false;
		double BestScore = TNumericLimits<double>::Max();
		if (Survival->GetNeedAmount(Type) >= Survival->GetCollapseThreshold())
		{
			for (const TPair<ANomadsUnit*, FString>& Candidate : Candidates)
			{
				ENomadsResourceType Found;
				ANomadsResourcePatch* Patch = nullptr;
				ANomadsResource* Grab = nullptr;
				float Way = 0.0f;
				if (!Candidate.Key->Survival->FindRescueSupply(this, Found, Patch, &Grab, &Way, &Type))
				{
					continue;
				}
				const bool bFetches = Patch || Grab;
				// Whoever has it in hand beats any fetcher. Two fetches go to two nomads if possible.
				double Score = Way + (bFetches ? 1.0e7 : 0.0) + (bFetches && Candidate.Key == OtherBringer ? 1.0e5 : 0.0);
				if (Candidate.Key == Slot.Get() && Candidate.Key->bBringingHelp)
				{
					Score -= 1.0e6; // already on its way: no swapping back and forth
				}
				if (Score < BestScore)
				{
					BestScore = Score;
					Best = Candidate.Key;
					BestHow = Candidate.Value;
					bBestFetches = bFetches;
				}
			}
			bSomeoneMustFetch |= !Best || bBestFetches;
			if (!Best)
			{
				// Nobody has any or knows where to get it: one goes and looks (MS4 T16). The same one goes on; the one who
				// calls, and the one who looks for the other thing, only when there is no one else.
				BestScore = TNumericLimits<double>::Max();
				for (const TPair<ANomadsUnit*, FString>& Candidate : Candidates)
				{
					const ANomadsUnit* Other = Candidate.Key;
					const bool bBusyForPlayer = Other->QueuedOrderKind != ENomadsOrderKind::None
						|| (Other->GetActiveOrder() != ENomadsOrderKind::None && !Other->IsRescuing(this) && Other->SiteJob.Get() == nullptr);
					if (bBusyForPlayer || Other->Survival->IsUrgent() || !Other->MaySearchForRescue())
					{
						continue;
					}
					const double Score = FVector::Dist2D(GetActorLocation(), Other->GetActorLocation())
						+ (Other == RescueCaller.Get() ? 1.0e6 : 0.0) + (Other == OtherBringer ? 2.0e6 : 0.0) - (Other == Slot.Get() ? 1.0e7 : 0.0);
					if (Score < BestScore)
					{
						BestScore = Score;
						Best = Candidate.Key;
						BestHow = Candidate.Value;
					}
				}
			}
		}
		Slot = Best;
		if (Best && !Best->IsRescuing(this))
		{
			Best->PickedHow = BestHow;
		}
	}

	// The caller: stays as long as it can; a new one only while the thing is not yet on its way in someone's hands.
	auto IsBringer = [this](const ANomadsUnit* Unit) { return Unit == WaterBringer.Get() || Unit == PlantsBringer.Get(); };
	ANomadsUnit* Caller = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (const TPair<ANomadsUnit*, FString>& Candidate : Candidates)
	{
		ANomadsUnit* Other = Candidate.Key;
		const bool bBusyForPlayer = Other->GetActiveOrder() != ENomadsOrderKind::None || Other->QueuedOrderKind != ENomadsOrderKind::None;
		// Not one that must see to its own life first, or that the player just called away from here.
		if (IsBringer(Other) || Other->Survival->IsUrgent() || (Other->LeftBehind.Get() == this && bBusyForPlayer))
		{
			continue;
		}
		if (Other == RescueCaller.Get())
		{
			Caller = Other;
			break;
		}
		const double Distance = FVector::Dist2D(GetActorLocation(), Other->GetActorLocation());
		if (bSomeoneMustFetch && Distance < BestDistance)
		{
			BestDistance = Distance;
			Caller = Other;
		}
	}
	if (Caller && !Caller->IsRescuing(this))
	{
		Caller->PickedHow = Candidates.FindByPredicate([Caller](const TPair<ANomadsUnit*, FString>& C) { return C.Key == Caller; })->Value;
	}
	RescueCaller = Caller;
}

bool ANomadsUnit::IsBeingHandedTo() const
{
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		if (It->RescueStage == ENomadsRescueStage::Helping && It->IsRescuing(this))
		{
			return true;
		}
	}
	return false;
}

bool ANomadsUnit::TryChooseRescueTarget()
{
	const UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() < NextRescueCheckTime)
	{
		return false;
	}
	NextRescueCheckTime = World->GetTimeSeconds() + 1.0f;

	FString How;
	ANomadsUnit* Target = FindRescueTarget(How);
	if (!Target)
	{
		return false;
	}
	RescueTarget = Target;
	SuspendOrder();
	LogAction(NomadsTags::Unit_State_Rescuing, FString::Printf(TEXT("Going to help %s (%s)"), *Target->GetNomadName().ToString(), *How), TEXT(" for"), true);
	return true;
}

void ANomadsUnit::SuspendOrder()
{
	// The order's own data (goal, target, stockpile) stays where every order keeps it, as for an order that waits for a rest.
	const bool bWasWaiting = QueuedOrderKind != ENomadsOrderKind::None;
	const ENomadsOrderKind Kind = bWasWaiting ? QueuedOrderKind : GetActiveOrder();
	QueuedOrderKind = ENomadsOrderKind::None;
	if (Kind != ENomadsOrderKind::None && Kind != ENomadsOrderKind::Rescue && ((Kind != ENomadsOrderKind::Gather && Kind != ENomadsOrderKind::Build) || bWasWaiting))
	{
		SuspendedOrderKind = Kind;
		bSuspendedWasWaiting = bWasWaiting;
		if (ActivityLog)
		{
			ActivityLog->CloseLine(StateForOrder(Kind)); // not finished: its line gets no "took ..."
		}
		AddLogEntry(FString::Printf(TEXT("Order paused to help: %s"), *DescribeOrder(Kind)));
	}
	// An ordered gather job or a site job under way is kept as it is: the tree goes back to it by itself.
	ActiveOrderKind = !bWasWaiting && bGatherJobOrdered && HasGatherTarget() ? ENomadsOrderKind::Gather : ENomadsOrderKind::None;
}

void ANomadsUnit::ResumeSuspendedOrder()
{
	if (SuspendedOrderKind == ENomadsOrderKind::None || UnitState == NomadsTags::Unit_State_Rescuing || IsDown() || bHeldStill
		|| bExhausted || QueuedOrderKind != ENomadsOrderKind::None || !GetRunningBrain())
	{
		return;
	}
	FString How;
	if (FindRescueTarget(How))
	{
		return; // about to help (the next one)
	}
	const ENomadsOrderKind Kind = SuspendedOrderKind;
	SuspendedOrderKind = ENomadsOrderKind::None;
	if (bSuspendedWasWaiting && IsTired() && Stamina < MaxStamina * GetRestTargetFraction(Kind))
	{
		QueuedOrderKind = Kind; // it was resting for this order: the rest comes first, also above 5 % (MS3 T1)
		UpdateStateLabel();
		return;
	}
	ResumeOrder(Kind);
}

bool ANomadsUnit::MaySearchForRescue() const
{
	return GetSearch() && GetWorld() && GetWorld()->GetTimeSeconds() >= RescueSearchRetryTime;
}

void ANomadsUnit::NoteRescueSearchFailed()
{
	if (GetWorld())
	{
		RescueSearchRetryTime = GetWorld()->GetTimeSeconds() + UNomadsCampSettings::Get(this)->SearchRetrySeconds;
	}
}

void ANomadsUnit::DelayRescue()
{
	if (const UWorld* World = GetWorld())
	{
		RescueRetryTime = World->GetTimeSeconds() + (Survival ? Survival->GetRetryCooldown() : 5.0f);
	}
}

// ---------------------------------------------------------------------------
// Night light (MS1 T5)
// Which light counts is the sky actor's answer (ANomadsTimeWeather): campfires today.
// ---------------------------------------------------------------------------

ANomadsTimeWeather* ANomadsUnit::GetTimeWeather() const
{
	if (!TimeWeather.IsValid() && GetWorld())
	{
		const TActorIterator<ANomadsTimeWeather> It(GetWorld());
		TimeWeather = It ? *It : nullptr;
	}
	return TimeWeather.Get();
}

bool ANomadsUnit::MustStayInLight() const
{
	// Only a nomad acting on its own: an order (running or waiting for a rest) beats the night.
	if (IsDown() || GetActiveOrder() != ENomadsOrderKind::None || QueuedOrderKind != ENomadsOrderKind::None)
	{
		return false;
	}
	const ANomadsTimeWeather* Sky = GetTimeWeather();
	FVector Light;
	float Radius = 0.0f;
	return Sky && Sky->IsDark() && Sky->FindNearestLight(GetActorLocation(), Light, Radius);
}

bool ANomadsUnit::ShouldGoToLight() const
{
	// Cheap checks first: this runs every tick for every nomad (the tree's "Should Go To Light").
	// A rest that began exhausted runs to its end before the walk to the light (MS3 T1: its length stays the same).
	if (bExhausted || bLeaving || (bRestFromExhaustion && UnitState == NomadsTags::Unit_State_Resting) || bGoingToLight || !GetWorld() || GetWorld()->GetTimeSeconds() < LightRetryTime
		|| UnitState == NomadsTags::Unit_State_Consuming || UnitState == NomadsTags::Unit_State_Rescuing
		// An urgent search may leave the light. Interrupting it here restarts its walk and timeout every retry.
		|| (UnitState == NomadsTags::Unit_State_Searching && Survival && Survival->IsUrgent())
		|| IsAtFire() || !MustStayInLight())
	{
		return false;
	}
	// Working: only the target decides. A job in the dark is left at once (also from inside the light),
	// and standing just past the edge at a lit one is fine, else the nomad swings back and forth there.
	if (UnitState == NomadsTags::Unit_State_Gathering && HasGatherTarget())
	{
		return !CanDoGatherJob();
	}
	if (UnitState == NomadsTags::Unit_State_Delivering)
	{
		const AActor* Target = ChooseDropOffTarget();
		return !(Target && IsTargetLit(Target));
	}
	return !GetTimeWeather()->IsLit(GetActorLocation());
}

bool ANomadsUnit::IsTargetLit(const AActor* Target) const
{
	const ANomadsTimeWeather* Sky = GetTimeWeather();
	FVector Light;
	float Radius = 0.0f;
	if (!Target || !Sky || !Sky->FindNearestLight(Target->GetActorLocation(), Light, Radius))
	{
		return true; // no light on the map: the night changes nothing
	}
	// The part of the target nearest to the light, so a big lake is lit where its shore is.
	FVector Point = Target->GetActorLocation();
	if (const ANomadsResource* Resource = Cast<ANomadsResource>(Target))
	{
		Point = Resource->GetClosestPointTo(Light);
	}
	else if (const ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Target))
	{
		Point += (Light - Point).GetClampedToMaxSize2D(Patch->GetRadius());
	}
	return Sky->IsLit(Point);
}

bool ANomadsUnit::CanDoGatherJob() const
{
	if (!HasGatherTarget() || !MayChooseTarget(GatherTarget.Get())) // a job outside the zone needs an order (MS4 T6)
	{
		return false;
	}
	if (!MustStayInLight())
	{
		return true;
	}
	// A full bag means the next step is the stockpile (or a site that needs it), so that is what has to be lit.
	if (IsCarryFull())
	{
		const AActor* Target = ChooseDropOffTarget();
		return Target && IsTargetLit(Target);
	}
	return IsTargetLit(GatherTarget.Get());
}

bool ANomadsUnit::FindLightToGoTo(FVector& OutLocation, float& OutRadius) const
{
	const ANomadsTimeWeather* Sky = GetTimeWeather();
	return Sky && Sky->FindNearestLight(GetActorLocation(), OutLocation, OutRadius);
}

void ANomadsUnit::BeginLightWalk()
{
	bGoingToLight = true;
}

void ANomadsUnit::EndLightWalk()
{
	if (!bGoingToLight)
	{
		return;
	}
	bGoingToLight = false;
	// Still in the dark (no way there, or interrupted): wait a moment before trying again, else it retries every tick.
	const ANomadsTimeWeather* Sky = GetTimeWeather();
	if (Sky && !Sky->IsLit(GetActorLocation()) && GetWorld())
	{
		LightRetryTime = GetWorld()->GetTimeSeconds() + (Survival ? Survival->GetRetryCooldown() : 5.0f);
	}
}

// ---------------------------------------------------------------------------
// Boredom and personal space (MS1 T6)
// Every nomad has two hidden factors (BeginPlay): how fast it gets bored, and how much room it likes.
// ---------------------------------------------------------------------------

namespace
{
	/** A setting at 0 is never and at 1 always, whatever the nomad's factor is; in between the factor scales it. */
	float PersonalChance(float Setting, float Factor)
	{
		if (Setting <= 0.0f)
		{
			return 0.0f;
		}
		return Setting >= 1.0f ? 1.0f : FMath::Clamp(Setting * Factor, 0.0f, 1.0f);
	}
}

void ANomadsUnit::RollBoredom()
{
	// One hidden roll per job: not bored, or bored after a random number of units, before the bag is full.
	UnitsUntilBored = 0;
	bBoredDelivers = false;
	ActionBoredIn = -1.0f; // a work site's timer of an earlier job must not drop this one
	const ANomadsResource* Resource = GatherTarget.Get();
	if (!HasGatherTarget() || ((bGatherJobOrdered || SiteJob.IsValid()) && IsBoredPause()))
	{
		return; // no job, or ordered while bored: that order is carried out (MS3 T2)
	}
	if (Resource->IsWorkSite())
	{
		RollActionBoredom(NomadsTags::Unit_State_Gathering, bGatherJobOrdered ? ENomadsOrderKind::Gather : ENomadsOrderKind::None, OtherBoredSeconds);
		return;
	}
	const int32 Remaining = FMath::Min(CarryCapacity - GetCarriedTotal(), Resource->GetAmount());
	if (Remaining < 2)
	{
		return; // nothing left to quit early
	}
	const float WanderOff = PersonalChance(WanderOffChance, BoredomFactor);
	const float DeliverPart = PersonalChance(DeliverPartChance, BoredomFactor);
	const float Roll = FMath::FRand(); // can be exactly 1, so a full chance must not depend on it
	if (WanderOff + DeliverPart < 1.0f && Roll >= WanderOff + DeliverPart)
	{
		return;
	}
	bBoredDelivers = Roll >= WanderOff;
	UnitsUntilBored = FMath::RandRange(1, Remaining - 1);
}

bool ANomadsUnit::GetsBoredNow()
{
	if (UnitsUntilBored <= 0 || --UnitsUntilBored > 0)
	{
		return false;
	}
	const ANomadsResource* Resource = GatherTarget.Get();
	if (!Resource || !GetWorld())
	{
		return false;
	}
	const ENomadsResourceType Type = Resource->GetResourceType();
	ENomadsActionSource Source;
	ENomadsActionKind Kind;
	GetActionTags(Source, Kind);
	if (Kind == ENomadsActionKind::Survival)
	{
		return false; // it needs this one right now: never dropped
	}
	bBoredDelivery = bBoredDelivers && GetCarriedTotal() > 0; // "Unit: Is Carry Full" passes, so the part load goes to a stockpile
	BoredUntil = GetWorld()->GetTimeSeconds() + BoredPauseSeconds;
	AddLogEntry(FString::Printf(TEXT("Got bored of gathering %s: %s%s"), *ANomadsResource::GetResourceTypeName(Type),
		bBoredDelivery ? *FString::Printf(TEXT("delivering %s"), *UnitBagSummary(this)) : TEXT("wandering off"),
		bGatherJobOrdered ? TEXT(" (dropped your order)") : SiteJob.IsValid() ? TEXT(" (left the building to the others)") : TEXT("")));
	LeaveSite();
	ClearGatherTarget();
	bGatherJobOrdered = false;
	return true;
}

void ANomadsUnit::GetActionTags(ENomadsActionSource& OutSource, ENomadsActionKind& OutKind) const
{
	// Who: ordered only while it does the very thing asked for. A meal, rest or delivery on the way there is its own.
	const ENomadsOrderKind Order = GetActiveOrder();
	// (StateForOrder has no gather entry on purpose: a gather job outlives its state, see SetUnitState.)
	const FGameplayTag OrderedState = Order == ENomadsOrderKind::Gather || (Order == ENomadsOrderKind::Build && IsGatheringForSite())
		? FGameplayTag(NomadsTags::Unit_State_Gathering) : StateForOrder(Order);
	OutSource = Order != ENomadsOrderKind::None && UnitState == OrderedState
		? ENomadsActionSource::Ordered : ENomadsActionSource::Autonomous;
	const bool bMovingWithTribe = bLeaving && UnitState == NomadsTags::Unit_State_Leaving;
	if (bMovingWithTribe)
	{
		OutSource = ENomadsActionSource::Ordered;
	}

	// Why: a need first (from ActThreshold), then an order, else it is free time.
	auto Needs = [this](ENomadsResourceType Type) { return Survival && Survival->IsNeedy(Type); };
	bool bSurvival = bGoingToLight || IsDown() || UnitState == NomadsTags::Unit_State_Resting || UnitState == NomadsTags::Unit_State_Sleeping
		|| UnitState == NomadsTags::Unit_State_Consuming || UnitState == NomadsTags::Unit_State_Rescuing;
	if (UnitState == NomadsTags::Unit_State_Gathering)
	{
		bSurvival |= HasGatherTarget() && !GatherTarget->IsWorkSite() && Needs(GatherTarget->GetResourceType());
	}
	else if (UnitState == NomadsTags::Unit_State_Delivering)
	{
		// An ordered delivery while needy ends in a meal at that stockpile (MS1 T3).
		bSurvival |= Order == ENomadsOrderKind::Deliver && (Needs(ENomadsResourceType::Water) || Needs(ENomadsResourceType::Plants));
	}
	else if (UnitState == NomadsTags::Unit_State_Meeting)
	{
		// Meeting someone who can give what it needs.
		const ANomadsUnit* Other = MeetTarget.Get();
		const UNomadsSurvivalComponent* Theirs = Other ? Other->GetSurvival() : nullptr;
		for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
		{
			bSurvival |= Theirs && Needs(Type) && Theirs->CanSpare(Type);
		}
	}
	const bool bForOrder = bMovingWithTribe || Order != ENomadsOrderKind::None || QueuedOrderKind != ENomadsOrderKind::None;
	OutKind = bSurvival ? ENomadsActionKind::Survival : bForOrder ? ENomadsActionKind::Forced : ENomadsActionKind::Enrichment;
}

ENomadsActionSource ANomadsUnit::GetActionSource() const
{
	ENomadsActionSource Source;
	ENomadsActionKind Kind;
	GetActionTags(Source, Kind);
	return Source;
}

ENomadsActionKind ANomadsUnit::GetActionKind() const
{
	ENomadsActionSource Source;
	ENomadsActionKind Kind;
	GetActionTags(Source, Kind);
	return Kind;
}

void ANomadsUnit::RollActionBoredom(FGameplayTag State, ENomadsOrderKind Order, float ExpectedSeconds)
{
	ActionBoredState = State;
	ActionBoredOrder = Order;
	const float Chance = Order != ENomadsOrderKind::None && IsBoredPause() ? 0.0f : PersonalChance(OtherBoredChance, BoredomFactor);
	ActionBoredIn = Chance >= 1.0f || FMath::FRand() < Chance
		? ExpectedSeconds * FMath::FRandRange(0.1f, 0.9f) : -1.0f;
}

bool ANomadsUnit::GetsBoredOfAction(float DeltaSeconds)
{
	// Only the action that was rolled for: the time does not run during a rest or a meal in between.
	if (ActionBoredIn < 0.0f || UnitState != ActionBoredState || GetActiveOrder() != ActionBoredOrder)
	{
		return false;
	}
	ActionBoredIn -= DeltaSeconds;
	if (ActionBoredIn > 0.0f)
	{
		return false;
	}
	ActionBoredIn = -1.0f;
	ENomadsActionSource Source;
	ENomadsActionKind Kind;
	GetActionTags(Source, Kind);
	if (Kind == ENomadsActionKind::Survival || !GetWorld())
	{
		return false;
	}

	FString What = TEXT("walking there");
	if (UnitState == NomadsTags::Unit_State_Delivering)
	{
		What = TEXT("delivering");
	}
	else if (UnitState == NomadsTags::Unit_State_Meeting && MeetTarget.IsValid())
	{
		What = TEXT("going to ") + MeetTarget->GetNomadName().ToString();
	}
	else if (UnitState == NomadsTags::Unit_State_Watching && WatchTarget.IsValid())
	{
		What = TEXT("watching ") + WatchTarget->GetNomadName().ToString();
	}
	else if (UnitState == NomadsTags::Unit_State_Gathering && HasGatherTarget())
	{
		What = TEXT("working at the ") + ANomadsResource::GetResourceTypeName(GatherTarget->GetResourceType());
	}
	else if (UnitState == NomadsTags::Unit_State_Building)
	{
		What = FString(TEXT("building the ")) + GetSiteName(SiteJob.Get());
	}
	BoredUntil = GetWorld()->GetTimeSeconds() + BoredPauseSeconds;
	// The dropped action's line must not end in "took ...". Gathering, delivering and meeting keep theirs open: the state
	// change turns "Heading to ..." into what happened.
	if (ActivityLog && UnitState != NomadsTags::Unit_State_Gathering && UnitState != NomadsTags::Unit_State_Delivering
		&& UnitState != NomadsTags::Unit_State_Meeting)
	{
		ActivityLog->CloseLine(UnitState);
	}
	AddLogEntry(FString::Printf(TEXT("Got bored of %s: wandering off%s"), *What,
		ActionBoredOrder == ENomadsOrderKind::Build ? TEXT(" (left it to the others)")
		: ActionBoredOrder != ENomadsOrderKind::None ? TEXT(" (dropped your order)") : TEXT("")));

	// Drop it. The bag stays as it is; a kept gather job goes too, else it would walk straight back to work.
	if (ActionBoredOrder != ENomadsOrderKind::None)
	{
		ActiveOrderKind = ENomadsOrderKind::None;
	}
	LeaveSite();
	if (UnitState == NomadsTags::Unit_State_Gathering || UnitState == NomadsTags::Unit_State_Delivering)
	{
		ClearGatherTarget();
		bGatherJobOrdered = false;
	}
	ClearMeetTarget();
	ClearDeliveryOrder();
	return true;
}

bool ANomadsUnit::IsBoredPause() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < FMath::Abs(BoredUntil);
}

ANomadsUnit* ANomadsUnit::PickRestCompanion(FVector& OutSpot) const
{
	UWorld* World = GetWorld();
	const UNavigationSystemV1* NavSys = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	const ANomadsDiscovery* Fog = ANomadsDiscovery::Get(this);
	if (!NavSys || RestNearChance <= 0.0f)
	{
		return nullptr;
	}
	// In sight, and close enough to get there on the stamina it has left (else it would sit down halfway).
	const FVector Here = GetActorLocation();
	double Range = Fog ? Fog->GetVisionRadius(this) : ResourceSightRadius;
	if (StaminaDrainPerSecond > 0.0f)
	{
		Range = FMath::Min(Range, 0.9 * WalkSpeed * Stamina / StaminaDrainPerSecond);
	}
	ANomadsUnit* Best = nullptr;
	double BestScore = TNumericLimits<double>::Max();
	for (TActorIterator<ANomadsUnit> It(World); It; ++It)
	{
		const double Distance = FVector::Dist2D(Here, It->GetActorLocation());
		// Someone already sitting comes first, however far in sight (MS3 T15), then the nearest; walkers last.
		const double Score = Distance + (It->IsSittingToRest() ? -1.0e6 : It->GetVelocity().Size2D() > 10.0 ? 1.0e6 : 0.0);
		if (*It != this && !It->IsDown() && Distance <= Range && Score < BestScore)
		{
			BestScore = Score;
			Best = *It;
		}
	}
	if (!Best || (RestNearChance < 1.0f && FMath::FRand() >= RestNearChance))
	{
		return nullptr;
	}
	// Places around them, the one on this nomad's own side first. Not on top of anyone, at night only lit ones.
	const ANomadsTimeWeather* Sky = MustStayInLight() ? GetTimeWeather() : nullptr;
	const UNomadsCampsite* Zone = MustStayInZone() ? UNomadsCampsite::Get(this) : nullptr;
	const FVector Centre = Best->GetActorLocation();
	const float Radius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const double FirstAngle = FMath::Atan2(Here.Y - Centre.Y, Here.X - Centre.X);
	for (int32 Try = 0; Try < 8; ++Try)
	{
		const double Angle = FirstAngle + (Try % 2 ? 1.0 : -1.0) * ((Try + 1) / 2) * UE_DOUBLE_PI / 4.0; // 0, 45, -45, 90...
		FVector Spot = Centre + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * RestNearDistance;
		Spot.Z -= GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		FNavLocation NavPoint;
		if (!NavSys->ProjectPointToNavigation(Spot, NavPoint, FVector(30.0, 30.0, 100.0)) || (Sky && !Sky->IsLit(NavPoint.Location))
			|| (Zone && !Zone->IsInside(NavPoint.Location)))
		{
			continue;
		}
		bool bFree = true;
		for (TActorIterator<ANomadsUnit> It(World); It && bFree; ++It)
		{
			bFree = *It == this || *It == Best || FVector::Dist2D(It->GetActorLocation(), NavPoint.Location) >= 2.5 * Radius;
		}
		if (bFree)
		{
			OutSpot = NavPoint.Location;
			return Best;
		}
	}
	return nullptr;
}

bool ANomadsUnit::PickSpaceSpot(FVector& OutSpot)
{
	UWorld* World = GetWorld();
	const UNavigationSystemV1* NavSys = World ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(World) : nullptr;
	if (!NavSys)
	{
		return false;
	}
	auto NearestNeighbour = [this, World](const FVector& Spot)
	{
		double Best = TNumericLimits<double>::Max();
		for (TActorIterator<ANomadsUnit> It(World); It; ++It)
		{
			if (*It != this && !It->IsDead())
			{
				Best = FMath::Min(Best, FVector::Dist2D(Spot, It->GetActorLocation()));
			}
		}
		return Best;
	};
	const FVector Here = GetActorLocation();
	double Best = NearestNeighbour(Here);
	if (Best > SpaceMinDistance || FMath::FRand() >= PersonalChance(SpaceBeforeRestChance, SpaceFactor))
	{
		return false;
	}
	const ANomadsTimeWeather* Sky = MustStayInLight() ? GetTimeWeather() : nullptr; // at night: lit spots only
	const UNomadsCampsite* Zone = MustStayInZone() ? UNomadsCampsite::Get(this) : nullptr;
	const float MaxDistance = FMath::Max(SpaceMaxDistance, SpaceMinDistance);
	bool bFound = false;
	for (int32 Try = 0; Try < 12; ++Try)
	{
		FNavLocation Candidate;
		if (!NavSys->GetRandomReachablePointInRadius(Here, MaxDistance, Candidate)
			|| FVector::Dist2D(Here, Candidate.Location) < SpaceMinDistance
			|| (Sky && !Sky->IsLit(Candidate.Location))
			|| (Zone && !Zone->IsInside(Candidate.Location)))
		{
			continue;
		}
		const double Gap = NearestNeighbour(Candidate.Location);
		if (Gap > Best)
		{
			Best = Gap;
			OutSpot = Candidate.Location;
			bFound = true;
		}
	}
	return bFound;
}

// ---------------------------------------------------------------------------
// Each nomad's own pace (MS3 T5)
// ---------------------------------------------------------------------------

float ANomadsUnit::GetRate(ENomadsRate Rate) const
{
	// The ONE place: traits, knowledge and personality multiply in here later.
	return Rate < ENomadsRate::Count ? Rates[static_cast<int32>(Rate)] : 1.0f;
}

void ANomadsUnit::RollPace(float Variation)
{
	const float Spread = FMath::Clamp(Variation, 0.0f, 0.9f);
	for (float& Rate : Rates)
	{
		Rate = 1.0f + FMath::FRandRange(-Spread, Spread);
	}
	bExhausted = false;
	Stamina = MaxStamina * (Spread > 0.0f ? FMath::FRandRange(FMath::Min(Pace.StartStaminaMin, 1.0f), 1.0f) : 1.0f);
	if (Status)
	{
		for (const ENomadsStatusEffect Need : { ENomadsStatusEffect::Hungry, ENomadsStatusEffect::Thirsty })
		{
			Status->SetAmount(Need, Spread > 0.0f ? FMath::FRandRange(0.0f, Pace.StartNeedMax) : 0.0f);
		}
	}
	UpdateHaulSpeed();
	UpdateStateLabel();
}

void ANomadsUnit::SetPaceVariation(float Variation)
{
	if (!bDead)
	{
		RollPace(Variation);
	}
}

// ---------------------------------------------------------------------------
// Moving the tribe (MS3 T22, Notes/world-maps.md). bLeaving is the lasting order: meals, rests from 0 %, rescues and
// single player orders come first, then the state "Leaving" (task "Unit: Leave") takes over again.
// ---------------------------------------------------------------------------

void ANomadsUnit::BeginJourney()
{
	if (!UNomadsJourneySubsystem::Get(this) || IsDead())
	{
		return;
	}
	bLeaving = true;
	bPacked = false;
	PackedAt.Reset();
	LeaveSite();
	if (IsDown())
	{
		return; // it goes by itself once it is up again
	}
	ReleaseHold();
	// The move replaces jobs and earlier orders. A rescue is finished first.
	ClearGatherTarget();
	ClearMeetTarget();
	ClearWatchTarget();
	ClearDeliveryOrder();
	if (ActiveOrderKind != ENomadsOrderKind::Rescue)
	{
		ActiveOrderKind = ENomadsOrderKind::None;
	}
	if (QueuedOrderKind != ENomadsOrderKind::Rescue)
	{
		QueuedOrderKind = ENomadsOrderKind::None;
	}
	SuspendedOrderKind = ENomadsOrderKind::None;
	AddLogEntry(TEXT("Ordered: move with the tribe"));
}

bool ANomadsUnit::IsReadyToLeave() const
{
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	return Journey && bLeaving && bPacked && !IsDown() && UnitState == NomadsTags::Unit_State_Leaving && Journey->IsAtLeaveEdge(this);
}

bool ANomadsUnit::IsWalkingToLeave() const
{
	return bLeaving && bPacked && !IsDown() && UnitState == NomadsTags::Unit_State_Leaving && !IsReadyToLeave();
}

void ANomadsUnit::EndJourney(bool bArrived)
{
	bLeaving = false;
	bPacked = false;
	PackedAt.Reset();
	if (!bArrived)
	{
		return; // cancelled: the task ends by itself, a meal, rescue or single order under way goes on
	}
	LeaveSite();
	SiteRetryTime = 0.0f;
	ClearGatherTarget();
	ClearMeetTarget();
	ClearWatchTarget();
	ClearDeliveryOrder();
	ActiveOrderKind = QueuedOrderKind = SuspendedOrderKind = ENomadsOrderKind::None;
	bRestFromExhaustion = false;
	StopMove();
}

bool ANomadsUnit::ShouldLeave() const
{
	// Every tick for every nomad (the tree's "Should Leave"). False while already leaving, else the state would restart.
	if (!bLeaving || IsDown() || bHeldStill || bExhausted || QueuedOrderKind != ENomadsOrderKind::None
		|| GetActiveOrder() != ENomadsOrderKind::None)
	{
		return false;
	}
	return UnitState != NomadsTags::Unit_State_Leaving && UnitState != NomadsTags::Unit_State_Consuming
		&& UnitState != NomadsTags::Unit_State_Rescuing
		&& !(UnitState == NomadsTags::Unit_State_Resting && bRestFromExhaustion); // a rest from 0 % runs to its end
}
