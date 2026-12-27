#include "NomadsSurvivalComponent.h"
#include "Campsite/NomadsCampsite.h"
#include "Memory/NomadsMemoryComponent.h"
#include "nomads_v1.h"
#include "NomadsUnit.h"
#include "NomadsResourcePatch.h"
#include "Status/NomadsStatusComponent.h"
#include "Log/NomadsActivityLogComponent.h"
#include "NomadsGameplayTags.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
	/** Water quenches Thirsty, Plants satisfy Hungry. */
	ENomadsStatusEffect EffectFor(ENomadsResourceType Type)
	{
		return Type == ENomadsResourceType::Water ? ENomadsStatusEffect::Thirsty : ENomadsStatusEffect::Hungry;
	}
}

UNomadsSurvivalComponent::UNomadsSurvivalComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

ANomadsUnit* UNomadsSurvivalComponent::GetUnit() const
{
	return Cast<ANomadsUnit>(GetOwner());
}

void UNomadsSurvivalComponent::LogEvent(const FString& Text) const
{
	if (const ANomadsUnit* Unit = GetUnit())
	{
		if (UNomadsActivityLogComponent* Log = Unit->GetActivityLog())
		{
			Log->AddEntry(Text);
		}
	}
}

void UNomadsSurvivalComponent::BeginPlay()
{
	Super::BeginPlay();
	// Start the first look-around at a random moment, so 12 nomads don't all scan in the same frame.
	GiveCheckTimer = FMath::FRandRange(0.0f, GiveCheckInterval);
}

// ---------------------------------------------------------------------------
// Needs and supply
// ---------------------------------------------------------------------------

float UNomadsSurvivalComponent::GetNeedAmount(ENomadsResourceType Type) const
{
	const ANomadsUnit* Unit = GetUnit();
	if (!IsSupplyType(Type) || !Unit || !Unit->GetStatus())
	{
		return 0.0f;
	}
	return Unit->GetStatus()->GetAmount(EffectFor(Type));
}

int32 UNomadsSurvivalComponent::GetSupply(ENomadsResourceType Type) const
{
	const int32* Held = Supplies.Find(Type);
	return Held ? *Held : 0;
}

int32 UNomadsSurvivalComponent::GetSupplyTotal() const
{
	int32 Total = 0;
	for (const TPair<ENomadsResourceType, int32>& Entry : Supplies)
	{
		Total += Entry.Value;
	}
	return Total;
}

int32 UNomadsSurvivalComponent::AddSupply(ENomadsResourceType Type, int32 Count)
{
	if (!IsSupplyType(Type) || Count <= 0)
	{
		return 0;
	}
	int32& Held = Supplies.FindOrAdd(Type);
	const int32 Added = FMath::Clamp(MaxSupplyPerType - Held, 0, Count);
	if (Added > 0)
	{
		Held += Added;
		OnDisplayChanged.Broadcast();
	}
	return Added;
}

FString UNomadsSurvivalComponent::GetSupplyText() const
{
	FString Text;
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		const int32 Held = GetSupply(Type);
		if (Held > 0)
		{
			Text += FString::Printf(TEXT("%s%s %d/%d"), Text.IsEmpty() ? TEXT("") : TEXT("\n"),
				*ANomadsResource::GetResourceTypeName(Type), Held, MaxSupplyPerType);
		}
	}
	return Text;
}

FString UNomadsSurvivalComponent::GetActivityText() const
{
	if (const ANomadsUnit* Target = GiveTarget.Get())
	{
		return FString::Printf(TEXT("giving %s to %s"), *ANomadsResource::GetResourceTypeName(GiveType), *Target->GetNomadName().ToString());
	}
	if (!ActivityText.IsEmpty() && IsUrgent())
	{
		return ActivityText + TEXT(" (urgent)");
	}
	return ActivityText;
}

void UNomadsSurvivalComponent::SetActivity(const FString& Text)
{
	if (ActivityText != Text)
	{
		ActivityText = Text;
		OnDisplayChanged.Broadcast();
	}
}

