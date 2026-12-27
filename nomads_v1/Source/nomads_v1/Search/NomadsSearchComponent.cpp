#include "Search/NomadsSearchComponent.h"

// Stubs for the shared first build (MS4): every function returns a harmless value.

UNomadsSearchComponent::UNomadsSearchComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ANomadsResource* UNomadsSearchComponent::FindKnown(ENomadsResourceType Type, ENomadsSearchArea Area) const
{
	return nullptr;
}

bool UNomadsSearchComponent::ShouldSearch() const
{
	return false;
}

bool UNomadsSearchComponent::GetWanted(ENomadsResourceType& OutType) const
{
	return false;
}

bool UNomadsSearchComponent::GetExploreGoal(FVector& OutGoal)
{
	return false;
}

void UNomadsSearchComponent::BeginSearch()
{
}

void UNomadsSearchComponent::EndSearch(bool bGaveUp)
{
}

void UNomadsSearchComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}
