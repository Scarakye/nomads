#include "Math/RandomStream.h"
#include "World/NomadsMapLayout.h"
#include "nomads_v1.h"

/**
 * The generator of the maps (MS3 T20, T21). It rolls a map, has FNomadsMapLayout::FindProblem walk over it, and rolls again when
 * something is wrong. The number of the try is part of the random seed, so the same world always ends up with the same maps.
 */
namespace NomadsMapGen
{
	namespace NM = NomadsMap;

	/** Cells at both ends of an edge that always stay flat, so that raised edges can't close off a corner. */
	constexpr int32 FlatCorner = 5;
	/** Cells to both sides of a gate's middle cell that stay flat and empty, and how far that reaches into the map. */
	constexpr int32 GateHalf = 2;
	constexpr int32 GateDepth = 5;
	/** The camp keeps this many cells free around its middle. */
	constexpr int32 CampHalf = 3;
	constexpr int32 MaxTries = 60;
	/** From this try on: no hills, and the first pond in a place that always leaves room for a camp. A dull map is better than a broken one. */
	constexpr int32 FlatFromTry = 40;

	uint32 Mix(uint32 Hash, int32 Value)
	{
		Hash ^= static_cast<uint32>(Value) + 0x9e3779b9u + (Hash << 6) + (Hash >> 2);
		Hash *= 0x85ebca6bu;
		Hash ^= Hash >> 13;
		Hash *= 0xc2b2ae35u;
		return Hash ^ (Hash >> 16);
	}

	FRandomStream MakeStream(std::initializer_list<int32> Values)
	{
		uint32 Hash = 17;
		for (const int32 Value : Values)
		{
			Hash = Mix(Hash, Value);
		}
		return FRandomStream(static_cast<int32>(Hash));
	}

	FIntRect Around(FIntPoint P, int32 Reach) { return FIntRect(P - FIntPoint(Reach, Reach), P + FIntPoint(Reach + 1, Reach + 1)); }
	FIntRect Grown(const FIntRect& Area, int32 By) { return FIntRect(Area.Min - FIntPoint(By, By), Area.Max + FIntPoint(By, By)); }

	template <class F>
	void ForCells(const FIntRect& Area, F&& Do)
	{
		for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
		{
			for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
			{
				Do(FIntPoint(X, Y));
			}
		}
	}

	int32 EdgeLength(ENomadsMapEdge Edge)
	{
		return Edge == ENomadsMapEdge::North || Edge == ENomadsMapEdge::South ? NM::SizeY : NM::SizeX;
	}

	/** The cells From to To along an edge, Near to Far cells away from it. */
	FIntRect EdgeRect(ENomadsMapEdge Edge, int32 From, int32 To, int32 Near, int32 Far)
	{
		switch (Edge)
		{
		case ENomadsMapEdge::North: return FIntRect(NM::SizeX - Far, From, NM::SizeX - Near, To);
		case ENomadsMapEdge::East:  return FIntRect(From, NM::SizeY - Far, To, NM::SizeY - Near);
		case ENomadsMapEdge::South: return FIntRect(Near, From, Far, To);
		default:                    return FIntRect(From, Near, To, Far);
		}
	}

	/** What two neighbouring maps share. Stretches along the edge, From to To; empty when both are 0. */
	struct FEdgeProfile
	{
		FIntPoint Raised[2] = { FIntPoint::ZeroValue, FIntPoint::ZeroValue };
		FIntPoint Forest = FIntPoint::ZeroValue;
	};