void UNomadsSurvivalComponent::ApplyRestore(ENomadsResourceType Type)
{
	const ANomadsUnit* Unit = GetUnit();
	if (IsSupplyType(Type) && Unit && Unit->GetStatus())
	{
		Unit->GetStatus()->AddAmount(EffectFor(Type), -RestorePerUnit);
	}
}

bool UNomadsSurvivalComponent::ConsumeFromSupply(ENomadsResourceType Type)
{
	int32* Held = Supplies.Find(Type);
	if (!Held || *Held <= 0)
	{
		return false;
	}
	--(*Held);
	ApplyRestore(Type);
	OnDisplayChanged.Broadcast();
	return true;
}

bool UNomadsSurvivalComponent::IsNeedy(ENomadsResourceType Type) const
{
	const ANomadsUnit* Unit = GetUnit();
	return !(Unit && Unit->IsDown()) && IsSupplyType(Type) && GetNeedAmount(Type) >= ActThreshold;
}

bool UNomadsSurvivalComponent::CanSpare(ENomadsResourceType Type) const
{
	// Not while helpless, and not while the unit it holds is meant for a collapsed nomad.
	const ANomadsUnit* Unit = GetUnit();
	if (Unit && (Unit->IsDown() || Unit->GetUnitState() == NomadsTags::Unit_State_Rescuing))
	{
		return false;
	}
	const int32 Held = GetSupply(Type);
	return Held >= 2 || (Held == 1 && !IsNeedy(Type));
}

ANomadsResourcePatch* UNomadsSurvivalComponent::TakeOrderedPatch(bool& bOutAfterDelivery)
{
	bOutAfterDelivery = bOrderedAfterDelivery;
	bOrderedAfterDelivery = false;
	ANomadsResourcePatch* Patch = OrderedPatch.Get();
	OrderedPatch = nullptr;
	return Patch;
}

void UNomadsSurvivalComponent::StartCooldown()
{
	if (const UWorld* World = GetWorld())
	{
		CooldownUntil = World->GetTimeSeconds() + RetryCooldown;
	}
}

bool UNomadsSurvivalComponent::IsOnCooldown() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < CooldownUntil;
}

// ---------------------------------------------------------------------------
// Collapse and rescue (MS1 T4)
// ---------------------------------------------------------------------------

bool UNomadsSurvivalComponent::IsAtCollapse() const
{
	return GetNeedAmount(ENomadsResourceType::Water) >= CollapseThreshold || GetNeedAmount(ENomadsResourceType::Plants) >= CollapseThreshold;
}

bool UNomadsSurvivalComponent::FindRescueSupply(const ANomadsUnit* Target, ENomadsResourceType& OutType, ANomadsResourcePatch*& OutPatch,
	ANomadsResource** OutResource, float* OutDistance,
	const ENomadsResourceType* OnlyType) const
{
	OutPatch = nullptr;
	if (OutResource)
	{
		*OutResource = nullptr;
	}
	const ANomadsUnit* Unit = GetUnit();
	const UNomadsSurvivalComponent* Other = IsValid(Target) ? Target->GetSurvival() : nullptr;
	if (!Unit || !Other)
	{
		return false;
	}
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		if (Other->GetNeedAmount(Type) < Other->CollapseThreshold || (OnlyType && *OnlyType != Type))
		{
			continue;
		}
		const FVector Here = Unit->GetActorLocation();
		const FVector There = Target->GetActorLocation();
		// Own supply or bag (its last unit too: a life comes first).
		if (GetSupply(Type) > 0 || Unit->GetCarriedAmount(Type) > 0)
		{
			if (OutDistance)
			{
				*OutDistance = FVector::Dist2D(Here, There);
			}
			OutType = Type;
			return true;
		}
		// Else the shortest way past a stockpile, or past a plant / water to grab one unit from (MS3 T3).
		double BestWay = TNumericLimits<double>::Max();
		ANomadsResource* Grab = nullptr;
		constexpr double FailedPenalty = 1.0e7; // cm: a source someone couldn't reach loses against any other
		constexpr double OutsidePenalty = 1.0e6; // cm: outside the zone only with no help inside (MS4 T6)
		const UNomadsCampsite* Zone = UNomadsCampsite::Get(this);
		for (TActorIterator<ANomadsResourcePatch> It(GetWorld()); It; ++It)
		{
			const double Way = FVector::Dist2D(Here, It->GetActorLocation()) + FVector::Dist2D(It->GetActorLocation(), There)
				+ (Target->HasRescueSourceFailed(*It) ? FailedPenalty : 0.0)
				+ (Zone && !Zone->IsActorInside(*It) ? OutsidePenalty : 0.0);
			if (It->GetStoredAmount(Type) > 0 && Way < BestWay)
			{
				BestWay = Way;
				OutPatch = *It;
			}
		}
		if (OutResource)
		{
			for (TActorIterator<ANomadsResource> It(GetWorld()); It; ++It)
			{
				if (!IsValid(*It) || It->GetResourceType() != Type || It->IsDepleted() || It->IsWorkSite()
					|| !Unit->GetMemory()->Remembers(*It))
				{
					continue;
				}
				const FVector Edge = It->GetClosestPointTo(Here);
				const double Way = FVector::Dist2D(Here, Edge) + FVector::Dist2D(Edge, There)
					+ (Target->HasRescueSourceFailed(*It) ? FailedPenalty : 0.0)
					+ (Zone && !Zone->IsActorInside(*It) ? OutsidePenalty : 0.0);
				if (Way < BestWay)
				{
					BestWay = Way;
					Grab = *It;
					OutPatch = nullptr;
				}
			}
			*OutResource = Grab;
		}
		if (OutPatch || Grab)
		{
			if (OutDistance)
			{
				*OutDistance = static_cast<float>(BestWay);
			}
			OutType = Type;
			return true;
		}
	}
	return false;
}

