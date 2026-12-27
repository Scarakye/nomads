#include "Campsite/NomadsSite.h"

#include "Campsite/NomadsCampSettings.h"
#include "Components/LocalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Environment/NomadsTimeWeather.h"
#include "Kismet/GameplayStatics.h"
#include "NomadsResourcePatch.h"
#include "NomadsUnit.h"
#include "FXSystemComponent.h"
#include "UObject/UnrealType.h"

// The building logic of a site: materials, work, fuel, who works there. Owner: the Search and sites lane.
// Notes: Notes/campsite-search.md.

namespace NomadsSiteTuning
{
	/** Below this many days of fuel a fire looks low. */
	constexpr float LowFuelDays = 0.5f;
	constexpr float LowFlameScale = 0.5f;
	constexpr float LowLightRadiusScale = 0.6f;
	/** The stockpile stage meshes are built for this patch radius (Notes/art-ms4.md). */
	constexpr float StockpileStageRadius = 310.0f;
}

int32 ANomadsSite::GetCost(ENomadsResourceType Type) const
{
	if (Kind != ENomadsSiteKind::Campfire)
	{
		return 0;
	}
	const UNomadsCampSettings* Settings = UNomadsCampSettings::Get(this);
	return Type == ENomadsResourceType::Rock ? Settings->CampfireRockCost
		: Type == ENomadsResourceType::Wood ? Settings->CampfireWoodCost : 0;
}

float ANomadsSite::GetWorkNeeded() const
{
	const UNomadsCampSettings* Settings = UNomadsCampSettings::Get(this);
	if (Kind == ENomadsSiteKind::Campfire)
	{
		return Settings->CampfireWorkSeconds;
	}
	// The slot count of the stockpile Blueprint that will be spawned. It has no getter, so it is read by name.
	int32 Slots = 4;
	if (const UClass* PatchClass = Settings->StockpileClass)
	{
		if (const FIntProperty* Property = FindFProperty<FIntProperty>(PatchClass, TEXT("SlotCount")))
		{
			Slots = Property->GetPropertyValue_InContainer(PatchClass->GetDefaultObject());
		}
	}
	return Settings->StockpileWorkSecondsPerSlot * Slots;
}

int32 ANomadsSite::GetMissing(ENomadsResourceType Type) const
{
	if (!bFinished)
	{
		return FMath::Max(0, GetCost(Type) - Delivered.FindRef(Type));
	}
	if (Kind != ENomadsSiteKind::Campfire || Type != ENomadsResourceType::Wood)
	{
		return 0;
	}
	// A fire holds at most today and tomorrow (2 days).
	const int32 PerDay = UNomadsCampSettings::Get(this)->WoodPerDay;
	return FMath::Max(0, FMath::FloorToInt((2.0f - Fuel) * PerDay + UE_KINDA_SMALL_NUMBER));
}

int32 ANomadsSite::Deliver(ENomadsResourceType Type, int32 Count)
{
	const int32 Taken = FMath::Clamp(Count, 0, GetMissing(Type));
	if (Taken == 0)
	{
		return 0;
	}
	if (bFinished)
	{
		Fuel += static_cast<float>(Taken) / UNomadsCampSettings::Get(this)->WoodPerDay;
		ShowFireState();
	}
	else
	{
		Delivered.FindOrAdd(Type) += Taken;
		ShowBuildingStage();
	}
	return Taken;
}

void ANomadsSite::AddWork(float Seconds)
{
	if (bFinished || Seconds <= 0.0f || GetMissing(ENomadsResourceType::Rock) > 0 || GetMissing(ENomadsResourceType::Wood) > 0)
	{
		return;
	}
	WorkSeconds += Seconds;
	if (WorkSeconds >= GetWorkNeeded())
	{
		Finish(); // Tick sends the builders away
	}
	else
	{
		ShowBuildingStage();
	}
}

float ANomadsSite::GetProgress() const
{
	const float Needed = GetWorkNeeded();
	return bFinished ? 1.0f : Needed > 0.0f ? FMath::Clamp(WorkSeconds / Needed, 0.0f, 1.0f) : 0.0f;
}