	/** Rolled from the border's own name, not from the map's: both neighbours work out the same one. */
	FEdgeProfile GetEdgeProfile(int32 WorldSeed, FIntPoint At, ENomadsMapEdge Edge)
	{
		const bool bNorthSouth = Edge == ENomadsMapEdge::North || Edge == ENomadsMapEdge::South;
		if (Edge == ENomadsMapEdge::South || Edge == ENomadsMapEdge::West)
		{
			At += NM::Step(Edge); // a border is named after the map south or west of it
		}
		FRandomStream Random = MakeStream({ WorldSeed, bNorthSouth ? 1 : 2, At.X, At.Y });

		FEdgeProfile Profile;
		const int32 Length = EdgeLength(Edge);
		const int32 Gate = Length / 2;
		const FIntPoint Sides[2] = { FIntPoint(FlatCorner, Gate - GateHalf), FIntPoint(Gate + GateHalf + 1, Length - FlatCorner) };
		for (int32 i = 0; i < 2; ++i)
		{
			const int32 Room = Sides[i].Y - Sides[i].X;
			const bool bRaised = Random.FRand() < 0.55f;
			const int32 Long = Random.RandRange(3, Room);
			const int32 From = Sides[i].X + Random.RandRange(0, Room - Long);
			if (bRaised)
			{
				Profile.Raised[i] = FIntPoint(From, From + Long);
			}
		}
		const bool bForest = Random.FRand() < 0.6f;
		const int32 Long = Random.RandRange(4, 7);
		const int32 From = Random.RandRange(1, Length - 1 - Long); // never the corner cells: they belong to two edges
		if (bForest)
		{
			Profile.Forest = FIntPoint(From, From + Long);
		}
		return Profile;
	}

	class FBuilder
	{
	public:
		FNomadsMapLayout L;

		FBuilder(int32 WorldSeed, FIntPoint At, int32 Try, const FNomadsMapAmounts& NewAmounts, float NewStartReach)
			: Amounts(NewAmounts), StartReach(NewStartReach), Random(MakeStream({ WorldSeed, 3, At.X, At.Y, Try }))
		{
			Taken.Init(false, L.Cells.Num());
		}

		/** False = no room for something the map can't do without. */
		bool Build(int32 WorldSeed, FIntPoint At, bool bPlain)
		{
			L.PutGatesInTheMiddle();
			for (const ENomadsMapEdge Edge : { ENomadsMapEdge::North, ENomadsMapEdge::East, ENomadsMapEdge::South, ENomadsMapEdge::West })
			{
				MakeEdge(GetEdgeProfile(WorldSeed, At, Edge), Edge);
			}
			if (!bPlain)
			{
				const int32 HillCount = Roll(Amounts.Hills);
				for (int32 i = 0; i < HillCount; ++i)
				{
					MakeHill();
				}
			}
			const int32 PondCount = FMath::Max(1, Roll(Amounts.Ponds));
			for (int32 i = 0; i < PondCount; ++i)
			{
				if (i == 0 && bPlain)
				{
					AddPond(FIntPoint(14, 8), false); // no edge reaches this far in, and the camp fits east of it
				}
				else if (!MakePond(/*bLowGround*/ i == 0) && i == 0)
				{
					return false;
				}
			}
			if (!MakeCamp())
			{
				return false;
			}
			MakeStatusAreas();
			MakeGroves();
			MakePlants();
			MakeRocks();
			MakeReeds();
			return true;
		}

	private:
		const FNomadsMapAmounts& Amounts;
		const float StartReach;
		FRandomStream Random;
		/** Cells that are spoken for. */
		TArray<bool> Taken;
		TArray<bool> Reachable;
		TArray<FIntPoint> Banks;
		TArray<FIntRect> Ponds;
		FIntPoint Camp = FIntPoint::ZeroValue;

		static int32 Index(FIntPoint P) { return P.Y * NM::SizeX + P.X; }
		bool IsTaken(FIntPoint P) const { return Taken[Index(P)]; }
		void Take(const FIntRect& Area) { ForCells(Area, [this](FIntPoint P) { if (FNomadsMapLayout::IsInside(P)) { Taken[Index(P)] = true; } }); }

		static bool IsWalkable(const FIntRect& Area)
		{
			return Area.Min.X >= NM::Ring && Area.Min.Y >= NM::Ring && Area.Max.X <= NM::SizeX - NM::Ring && Area.Max.Y <= NM::SizeY - NM::Ring;
		}

		/** Inside the walls, nothing on it, and all of it on this height. */
		bool IsFree(const FIntRect& Area, int32 Tier) const
		{
			if (!IsWalkable(Area))
			{
				return false;
			}
			bool bFree = true;
			ForCells(Area, [&](FIntPoint P) { bFree &= !IsTaken(P) && L.At(P).Tier == Tier; });
			return bFree;
		}

		/** Paints the ground, but not the outermost cells: those must match the neighbour. */
		void Paint(FIntPoint P, ENomadsGroundKind Ground, bool bOverForest = true)
		{
			if (IsWalkable(Around(P, 0)) && (bOverForest || L.At(P).Ground == ENomadsGroundKind::Grass))
			{
				L.At(P).Ground = Ground;
			}
		}

