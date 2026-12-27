#include "Campsite/NomadsSite.h"

#include "Components/StaticMeshComponent.h"

// Creating, finding, finishing and removing a site, and its look. Owner: the Build menu lane.
// Empty for now (first header build).

ANomadsSite::ANomadsSite()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
}

ANomadsSite* ANomadsSite::Designate(const UObject* WorldContext, ENomadsSiteKind SiteKind, FVector Location) { return nullptr; }
ANomadsSite* ANomadsSite::FindFor(const AActor* Actor) { return nullptr; }
float ANomadsSite::GetFootprintRadius() const { return 0.0f; }
void ANomadsSite::Finish() {}
void ANomadsSite::Remove() {}
void ANomadsSite::BeginPlay() { Super::BeginPlay(); }
void ANomadsSite::EndPlay(const EEndPlayReason::Type Reason) { Super::EndPlay(Reason); }
