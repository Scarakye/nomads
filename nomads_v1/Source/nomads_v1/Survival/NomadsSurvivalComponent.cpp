#include "NomadsSurvivalComponent.h"
#include "nomads_v1.h"
#include "NomadsUnit.h"
#include "NomadsResourcePatch.h"
#include "Status/NomadsStatusComponent.h"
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

bool UNomadsSurvivalComponent::CanSpare(ENomadsResourceType Type) const
{
	const int32 Held = GetSupply(Type);
	return Held >= 2 || (Held == 1 && !IsNeedy(Type));
}

ANomadsResourcePatch* UNomadsSurvivalComponent::TakeOrderedPatch()
{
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
// Choosing
// ---------------------------------------------------------------------------

ANomadsResourcePatch* UNomadsSurvivalComponent::FindStockpileWith(ENomadsResourceType Type, float Radius) const
{
	const ANomadsUnit* Unit = GetUnit();
	ANomadsResourcePatch* Best = nullptr;
	float BestDistSq = FMath::Square(Radius);
	for (TActorIterator<ANomadsResourcePatch> It(GetWorld()); It; ++It)
	{
		if (It->GetStoredAmount(Type) <= 0)
		{
			continue;
		}
		// Measure to the patch's edge, so a big patch counts as near when you stand beside it.
		const float Edge = FMath::Max(0.0f, FVector::Dist2D(Unit->GetActorLocation(), It->GetActorLocation()) - It->GetRadius());
		if (FMath::Square(Edge) <= BestDistSq)
		{
			BestDistSq = FMath::Square(Edge);
			Best = *It;
		}
	}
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

bool UNomadsSurvivalComponent::ChooseSourceFor(ENomadsResourceType Type, ENomadsSurvivalSource& OutSource, ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier) const
{
	OutPatch = nullptr;
	OutCarrier = nullptr;
	// Source order (user, 2026-12-20): own supply, then a stockpile within range, otherwise a nearby carrier.
	if (GetSupply(Type) > 0)
	{
		OutSource = ENomadsSurvivalSource::OwnSupply;
		return true;
	}
	if (ANomadsResourcePatch* Patch = FindStockpileWith(Type, StockpileSeekRadius))
	{
		OutPatch = Patch;
		OutSource = ENomadsSurvivalSource::Stockpile;
		return true;
	}
	if (ANomadsUnit* Carrier = FindCarrierFor(Type))
	{
		OutCarrier = Carrier;
		OutSource = ENomadsSurvivalSource::Carrier;
		return true;
	}
	OutSource = ENomadsSurvivalSource::None;
	return false;
}

bool UNomadsSurvivalComponent::ChooseAction(ENomadsResourceType& OutType, ENomadsSurvivalSource& OutSource, ANomadsResourcePatch*& OutPatch, ANomadsUnit*& OutCarrier) const
{
	OutSource = ENomadsSurvivalSource::None;
	OutPatch = nullptr;
	OutCarrier = nullptr;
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
		if (IsNeedy(Type) && ChooseSourceFor(Type, OutSource, OutPatch, OutCarrier))
		{
			OutType = Type;
			return true;
		}
	}
	return false;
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

// ---------------------------------------------------------------------------
// Stockpile pick-up
// ---------------------------------------------------------------------------

bool UNomadsSurvivalComponent::ShouldPickUpSupplies_Implementation(ANomadsResourcePatch* Patch, ENomadsResourceType Type) const
{
	// PLACEHOLDER: pure chance. Later: only when the area is dangerous, the trip is long, the nomad is worried, etc.
	return FMath::FRand() < PickUpChance;
}

void UNomadsSurvivalComponent::TryPickUpSupplies(ANomadsResourcePatch* Patch)
{
	if (!IsValid(Patch))
	{
		return;
	}
	for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
	{
		const int32 Room = MaxSupplyPerType - GetSupply(Type);
		if (Room <= 0 || Patch->GetStoredAmount(Type) <= 0 || !ShouldPickUpSupplies(Patch, Type))
		{
			continue;
		}
		const int32 Taken = AddSupply(Type, Patch->Withdraw(Type, Room));
		if (bLogEvents && Taken > 0)
		{
			UE_LOG(LogNomads, Log, TEXT("%s picked up %d %s from the stockpile."), *GetOwner()->GetName(), Taken, *ANomadsResource::GetResourceTypeName(Type));
		}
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
	return true;
}

void UNomadsSurvivalComponent::BeginGive(ANomadsUnit* Target, ENomadsResourceType Type)
{
	GiveTarget = Target;
	GiveType = Type;
	GiveTimeLeft = GiveSeconds;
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
			if (Receiver && GetSupply(GiveType) > 0
				&& FVector::Dist2D(Unit->GetActorLocation(), Target->GetActorLocation()) <= HelpRadius * 1.5f
				&& Receiver->AddSupply(GiveType, 1) > 0)
			{
				--Supplies.FindOrAdd(GiveType);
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