bool ANomadsSite::IsBurning() const
{
	return GetFuel() > 0.0f;
}

float ANomadsSite::GetFuel() const
{
	return bFinished && Kind == ENomadsSiteKind::Campfire ? Fuel : 0.0f;
}

void ANomadsSite::SetFuel(float Days)
{
	Fuel = FMath::Max(0.0f, Days);
	ShowFireState();
}

bool ANomadsSite::HasWork() const
{
	return !bFinished || GetMissing(ENomadsResourceType::Wood) > 0;
}

bool ANomadsSite::AddNomad(ANomadsUnit* Unit, bool bByPlayer)
{
	if (!IsValid(Unit) || !HasWork())
	{
		return false;
	}
	if (Unit->GetSite() == this && Nomads.Contains(Unit))
	{
		// Picked by the site already: a right-click still has to make it the player's.
		return !bByPlayer || Unit->JoinSite(this, true);
	}
	const int32 Count = GetNomadCount();
	// A finished fire needs only one nomad to bring its wood.
	const int32 Limit = bFinished ? FMath::Min(1, GetMaxNomads()) : GetMaxNomads();
	if ((!bByPlayer && Count >= Limit) || !Unit->JoinSite(this, bByPlayer))
	{
		return false;
	}
	Nomads.AddUnique(Unit);
	if (bByPlayer && GetNomadCount() > GetMaxNomads())
	{
		MaxNomads = GetNomadCount();
	}
	return true;
}

void ANomadsSite::RemoveNomad(ANomadsUnit* Unit)
{
	// Only the list: the nomad's side calls this from LeaveSite.
	Nomads.RemoveAll([Unit](const TWeakObjectPtr<ANomadsUnit>& Entry) { return !Entry.IsValid() || Entry.Get() == Unit; });
}

TArray<ANomadsUnit*> ANomadsSite::GetNomads() const
{
	TArray<ANomadsUnit*> Result;
	for (const TWeakObjectPtr<ANomadsUnit>& Entry : Nomads)
	{
		ANomadsUnit* Unit = Entry.Get();
		if (Unit && !Unit->IsDead() && Unit->GetSite() == this) // the nomad's own answer is the truth
		{
			Result.Add(Unit);
		}
	}
	return Result;
}

int32 ANomadsSite::GetNomadCount() const
{
	return GetNomads().Num();
}

int32 ANomadsSite::GetMaxNomads() const
{
	return MaxNomads >= 0 ? MaxNomads : UNomadsCampSettings::Get(this)->GetDefaultMaxNomads(Kind);
}

void ANomadsSite::SetMaxNomads(int32 Count)
{
	MaxNomads = FMath::Max(0, Count);
	ReleaseNomads(MaxNomads);
}

void ANomadsSite::ReleaseNomads(int32 Keep)
{
	const TArray<ANomadsUnit*> Current = GetNomads(); // a copy: LeaveSite changes the list
	for (int32 Index = Current.Num() - 1; Index >= Keep; --Index)
	{
		Current[Index]->LeaveSite();
		RemoveNomad(Current[Index]);
	}
}

void ANomadsSite::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// Set here so this file doesn't depend on the constructor (NomadsSiteLook.cpp). Ticks register at BeginPlay.
	PrimaryActorTick.bCanEverTick = true;
}

void ANomadsSite::Destroyed()
{
	ReleaseNomads(0);
	Super::Destroyed();
}

void ANomadsSite::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bFinished != bSeenFinished)
	{
		bSeenFinished = bFinished;
		ReleaseNomads(0); // the building job is over; a fire picks a wood carrier below
	}

	if (!Clock.IsValid())
	{
		Clock = Cast<ANomadsTimeWeather>(UGameplayStatics::GetActorOfClass(this, ANomadsTimeWeather::StaticClass()));
		LastDays = -1.0f;
	}
	if (const ANomadsTimeWeather* Time = Clock.Get())
	{
		const float Days = Time->GetDaysElapsed();
		if (bFinished && Kind == ENomadsSiteKind::Campfire && LastDays >= 0.0f && UNomadsCampSettings::Get(this)->WoodPerDay > 0)
		{
			Fuel = FMath::Max(0.0f, Fuel - FMath::Max(0.0f, Days - LastDays));
		}
		LastDays = Days;
	}

	// Real upkeep a few times a second is enough.
	PickTimer -= DeltaSeconds;
	if (PickTimer > 0.0f)
	{
		return;
	}
	PickTimer = 1.0f;
	ShowFireState();
	if (HasWork())
	{
		ANomadsUnit::PickNomadsForSite(this);
	}
	else
	{
		ReleaseNomads(0);
	}
}

