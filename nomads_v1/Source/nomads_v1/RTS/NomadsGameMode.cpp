#include "NomadsGameMode.h"
#include "nomads_v1.h"
#include "NomadsCameraPawn.h"
#include "NomadsHUD.h"
#include "NomadsRTSController.h"
#include "NomadsUnit.h"
#include "Appearance/NomadBipedAppearanceComponent.h"
#include "Campsite/NomadsCampSettings.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "NavigationSystem.h"
#include "UObject/ConstructorHelpers.h"

ANomadsGameMode::ANomadsGameMode()
{
	DefaultPawnClass = ANomadsCameraPawn::StaticClass();
	PlayerControllerClass = ANomadsRTSController::StaticClass();
	HUDClass = ANomadsHUD::StaticClass();
	TestUnitClass = ANomadsUnit::StaticClass();

	// A hard link: what the asset points to is in the packaged game. Optional: without it the numbers in the class apply.
	static ConstructorHelpers::FObjectFinderOptional<UNomadsCampSettings> Camp(TEXT("/Game/Nomads/Data/DA_NomadsCamp.DA_NomadsCamp"));
	CampSettings = Camp.Get();
}

void ANomadsGameMode::StartPlay()
{
	Super::StartPlay();
	StartTribe();
}

void ANomadsGameMode::StartTribe()
{
	FVector Centre = FVector::ZeroVector;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Centre = It->GetActorLocation() + TestUnitOffset;
		break;
	}
	SpawnNomads(NumTestUnits, Centre);
	RandomiseMorphs();
}

void ANomadsGameMode::RandomiseMorphs()
{
	if (!bRandomMorphsOnStart)
	{
		return;
	}

	// Every nomad in the world, in numbered order so a fixed seed always deals the same coat to the same nomad.
	TArray<ANomadsUnit*> Units;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		Units.Add(*It);
	}
	Units.Sort([](const ANomadsUnit& A, const ANomadsUnit& B) { return A.GetNomadNumber() < B.GetNomadNumber(); });

	int32 Seed = MorphSeed;
	if (Seed == 0)
	{
		FRandomStream Fresh;
		Fresh.GenerateNewSeed();
		Seed = Fresh.GetCurrentSeed();
		if (Seed == 0)
		{
			Seed = 1;
		}
	}

	int32 Count = 0;
	for (int32 i = 0; i < Units.Num(); ++i)
	{
		UNomadBipedAppearanceComponent* Look = Units[i] ? Units[i]->GetAppearance() : nullptr;
		if (!Look)
		{
			continue;
		}
		// One stream per nomad, in the Gen Tool's morph seed domain (never touches the body-gene rolls).
		FRandomStream Stream(static_cast<int32>(static_cast<uint32>(Seed) ^ NomadMorph::SeedDomain ^ (static_cast<uint32>(i) * 0x9E3779B1u)));
		Look->RandomiseMorphFromStream(Stream);
		++Count;
	}
	UE_LOG(LogNomads, Log, TEXT("Random morphs: %d nomads, seed %d%s"), Count, Seed, MorphSeed == 0 ? TEXT(" (random; set Morph Seed to repeat)") : TEXT(""));
}

int32 ANomadsGameMode::SpawnNomads(int32 Count, const FVector& Centre)
{
	if (Count <= 0 || !TestUnitClass)
	{
		return 0;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	const float HalfHeight = GetDefault<ANomadsUnit>(TestUnitClass)->GetSimpleCollisionHalfHeight();

	// Square block of units around Centre.
	const int32 Columns = FMath::CeilToInt(FMath::Sqrt(static_cast<float>(Count)));
	int32 Spawned = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Row = i / Columns;
		const int32 Col = i % Columns;
		FVector Location = Centre + FVector((Row - (Columns - 1) * 0.5f) * TestUnitSpacing,
		                                    (Col - (Columns - 1) * 0.5f) * TestUnitSpacing, 0.0f);

		// Put the unit's feet on the NavMesh, so it starts somewhere it can walk from.
		FNavLocation NavLocation;
		if (NavSys && NavSys->ProjectPointToNavigation(Location, NavLocation, SpawnNavSnapExtent))
		{
			Location = NavLocation.Location + FVector(0.0f, 0.0f, HalfHeight + 2.0f);
		}

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (GetWorld()->SpawnActor<ANomadsUnit>(TestUnitClass, Location, FRotator::ZeroRotator, Params))
		{
			++Spawned;
		}
	}
	UE_LOG(LogNomads, Log, TEXT("Spawned %d/%d test units around %s"), Spawned, Count, *Centre.ToString());
	return Spawned;
}