bool UNomadsSurvivalComponent::GiveRescueUnit(ANomadsUnit* Target, ENomadsResourceType Type)
{
	ANomadsUnit* Unit = GetUnit();
	UNomadsSurvivalComponent* Receiver = IsValid(Target) ? Target->GetSurvival() : nullptr;
	if (!Unit || !Receiver || GetSupply(Type) <= 0)
	{
		return false;
	}
	--Supplies.FindOrAdd(Type);
	OnDisplayChanged.Broadcast();
	Receiver->ApplyRestore(Type);
	Target->ResetCollapseTimer();
	const FString TypeName = ANomadsResource::GetResourceTypeName(Type);
	const FString Rescued = FString::Printf(TEXT("Rescued %s with 1 %s"), *Target->GetNomadName().ToString(), *TypeName);
	const FString Saved = FString::Printf(TEXT("Saved by %s (1 %s)"), *Unit->GetNomadName().ToString(), *TypeName);
	if (Receiver->IsAtCollapse())
	{
		Unit->AddLogEntry(Rescued); // the other need still has to be met: a second trip follows
		Target->AddLogEntry(Saved);
	}
	else
	{
		Unit->LogAction(NomadsTags::Unit_State_Rescuing, Rescued, TEXT(" after"));
		Target->LogAction(NomadsTags::Unit_State_Collapsed, Saved, TEXT(": back on its feet after"), true);
	}
	return true;
}

// ---------------------------------------------------------------------------
// Choosing
// ---------------------------------------------------------------------------

ANomadsResourcePatch* UNomadsSurvivalComponent::FindStockpileWith(ENomadsResourceType Type, float Radius, float& OutGap, bool bLitOnly, bool bZoneOnly) const
{
	const ANomadsUnit* Unit = GetUnit();
	ANomadsResourcePatch* Best = nullptr;
	float BestGap = Radius;
	for (TActorIterator<ANomadsResourcePatch> It(GetWorld()); It; ++It)
	{
		if (It->GetStoredAmount(Type) <= 0 || (bLitOnly && !Unit->IsTargetLit(*It))
			|| (bZoneOnly && !UNomadsCampsite::Get(this)->IsActorInside(*It)))
		{
			continue;
		}
		// Measure to the patch's edge, so a big patch counts as near when you stand beside it.
		const float Edge = FMath::Max(0.0f, FVector::Dist2D(Unit->GetActorLocation(), It->GetActorLocation()) - It->GetRadius());
		if (Edge <= BestGap)
		{
			BestGap = Edge;
			Best = *It;
		}
	}
	OutGap = BestGap;
	return Best;
}

