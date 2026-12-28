#include "NomadsStatusComponent.h"
#include "nomads_v1.h"
#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Campsite/NomadsSite.h"
#include "NomadsStatusArea.h"
#include "NomadsUnit.h"
#include "NomadsResource.h"
#include "NomadsGameplayTags.h"

namespace
{
	/** How many times faster Cold falls here: WarmFactor beside a burning campfire of the campsite, else 0 (no fire). */
	float GetCampfireWarmth(const AActor* Nomad)
	{
		const UNomadsCampsite* Camp = UNomadsCampsite::Get(Nomad);
		if (!Camp)
		{
			return 0.0f;
		}
		const UNomadsCampSettings* Settings = UNomadsCampSettings::Get(Nomad);
		for (const ANomadsSite* Site : Camp->GetSites())
		{
			if (IsValid(Site) && Site->GetKind() == ENomadsSiteKind::Campfire && Site->IsFinished() && Site->IsBurning()
				&& FVector::DistSquared2D(Site->GetActorLocation(), Nomad->GetActorLocation()) <= FMath::Square(Settings->WarmRadius))
			{
				return FMath::Max(1.0f, Settings->WarmFactor);
			}
		}
		return 0.0f;
	}
}

UNomadsStatusComponent::UNomadsStatusComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	FillDefaultConfigs();
}

void UNomadsStatusComponent::FillDefaultConfigs()
{
	// Dummy tuning (all editable on BP_NomadsUnit -> Status). Times are short on purpose so effects are easy to see in tests.
	auto Add = [this](ENomadsStatusEffect Effect, bool bDecays, float Decay, float Passive, float Threshold, float Chance, float Start, float Build)
	{
		FNomadsStatusEffectConfig Config;
		Config.bDecays = bDecays;
		Config.DecayPerSecond = Decay;
		Config.PassiveRisePerSecond = Passive;
		Config.ExposureSecondsToTrigger = Threshold;
		Config.BaseStartChance = Chance;
		Config.StartAmount = Start;
		Config.BuildPerSecond = Build;
		EffectConfigs.Add(Effect, Config);
	};
	//                          decays  decay  passive  seconds  chance  start  build/s
	// Hungry / Thirsty rise on their own; Build lets a Hungry / Thirsty area make them rise faster.
	Add(ENomadsStatusEffect::Hungry,   false, 0.0f,  0.05f,   0.0f,  0.0f,  0.0f,  3.0f);
	Add(ENomadsStatusEffect::Thirsty,  false, 0.0f,  0.08f,   0.0f,  0.0f,  0.0f,  3.0f);
	Add(ENomadsStatusEffect::Cold,     true,  2.0f,  0.0f,    4.0f,  0.5f,  5.0f,  6.0f);
	Add(ENomadsStatusEffect::Hot,      true,  2.0f,  0.0f,    4.0f,  0.5f,  5.0f,  6.0f);
	Add(ENomadsStatusEffect::Wet,      true,  3.0f,  0.0f,    2.0f,  0.9f,  8.0f,  10.0f);
	Add(ENomadsStatusEffect::Poisoned, false, 0.0f,  0.0f,    4.0f,  0.4f,  5.0f,  4.0f);
	Add(ENomadsStatusEffect::Burned,   false, 0.0f,  0.0f,    2.0f,  0.6f,  8.0f,  8.0f);
	Add(ENomadsStatusEffect::Insane,   false, 0.0f,  0.0f,    6.0f,  0.3f,  3.0f,  3.0f);
}