		template <class T>
		const T& Pick(const TArray<T>& List) { return List[Random.RandRange(0, List.Num() - 1)]; }

		/** One roll after the other. Two rolls as arguments of one call could swap places in another build, and with them the whole map. */
		FIntPoint RollPoint(int32 MinX, int32 MaxX, int32 MinY, int32 MaxY)
		{
			const int32 X = Random.RandRange(MinX, MaxX);
			const int32 Y = Random.RandRange(MinY, MaxY);
			return FIntPoint(X, Y);
		}

		int32 Roll(const FInt32Interval& Amount) { return FMath::Max(0, Random.RandRange(Amount.Min, FMath::Max(Amount.Min, Amount.Max))); }

		int32 PickSize(float Small, float Medium)
		{
			const float Chance = Random.FRand();
			return Chance < Small ? 0 : (Chance < Small + Medium ? 1 : 2);
		}

		/** Something small in a cell, not exactly in its middle. */
		void Put(ENomadsMapThing Kind, FIntPoint P, int32 Size, float Shift)
		{
			FNomadsMapThing& Thing = L.AddThing(Kind, P, Size, Random.FRandRange(0.0f, 360.0f));
			Thing.Location.X += Random.FRandRange(-Shift, Shift);
			Thing.Location.Y += Random.FRandRange(-Shift, Shift);
			Taken[Index(P)] = true;
		}

		/** Something that is in the way. Not next to another one, and not where it would cut off a part of the map. */
		bool PutSolid(ENomadsMapThing Kind, FIntPoint P, int32 Size, float Shift)
		{
			for (const FNomadsMapThing& Other : L.Things)
			{
				const FIntPoint Away = FNomadsMapLayout::CellAt(Other.Location) - P;
				if (FNomadsMapLayout::IsSolid(Other.Kind) && FMath::Max(FMath::Abs(Away.X), FMath::Abs(Away.Y)) <= 1)
				{
					return false;
				}
			}
			const int32 Before = CountReachable();
			Put(Kind, P, Size, Shift);
			TArray<bool> Now = L.FindReachable();
			Swap(Now, Reachable);
			if (CountReachable() < Before - 1)
			{
				Swap(Now, Reachable);
				L.Things.Pop();
				Taken[Index(P)] = false;
				return false;
			}
			return true;
		}

		int32 CountReachable() const
		{
			int32 Count = 0;
			for (const bool bReached : Reachable)
			{
				Count += bReached;
			}
			return Count;
		}

		/** Free cells the tribe can walk to, From to To cells from Middle. */
		TArray<FIntPoint> FindCells(FIntPoint Middle, float From, float To) const
		{
			TArray<FIntPoint> Found;
			ForCells(FIntRect(0, 0, NM::SizeX, NM::SizeY), [&](FIntPoint P)
			{
				const double Away = FVector2D(P - Middle).Size();
				if (!IsTaken(P) && Reachable[Index(P)] && Away >= From && Away <= To)
				{
					Found.Add(P);
				}
			});
			return Found;
		}

		void MakeEdge(const FEdgeProfile& Profile, ENomadsMapEdge Edge)
		{
			for (const FIntPoint Stretch : Profile.Raised)
			{
				if (Stretch.Y > Stretch.X)
				{
					L.FillTier(EdgeRect(Edge, Stretch.X, Stretch.Y, 0, Random.RandRange(2, 3)), 1);
				}
			}
			if (Profile.Forest.Y > Profile.Forest.X)
			{
				L.FillGround(EdgeRect(Edge, Profile.Forest.X, Profile.Forest.Y, 0, Random.RandRange(2, 3)), ENomadsGroundKind::Forest);
			}
			const int32 Gate = EdgeLength(Edge) / 2;
			Take(EdgeRect(Edge, Gate - GateHalf, Gate + GateHalf + 1, 0, GateDepth));
		}

