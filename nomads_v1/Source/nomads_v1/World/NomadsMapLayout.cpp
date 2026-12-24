#include "World/NomadsMapLayout.h"

namespace NM = NomadsMap;

FVector FNomadsMapLayout::CellCentre(FIntPoint P) const
{
	return FVector(NM::MapMin() + (FVector2D(P) + FVector2D(0.5, 0.5)) * NM::Cell, At(P).Tier * NM::Tier);
}

FIntPoint FNomadsMapLayout::CellAt(const FVector& Location)
{
	const FVector2D InCells = (FVector2D(Location) - NM::MapMin()) / NM::Cell;
	return FIntPoint(FMath::Clamp(FMath::FloorToInt32(InCells.X), 0, NM::SizeX - 1), FMath::Clamp(FMath::FloorToInt32(InCells.Y), 0, NM::SizeY - 1));
}

void FNomadsMapLayout::FillTier(const FIntRect& Area, uint8 NewTier)
{
	for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
	{
		for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
		{
			At(FIntPoint(X, Y)).Tier = NewTier;
		}
	}
}

void FNomadsMapLayout::FillGround(const FIntRect& Area, ENomadsGroundKind Ground)
{
	for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
	{
		for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
		{
			At(FIntPoint(X, Y)).Ground = Ground;
		}
	}
}

void FNomadsMapLayout::AddRamp(const FIntRect& Area, ENomadsMapEdge Up)
{
	Ramps.Add({ Area, Up });
	for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
	{
		for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
		{
			At(FIntPoint(X, Y)).bRamp = true;
		}
	}
}

void FNomadsMapLayout::AddPond(FIntPoint Min, bool bTurned)
{
	const FIntPoint Size = bTurned ? FIntPoint(3, 4) : FIntPoint(4, 3);
	for (int32 Y = 0; Y < Size.Y; ++Y)
	{
		for (int32 X = 0; X < Size.X; ++X)
		{
			At(Min + FIntPoint(X, Y)).bWater = true;
		}
	}
	FNomadsMapThing& Pond = Things.AddDefaulted_GetRef();
	Pond.Kind = ENomadsMapThing::Water;
	Pond.Location = FVector(NM::MapMin() + (FVector2D(Min) + FVector2D(Size) * 0.5) * NM::Cell, At(Min).Tier * NM::Tier - NM::PondDepth);
	Pond.Yaw = bTurned ? 90.0f : 0.0f;
}

FNomadsMapThing& FNomadsMapLayout::AddThing(ENomadsMapThing Kind, FIntPoint CellPoint, int32 Size, float Yaw)
{
	FNomadsMapThing& Thing = Things.AddDefaulted_GetRef();
	Thing.Kind = Kind;
	Thing.Size = Size;
	Thing.Location = CellCentre(CellPoint);
	Thing.Yaw = Yaw;
	return Thing;
}

void FNomadsMapLayout::PutGatesInTheMiddle()
{
	Gates[static_cast<uint8>(ENomadsMapEdge::North)] = CellCentre(FIntPoint(NM::SizeX - 1 - NM::Ring, NM::SizeY / 2));
	Gates[static_cast<uint8>(ENomadsMapEdge::South)] = CellCentre(FIntPoint(NM::Ring, NM::SizeY / 2));
	Gates[static_cast<uint8>(ENomadsMapEdge::East)] = CellCentre(FIntPoint(NM::SizeX / 2, NM::SizeY - 1 - NM::Ring));
	Gates[static_cast<uint8>(ENomadsMapEdge::West)] = CellCentre(FIntPoint(NM::SizeX / 2, NM::Ring));
}

