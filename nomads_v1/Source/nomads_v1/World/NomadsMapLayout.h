#pragma once

#include "CoreMinimal.h"
#include "NomadsWorldTypes.h"
#include "Status/NomadsStatusTypes.h"

/**
 * A map as plain data, before anything is built: 32 x 24 cells of 4 m, ramps, and a list of things.
 * No level needed, so a script can check many maps at once. ANomadsMap turns it into ground and actors.
 * Cell (X, Y): X counts north, Y counts east. The middle of the map is the world origin.
 */
namespace NomadsMap
{
	constexpr int32 SizeX = 32;
	constexpr int32 SizeY = 24;
	constexpr float Cell = 400.0f;
	/** Height of one tier. A ramp climbs one tier over two cells. */
	constexpr float Tier = 400.0f;
	/** How deep a pond's floor lies below the ground around it. */
	constexpr float PondDepth = 100.0f;
	/** Cells along every edge that can be seen but not walked on. */
	constexpr int32 Ring = 1;

	inline FVector2D MapMin() { return FVector2D(SizeX, SizeY) * Cell * -0.5; }
	inline FVector2D MapSize() { return FVector2D(SizeX, SizeY) * Cell; }

	/** One step in this direction, in cells or maps. */
	inline FIntPoint Step(ENomadsMapEdge Edge)
	{
		switch (Edge)
		{
		case ENomadsMapEdge::North: return FIntPoint(1, 0);
		case ENomadsMapEdge::East:  return FIntPoint(0, 1);
		case ENomadsMapEdge::South: return FIntPoint(-1, 0);
		default:                    return FIntPoint(0, -1);
		}
	}
	inline ENomadsMapEdge Opposite(ENomadsMapEdge Edge) { return static_cast<ENomadsMapEdge>((static_cast<uint8>(Edge) + 2) % 4); }
	/** Yaw that looks in this direction. */
	inline float Yaw(ENomadsMapEdge Edge) { return static_cast<uint8>(Edge) * 90.0f; }
}

enum class ENomadsGroundKind : uint8
{
	Grass,
	Forest,
	Dirt
};

struct FNomadsMapCell
{
	uint8 Tier = 0;
	ENomadsGroundKind Ground = ENomadsGroundKind::Grass;
	bool bWater = false;
	/** Covered by a ramp. Its Tier is the lower one. */
	bool bRamp = false;
};

/** Climbs one tier in direction Up. */
struct FNomadsMapRamp
{
	/** Its cells: Min to Max, Max not included. Two cells long, one or more wide. */
	FIntRect Cells;
	ENomadsMapEdge Up = ENomadsMapEdge::North;
};

enum class ENomadsMapThing : uint8
{
	Tree,
	Plant,
	Rock,
	Water,
	Reeds,
	Campfire,
	Stockpile,
	StatusArea
};

struct FNomadsMapThing
{
	ENomadsMapThing Kind = ENomadsMapThing::Tree;
	/** Which class from the list in DA_NomadsWorld: 0 = small. */
	int32 Size = 0;
	/** On the ground, middle of the thing. */
	FVector Location = FVector::ZeroVector;
	float Yaw = 0.0f;
	/** Status areas only. */
	ENomadsStatusEffect Effect = ENomadsStatusEffect::Wet;
	FVector2D HalfSize = FVector2D(400.0, 400.0);
};

struct FNomadsMapLayout
{
	TArray<FNomadsMapCell> Cells;
	TArray<FNomadsMapRamp> Ramps;
	/** A thing's number in this list never changes: memories and amounts of a visited map are kept by it. */
	TArray<FNomadsMapThing> Things;
	/** Where a new tribe starts: flat, near water. */
	FVector Camp = FVector::ZeroVector;
	/** Per edge: where the tribe leaves and arrives, just inside the ring. 20 m wide and 16 m deep are free around it. */
	FVector Gates[4];
	/** How many maps were rolled until this one was good. */
	int32 Tries = 1;

	FNomadsMapLayout() { Cells.SetNum(NomadsMap::SizeX * NomadsMap::SizeY); }

	static bool IsInside(FIntPoint P) { return P.X >= 0 && P.Y >= 0 && P.X < NomadsMap::SizeX && P.Y < NomadsMap::SizeY; }
	FNomadsMapCell& At(FIntPoint P) { return Cells[P.Y * NomadsMap::SizeX + P.X]; }
	const FNomadsMapCell& At(FIntPoint P) const { return Cells[P.Y * NomadsMap::SizeX + P.X]; }
	/** Middle of a cell, on its ground. */
	FVector CellCentre(FIntPoint P) const;
	/** The cell under a world position, kept inside the map. */
	static FIntPoint CellAt(const FVector& Location);

	void FillTier(const FIntRect& Area, uint8 Tier);
	void FillGround(const FIntRect& Area, ENomadsGroundKind Ground);
	void AddRamp(const FIntRect& Area, ENomadsMapEdge Up);
	/** A pond of 4 x 3 cells from Min on, or 3 x 4 when turned. */
	void AddPond(FIntPoint Min, bool bTurned);
	FNomadsMapThing& AddThing(ENomadsMapThing Kind, FIntPoint Cell, int32 Size = 0, float Yaw = 0.0f);
	void PutGatesInTheMiddle();

	/** Things nobody can walk through. */
	static bool IsSolid(ENomadsMapThing Kind)
	{
		return Kind == ENomadsMapThing::Tree || Kind == ENomadsMapThing::Rock || Kind == ENomadsMapThing::Campfire;
	}
	/** Per cell: can the tribe walk there from the camp? A cell with something solid counts as closed, so this is on the safe side. */
	TArray<bool> FindReachable() const;
	/** Walks over the finished map on paper. Empty = good, else what is wrong with it. Up to a quarter of the smallest amounts may be missing. */
	FString FindProblem(const FNomadsMapAmounts& Amounts) const;
	bool IsSameAs(const FNomadsMapLayout& Other) const;
	/** Do the outermost cells of this map's edge look like those of the neighbour behind it? */
	bool MatchesNeighbour(const FNomadsMapLayout& Neighbour, ENomadsMapEdge Edge) const;
};

/** Works out a map from the world seed and the map's place. Same input = same map. */
struct FNomadsMapGenerator
{
	/** In NomadsMapGenerator.cpp. StartReach: the start spot is at most this far (cm) from the middle of the map. */
	static FNomadsMapLayout Generate(int32 WorldSeed, FIntPoint Map, const FNomadsMapAmounts& Amounts, float StartReach);
};
