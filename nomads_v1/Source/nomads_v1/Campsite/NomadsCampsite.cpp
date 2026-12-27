#include "Campsite/NomadsCampsite.h"
#include "Engine/World.h"

// Step 1 of MS4: empty functions that return harmless values, so the other lanes can build against the names.

UNomadsCampsite* UNomadsCampsite::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UNomadsCampsite>() : nullptr;
}

bool UNomadsCampsite::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UNomadsCampsite::HasZone() const
{
	return false;
}

bool UNomadsCampsite::IsInside(const FVector& Point) const
{
	return true;
}

bool UNomadsCampsite::IsActorInside(const AActor* Actor) const
{
	return true;
}

FVector UNomadsCampsite::GetClosestPointInside(const FVector& From) const
{
	return From;
}

bool UNomadsCampsite::FindRandomPointInside(const FVector& Near, float MaxDistance, FVector& OutPoint) const
{
	OutPoint = Near;
	return false;
}

void UNomadsCampsite::PaintZone(const FVector& Point, float Radius, bool bErase)
{
}

void UNomadsCampsite::SetZoneShown(bool bShown)
{
	bZoneShown = bShown;
}

void UNomadsCampsite::GetZoneEdge(TArray<FVector>& OutLines) const
{
	OutLines.Reset();
}

void UNomadsCampsite::DrawZoneEdge(AHUD& HUD) const
{
}

void UNomadsCampsite::AddSite(ANomadsSite* Site)
{
}

void UNomadsCampsite::ForgetSite(ANomadsSite* Site)
{
}

void UNomadsCampsite::RemoveSite(ANomadsSite* Site)
{
}

void UNomadsCampsite::NotifySiteFinished(ANomadsSite* Site)
{
}

TArray<ANomadsSite*> UNomadsCampsite::GetSites() const
{
	return TArray<ANomadsSite*>();
}

ANomadsSite* UNomadsCampsite::FindNearestSite(const FVector& From, ENomadsSiteKind Kind, bool bFinished) const
{
	return nullptr;
}

float UNomadsCampsite::GetPickUpSecondsPerUnit(const AActor* Resource) const
{
	return 0.0f;
}

ANomadsSite* UNomadsCampsite::CheatPlaceSite(ENomadsSiteKind Kind, const FVector& Location, bool bFinished)
{
	return nullptr;
}
