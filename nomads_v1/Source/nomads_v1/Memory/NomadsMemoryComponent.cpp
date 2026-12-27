#include "Memory/NomadsMemoryComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NomadsEnvProp.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsUnit.h"
#include "Search/NomadsSearchComponent.h"
#include "Status/NomadsStatusArea.h"
#include "Status/NomadsStatusComponent.h"

namespace NomadsMemoryPrivate
{
	template <class T>
	void AddPoints(UWorld& World, TArray<FNomadsPointOfInterest>& OutPoints)
	{
		for (TActorIterator<T> It(&World); It; ++It)
		{
			OutPoints.Add({ *It, UNomadsMemoryComponent::GetBoundsFromAbove(**It) });
		}
	}
}

FString UNomadsMemoryComponent::GetPointName(const AActor& Actor)
{
	if (const ANomadsResource* Resource = Cast<ANomadsResource>(&Actor))
	{
		if (Resource->IsWorkSite())
		{
			return TEXT("Point of interest");
		}
		// The thing that stands there, not what it gives. Each type has one kind of object so far.
		switch (Resource->GetResourceType())
		{
		case ENomadsResourceType::Wood:   return TEXT("Tree");
		case ENomadsResourceType::Plants: return TEXT("Grass");
		default:                          return ANomadsResource::GetResourceTypeName(Resource->GetResourceType()); // Rock, Water
		}
	}
	if (Actor.IsA<ANomadsResourcePatch>())
	{
		return TEXT("Stockpile");
	}
	if (const ANomadsStatusArea* Area = Cast<ANomadsStatusArea>(&Actor))
	{
		return UNomadsStatusComponent::GetEffectName(Area->GetEffect()) + TEXT(" area");
	}
	if (const ANomadsEnvProp* Prop = Cast<ANomadsEnvProp>(&Actor))
	{
		return !Prop->GetPropName().IsEmpty() ? Prop->GetPropName().ToString()
			: FString(Prop->IsLightSource() ? TEXT("Campfire") : TEXT("Landmark"));
	}
	return TEXT("Something");
}

UNomadsMemoryComponent::UNomadsMemoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // ANomadsDiscovery calls Look
}

void UNomadsMemoryComponent::FindPointsOfInterest(UWorld& World, TArray<FNomadsPointOfInterest>& OutPoints)
{
	using namespace NomadsMemoryPrivate;
	AddPoints<ANomadsResource>(World, OutPoints);
	AddPoints<ANomadsResourcePatch>(World, OutPoints);
	AddPoints<ANomadsEnvProp>(World, OutPoints);
	AddPoints<ANomadsStatusArea>(World, OutPoints);
}

FBox2D UNomadsMemoryComponent::GetBoundsFromAbove(const AActor& Actor)
{
	FBox Box(ForceInit);
	if (Actor.IsA<ANomadsStatusArea>())
	{
		// The area itself counts, also when its placeholder floor slab is switched off.
		if (const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Actor.GetRootComponent()))
		{
			Box = Root->Bounds.GetBox();
		}
	}
	else
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Actor);
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			// Hidden parts: the placeholder behind the real art, Editor previews.
			if (Mesh->IsRegistered() && Mesh->IsVisible() && !Mesh->bHiddenInGame && Mesh->GetStaticMesh())
			{
				Box += Mesh->Bounds.GetBox();
			}
		}
	}
	if (!Box.IsValid)
	{
		Box = FBox(Actor.GetActorLocation(), Actor.GetActorLocation());
	}
	return FBox2D(FVector2D(Box.Min), FVector2D(Box.Max));
}

void UNomadsMemoryComponent::Look(const FVector2D& Eye, float Radius, TConstArrayView<FNomadsPointOfInterest> Points)
{
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const double RadiusSq = FMath::Square(static_cast<double>(Radius));

	for (TPair<TObjectKey<AActor>, FNomadsMemory>& Pair : Memories)
	{
		Pair.Value.bInView = false;
	}

	for (const FNomadsPointOfInterest& Point : Points)
	{
		if (Point.Bounds.ComputeSquaredDistanceToPoint(Eye) > RadiusSq)
		{
			continue;
		}
		const TObjectKey<AActor> Key(Point.Actor);
		FNomadsMemory* Memory = Memories.Find(Key);
		if (!Memory)
		{
			Memory = &Memories.Add(Key);
			Memory->Name = GetPointName(*Point.Actor);
			Memory->FirstSeen = Now;
			NamesToLog.Add(Memory->Name);
		}
		const ANomadsResource* Resource = Cast<ANomadsResource>(Point.Actor);
		Memory->Amount = Resource && !Resource->IsWorkSite() ? Resource->GetAmount() : -1;
		Memory->Bounds = Point.Bounds;
		Memory->Location = Point.Bounds.GetCenter();
		Memory->LastSeen = Now;
		Memory->bInView = true;
	}

	// The place is in view but the thing isn't there any more: forget it.
	for (auto It = Memories.CreateIterator(); It; ++It)
	{
		if (!It.Value().bInView && !It.Key().ResolveObjectPtr()
			&& It.Value().Bounds.ComputeSquaredDistanceToPoint(Eye) <= RadiusSq)
		{
			It.RemoveCurrent();
		}
	}

	LogNewMemories(Now);
}