ANomadsResource* UNomadsSurvivalComponent::FindResourceWith(ENomadsResourceType Type, float Radius, float& OutGap, bool bLitOnly, bool bZoneOnly) const
{
	const FVector Here = GetUnit()->GetActorLocation();
	ANomadsResource* Best = nullptr;
	float BestGap = Radius;
	// Fine for dozens of resources (only runs while a need is at or above its threshold).
	for (TActorIterator<ANomadsResource> It(GetWorld()); It; ++It)
	{
		// Work sites (points of interest) give nothing, so they never feed anyone.
		if (!IsValid(*It) || It->GetResourceType() != Type || It->IsDepleted() || It->IsWorkSite()
			|| !GetUnit()->GetMemory()->Remembers(*It) // never straight to something undiscovered (MS4 T16)
			|| (bLitOnly && !GetUnit()->IsTargetLit(*It))
			|| (bZoneOnly && !UNomadsCampsite::Get(this)->IsActorInside(*It)))
		{
			continue;
		}
		// Cheap early-out by rough size, then measure to the real edge (a lake is near when you stand on its shore).
		if (FVector::Dist2D(Here, It->GetActorLocation()) - It->GetFootprintRadius() > BestGap)
		{
			continue;
		}
		const float Gap = FVector::Dist2D(Here, It->GetClosestPointTo(Here));
		if (Gap <= BestGap)
		{
			BestGap = Gap;
			Best = *It;
		}
	}
	OutGap = BestGap;
	return Best;
}

ANomadsUnit* UNomadsSurvivalComponent::FindCarrierFor(ENomadsResourceType Type) const
{
	const ANomadsUnit* Unit = GetUnit();
	ANomadsUnit* Best = nullptr;
	float BestDistSq = FMath::Square(HelpRadius);
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		const UNomadsSurvivalComponent* Other = It->GetSurvival();
		if (*It == Unit || !Other || !Other->CanSpare(Type) || Other->GiveTarget.IsValid())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared2D(Unit->GetActorLocation(), It->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = *It;
		}
	}
	return Best;
}

bool UNomadsSurvivalComponent::HasKnownSource(ENomadsResourceType Type) const
{
	float Gap = 0.0f;
	return GetSupply(Type) > 0 || FindStockpileWith(Type, StockpileSeekRadius, Gap)
		|| FindResourceWith(Type, ResourceSeekRadius, Gap) || FindCarrierFor(Type);
}

bool UNomadsSurvivalComponent::ChooseSourceFor(ENomadsResourceType Type, ENomadsSurvivalSource& OutSource, ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier,
	ANomadsResource*& OutResource) const
{
	OutPatch = nullptr;
	OutCarrier = nullptr;
	OutResource = nullptr;
	// Source order (user, 2026-12-20; resources added in batch 2): own supply, then the nearer of a stockpile or a
	// Water / Plants resource (each within its range), otherwise a nearby carrier.
	if (GetSupply(Type) > 0)
	{
		OutSource = ENomadsSurvivalSource::OwnSupply;
		return true;
	}
	float PatchGap = 0.0f;
	float ResourceGap = 0.0f;
	// At night, on its own: lit sources only (and a carrier close by). With a campsite zone, on its own: sources inside it.
	// Urgently needy, it goes into the dark and out of the zone after all.
	const bool bLitOnly = GetUnit()->MustStayInLight();
	const bool bZoneOnly = GetUnit()->MustStayInZone();
	auto FindPlace = [&](bool bOnlyLit, bool bOnlyZone)
	{
		ANomadsResourcePatch* Patch = FindStockpileWith(Type, StockpileSeekRadius, PatchGap, bOnlyLit, bOnlyZone);
		ANomadsResource* Resource = FindResourceWith(Type, ResourceSeekRadius, ResourceGap, bOnlyLit, bOnlyZone);
		if (Patch && (!Resource || PatchGap <= ResourceGap))
		{
			OutPatch = Patch;
			OutSource = ENomadsSurvivalSource::Stockpile;
			return true;
		}
		if (Resource)
		{
			OutResource = Resource;
			OutSource = ENomadsSurvivalSource::Resource;
			return true;
		}
		return false;
	};
	if (FindPlace(bLitOnly, bZoneOnly))
	{
		return true;
	}
	if (ANomadsUnit* Carrier = FindCarrierFor(Type))
	{
		OutCarrier = Carrier;
		OutSource = ENomadsSurvivalSource::Carrier;
		return true;
	}
	if ((bLitOnly || bZoneOnly) && GetNeedAmount(Type) >= UrgentThreshold && FindPlace(false, false))
	{
		return true;
	}
	OutSource = ENomadsSurvivalSource::None;
	return false;
}