TArray<bool> FNomadsMapLayout::FindReachable() const
{
	// Two neighbouring cells are connected when the ground meets at the same height on their shared side. A ramp's ends lie
	// at its lower and upper tier; its flanks only meet the ramp cell next to them. Heights are in half tiers.
	struct FRampCell
	{
		int32 Up = -1; // -1 = no ramp
		int32 Half = 0; // 0 = lower cell, 1 = upper cell
	};
	TArray<FRampCell> RampCells;
	RampCells.SetNum(Cells.Num());
	for (const FNomadsMapRamp& Ramp : Ramps)
	{
		const FIntPoint Step = NM::Step(Ramp.Up);
		for (int32 Y = Ramp.Cells.Min.Y; Y < Ramp.Cells.Max.Y; ++Y)
		{
			for (int32 X = Ramp.Cells.Min.X; X < Ramp.Cells.Max.X; ++X)
			{
				const FIntPoint Before = FIntPoint(X, Y) - Step;
				FRampCell& RampCell = RampCells[Y * NM::SizeX + X];
				RampCell.Up = static_cast<int32>(Ramp.Up);
				RampCell.Half = Ramp.Cells.Contains(Before) ? 1 : 0; // Contains leaves Max out
			}
		}
	}
	auto SideHeight = [&](FIntPoint P, int32 Side)
	{
		const int32 Low = At(P).Tier * 2;
		const FRampCell& RampCell = RampCells[P.Y * NM::SizeX + P.X];
		if (RampCell.Up < 0)
		{
			return Low;
		}
		if (Side == RampCell.Up)
		{
			return Low + RampCell.Half + 1;
		}
		if (Side == (RampCell.Up + 2) % 4)
		{
			return Low + RampCell.Half;
		}
		return 1000 + RampCell.Up * 100 + Low * 10 + RampCell.Half;
	};

	TArray<bool> Closed;
	Closed.Init(false, Cells.Num());
	for (int32 i = 0; i < Cells.Num(); ++i)
	{
		const FIntPoint P(i % NM::SizeX, i / NM::SizeX);
		Closed[i] = Cells[i].bWater || P.X < NM::Ring || P.Y < NM::Ring || P.X >= NM::SizeX - NM::Ring || P.Y >= NM::SizeY - NM::Ring;
	}
	for (const FNomadsMapThing& Thing : Things)
	{
		if (IsSolid(Thing.Kind))
		{
			const FIntPoint P = CellAt(Thing.Location);
			Closed[P.Y * NM::SizeX + P.X] = true;
		}
	}

	TArray<bool> Reached;
	Reached.Init(false, Cells.Num());
	const FIntPoint Start = CellAt(Camp);
	TArray<FIntPoint> Open;
	if (!Closed[Start.Y * NM::SizeX + Start.X])
	{
		Reached[Start.Y * NM::SizeX + Start.X] = true;
		Open.Add(Start);
	}
	while (!Open.IsEmpty())
	{
		const FIntPoint P = Open.Pop();
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FIntPoint Next = P + NM::Step(static_cast<ENomadsMapEdge>(Side));
			const int32 NextIndex = Next.Y * NM::SizeX + Next.X;
			if (IsInside(Next) && !Reached[NextIndex] && !Closed[NextIndex] && SideHeight(P, Side) == SideHeight(Next, (Side + 2) % 4))
			{
				Reached[NextIndex] = true;
				Open.Add(Next);
			}
		}
	}
	return Reached;
}

FString FNomadsMapLayout::FindProblem(const FNomadsMapAmounts& Amounts) const
{
	const TArray<bool> Reached = FindReachable();
	auto IsReached = [&](FIntPoint P) { return IsInside(P) && Reached[P.Y * NM::SizeX + P.X]; };
	// Somebody can stand on it or right next to it, at the same height.
	auto IsInReach = [&](FIntPoint P)
	{
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FIntPoint Next = P + NM::Step(static_cast<ENomadsMapEdge>(Side));
			if (IsReached(Next) && !At(Next).bRamp && At(Next).Tier == At(P).Tier)
			{
				return true;
			}
		}
		return IsReached(P);
	};

	const FIntPoint CampCell = CellAt(Camp);
	for (int32 Y = -2; Y <= 2; ++Y)
	{
		for (int32 X = -2; X <= 2; ++X)
		{
			const FIntPoint P = CampCell + FIntPoint(X, Y);
			if (!IsInside(P) || At(P).Tier != At(CampCell).Tier || At(P).bRamp || At(P).bWater)
			{
				return TEXT("the camp isn't flat");
			}
		}
	}

	int32 Counts[8] = {};
	double NearestWater = TNumericLimits<double>::Max();
	double NearestPlant = TNumericLimits<double>::Max();
	for (int32 i = 0; i < Things.Num(); ++i)
	{
		const FNomadsMapThing& Thing = Things[i];
		++Counts[static_cast<uint8>(Thing.Kind)];
		bool bFound = false;
		if (Thing.Kind == ENomadsMapThing::Water)
		{
			// Any cell of the pond will do: the bank is next to it.
			const FVector2D Half = (Thing.Yaw == 0.0f ? FVector2D(2.0, 1.5) : FVector2D(1.5, 2.0)) * NM::Cell;
			const FIntPoint Min = CellAt(Thing.Location - FVector(Half - FVector2D(1.0, 1.0), 0.0));
			const FIntPoint Max = CellAt(Thing.Location + FVector(Half - FVector2D(1.0, 1.0), 0.0));
			for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
			{
				for (int32 X = Min.X; X <= Max.X; ++X)
				{
					bFound |= IsInReach(FIntPoint(X, Y));
				}
			}
			NearestWater = FMath::Min(NearestWater, FVector::Dist2D(Thing.Location, Camp));
		}
		else
		{
			bFound = IsInReach(CellAt(Thing.Location));
			if (Thing.Kind == ENomadsMapThing::Plant)
			{
				NearestPlant = FMath::Min(NearestPlant, FVector::Dist2D(Thing.Location, Camp));
			}
		}
		if (!bFound)
		{
			return FString::Printf(TEXT("no way to thing %d (kind %d) at %s"), i, static_cast<int32>(Thing.Kind), *Thing.Location.ToCompactString());
		}
	}

	auto Count = [&](ENomadsMapThing Kind) { return Counts[static_cast<uint8>(Kind)]; };
	if (Count(ENomadsMapThing::Campfire) != 1 || Count(ENomadsMapThing::Stockpile) != 1)
	{
		return TEXT("not one campfire and one stockpile");
	}
	auto Enough = [](int32 Smallest) { return FMath::DivideAndRoundUp(FMath::Max(0, Smallest) * 3, 4); };
	if (Count(ENomadsMapThing::Water) < 1 || Count(ENomadsMapThing::Tree) < Enough(Amounts.Groves.Min * Amounts.TreesPerGrove.Min)
		|| Count(ENomadsMapThing::Plant) < FMath::Max(1, Enough(Amounts.PlantPatches.Min * Amounts.PlantsPerPatch.Min))
		|| Count(ENomadsMapThing::Rock) < Enough(Amounts.Rocks.Min))
	{
		return FString::Printf(TEXT("too little: %d ponds, %d trees, %d plants, %d rocks"), Count(ENomadsMapThing::Water), Count(ENomadsMapThing::Tree),
			Count(ENomadsMapThing::Plant), Count(ENomadsMapThing::Rock));
	}
	if (NearestWater > 12.0 * NM::Cell || NearestPlant > 13.0 * NM::Cell)
	{
		return FString::Printf(TEXT("too far from the camp: water %.0f m, plants %.0f m"), NearestWater / 100.0, NearestPlant / 100.0);
	}

	for (int32 Edge = 0; Edge < 4; ++Edge)
	{
		const FIntPoint Inward = NM::Step(NM::Opposite(static_cast<ENomadsMapEdge>(Edge)));
		const FIntPoint Across(FMath::Abs(Inward.Y), FMath::Abs(Inward.X));
		for (int32 Row = 0; Row < 2; ++Row)
		{
			for (int32 Side = -1; Side <= 1; ++Side)
			{
				if (!IsReached(CellAt(Gates[Edge]) + Inward * Row + Across * Side))
				{
					return FString::Printf(TEXT("no way to edge %d"), Edge);
				}
			}
		}
	}
	return FString();
}

