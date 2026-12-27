#include "Campsite/NomadsSite.h"

#include "Campsite/NomadsBuildTool.h"
#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/NomadsTimeWeather.h"
#include "NomadsResourcePatch.h"
#include "nomads_v1.h"

// Creating, finding, finishing and removing a site, and its look. Owner: the Build menu lane.

namespace
{
	/** A marked site: pale blue (the colour of Codex's preview material). */
	const FLinearColor MarkedColor(0.34f, 0.72f, 1.0f);
	constexpr float MarkedOpacity = 0.52f;
}

ANomadsSite::ANomadsSite()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	// Only the mouse trace sees it: nomads walk through a marked site.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
}

ANomadsSite* ANomadsSite::Designate(const UObject* WorldContext, ENomadsSiteKind SiteKind, FVector Location)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !NomadsBuild::SnapToGround(WorldContext, Location))
	{
		return nullptr;
	}
	// Deferred: kind and place must be set before BeginPlay, where the campsite reads them.
	const FTransform Place(Location);
	ANomadsSite* Site = World->SpawnActorDeferred<ANomadsSite>(StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Site)
	{
		Site->Kind = SiteKind;
		Site->FinishSpawning(Place);
	}
	return Site;
}

ANomadsSite* ANomadsSite::FindFor(const AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	if (const ANomadsSite* Site = Cast<ANomadsSite>(Actor))
	{
		return const_cast<ANomadsSite*>(Site);
	}
	for (TActorIterator<ANomadsSite> It(Actor->GetWorld()); It; ++It)
	{
		const AActor* Finished = It->GetFinishedActor();
		// A pile on a stockpile is owned by the stockpile.
		if (Finished && (Finished == Actor || Finished == Actor->GetOwner()))
		{
			return *It;
		}
	}
	return nullptr;
}

float ANomadsSite::GetFootprintRadius() const
{
	return NomadsBuild::GetFootprintRadius(this, Kind);
}

void ANomadsSite::BeginPlay()
{
	Super::BeginPlay();
	NomadsBuild::SetSiteShape(this, *Mesh, Kind);
	NomadsBuild::Tint(this, *Mesh, MarkedColor, MarkedOpacity);
	if (UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		Camp->AddSite(this);
	}
}

void ANomadsSite::EndPlay(const EEndPlayReason::Type Reason)
{
	// Only off the list (also right when the map unloads). Removing on purpose goes through Remove().
	if (UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		Camp->ForgetSite(this);
	}
	FinishedActor.Reset();
	Super::EndPlay(Reason);
}

void ANomadsSite::Finish()
{
	if (bFinished)
	{
		return;
	}
	const UNomadsCampSettings& Settings = *UNomadsCampSettings::Get(this);
	UClass* Class = Kind == ENomadsSiteKind::Campfire ? Settings.CampfireClass.Get() : Settings.StockpileClass.Get();
	if (!Class)
	{
		UE_LOG(LogNomads, Warning, TEXT("%s cannot be finished: DA_NomadsCamp names no Blueprint for this kind."), *GetName());
		return;
	}

	// A stockpile's disc lies on the ground, not in it (as ANomadsMap places them).
	const float Lift = Kind == ENomadsSiteKind::Stockpile ? 2.0f : 0.0f;
	const FTransform Place(GetActorLocation() + FVector(0, 0, Lift));
	AActor* Built = GetWorld()->SpawnActorDeferred<AActor>(Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Built)
	{
		return;
	}
	Built->FinishSpawning(Place, false, nullptr, ESpawnActorScaleMethod::MultiplyWithRoot);
	FinishedActor = Built;
	bFinished = true;
	Mesh->SetVisibility(false);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (Kind == ENomadsSiteKind::Campfire)
	{
		// The weather actor only looks for fires when a level loads: tell it about this one.
		if (TActorIterator<ANomadsTimeWeather> Weather(GetWorld()); Weather)
		{
			Weather->RegisterCampfire(Built);
		}
	}
	if (UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		Camp->NotifySiteFinished(this);
	}
}

void ANomadsSite::Remove()
{
	// The campsite takes the site, its circle and its fire away (T15, World lane).
	if (UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		Camp->RemoveSite(this);
	}
}
