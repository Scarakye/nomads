// The cheat buttons for a selected nomad (MS3 T6). Each runs the real action and first gives it what it needs.
#include "NomadsUnit.h"
#include "NomadsResourcePatch.h"
#include "NomadsGameplayTags.h"
#include "Survival/NomadsSurvivalComponent.h"
#include "Status/NomadsStatusComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "NavigationSystem.h"
#include "EngineUtils.h"

namespace
{
	constexpr float CheatGiveRange = 500.0f;
	constexpr float CheatWalkRadius = 1000.0f;

	/** The nearest other nomad that passes, or null. */
	ANomadsUnit* NearestNomad(const ANomadsUnit* From, TFunctionRef<bool(const ANomadsUnit&)> Passes)
	{
		ANomadsUnit* Best = nullptr;
		double BestDistance = TNumericLimits<double>::Max();
		for (TActorIterator<ANomadsUnit> It(From->GetWorld()); It; ++It)
		{
			const double Distance = FVector::Dist2D(From->GetActorLocation(), It->GetActorLocation());
			if (*It != From && Passes(**It) && Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = *It;
			}
		}
		return Best;
	}
}

bool ANomadsUnit::DoCheat(ENomadsCheat Cheat)
{
	if (bDead || !Survival || !Status || !GetWorld())
	{
		return false;
	}
	const float Collapsing = Survival->GetCollapseThreshold();

	if (Cheat == ENomadsCheat::Kill)
	{
		if (!bCollapsed)
		{
			DropEverything();
		}
		Die(TEXT("Killed (cheat)"));
		return true;
	}
	if (Cheat == ENomadsCheat::GetUp)
	{
		if (bCollapsed)
		{
			for (const ENomadsStatusEffect Need : { ENomadsStatusEffect::Hungry, ENomadsStatusEffect::Thirsty })
			{
				Status->SetAmount(Need, FMath::Min(Status->GetAmount(Need), 50.0f));
			}
			GetUp();
			return true;
		}
		if (UnitState == NomadsTags::Unit_State_Resting)
		{
			AddStamina(MaxStamina, true); // rested: the Rest task ends, a waiting order starts
			return true;
		}
		return false;
	}
	if (bCollapsed)
	{
		return false; // everything else needs it on its feet
	}

	// Puts stamina at a level that reads "tired", whatever it was.
	auto MakeTired = [this]()
	{
		AddStamina(MaxStamina * TiredFraction * 0.8f - Stamina, true);
	};
	// A short walk somewhere reachable, as a move order.
	auto WalkSomewhere = [this]()
	{
		const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		FNavLocation Point;
		if (!NavSys || !NavSys->GetRandomReachablePointInRadius(GetActorLocation(), CheatWalkRadius, Point))
		{
			return false;
		}
		MoveToLocation(Point.Location);
		return true;
	};

	switch (Cheat)
	{
	case ENomadsCheat::Collapse:
		Status->SetAmount(ENomadsStatusEffect::Thirsty, Collapsing);
		Collapse();
		return true;

	case ENomadsCheat::Exhausted:
		ReleaseHold();
		AddStamina(-MaxStamina, true);
		return true;

	case ENomadsCheat::Tired:
		ReleaseHold();
		MakeTired();
		return true;

	case ENomadsCheat::Bored:
		DropEverything();
		BoredUntil = GetWorld()->GetTimeSeconds() + BoredPauseSeconds;
		AddLogEntry(TEXT("Got bored (cheat): wandering off"));
		StartBrain();
		UpdateStateLabel();
		return true;

	case ENomadsCheat::Eat:
	case ENomadsCheat::Drink:
	{
		if (bExhausted)
		{
			return false; // it can only rest
		}
		ReleaseHold();
		UStateTreeAIComponent* Brain = GetRunningBrain();
		if (!Brain)
		{
			return false;
		}
		const bool bEat = Cheat == ENomadsCheat::Eat;
		const ENomadsResourceType Type = bEat ? ENomadsResourceType::Plants : ENomadsResourceType::Water;
		const ENomadsStatusEffect Need = bEat ? ENomadsStatusEffect::Hungry : ENomadsStatusEffect::Thirsty;
		const ENomadsStatusEffect Other = bEat ? ENomadsStatusEffect::Thirsty : ENomadsStatusEffect::Hungry;
		// Needy, and needier than for the other one, so this is what it takes; never enough to collapse.
		const float Wanted = FMath::Min(FMath::Max(Status->GetAmount(Other) + 1.0f, 80.0f), Collapsing - 1.0f);
		Status->SetAmount(Need, FMath::Max(Status->GetAmount(Need), Wanted));
		Survival->AddSupply(Type, 1);
		Survival->ClearCooldown();
		QueuedOrderKind = ENomadsOrderKind::None;
		ClearDeliveryOrder();
		Survival->SetOrderedPatch(nullptr); // no stockpile named: the task takes from its supply
		ActiveOrderKind = ENomadsOrderKind::Consume; // as an order, so tiredness does not pull it back to rest
		Brain->SendStateTreeEvent(NomadsTags::Unit_Order_Consume);
		return true;
	}

	case ENomadsCheat::Call:
		if (ANomadsUnit* Fallen = NearestNomad(this, [](const ANomadsUnit& Nomad) { return Nomad.IsCollapsed(); }))
		{
			RescueNomad(Fallen);
		}
		else
		{
			PlayAction(CallForHelpAnimation, true); // nobody to call for: only the movement
		}
		return true;

	case ENomadsCheat::Help:
		if (ANomadsUnit* Fallen = NearestNomad(this, [](const ANomadsUnit& Nomad) { return Nomad.IsCollapsed(); }))
		{
			RescueNomad(Fallen);
			return true;
		}
		return false;

	case ENomadsCheat::Give:
	{
		ANomadsUnit* Near = NearestNomad(this, [](const ANomadsUnit& Nomad) { return !Nomad.IsDown(); });
		if (!Near || FVector::Dist2D(GetActorLocation(), Near->GetActorLocation()) > CheatGiveRange)
		{
			return false;
		}
		if (Survival->GetSupplyTotal() == 0)
		{
			Survival->AddSupply(ENomadsResourceType::Water, 1);
			Survival->AddSupply(ENomadsResourceType::Plants, 1);
		}
		return Survival->GiveNow(Near);
	}

	case ENomadsCheat::Take:
	{
		// The nearest stockpile holding water or plants: one unit changes hands at once, with the Take movement.
		ANomadsResourcePatch* Best = nullptr;
		ENomadsResourceType BestType = ENomadsResourceType::Water;
		double BestDistance = TNumericLimits<double>::Max();
		for (TActorIterator<ANomadsResourcePatch> It(GetWorld()); It; ++It)
		{
			const double Distance = FVector::Dist2D(GetActorLocation(), It->GetActorLocation());
			for (const ENomadsResourceType Type : { ENomadsResourceType::Water, ENomadsResourceType::Plants })
			{
				if (Distance < BestDistance && It->GetStoredAmount(Type) > 0 && Survival->GetSupply(Type) < Survival->GetMaxSupply())
				{
					BestDistance = Distance;
					Best = *It;
					BestType = Type;
				}
			}
		}
		if (!Best)
		{
			return false;
		}
		const FVector Pile = Best->GetPileLocation(BestType);
		Survival->AddSupply(BestType, Best->Withdraw(BestType, 1));
		PlayTake(Pile);
		AddLogEntry(FString::Printf(TEXT("Took 1 %s from the stockpile (cheat)"), *ANomadsResource::GetResourceTypeName(BestType)));
		return true;
	}

	case ENomadsCheat::DropOff:
	{
		if (GetCarriedAmount(ENomadsResourceType::Wood) == 0)
		{
			AddCarried(ENomadsResourceType::Wood, 1);
		}
		if (!FindNearestPatch())
		{
			return false;
		}
		OrderDeliverToStockpile(nullptr);
		return true;
	}

	case ENomadsCheat::Rest:
		DropEverything();
		AddStamina(FMath::Min(0.0f, MaxStamina * TiredFraction * 0.8f - Stamina), true);
		StartBrain(); // tired and on its own: it rests
		return true;

	case ENomadsCheat::WalkLoaded:
		AddStamina(MaxStamina, true); // else a tired nomad rests before the walk
		AddCarried(ENomadsResourceType::Wood, CarryCapacity - GetCarriedTotal());
		return WalkSomewhere();

	case ENomadsCheat::WalkTired:
		AddStamina(MaxStamina, true); // the order first (a tired nomad would rest before it), then the tiredness
		if (!WalkSomewhere())
		{
			return false;
		}
		MakeTired();
		return true;

	default:
		return false;
	}
}
