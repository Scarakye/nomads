#pragma once

#include "CoreMinimal.h"

/**
 * The ground the player painted into the campsite zone (MS4 T5): 1 m cells in world coordinates.
 * Only data. UNomadsCampsite holds one; the circles around sites are kept apart, so erasing never touches them.
 * Height is ignored.
 */
struct NOMADS_V1_API FNomadsPaintedArea
{
	static constexpr float CellSize = 100.0f;

	static FIntPoint CellAt(const FVector& Point)
	{
		return FIntPoint(FMath::FloorToInt(Point.X / CellSize), FMath::FloorToInt(Point.Y / CellSize));
	}
	/** Middle of a cell, at height 0. */
	static FVector CellCentre(const FIntPoint& Cell)
	{
		return FVector((Cell.X + 0.5f) * CellSize, (Cell.Y + 0.5f) * CellSize, 0.0f);
	}

	/** Adds every cell whose middle is within Radius (cm) of Point. True = something changed. */
	bool Paint(const FVector& Point, float Radius);
	/** Takes those cells away. True = something changed. */
	bool Erase(const FVector& Point, float Radius);
	bool Contains(const FVector& Point) const;
	void Clear();

	bool IsEmpty() const { return Cells.IsEmpty(); }
	const TSet<FIntPoint>& GetCells() const { return Cells; }

private:
	TSet<FIntPoint> Cells;
};
