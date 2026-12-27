// A nomad and the campsite (MS4): building and feeding sites (T12, T13), living inside the zone (T6), evenings at the
// fire (T7, T9, T10). Notes: Notes/campsite-behaviour.md.
// Empty for now (first header build): every answer is "no", so nothing in the game changes yet.
#include "NomadsUnit.h"
#include "Campsite/NomadsSite.h"

// --- Building and feeding sites -----------------------------------------------------------------------------------

bool ANomadsUnit::JoinSite(ANomadsSite* Site, bool bByPlayer) { return false; }
void ANomadsUnit::LeaveSite() {}
bool ANomadsUnit::CanBePickedForSite(const ANomadsSite* Site) const { return false; }
void ANomadsUnit::PickNomadsForSite(ANomadsSite* Site) {}
bool ANomadsUnit::ShouldBuild() const { return false; }
int32 ANomadsUnit::GetUnclaimedForSite(const ANomadsSite* Site, ENomadsResourceType Type) const { return 0; }
bool ANomadsUnit::IsGatheringForSite() const { return false; }
ANomadsSite* ANomadsUnit::FindSiteForBag() const { return nullptr; }
int32 ANomadsUnit::DropOffAtSite(ANomadsSite* Site) { return 0; }
bool ANomadsUnit::IsInSiteReach(const ANomadsSite* Site) const { return false; }

// --- Living inside the zone ---------------------------------------------------------------------------------------

bool ANomadsUnit::MustStayInZone() const { return false; }
bool ANomadsUnit::MayChooseTarget(const AActor* Target) const { return true; }
bool ANomadsUnit::ShouldReturnToZone() const { return false; }
void ANomadsUnit::BeginZoneWalk() {}
void ANomadsUnit::EndZoneWalk() {}

// --- At the campfire ----------------------------------------------------------------------------------------------

bool ANomadsUnit::ShouldGoToFire() const { return false; }
bool ANomadsUnit::ClaimFirePlace(FVector& OutPlace, FVector& OutFire) { return false; }
bool ANomadsUnit::WantsToSleep() const { return false; }