void UNomadsMemoryComponent::LogNewMemories(double Now)
{
	if (NamesToLog.IsEmpty() || (LastLogTime >= 0.0 && Now - LastLogTime < LogPauseSeconds))
	{
		return;
	}

	// "Remembers Tree x3, Stockpile"
	TMap<FString, int32> Counts;
	for (const FString& Name : NamesToLog)
	{
		++Counts.FindOrAdd(Name);
	}
	TArray<FString> Parts;
	for (const TPair<FString, int32>& Pair : Counts)
	{
		Parts.Add(Pair.Value > 1 ? FString::Printf(TEXT("%s x%d"), *Pair.Key, Pair.Value) : Pair.Key);
	}
	if (const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner()))
	{
		Unit->AddLogEntry(TEXT("Remembers ") + FString::Join(Parts, TEXT(", ")));
	}
	NamesToLog.Reset();
	LastLogTime = Now;
}

void UNomadsMemoryComponent::ForgetEverything()
{
	Memories.Reset();
	NamesToLog.Reset();
}

TMap<TObjectKey<AActor>, FNomadsMemory> UNomadsMemoryComponent::TakeMemories()
{
	TMap<TObjectKey<AActor>, FNomadsMemory> Taken = MoveTemp(Memories);
	ForgetEverything();
	if (UNomadsSearchComponent* Search = GetOwner()->FindComponentByClass<UNomadsSearchComponent>())
	{
		Search->ForgetGround(); // a new map: nothing of it has been seen
	}
	return Taken;
}

void UNomadsMemoryComponent::RestoreMemories(TMap<TObjectKey<AActor>, FNomadsMemory>&& Known)
{
	for (TPair<TObjectKey<AActor>, FNomadsMemory>& Pair : Known)
	{
		Pair.Value.bInView = false; // the next look decides
	}
	Known.Append(MoveTemp(Memories)); // what it has seen since is newer
	Memories = MoveTemp(Known);
}

void UNomadsMemoryComponent::RememberEverything()
{
	TArray<FNomadsPointOfInterest> Points;
	FindPointsOfInterest(*GetWorld(), Points);
	Look(FVector2D(GetOwner()->GetActorLocation()), 1.0e7f, Points);
}

bool UNomadsMemoryComponent::Remembers(const AActor* Actor) const
{
	return Actor && Memories.Contains(TObjectKey<AActor>(Actor));
}

TArray<FNomadsMemory> UNomadsMemoryComponent::GetMemories() const
{
	TArray<FNomadsMemory> Result;
	Memories.GenerateValueArray(Result);
	// Things in view share the same LastSeen: the newest discovery comes first, because the HUD cuts the end of a long list.
	Result.StableSort([](const FNomadsMemory& A, const FNomadsMemory& B)
	{
		return A.LastSeen != B.LastSeen ? A.LastSeen > B.LastSeen : A.FirstSeen > B.FirstSeen;
	});
	return Result;
}

FText UNomadsMemoryComponent::GetSidePanelTitle() const
{
	return FText::FromString(TEXT("Memories")); // must match the HUD tab's name exactly
}

void UNomadsMemoryComponent::GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const
{
	const AActor* Nomad = GetOwner();
	if (!Nomad)
	{
		return;
	}
	const FVector2D Here(Nomad->GetActorLocation());

	// One line per kind of thing, as three columns: "Tree:"  "Count: 6"  "Closest: 23 m".
	struct FKind { int32 Seen = 0; double DistanceSq = 0.0; const FNomadsMemory* Nearest = nullptr; };
	TMap<FString, FKind> Kinds;
	for (const TPair<TObjectKey<AActor>, FNomadsMemory>& Pair : Memories)
	{
		FKind& Kind = Kinds.FindOrAdd(Pair.Value.Name);
		++Kind.Seen;
		const double DistanceSq = Pair.Value.Bounds.ComputeSquaredDistanceToPoint(Here);
		if (!Kind.Nearest || DistanceSq < Kind.DistanceSq)
		{
			Kind.Nearest = &Pair.Value;
			Kind.DistanceSq = DistanceSq;
		}
	}
	Kinds.KeySort(TLess<FString>()); // by name, so lines don't swap places while the nomad walks

	for (const TPair<FString, FKind>& Pair : Kinds)
	{
		FNomadsPanelLine Line;
		Line.Columns = { Pair.Key + TEXT(":"), FString::Printf(TEXT("Count: %d"), Pair.Value.Seen),
			FString::Printf(TEXT("Closest: %d m"), FMath::RoundToInt32(FMath::Sqrt(Pair.Value.DistanceSq) / 100.0)) };
		Line.Text = FString::Join(Line.Columns, TEXT(" "));
		Line.Color = Pair.Value.Nearest->bInView ? FColor::White : FColor(170, 170, 170);
		OutLines.Add(MoveTemp(Line));
	}
}
