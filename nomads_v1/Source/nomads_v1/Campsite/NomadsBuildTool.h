#pragma once

#include "CoreMinimal.h"
#include "Campsite/NomadsSite.h" // ENomadsSiteKind

class UStaticMeshComponent;

/**
 * Shared by the placement preview (controller) and the marked site (MS4 T2): how a kind of site looks, how much ground
 * it takes, and where it may stand. Notes: Notes/build-menu.md.
 */
namespace NomadsBuild
{
	/** Radius (cm) a site of this kind takes up on the ground. */
	float GetFootprintRadius(const UObject* WorldContext, ENomadsSiteKind Kind);

	/** Gives Mesh the campfire's or stockpile's shape and scale. Uses the Blueprint set in DA_NomadsCamp. */
	void SetSiteShape(const UObject* WorldContext, UStaticMeshComponent& Mesh, ENomadsSiteKind Kind);

	/** Puts the see-through material (GhostMaterial) on every part of Mesh, with this colour. */
	void Tint(const UObject* WorldContext, UStaticMeshComponent& Mesh, const FLinearColor& Color, float Opacity);

	/** Point moved onto the ground below (or above) it. False = no walkable ground there. */
	bool SnapToGround(const UObject* WorldContext, FVector& InOutPoint);

	/** Seen or remembered, flat walkable ground, nothing else on it, and a nomad can walk there. */
	bool CanPlace(const UObject* WorldContext, ENomadsSiteKind Kind, FVector Point);
}
