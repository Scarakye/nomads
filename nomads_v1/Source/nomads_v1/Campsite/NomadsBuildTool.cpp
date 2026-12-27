#include "Campsite/NomadsBuildTool.h"

#include "Campsite/NomadsCampSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Discovery/NomadsDiscovery.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NavigationSystem.h"
#include "NomadsEnvProp.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsUnit.h"

namespace
{
	/** Used while DA_NomadsCamp names no Blueprint: half the medium campfire, and BP_ResourcePatch's radius. */
	constexpr float FallbackCampfireRadius = 91.0f;
	constexpr float FallbackStockpileRadius = 200.0f;

	/** How far to each side the NavMesh may be and still count as "this spot is walkable". */
	constexpr float NavReach = 25.0f;
	constexpr float NavHeightSearch = 300.0f;

	const ANomadsResourcePatch* PatchDefaults(const UNomadsCampSettings& Settings)
	{
		return Settings.StockpileClass ? Settings.StockpileClass->GetDefaultObject<ANomadsResourcePatch>() : nullptr;
	}

	const UStaticMeshComponent* CampfireDefaultMesh(const UNomadsCampSettings& Settings)
	{
		return Settings.CampfireClass ? Settings.CampfireClass->GetDefaultObject<AActor>()->FindComponentByClass<UStaticMeshComponent>() : nullptr;
	}

	/** The disc art of a stockpile is a protected property of the patch class: read it by name. */
	UStaticMesh* StockpileDiscMesh(const ANomadsResourcePatch& Patch)
	{
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(Patch.GetClass(), TEXT("DiscDisplayMesh"));
		return Property ? Cast<UStaticMesh>(Property->GetObjectPropertyValue_InContainer(&Patch)) : nullptr;
	}

	/** Flat distance from a point to the outline of a box (0 inside it). */
	double FlatDistance(const FBox& Box, const FVector& Point)
	{
		const double X = FMath::Max3(Box.Min.X - Point.X, 0.0, Point.X - Box.Max.X);
		const double Y = FMath::Max3(Box.Min.Y - Point.Y, 0.0, Point.Y - Box.Max.Y);
		return FMath::Sqrt(X * X + Y * Y);
	}

	/** Something already stands within Radius of Point. */
	bool IsTaken(UWorld& World, const FVector& Point, float Radius)
	{
		// By bounds, not by actor location: a pond's origin is at its corner.
		for (TActorIterator<ANomadsResource> It(&World); It; ++It)
		{
			if (FlatDistance(It->GetComponentsBoundingBox(), Point) < Radius)
			{
				return true;
			}
		}
		for (TActorIterator<ANomadsSite> It(&World); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), Point) < Radius + It->GetFootprintRadius())
			{
				return true;
			}
		}
		// Fires and stockpiles that stand in a level without a site (the Gym).
		for (TActorIterator<ANomadsResourcePatch> It(&World); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), Point) < Radius + It->GetRadius())
			{
				return true;
			}
		}
		for (TActorIterator<ANomadsEnvProp> It(&World); It; ++It)
		{
			if (It->IsLightSource() && FlatDistance(It->GetComponentsBoundingBox(), Point) < Radius)
			{
				return true;
			}
		}
		return false;
	}

	/** At least one living nomad has a complete path to Point. No nomads = yes (empty test levels). */
	bool CanSomeoneWalkTo(UWorld& World, UNavigationSystemV1& Nav, const FVector& Point)
	{
		const ANavigationData* NavData = Nav.GetDefaultNavDataInstance();
		bool bAnyNomad = false;
		for (TActorIterator<ANomadsUnit> It(&World); It && NavData; ++It)
		{
			if (It->IsDead())
			{
				continue;
			}
			bAnyNomad = true;
			if (Nav.TestPathSync(FPathFindingQuery(nullptr, *NavData, It->GetNavAgentLocation(), Point)))
			{
				return true;
			}
		}
		return !bAnyNomad;
	}
}

float NomadsBuild::GetFootprintRadius(const UObject* WorldContext, ENomadsSiteKind Kind)
{
	const UNomadsCampSettings& Settings = *UNomadsCampSettings::Get(WorldContext);
	if (Kind == ENomadsSiteKind::Stockpile)
	{
		const ANomadsResourcePatch* Patch = PatchDefaults(Settings);
		return Patch ? Patch->GetRadius() : FallbackStockpileRadius;
	}
	const UStaticMeshComponent* Fire = CampfireDefaultMesh(Settings);
	if (!Fire || !Fire->GetStaticMesh())
	{
		return FallbackCampfireRadius;
	}
	const FVector Extent = Fire->GetStaticMesh()->GetBounds().BoxExtent * Fire->GetRelativeScale3D().GetAbs();
	return FMath::Max(Extent.X, Extent.Y);
}