bool UNomadsSurvivalComponent::ChooseAction(ENomadsResourceType& OutType, ENomadsSurvivalSource& OutSource, ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier,
	ANomadsResource*& OutResource, bool bUrgentOnly) const
{
	OutSource = ENomadsSurvivalSource::None;
	OutPatch = nullptr;
	OutCarrier = nullptr;
	OutResource = nullptr;
	if (IsOnCooldown() || !GetUnit())
	{
		return false;
	}

	// The needier of the two first; if it has no source, try the other one.
	ENomadsResourceType Order[2] = { ENomadsResourceType::Water, ENomadsResourceType::Plants };
	if (GetNeedAmount(Order[1]) > GetNeedAmount(Order[0]))
	{
		Swap(Order[0], Order[1]);
	}
	for (const ENomadsResourceType Type : Order)
	{
		const bool bNeedy = bUrgentOnly ? (GetNeedAmount(Type) >= UrgentThreshold) : IsNeedy(Type);
		if (bNeedy && ChooseSourceFor(Type, OutSource, OutPatch, OutCarrier, OutResource))
		{
			OutType = Type;
			return true;
		}
	}
	return false;
}

bool UNomadsSurvivalComponent::IsUrgent() const
{
	return GetNeedAmount(ENomadsResourceType::Water) >= UrgentThreshold || GetNeedAmount(ENomadsResourceType::Plants) >= UrgentThreshold;
}

void UNomadsSurvivalComponent::MoveBagToSupply()
{
	ANomadsUnit* Unit = GetUnit();
	if (!Unit)
	{
		return;
	}
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		const int32 Room = MaxSupplyPerType - GetSupply(Type);
		const int32 InBag = Unit->GetCarriedAmount(Type);
		if (Room <= 0 || InBag <= 0)
		{
			continue;
		}
		// Negative count removes from the bag (AddCarried never recurses back here: only gains call this function).
		const int32 Moved = AddSupply(Type, -Unit->AddCarried(Type, -FMath::Min(Room, InBag)));
		if (Moved > 0)
		{
			LogEvent(FString::Printf(TEXT("Moved %d %s from bag to supply"), Moved, *ANomadsResource::GetResourceTypeName(Type)));
		}
	}
}

void UNomadsSurvivalComponent::NotifyStarted(ENomadsResourceType Type, ENomadsSurvivalSource Source)
{
	const TCHAR* Where = Source == ENomadsSurvivalSource::OwnSupply ? TEXT("using own supply")
		: Source == ENomadsSurvivalSource::Stockpile ? TEXT("heading to the stockpile")
		: Source == ENomadsSurvivalSource::Resource ? (Type == ENomadsResourceType::Water ? TEXT("heading to a Water resource") : TEXT("heading to a Plants resource"))
		: TEXT("asking a carrier");
	// "stopped work" only when a gather job was interrupted (idle / wandering nomads have none).
	const ANomadsUnit* Unit = GetUnit();
	const TCHAR* Urgent = !IsUrgent() ? TEXT("") : (Unit && Unit->HasGatherTarget()) ? TEXT(" (urgent, stopped work)") : TEXT(" (urgent)");
	MealIntro = FString::Printf(TEXT("%s %.0f%%%s"), Type == ENomadsResourceType::Water ? TEXT("Thirsty") : TEXT("Hungry"),
		GetNeedAmount(Type), Urgent);
	UnitsThisMeal = 0;
	if (Unit)
	{
		Unit->LogAction(NomadsTags::Unit_State_Consuming, FString::Printf(TEXT("%s: %s"), *MealIntro, Where), TEXT(" for"));
	}
}

