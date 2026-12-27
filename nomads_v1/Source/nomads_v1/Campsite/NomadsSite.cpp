#include "Campsite/NomadsSite.h"

// The building logic of a site: materials, work, fuel, who works there.
// Empty for now (first header build). Owner after it: the Search and sites lane.

int32 ANomadsSite::GetMissing(ENomadsResourceType Type) const { return 0; }
int32 ANomadsSite::Deliver(ENomadsResourceType Type, int32 Count) { return 0; }
void ANomadsSite::AddWork(float Seconds) {}
float ANomadsSite::GetProgress() const { return 0.0f; }
bool ANomadsSite::IsBurning() const { return false; }
float ANomadsSite::GetFuel() const { return 0.0f; }
void ANomadsSite::SetFuel(float Days) {}
bool ANomadsSite::AddNomad(ANomadsUnit* Unit, bool bByPlayer) { return false; }
void ANomadsSite::RemoveNomad(ANomadsUnit* Unit) {}
TArray<ANomadsUnit*> ANomadsSite::GetNomads() const { return TArray<ANomadsUnit*>(); }
int32 ANomadsSite::GetNomadCount() const { return 0; }
int32 ANomadsSite::GetMaxNomads() const { return 0; }
void ANomadsSite::SetMaxNomads(int32 Count) {}
void ANomadsSite::Tick(float DeltaSeconds) { Super::Tick(DeltaSeconds); }
