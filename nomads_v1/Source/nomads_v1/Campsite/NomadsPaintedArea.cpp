#include "Campsite/NomadsPaintedArea.h"

namespace
{
	/** Calls Visit for every 1 m cell whose middle is within Radius of Point. Height is ignored. */
	template <typename TVisit>
	void ForCellsInCircle(const FVector& Point, float Radius, TVisit Visit)
	{
		const FIntPoint Low = FNomadsPaintedArea::CellAt(Point - FVector(Radius, Radius, 0));
		const FIntPoint High = FNomadsPaintedArea::CellAt(Point + FVector(Radius, Radius, 0));
		for (int32 X = Low.X; X <= High.X; ++X)
		{
			for (int32 Y = Low.Y; Y <= High.Y; ++Y)
			{
				if (FVector::DistSquared2D(FNomadsPaintedArea::CellCentre(FIntPoint(X, Y)), Point) <= FMath::Square(Radius))
				{
					Visit(FIntPoint(X, Y));
				}
			}
		}
	}
}

bool FNomadsPaintedArea::Paint(const FVector& Point, float Radius)
{
	const int32 Before = Cells.Num();
	ForCellsInCircle(Point, Radius, [this](const FIntPoint& Cell) { Cells.Add(Cell); });
	return Cells.Num() != Before;
}

bool FNomadsPaintedArea::Erase(const FVector& Point, float Radius)
{
	const int32 Before = Cells.Num();
	ForCellsInCircle(Point, Radius, [this](const FIntPoint& Cell) { Cells.Remove(Cell); });
	return Cells.Num() != Before;
}

bool FNomadsPaintedArea::Contains(const FVector& Point) const
{
	return Cells.Contains(CellAt(Point));
}

void FNomadsPaintedArea::Clear()
{
	Cells.Reset();
}