void UNomadsSurvivalComponent::NotifyUsed(ENomadsResourceType Type, ENomadsSurvivalSource Source)
{
	const FString TypeName = ANomadsResource::GetResourceTypeName(Type);
	const FString From = Source == ENomadsSurvivalSource::Stockpile ? FString(TEXT("the stockpile"))
		: Source == ENomadsSurvivalSource::Resource ? FString::Printf(TEXT("a %s resource"), *TypeName)
		: FString(TEXT("own supply"));
	++UnitsThisMeal;
	if (const ANomadsUnit* Unit = GetUnit())
	{
		Unit->LogAction(NomadsTags::Unit_State_Consuming, FString::Printf(TEXT("%s: %s %d %s from %s"), *MealIntro,
			Type == ENomadsResourceType::Water ? TEXT("drank") : TEXT("ate"), UnitsThisMeal, *TypeName, *From), TEXT(" in"));
	}
}

bool UNomadsSurvivalComponent::ChooseOrderedAction(ANomadsResourcePatch* Patch, ENomadsResourceType& OutType) const
{
	if (!IsValid(Patch))
	{
		return false;
	}
	bool bFound = false;
	float BestNeed = 0.0f;
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		const float Need = GetNeedAmount(Type);
		// An order needs some need to satisfy (1 %) and something of that type in the stockpile.
		if (Need >= 1.0f && Patch->GetStoredAmount(Type) > 0 && (!bFound || Need > BestNeed))
		{
			bFound = true;
			BestNeed = Need;
			OutType = Type;
		}
	}
	return bFound;
}