bool FNomadsMapLayout::IsSameAs(const FNomadsMapLayout& Other) const
{
	if (Ramps.Num() != Other.Ramps.Num() || Things.Num() != Other.Things.Num() || Camp != Other.Camp)
	{
		return false;
	}
	for (int32 i = 0; i < Cells.Num(); ++i)
	{
		const FNomadsMapCell& A = Cells[i];
		const FNomadsMapCell& B = Other.Cells[i];
		if (A.Tier != B.Tier || A.Ground != B.Ground || A.bWater != B.bWater || A.bRamp != B.bRamp)
		{
			return false;
		}
	}
	for (int32 i = 0; i < Ramps.Num(); ++i)
	{
		if (Ramps[i].Cells != Other.Ramps[i].Cells || Ramps[i].Up != Other.Ramps[i].Up)
		{
			return false;
		}
	}
	for (int32 i = 0; i < Things.Num(); ++i)
	{
		const FNomadsMapThing& A = Things[i];
		const FNomadsMapThing& B = Other.Things[i];
		if (A.Kind != B.Kind || A.Size != B.Size || A.Location != B.Location || A.Yaw != B.Yaw || A.Effect != B.Effect || A.HalfSize != B.HalfSize)
		{
			return false;
		}
	}
	return true;
}

bool FNomadsMapLayout::MatchesNeighbour(const FNomadsMapLayout& Neighbour, ENomadsMapEdge Edge) const
{
	const bool bNorthSouth = Edge == ENomadsMapEdge::North || Edge == ENomadsMapEdge::South;
	const int32 Length = bNorthSouth ? NM::SizeY : NM::SizeX;
	auto OnEdge = [bNorthSouth](ENomadsMapEdge Side, int32 i)
	{
		const bool bFar = Side == ENomadsMapEdge::North || Side == ENomadsMapEdge::East;
		return bNorthSouth ? FIntPoint(bFar ? NM::SizeX - 1 : 0, i) : FIntPoint(i, bFar ? NM::SizeY - 1 : 0);
	};
	for (int32 i = 0; i < Length; ++i)
	{
		const FNomadsMapCell& Mine = At(OnEdge(Edge, i));
		const FNomadsMapCell& Theirs = Neighbour.At(OnEdge(NM::Opposite(Edge), i));
		if (Mine.Tier != Theirs.Tier || Mine.Ground != Theirs.Ground)
		{
			return false;
		}
	}
	return true;
}
