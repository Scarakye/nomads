#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsSite.h"
#include "Engine/World.h"
#include "RTS/NomadsGameMode.h"

const UNomadsCampSettings* UNomadsCampSettings::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const ANomadsGameMode* GameMode = World ? World->GetAuthGameMode<ANomadsGameMode>() : nullptr;
	const UNomadsCampSettings* Settings = GameMode ? GameMode->GetCampSettings() : nullptr;
	return Settings ? Settings : GetDefault<UNomadsCampSettings>();
}

int32 UNomadsCampSettings::GetDefaultMaxNomads(ENomadsSiteKind Kind) const
{
	return Kind == ENomadsSiteKind::Campfire ? CampfireMaxNomads : StockpileMaxNomads;
}