bool UNomadsSurvivalComponent::ChooseMealAfterDelivery(ANomadsResourcePatch* Patch, ENomadsResourceType& OutType, ENomadsSurvivalSource& OutSource,
	ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier, ANomadsResource*& OutResource) const
{
	OutPatch = nullptr;
	OutCarrier = nullptr;
	OutResource = nullptr;
	if (!IsValid(Patch) || !GetUnit())
	{
		return false;
	}
	ENomadsResourceType Order[2] = { ENomadsResourceType::Water, ENomadsResourceType::Plants };
	if (GetNeedAmount(Order[1]) > GetNeedAmount(Order[0]))
	{
		Swap(Order[0], Order[1]);
	}
	for (const ENomadsResourceType Type : Order)
	{
		if (!IsNeedy(Type))
		{
			continue;
		}
		if (Patch->GetStoredAmount(Type) > 0)
		{
			OutType = Type;
			OutSource = ENomadsSurvivalSource::Stockpile;
			OutPatch = Patch;
			return true;
		}
		// Nothing at hand: the nearest plant or water, then back to work (MS2 T3).
		if (ChooseSourceFor(Type, OutSource, OutPatch, OutCarrier, OutResource))
		{
			OutType = Type;
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// Stockpile pick-up
// ---------------------------------------------------------------------------

bool UNomadsSurvivalComponent::ShouldPickUpSupplies_Implementation(ANomadsResourcePatch* Patch, ENomadsResourceType Type) const
{
	// Round 2 (user): nomads always try to fill their supply. Later: only when the area is dangerous, the trip is long, etc.
	return true;
}

void UNomadsSurvivalComponent::TryPickUpSupplies(ANomadsResourcePatch* Patch)
{
	if (!IsValid(Patch))
	{
		return;
	}
	bool bTook = false;
	FVector Pile = FVector::ZeroVector;
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		const int32 Room = MaxSupplyPerType - GetSupply(Type);
		if (Room <= 0 || Patch->GetStoredAmount(Type) <= 0 || !ShouldPickUpSupplies(Patch, Type))
		{
			continue;
		}
		const FVector ThisPile = Patch->GetPileLocation(Type); // read first: the last unit removes the pile
		const int32 Taken = AddSupply(Type, Patch->Withdraw(Type, Room));
		if (Taken > 0 && !bTook)
		{
			bTook = true;
			Pile = ThisPile;
		}
		if (Taken > 0)
		{
			LogEvent(FString::Printf(TEXT("Took %d %s from the stockpile into supply"), Taken, *ANomadsResource::GetResourceTypeName(Type)));
		}
		if (bLogEvents && Taken > 0)
		{
			UE_LOG(LogNomads, Log, TEXT("%s picked up %d %s from the stockpile."), *GetOwner()->GetName(), Taken, *ANomadsResource::GetResourceTypeName(Type));
		}
	}
	if (ANomadsUnit* Unit = GetUnit(); Unit && bTook)
	{
		Unit->PlayTake(Pile);
	}
}

// ---------------------------------------------------------------------------
// Giving and requesting
// ---------------------------------------------------------------------------

bool UNomadsSurvivalComponent::ReceiveRequest(ANomadsUnit* Requester, ENomadsResourceType Type)
{
	if (!IsValid(Requester) || GiveTarget.IsValid() || !CanSpare(Type))
	{
		return false;
	}
	const ANomadsUnit* Unit = GetUnit();
	if (!Unit || FVector::Dist2D(Unit->GetActorLocation(), Requester->GetActorLocation()) > HelpRadius)
	{
		return false;
	}
	BeginGive(Requester, Type);
	return true;
}

bool UNomadsSurvivalComponent::RequestFrom(ANomadsUnit* Carrier, ENomadsResourceType Type)
{
	UNomadsSurvivalComponent* Other = IsValid(Carrier) ? Carrier->GetSurvival() : nullptr;
	if (!Other || !GetUnit() || !Other->ReceiveRequest(GetUnit(), Type))
	{
		return false;
	}
	if (bLogEvents)
	{
		UE_LOG(LogNomads, Log, TEXT("%s asked %s for %s: accepted."), *GetOwner()->GetName(), *Carrier->GetName(), *ANomadsResource::GetResourceTypeName(Type));
	}
	SetActivity(FString::Printf(TEXT("asking %s for %s"), *Carrier->GetNomadName().ToString(), *ANomadsResource::GetResourceTypeName(Type)));
	if (const ANomadsUnit* Asker = GetUnit())
	{
		Asker->LogAction(NomadsTags::Unit_State_Consuming, FString::Printf(TEXT("%s: asked %s for %s"), *MealIntro,
			*Carrier->GetNomadName().ToString(), *ANomadsResource::GetResourceTypeName(Type)), TEXT(" for"));
	}
	return true;
}

bool UNomadsSurvivalComponent::MeetWith(ANomadsUnit* Other)
{
	ANomadsUnit* Unit = GetUnit();
	UNomadsSurvivalComponent* OtherSurvival = IsValid(Other) ? Other->GetSurvival() : nullptr;
	if (!Unit || !OtherSurvival)
	{
		return false;
	}
	// One gift at a time per giver (the give code holds one target), so each side gives at most one unit.
	FString Result; // e.g. "Nomad 2 gives Water"
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		const FString TypeName = ANomadsResource::GetResourceTypeName(Type);
		if (IsNeedy(Type) && !OtherSurvival->GiveTarget.IsValid() && OtherSurvival->CanSpare(Type))
		{
			OtherSurvival->BeginGive(Unit, Type);
			Result += FString::Printf(TEXT("%s%s gives %s"), Result.IsEmpty() ? TEXT("") : TEXT("; "), *Other->GetNomadName().ToString(), *TypeName);
		}
		if (OtherSurvival->IsNeedy(Type) && !GiveTarget.IsValid() && CanSpare(Type))
		{
			BeginGive(Other, Type);
			Result += FString::Printf(TEXT("%s%s gives %s"), Result.IsEmpty() ? TEXT("") : TEXT("; "), *Unit->GetNomadName().ToString(), *TypeName);
		}
	}
	if (Result.IsEmpty())
	{
		Result = TEXT("nothing needed");
	}
	Unit->LogAction(NomadsTags::Unit_State_Meeting, FString::Printf(TEXT("Met %s: %s"), *Other->GetNomadName().ToString(), *Result), TEXT(", took"));
	OtherSurvival->LogEvent(FString::Printf(TEXT("Met %s: %s"), *Unit->GetNomadName().ToString(), *Result));
	return Result != TEXT("nothing needed");
}

bool UNomadsSurvivalComponent::GiveNow(ANomadsUnit* To)
{
	UNomadsSurvivalComponent* Receiver = IsValid(To) ? To->GetSurvival() : nullptr;
	if (!Receiver || GiveTarget.IsValid())
	{
		return false;
	}
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		if (GetSupply(Type) > 0 && Receiver->GetSupply(Type) < Receiver->MaxSupplyPerType)
		{
			BeginGive(To, Type);
			return true;
		}
	}
	return false;
}

