#include "World/NomadsWorldGameMode.h"

#include "Kismet/GameplayStatics.h"
#include "World/NomadsJourneySubsystem.h"

ANomadsWorldGameMode::ANomadsWorldGameMode()
{
	NumTestUnits = 6;
}

void ANomadsWorldGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (UNomadsJourneySubsystem* Journey = GetWorld()->GetSubsystem<UNomadsJourneySubsystem>())
	{
		Journey->Prepare(WorldData, UGameplayStatics::GetIntOption(Options, TEXT("Seed"), FixedWorldSeed));
	}
}

void ANomadsWorldGameMode::StartTribe()
{
	// Not yet: there is no ground. The journey calls SpawnTribeAt.
	if (UNomadsJourneySubsystem* Journey = GetWorld()->GetSubsystem<UNomadsJourneySubsystem>())
	{
		Journey->Begin();
	}
}

void ANomadsWorldGameMode::SpawnTribeAt(const FVector& Camp)
{
	SpawnNomads(NumTestUnits, Camp);
	RandomiseMorphs();
}