void ANomadsSite::ShowBuildingStage()
{
	const UNomadsCampSettings* Settings = UNomadsCampSettings::Get(this);
	const bool bStockpile = Kind == ENomadsSiteKind::Stockpile;
	const TArray<TObjectPtr<UStaticMesh>>& Stages = bStockpile ? Settings->StockpileStageMeshes : Settings->CampfireStageMeshes;
	if (bFinished || Stages.IsEmpty())
	{
		return;
	}
	UStaticMesh* Stage = Stages[FMath::Clamp(FMath::FloorToInt(GetProgress() * Stages.Num()), 0, Stages.Num() - 1)];
	if (!Stage || Mesh->GetStaticMesh() == Stage)
	{
		return;
	}
	Mesh->SetStaticMesh(Stage);
	Mesh->EmptyOverrideMaterials(); // the see-through material goes: stages have their own
	const float Scale = bStockpile ? GetFootprintRadius() / NomadsSiteTuning::StockpileStageRadius : 1.0f;
	Mesh->SetRelativeScale3D(Scale > 0.0f ? FVector(Scale, Scale, 1.0f) : FVector::OneVector);
}

void ANomadsSite::ShowFireState()
{
	AActor* Fire = GetFinishedActor();
	if (!Fire || Kind != ENomadsSiteKind::Campfire)
	{
		return;
	}
	const bool bOut = Fuel <= 0.0f;
	const bool bLow = !bOut && Fuel < NomadsSiteTuning::LowFuelDays;

	TInlineComponentArray<UStaticMeshComponent*> Meshes(Fire);
	for (UStaticMeshComponent* Component : Meshes)
	{
		const FString Name = Component->GetStaticMesh() ? Component->GetStaticMesh()->GetName() : FString();
		if (!Hearth.IsValid() && Name.StartsWith(TEXT("SM_Campfire_")))
		{
			Hearth = Component;
			HearthFullMesh = Component->GetStaticMesh();
		}
		else if (Component != Hearth.Get() && (Name.Contains(TEXT("Sprite")) || Name.Contains(TEXT("Ember"))))
		{
			Component->SetVisibility(!bOut);
		}
	}
	if (Hearth.IsValid())
	{
		const UNomadsCampSettings* Settings = UNomadsCampSettings::Get(this);
		UStaticMesh* Wanted = bOut ? Settings->CampfireOutMesh.Get() : bLow ? Settings->CampfireLowMesh.Get() : nullptr;
		Hearth->SetStaticMesh(Wanted ? Wanted : HearthFullMesh.Get()); // an empty slot keeps the full one
	}

	TInlineComponentArray<UFXSystemComponent*> Flames(Fire);
	for (UFXSystemComponent* Flame : Flames)
	{
		const FVector* Full = FlameScales.Find(Flame);
		const FVector FullScale = Full ? *Full : FlameScales.Add(Flame, Flame->GetRelativeScale3D());
		Flame->SetRelativeScale3D(bLow ? FullScale * NomadsSiteTuning::LowFlameScale : FullScale);
		Flame->SetVisibility(!bOut);
	}

	// Hidden lights light nothing for the nomads either (ANomadsTimeWeather::ForEachLight).
	TInlineComponentArray<ULocalLightComponent*> Lights(Fire);
	for (ULocalLightComponent* Light : Lights)
	{
		const float* Full = LightRadii.Find(Light);
		const float FullRadius = Full ? *Full : LightRadii.Add(Light, Light->AttenuationRadius);
		Light->SetAttenuationRadius(bLow ? FullRadius * NomadsSiteTuning::LowLightRadiusScale : FullRadius);
		Light->SetVisibility(!bOut);
	}
}