void UNomadsSurvivalComponent::BeginGive(ANomadsUnit* Target, ENomadsResourceType Type)
{
	GiveTarget = Target;
	GiveType = Type;
	GiveTimeLeft = GiveSeconds;
	if (ANomadsUnit* Unit = GetUnit())
	{
		Unit->PlayGive(Target);
	}
	OnDisplayChanged.Broadcast();
}

void UNomadsSurvivalComponent::LookForNeedyNomad()
{
	const ANomadsUnit* Unit = GetUnit();
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		if (!CanSpare(Type))
		{
			continue;
		}
		ANomadsUnit* Best = nullptr;
		float BestDistSq = FMath::Square(HelpRadius);
		for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
		{
			const UNomadsSurvivalComponent* Other = It->GetSurvival();
			// Needy, and holding none of it (someone with supply can help themselves).
			if (*It == Unit || !Other || !Other->IsNeedy(Type) || Other->GetSupply(Type) > 0)
			{
				continue;
			}
			const float DistSq = FVector::DistSquared2D(Unit->GetActorLocation(), It->GetActorLocation());
			if (DistSq <= BestDistSq)
			{
				BestDistSq = DistSq;
				Best = *It;
			}
		}
		if (Best)
		{
			if (bLogEvents)
			{
				UE_LOG(LogNomads, Log, TEXT("%s offers %s to %s."), *GetOwner()->GetName(), *ANomadsResource::GetResourceTypeName(Type), *Best->GetName());
			}
			BeginGive(Best, Type);
			return;
		}
	}
}

void UNomadsSurvivalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ANomadsUnit* Owner = GetUnit();
	if (Owner && Owner->IsDown())
	{
		GiveTarget = nullptr; // a collapsed nomad hands nothing over
		SetActivity(FString());
		return;
	}

	if (GiveTarget.IsValid())
	{
		// Handing over: re-check at the end (the receiver may have walked off, or the supply was used).
		GiveTimeLeft -= DeltaTime;
		if (GiveTimeLeft <= 0.0f)
		{
			ANomadsUnit* Target = GiveTarget.Get();
			const ANomadsUnit* Unit = GetUnit();
			UNomadsSurvivalComponent* Receiver = Target ? Target->GetSurvival() : nullptr;
			GiveTarget = nullptr;
			if (Receiver && !Target->IsDown() && GetSupply(GiveType) > 0
				&& FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) <= HelpRadius * 1.5f
				&& Receiver->AddSupply(GiveType, 1) > 0)
			{
				--Supplies.FindOrAdd(GiveType);
				LogEvent(FString::Printf(TEXT("Gave 1 %s to %s"), *ANomadsResource::GetResourceTypeName(GiveType), *Target->GetNomadName().ToString()));
				Receiver->LogEvent(FString::Printf(TEXT("Received 1 %s from %s"), *ANomadsResource::GetResourceTypeName(GiveType), *Unit->GetNomadName().ToString()));
				if (bLogEvents)
				{
					UE_LOG(LogNomads, Log, TEXT("%s gave 1 %s to %s."), *GetOwner()->GetName(), *ANomadsResource::GetResourceTypeName(GiveType), *Target->GetName());
				}
			}
			OnDisplayChanged.Broadcast();
		}
		return;
	}

	// Carriers offer help on their own now and then (the "can choose to give" case).
	if (GetSupplyTotal() > 0)
	{
		GiveCheckTimer -= DeltaTime;
		if (GiveCheckTimer <= 0.0f)
		{
			GiveCheckTimer = GiveCheckInterval;
			LookForNeedyNomad();
		}
	}
}