void UNomadsStatusComponent::BeginPlay()
{
	Super::BeginPlay();
	// The map is created in the constructor; Blueprint edits to it are saved per Blueprint. Make sure no effect is missing.
	for (const ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
	{
		if (!EffectConfigs.Contains(Effect))
		{
			EffectConfigs.Add(Effect, FNomadsStatusEffectConfig());
		}
		States.FindOrAdd(Effect);
	}
}

float UNomadsStatusComponent::GetNeedSpeed(ENomadsStatusEffect Effect) const
{
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	if (!Unit)
	{
		return 1.0f;
	}
	switch (Effect)
	{
	case ENomadsStatusEffect::Hungry:  return Unit->GetRate(ENomadsRate::Hunger);
	case ENomadsStatusEffect::Thirsty: return Unit->GetRate(ENomadsRate::Thirst);
	default:                           return 1.0f;
	}
}

const FNomadsStatusEffectConfig& UNomadsStatusComponent::GetConfig(ENomadsStatusEffect Effect) const
{
	static const FNomadsStatusEffectConfig Fallback;
	const FNomadsStatusEffectConfig* Config = EffectConfigs.Find(Effect);
	return Config ? *Config : Fallback;
}

FNomadsStatusEffectState& UNomadsStatusComponent::GetState(ENomadsStatusEffect Effect)
{
	return States.FindOrAdd(Effect);
}

FString UNomadsStatusComponent::GetEffectName(ENomadsStatusEffect Effect)
{
	return UEnum::GetDisplayValueAsText(Effect).ToString();
}

float UNomadsStatusComponent::GetAmount(ENomadsStatusEffect Effect) const
{
	const FNomadsStatusEffectState* State = States.Find(Effect);
	return State ? State->Amount : 0.0f;
}

bool UNomadsStatusComponent::HasEffect(ENomadsStatusEffect Effect) const
{
	return GetAmount(Effect) >= MinShownAmount && GetAmount(Effect) > 0.0f;
}

int32 UNomadsStatusComponent::GetShownEffectCount() const
{
	int32 Count = 0;
	for (const ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
	{
		Count += HasEffect(Effect) ? 1 : 0;
	}
	return Count;
}

FString UNomadsStatusComponent::GetStatusText() const
{
	FString Text;
	for (const ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
	{
		if (HasEffect(Effect))
		{
			if (!Text.IsEmpty())
			{
				Text += TEXT("\n");
			}
			Text += FString::Printf(TEXT("%s %d%%"), *GetEffectName(Effect), FMath::FloorToInt(GetAmount(Effect)));
		}
	}
	return Text;
}

// ---------------------------------------------------------------------------
// Changing amounts
// ---------------------------------------------------------------------------

void UNomadsStatusComponent::AddAmount(ENomadsStatusEffect Effect, float Delta)
{
	SetAmount(Effect, GetAmount(Effect) + Delta);
}

void UNomadsStatusComponent::SetAmount(ENomadsStatusEffect Effect, float NewAmount)
{
	ApplyAmount(Effect, NewAmount);
}

void UNomadsStatusComponent::StartEffect(ENomadsStatusEffect Effect, float AtAmount)
{
	FNomadsStatusEffectState& State = GetState(Effect);
	if (State.bActive)
	{
		return;
	}
	State.bActive = true;
	if (bLogEvents)
	{
		UE_LOG(LogNomads, Log, TEXT("%s: %s started at %.1f%%"), *GetOwner()->GetName(), *GetEffectName(Effect), AtAmount);
	}
	OnStatusStarted.Broadcast(Effect, AtAmount);
}

void UNomadsStatusComponent::ApplyAmount(ENomadsStatusEffect Effect, float NewAmount)
{
	FNomadsStatusEffectState& State = GetState(Effect);
	const float OldAmount = State.Amount;
	State.Amount = FMath::Clamp(NewAmount, 0.0f, 100.0f);

	if (State.Amount > 0.0f && !State.bActive)
	{
		StartEffect(Effect, State.Amount);
	}
	else if (State.Amount <= 0.0f && State.bActive)
	{
		State.bActive = false;
		State.ExposureTime = 0.0f;
		if (bLogEvents)
		{
			UE_LOG(LogNomads, Log, TEXT("%s: %s ended"), *GetOwner()->GetName(), *GetEffectName(Effect));
		}
		OnStatusEnded.Broadcast(Effect);
	}

	const int32 Percent = FMath::FloorToInt(State.Amount);
	if (Percent != State.AnnouncedPercent)
	{
		State.AnnouncedPercent = Percent;
		OnStatusChanged.Broadcast(Effect, State.Amount, OldAmount);
		// The unit's debug text shows whole percents, so it only needs a refresh when the whole percent changes.
		OnDisplayChanged.Broadcast();
	}
}

// ---------------------------------------------------------------------------
// Exposure
// ---------------------------------------------------------------------------

void UNomadsStatusComponent::NotifyAreaEntered(ANomadsStatusArea* Area)
{
	if (Area)
	{
		InAreas.AddUnique(Area);
	}
}

void UNomadsStatusComponent::NotifyAreaExited(ANomadsStatusArea* Area)
{
	InAreas.Remove(Area);
}

void UNomadsStatusComponent::ReportExposure(ENomadsStatusEffect Effect, float TimeMultiplier, float BonusChance)
{
	AddExposure(PendingReports, Effect, TimeMultiplier, BonusChance);
}

void UNomadsStatusComponent::AddExposure(TMap<ENomadsStatusEffect, FExposure>& Map, ENomadsStatusEffect Effect, float TimeMultiplier, float BonusChance)
{
	FExposure& Exposure = Map.FindOrAdd(Effect);
	Exposure.bExposed = true;
	Exposure.TimeMultiplier *= TimeMultiplier; // several sources multiply
	Exposure.BonusChance += BonusChance;       // and their bonuses add
}

void UNomadsStatusComponent::GatherExposure(TMap<ENomadsStatusEffect, FExposure>& OutExposure) const
{
	// 1. Areas the nomad stands in.
	for (const TWeakObjectPtr<ANomadsStatusArea>& Area : InAreas)
	{
		if (Area.IsValid())
		{
			AddExposure(OutExposure, Area->GetEffect(), Area->GetTimeMultiplier(), Area->GetBonusChance());
		}
	}

	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	if (!Unit)
	{
		return;
	}

	// 2. Task exposures: the unit's current state exposes it to an effect.
	for (const FNomadsStatusTaskExposure& Task : TaskExposures)
	{
		if (Task.UnitState.IsValid() && Unit->GetUnitState() == Task.UnitState)
		{
			AddExposure(OutExposure, Task.Effect, Task.TimeMultiplier, Task.BonusChance);
		}
	}

	// 3. Working at a resource / point of interest: its modifiers boost an effect the nomad is already exposed to,
	//    or (bExposesOnItsOwn) expose it by themselves.
	const ANomadsResource* Target = Unit->GetGatherTarget();
	if (Target && Unit->GetUnitState() == NomadsTags::Unit_State_Gathering && Unit->IsInGatherReach(Target))
	{
		for (const FNomadsStatusModifier& Mod : Target->GetStatusModifiers())
		{
			const FExposure* Existing = OutExposure.Find(Mod.Effect);
			if (Existing && Existing->bExposed)
			{
				AddExposure(OutExposure, Mod.Effect, Mod.TimeMultiplier, Mod.BonusChance);
			}
			else if (Mod.bExposesOnItsOwn)
			{
				AddExposure(OutExposure, Mod.Effect, Mod.TimeMultiplier, Mod.BonusChance);
			}
		}
	}
}

void UNomadsStatusComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TMap<ENomadsStatusEffect, FExposure> Exposure = MoveTemp(PendingReports);
	PendingReports.Reset();
	if (bFrozen)
	{
		return; // cheat: every effect stays exactly where it is
	}
	GatherExposure(Exposure);

	for (const ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
	{
		const FExposure* Found = Exposure.Find(Effect);
		UpdateEffect(Effect, Found ? *Found : FExposure(), DeltaTime);
	}
}

void UNomadsStatusComponent::UpdateEffect(ENomadsStatusEffect Effect, const FExposure& Exposure, float DeltaTime)
{
	const FNomadsStatusEffectConfig& Config = GetConfig(Effect);
	FNomadsStatusEffectState& State = GetState(Effect);
	float Amount = State.Amount;

	// Slow rise with no cause (Hungry, Thirsty).
	if (Config.PassiveRisePerSecond > 0.0f)
	{
		Amount += Config.PassiveRisePerSecond * GetNeedSpeed(Effect) * DeltaTime;
	}

	// A burning campfire beats the cold: beside it Cold never builds, also in a cold area, and falls faster (MS4 T9).
	const float Warmth = Effect == ENomadsStatusEffect::Cold && (State.bActive || Exposure.bExposed) ? GetCampfireWarmth(GetOwner()) : 0.0f;

	if (Exposure.bExposed && Warmth <= 0.0f)
	{
		if (State.bActive)
		{
			// Already on: the amount builds while the nomad stays exposed.
			Amount += Config.BuildPerSecond * Exposure.TimeMultiplier * DeltaTime;
		}
		else if (Config.BuildPerSecond > 0.0f || Config.StartAmount > 0.0f)
		{
			// Not on yet: collect time; at the threshold roll the dice once, then start over.
			State.ExposureTime += DeltaTime * Exposure.TimeMultiplier;
			if (State.ExposureTime >= Config.ExposureSecondsToTrigger)
			{
				State.ExposureTime = 0.0f;
				const float Chance = FMath::Clamp(Config.BaseStartChance + Exposure.BonusChance, 0.0f, 1.0f);
				const bool bWon = FMath::FRand() < Chance;
				if (bLogEvents)
				{
					UE_LOG(LogNomads, Log, TEXT("%s: %s roll, chance %.0f%% -> %s"), *GetOwner()->GetName(), *GetEffectName(Effect),
						Chance * 100.0f, bWon ? TEXT("start") : TEXT("miss"));
				}
				if (bWon)
				{
					Amount = FMath::Max(Amount, Config.StartAmount);
				}
			}
		}
	}
	else
	{
		State.ExposureTime = FMath::Max(0.0f, State.ExposureTime - Config.ExposureCooldownPerSecond * DeltaTime);
		if (State.bActive && Config.bDecays)
		{
			Amount -= Config.DecayPerSecond * FMath::Max(1.0f, Warmth) * DeltaTime;
		}
	}

	if (!FMath::IsNearlyEqual(Amount, State.Amount))
	{
		ApplyAmount(Effect, Amount);
	}
}