		void MakeHill()
		{
			for (int32 Try = 0; Try < 40; ++Try)
			{
				const FIntPoint Size = RollPoint(6, 11, 5, 8);
				const FIntPoint Min = RollPoint(2, NM::SizeX - 2 - Size.X, 2, NM::SizeY - 2 - Size.Y);
				const FIntRect Area(Min, Min + Size);
				if (!IsFree(Grown(Area, 1), 0))
				{
					continue;
				}
				L.FillTier(Area, 1);
				if (Random.FRand() < 0.6f)
				{
					// Without one corner it looks less like a box.
					const FIntPoint Cut = RollPoint(2, Size.X / 2, 2, Size.Y / 2);
					const FIntPoint Side = RollPoint(0, 1, 0, 1);
					const FIntPoint From(Side.X ? Area.Min.X : Area.Max.X - Cut.X, Side.Y ? Area.Min.Y : Area.Max.Y - Cut.Y);
					L.FillTier(FIntRect(From, From + Cut), 0);
				}
				if (!MakeRamp(Area, 1))
				{
					L.FillTier(Area, 0);
					continue;
				}
				MakeRamp(Area, 1); // a second way up, if there is room
				if (Size.X >= 8 && Size.Y >= 6 && Random.FRand() < 0.6f)
				{
					MakeSummit(Area);
				}
				return;
			}
		}

		void MakeSummit(const FIntRect& Hill)
		{
			for (int32 Try = 0; Try < 20; ++Try)
			{
				const FIntPoint Size = RollPoint(3, 5, 3, 4);
				const FIntPoint Min = RollPoint(Hill.Min.X, Hill.Max.X - Size.X, Hill.Min.Y, Hill.Max.Y - Size.Y);
				const FIntRect Area(Min, Min + Size);
				if (!IsFree(Area, 1))
				{
					continue;
				}
				L.FillTier(Area, 2);
				if (MakeRamp(Area, 2))
				{
					return;
				}
				L.FillTier(Area, 1);
			}
		}

		/** A ramp two cells wide from the ground around Hill up to it, with a free cell before and behind it. */
		bool MakeRamp(const FIntRect& Hill, int32 ToTier)
		{
			struct FPlace
			{
				FIntRect Ramp, All;
				ENomadsMapEdge Up = ENomadsMapEdge::North;
			};
			TArray<FPlace> Places;
			for (const ENomadsMapEdge Up : { ENomadsMapEdge::North, ENomadsMapEdge::East, ENomadsMapEdge::South, ENomadsMapEdge::West })
			{
				const FIntPoint Step = NM::Step(Up);
				const FIntPoint Side(FMath::Abs(Step.Y), FMath::Abs(Step.X));
				auto Strip = [&](FIntPoint First, int32 From, int32 To) // cells From to To (included) along the way up, two wide
				{
					const FIntPoint A = First + Step * From;
					const FIntPoint B = First + Step * To + Side;
					return FIntRect(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y), FMath::Max(A.X, B.X) + 1, FMath::Max(A.Y, B.Y) + 1);
				};
				ForCells(Grown(Hill, 3), [&](FIntPoint First) // First: lower cell of the ramp
				{
					// Its upper end must be on this hill: a raised edge next to it is just as high.
					const bool bOnHill = Hill.Contains(First + Step * 2) && Hill.Contains(First + Step * 2 + Side);
					if (bOnHill && IsFree(Strip(First, -1, 1), ToTier - 1) && IsFree(Strip(First, 2, 2), ToTier))
					{
						Places.Add({ Strip(First, 0, 1), Strip(First, -1, 2), Up });
					}
				});
			}
			if (Places.IsEmpty())
			{
				return false;
			}
			const FPlace Place = Pick(Places);
			L.AddRamp(Place.Ramp, Place.Up);
			Take(Place.All);
			ForCells(Place.All, [this](FIntPoint P) { Paint(P, ENomadsGroundKind::Dirt); });
			return true;
		}

		bool MakePond(bool bLowGround)
		{
			for (int32 Try = 0; Try < 60; ++Try)
			{
				const bool bTurned = Random.RandRange(0, 1) != 0;
				const FIntPoint Size = bTurned ? FIntPoint(3, 4) : FIntPoint(4, 3);
				const FIntPoint Min = RollPoint(2, NM::SizeX - 2 - Size.X, 2, NM::SizeY - 2 - Size.Y);
				const FIntRect Area(Min, Min + Size);
				const int32 Tier = L.At(Min).Tier;
				if ((bLowGround && Tier != 0) || !IsFree(Grown(Area, 1), Tier))
				{
					continue;
				}
				AddPond(Min, bTurned);
				return true;
			}
			return false;
		}