void NomadsBuild::SetSiteShape(const UObject* WorldContext, UStaticMeshComponent& Mesh, ENomadsSiteKind Kind)
{
	const UNomadsCampSettings& Settings = *UNomadsCampSettings::Get(WorldContext);
	UStaticMesh* Shape = nullptr;
	FVector Scale = FVector::OneVector;
	if (Kind == ENomadsSiteKind::Campfire)
	{
		if (const UStaticMeshComponent* Fire = CampfireDefaultMesh(Settings))
		{
			Shape = Fire->GetStaticMesh();
			Scale = Fire->GetRelativeScale3D();
		}
	}
	else if (const ANomadsResourcePatch* Patch = PatchDefaults(Settings))
	{
		Shape = StockpileDiscMesh(*Patch);
		if (Shape)
		{
			// Same scaling as ANomadsResourcePatch::OnConstruction: sideways to the patch's radius.
			const FVector Extent = Shape->GetBounds().BoxExtent;
			const float Side = Patch->GetRadius() / FMath::Max(1.0f, FMath::Max(Extent.X, Extent.Y));
			Scale = FVector(Side, Side, 1.0f);
		}
	}

	if (!Shape)
	{
		// Placeholder: a flat engine cylinder (100 cm across) as wide as the footprint.
		Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		const float Width = GetFootprintRadius(WorldContext, Kind) * 2.0f / 100.0f;
		Scale = FVector(Width, Width, 0.1f);
	}
	Mesh.SetStaticMesh(Shape);
	Mesh.SetWorldScale3D(Scale);
}

void NomadsBuild::Tint(const UObject* WorldContext, UStaticMeshComponent& Mesh, const FLinearColor& Color, float Opacity)
{
	UMaterialInterface* Ghost = UNomadsCampSettings::Get(WorldContext)->GhostMaterial;
	if (!Ghost)
	{
		// Empty art slot: the engine's plain material takes the colour (opaque) until the see-through one is set.
		Ghost = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	for (int32 Slot = 0; Slot < Mesh.GetNumMaterials(); ++Slot)
	{
		UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Mesh.GetMaterial(Slot));
		if (!Instance || Instance->Parent != Ghost)
		{
			Instance = UMaterialInstanceDynamic::Create(Ghost, &Mesh);
			Mesh.SetMaterial(Slot, Instance);
		}
		Instance->SetVectorParameterValue(TEXT("Color"), Color);
		Instance->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	}
}

bool NomadsBuild::SnapToGround(const UObject* WorldContext, FVector& InOutPoint)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
	FNavLocation OnNav;
	if (!Nav || !Nav->ProjectPointToNavigation(InOutPoint, OnNav, FVector(NavReach, NavReach, NavHeightSearch)))
	{
		return false;
	}
	InOutPoint = OnNav.Location;
	// The NavMesh floats a few cm above the ground: the trace finds the ground itself.
	FHitResult Ground;
	if (World->LineTraceSingleByObjectType(Ground, InOutPoint + FVector(0, 0, 50), InOutPoint - FVector(0, 0, 100),
		FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		InOutPoint.Z = Ground.ImpactPoint.Z;
	}
	return true;
}

bool NomadsBuild::CanPlace(const UObject* WorldContext, ENomadsSiteKind Kind, FVector Point)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
	if (!Nav)
	{
		return false;
	}

	// The middle and 8 points on the rim must all be walkable and nearly level: that rules out water, slopes,
	// cliffs, the map's edge, trees and rocks in one test.
	const float Radius = GetFootprintRadius(WorldContext, Kind);
	const FVector Reach(NavReach, NavReach, NavHeightSearch);
	FNavLocation Middle;
	if (!Nav->ProjectPointToNavigation(Point, Middle, Reach) || !ANomadsDiscovery::CanSeePoint(WorldContext, Middle.Location))
	{
		return false;
	}
	double Low = Middle.Location.Z;
	double High = Middle.Location.Z;
	for (int32 Step = 0; Step < 8; ++Step)
	{
		const float Angle = Step * UE_PI / 4.0f;
		FNavLocation Rim;
		if (!Nav->ProjectPointToNavigation(Middle.Location + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0) * Radius, Rim, Reach))
		{
			return false;
		}
		Low = FMath::Min(Low, Rim.Location.Z);
		High = FMath::Max(High, Rim.Location.Z);
	}
	return High - Low <= UNomadsCampSettings::Get(WorldContext)->MaxHeightDifference
		&& !IsTaken(*World, Middle.Location, Radius)
		&& CanSomeoneWalkTo(*World, *Nav, Middle.Location);
}