		void AddPond(FIntPoint Min, bool bTurned)
		{
			const FIntRect Area(Min, Min + (bTurned ? FIntPoint(3, 4) : FIntPoint(4, 3)));
			L.AddPond(Min, bTurned);
			Ponds.Add(Area);
			Take(Grown(Area, 1));
			ForCells(Grown(Area, 1), [&](FIntPoint P)
			{
				const bool bInX = P.X >= Area.Min.X && P.X < Area.Max.X;
				const bool bInY = P.Y >= Area.Min.Y && P.Y < Area.Max.Y;
				if (bInX != bInY) // the bank, without its corners
				{
					Banks.Add(P);
				}
			});
		}

		bool MakeCamp()
		{
			// Near the middle of the map, with a pond close by if one of those spots has one, else one further off.
			TArray<FIntPoint> Places, FartherFromWater;
			ForCells(FIntRect(0, 0, NM::SizeX, NM::SizeY), [&](FIntPoint P)
			{
				if (L.CellCentre(P).Size2D() > StartReach || !IsFree(Around(P, CampHalf), 0))
				{
					return;
				}
				double Nearest = TNumericLimits<double>::Max();
				for (const FIntRect& Pond : Ponds)
				{
					const FIntPoint Away(FMath::Max3(Pond.Min.X - P.X, P.X - Pond.Max.X + 1, 0), FMath::Max3(Pond.Min.Y - P.Y, P.Y - Pond.Max.Y + 1, 0));
					if (L.At(Pond.Min).Tier == 0)
					{
						Nearest = FMath::Min(Nearest, FVector2D(Away).Size());
					}
				}
				if (Nearest <= 8.0)
				{
					Places.Add(P);
				}
				else if (Nearest <= 11.0)
				{
					FartherFromWater.Add(P);
				}
			});
			if (Places.IsEmpty())
			{
				Places = MoveTemp(FartherFromWater);
			}
			if (Places.IsEmpty())
			{
				return false;
			}
			Camp = Pick(Places);
			L.Camp = L.CellCentre(Camp);
			Take(Around(Camp, CampHalf));
			ForCells(Around(Camp, 2), [this](FIntPoint P)
			{
				if (FVector2D(P - Camp).Size() < 2.6)
				{
					Paint(P, ENomadsGroundKind::Dirt);
				}
			});

			// Nothing is built: the tribe designates its own campfire and stockpile (MS4 T3).
			Reachable = L.FindReachable();
			return true;
		}

		void MakeStatusAreas()
		{
			// The four that have their own ground.
			TArray<ENomadsStatusEffect> Effects = { ENomadsStatusEffect::Wet, ENomadsStatusEffect::Cold, ENomadsStatusEffect::Hot, ENomadsStatusEffect::Poisoned };
			const int32 Count = FMath::Min(Roll(Amounts.StatusAreas), Effects.Num());
			for (int32 i = 0; i < Count; ++i)
			{
				TArray<FIntPoint> Places = FindCells(Camp, 7.0f, 100.0f);
				Places.RemoveAll([this](FIntPoint P) { return !IsFree(Around(P, 1), L.At(P).Tier); });
				if (Places.IsEmpty())
				{
					return;
				}
				const FIntPoint P = Pick(Places);
				FNomadsMapThing& Area = L.AddThing(ENomadsMapThing::StatusArea, P);
				Area.Effect = Pick(Effects);
				Effects.Remove(Area.Effect);
				Take(Around(P, 1));
			}
		}

		void MakeGroves()
		{
			const int32 Count = Roll(Amounts.Groves);
			for (int32 i = 0; i < Count; ++i)
			{
				const TArray<FIntPoint> Middles = FindCells(Camp, 6.0f, 100.0f);
				if (Middles.IsEmpty())
				{
					return;
				}
				const FIntPoint Middle = Pick(Middles);
				const float Reach = Random.FRandRange(2.5f, 4.0f);
				ForCells(Around(Middle, 4), [&](FIntPoint P)
				{
					const double Away = FVector2D(P - Middle).Size() + Random.FRandRange(-0.6f, 0.6f);
					if (FNomadsMapLayout::IsInside(P) && Away <= Reach && L.At(P).Tier == L.At(Middle).Tier)
					{
						Paint(P, ENomadsGroundKind::Forest, /*bOverForest*/ false);
					}
				});
				PutSpread(ENomadsMapThing::Tree, Middle, Reach, Roll(Amounts.TreesPerGrove));
			}
		}

		void MakePlants()
		{
			const int32 Patches = Roll(Amounts.PlantPatches);
			for (int32 i = 0; i < Patches; ++i)
			{
				// The first one is close to the camp: the start must work.
				const TArray<FIntPoint> Middles = i == 0 ? FindCells(Camp, 3.0f, 9.0f) : FindCells(Camp, 6.0f, 100.0f);
				if (!Middles.IsEmpty())
				{
					const FIntPoint Middle = Pick(Middles);
					PutSpread(ENomadsMapThing::Plant, Middle, 2.9f, Roll(Amounts.PlantsPerPatch));
				}
			}
		}

		/** Up to Count trees or plants around Middle. */
		void PutSpread(ENomadsMapThing Kind, FIntPoint Middle, float Reach, int32 Count)
		{
			TArray<FIntPoint> Cells = FindCells(Middle, 0.0f, Reach);
			while (Count > 0 && !Cells.IsEmpty())
			{
				const int32 Which = Random.RandRange(0, Cells.Num() - 1);
				const FIntPoint P = Cells[Which];
				Cells.RemoveAt(Which);
				if (Kind == ENomadsMapThing::Tree)
				{
					Count -= PutSolid(Kind, P, PickSize(0.4f, 0.4f), 80.0f);
				}
				else
				{
					Put(Kind, P, PickSize(0.7f, 0.3f), 110.0f);
					--Count;
				}
			}
		}

		void MakeRocks()
		{
			int32 Count = Roll(Amounts.Rocks);
			for (int32 Try = 0; Try < 40 && Count > 0; ++Try)
			{
				const TArray<FIntPoint> Cells = FindCells(Camp, 5.0f, 100.0f);
				if (Cells.IsEmpty())
				{
					return;
				}
				// Rather below a cliff, where stone would come down: the first of some random places that is.
				FIntPoint Best = Pick(Cells);
				for (int32 Look = 0; Look < 8 && !IsBelowCliff(Best); ++Look)
				{
					Best = Pick(Cells);
				}
				if (PutSolid(ENomadsMapThing::Rock, Best, PickSize(0.45f, 0.35f), 40.0f))
				{
					Paint(Best, ENomadsGroundKind::Dirt);
					--Count;
				}
			}
		}

		bool IsBelowCliff(FIntPoint P) const
		{
			for (const ENomadsMapEdge Edge : { ENomadsMapEdge::North, ENomadsMapEdge::East, ENomadsMapEdge::South, ENomadsMapEdge::West })
			{
				const FIntPoint Next = P + NM::Step(Edge);
				if (FNomadsMapLayout::IsInside(Next) && L.At(Next).Tier > L.At(P).Tier)
				{
					return true;
				}
			}
			return false;
		}

		/** Last of all, so that filling the empty slot later changes nothing else on a map. */
		void MakeReeds()
		{
			Banks.RemoveAll([this](FIntPoint P) { return !Reachable[Index(P)]; });
			for (int32 Count = Roll(Amounts.ReedSpots); Count > 0 && !Banks.IsEmpty(); --Count)
			{
				const FIntPoint P = Pick(Banks);
				Banks.Remove(P);
				Put(ENomadsMapThing::Reeds, P, 0, 60.0f);
			}
		}
	};
}

FNomadsMapLayout FNomadsMapGenerator::Generate(int32 WorldSeed, FIntPoint Map, const FNomadsMapAmounts& Amounts, float StartReach)
{
	using namespace NomadsMapGen;
	FNomadsMapLayout Last;
	for (int32 Try = 0; Try < MaxTries; ++Try)
	{
		FBuilder Builder(WorldSeed, Map, Try, Amounts, StartReach);
		const bool bBuilt = Builder.Build(WorldSeed, Map, /*bPlain*/ Try >= FlatFromTry);
		Last = MoveTemp(Builder.L);
		Last.Tries = Try + 1;
		if (bBuilt && Last.FindProblem(Amounts).IsEmpty())
		{
			return Last;
		}
	}
	UE_LOG(LogNomads, Error, TEXT("World %d, map (%d, %d): not good after %d tries: %s. The last one is used."),
		WorldSeed, Map.X, Map.Y, MaxTries, *Last.FindProblem(Amounts));
	return Last;
}
