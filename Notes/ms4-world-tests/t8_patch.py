# MS4 T8. Run from the Source/nomads_v1 folder, only while no build.lock exists. All or nothing.
files = {}
def load(p):
    if p not in files: files[p] = open(p, encoding='utf-8', newline='').read()
    return files[p]
def nl(p): return '\r\n' if '\r\n' in load(p) else '\n'
def edit(p, a, b):
    s, n = load(p), nl(p); a = a.replace('\n', n); b = b.replace('\n', n)
    assert s.count(a) == 1, (p, a, s.count(a))
    files[p] = s.replace(a, b)
def cut(p, start, end, new=''):
    s, n = load(p), nl(p); a = s.index(start.replace('\n', n)); b = s.index(end.replace('\n', n), a)
    files[p] = s[:a] + new.replace('\n', n) + s[b:]

h, j = 'World/NomadsJourneySubsystem.h', 'World/NomadsJourneySubsystem.cpp'
ch, cc = 'Campsite/NomadsCampsite.h', 'Campsite/NomadsCampsite.cpp'
lh, lc = 'Resources/NomadsLooseResource.h', 'Resources/NomadsLooseResource.cpp'

edit(h, 'class ANomadsMap;\n', 'class ANomadsMap;\nclass UStaticMesh;\nenum class ENomadsSiteKind : uint8;\n')
edit(h, '	/** One visited map,', '''	/** A finished campfire or stockpile the tribe left behind (T8). Unfinished sites are not kept. */
	struct FSiteRecord
	{
		ENomadsSiteKind Kind;
		FVector Location = FVector::ZeroVector;
		TMap<ENomadsResourceType, int32> Stock;
	};
	/** A heap left on the ground. */
	struct FLooseRecord
	{
		ENomadsResourceType Type;
		int32 Amount = 0;
		FVector Location = FVector::ZeroVector;
		TWeakObjectPtr<UStaticMesh> PileLook;
		FVector PileScale = FVector::OneVector;
	};

	/** One visited map,''')
edit(h, '''		TMap<ENomadsResourceType, int32> Stock;
		/** The same for the stored plants: the part of a unit that has spoiled but is still counted. */
		float SpoilOwed = 0.0f;
''', '''		TArray<FSiteRecord> Sites;
		TArray<FLooseRecord> Loose;
		/** Per stockpile or heap of plants, by its place: the part of a unit that has spoiled but is still counted. */
		TMap<FIntPoint, float> SpoilOwed;
''')
# Memories: things of the layout first by their number, then the sites, then the heaps.
edit(h, '	void RestoreMap();\n', '''	void RestoreMap();
	/** Campfires, stockpiles and heaps. Needs the NavMesh, so it runs when the map change finishes. */
	void RestoreCamp();
	/** Gives the nomads back what they knew about these things; Things[i] is thing number First + i. */
	void RestoreMemoriesOf(const FMapRecord& Record, int32 First, const TArray<AActor*>& Things);
	/** What is left of stored or heaped plants after DaysAway. */
	int32 SpoilPlants(int32 Count, const FVector& Place, FMapRecord& Record, double DaysAway) const;
''')

# --- Save ---
edit(j, '''	TArray<float> Owed = MoveTemp(Record.Owed);
	const float SpoilOwed = Record.SpoilOwed;
	Record = FMapRecord();
	Record.Owed = MoveTemp(Owed);
	Record.SpoilOwed = SpoilOwed;
''', '''	TArray<float> Owed = MoveTemp(Record.Owed);
	TMap<FIntPoint, float> SpoilOwed = MoveTemp(Record.SpoilOwed);
	Record = FMapRecord();
	Record.Owed = MoveTemp(Owed);
	Record.SpoilOwed = MoveTemp(SpoilOwed);
''')
cut(j, '	if (const ANomadsResourcePatch* Patch = GetStockpile())\n	{\n		for (const ENomadsResourceType Type', '	for (const ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))', '''	// What the tribe built and left lying. Each gets a thing number after the layout's, for the memories.
	UNomadsCampsite* Camp = UNomadsCampsite::Get(this);
	TMap<TObjectKey<AActor>, int32> CampNumbers;
	if (Camp)
	{
		for (const ANomadsSite* Site : Camp->GetSites())
		{
			AActor* Built = Site->GetFinishedActor();
			if (!Built)
			{
				continue;
			}
			FSiteRecord& Saved = Record.Sites.AddDefaulted_GetRef();
			Saved.Kind = Site->GetKind();
			Saved.Location = Site->GetActorLocation();
			if (const ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Built))
			{
				for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
				{
					Saved.Stock.Add(Type, Patch->GetStoredAmount(Type));
				}
			}
			CampNumbers.Add(TObjectKey<AActor>(Built), Things.Num() + Record.Sites.Num() - 1);
		}
	}
	for (TActorIterator<ANomadsLooseResource> It(GetWorld()); It; ++It)
	{
		Record.Loose.Add({ It->GetResourceType(), It->GetAmount(), It->GetActorLocation(), It->GetPileLook(), It->GetPileScale() });
		CampNumbers.Add(TObjectKey<AActor>(*It), Things.Num() + Record.Sites.Num() + Record.Loose.Num() - 1);
	}

''')
edit(j, '''				const int32 Index = MapActor->FindThing(Pair.Key);
				if (MapActor->GetThing(Index)) // used up by now: forgotten
				{
					Known.Add(Index, Pair.Value);
				}''', '''				const int32 Index = MapActor->FindThing(Pair.Key);
				if (MapActor->GetThing(Index)) // used up by now: forgotten
				{
					Known.Add(Index, Pair.Value);
				}
				else if (const int32* Number = CampNumbers.Find(Pair.Key))
				{
					Known.Add(*Number, Pair.Value);
				}''')
# The campsite goes with the map.
edit(j, 'void UNomadsJourneySubsystem::RestoreMap()\n{', 'void UNomadsJourneySubsystem::RestoreMap()\n{')
s, n = load(j), nl(j)
a = s.index('void UNomadsJourneySubsystem::RestoreMap()')
close = s.rindex(n + '}' + n, 0, a)
files[j] = s[:close] + n + n + '	if (Camp)' + n + '	{' + n + '		Camp->ClearMap();' + n + '	}' + s[close:]

# --- Restore ---
cut(j, '	if (ANomadsResourcePatch* Patch = GetStockpile())\n	{\n		for (const TPair<ENomadsResourceType, int32>& Stored', 'void UNomadsJourneySubsystem::UpdateBodies()', '''	TArray<AActor*> LayoutThings;
	for (int32 i = 0; i < Things.Num(); ++i)
	{
		LayoutThings.Add(MapActor->GetThing(i));
	}
	RestoreMemoriesOf(Record, 0, LayoutThings);
}

void UNomadsJourneySubsystem::RestoreMemoriesOf(const FMapRecord& Record, int32 First, const TArray<AActor*>& Things)
{
	for (const ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		const TMap<int32, FNomadsMemory>* Known = Record.Memories.Find(TObjectKey<ANomadsUnit>(Nomad));
		UNomadsMemoryComponent* Memory = Nomad->GetMemory();
		if (!Known || !Memory)
		{
			continue;
		}
		TMap<TObjectKey<AActor>, FNomadsMemory> Back;
		for (const TPair<int32, FNomadsMemory>& Pair : *Known)
		{
			if (Things.IsValidIndex(Pair.Key - First) && Things[Pair.Key - First])
			{
				Back.Add(TObjectKey<AActor>(Things[Pair.Key - First]), Pair.Value);
			}
		}
		Memory->RestoreMemories(MoveTemp(Back));
	}
}

int32 UNomadsJourneySubsystem::SpoilPlants(int32 Count, const FVector& Place, FMapRecord& Record, double DaysAway) const
{
	// What is really left, with parts of units. A unit goes only once all of it has spoiled.
	float& Owed = Record.SpoilOwed.FindOrAdd(FIntPoint(FMath::RoundToInt(Place.X / 100.0), FMath::RoundToInt(Place.Y / 100.0)));
	const double Exact = FMath::Max<double>(0.0, Count - Owed) * FMath::Pow(1.0 - Data->PlantsSpoilPerDay, DaysAway);
	const int32 Left = FMath::CeilToInt32(Exact - 1e-4);
	Owed = static_cast<float>(FMath::Max(0.0, Left - Exact));
	return Left;
}

void UNomadsJourneySubsystem::RestoreCamp()
{
	FMapRecord& Record = Records.FindOrAdd(CurrentMap);
	UNomadsCampsite* Camp = UNomadsCampsite::Get(this);
	if (!Camp || (Record.Sites.IsEmpty() && Record.Loose.IsEmpty()))
	{
		return;
	}
	const double DaysAway = FMath::Max(0.0, GetDay() - Record.LeftOnDay);
	TArray<AActor*> Back;
	for (const FSiteRecord& Saved : Record.Sites)
	{
		ANomadsSite* Site = ANomadsSite::Designate(this, Saved.Kind, Saved.Location);
		if (Site)
		{
			Site->Finish();
			Site->SetFuel(0.0f); // out until somebody brings wood
		}
		else
		{
			UE_LOG(LogNomads, Warning, TEXT("Journey: a site at %s could not be put back"), *Saved.Location.ToCompactString());
		}
		AActor* Built = Site ? Site->GetFinishedActor() : nullptr;
		if (ANomadsResourcePatch* Patch = Cast<ANomadsResourcePatch>(Built))
		{
			for (const TPair<ENomadsResourceType, int32>& Stored : Saved.Stock)
			{
				Patch->Deposit(Stored.Key, Stored.Key == ENomadsResourceType::Plants
					? SpoilPlants(Stored.Value, Saved.Location, Record, DaysAway) : Stored.Value);
			}
		}
		Back.Add(Built);
	}
	for (const FLooseRecord& Saved : Record.Loose)
	{
		const int32 Count = Saved.Type == ENomadsResourceType::Plants ? SpoilPlants(Saved.Amount, Saved.Location, Record, DaysAway) : Saved.Amount;
		Back.Add(Count > 0 ? Camp->RestoreLoose(Saved.Type, Count, Saved.Location, Saved.PileLook.Get(), Saved.PileScale) : nullptr);
	}
	RestoreMemoriesOf(Record, MapActor->GetLayout().Things.Num(), Back);
}

''')
edit(j, '''		const TArray<ANomadsUnit*> Nomads = GetNomads(/*bAliveOnly*/ true);
		bAnyoneAlive = !Nomads.IsEmpty();''', '''		RestoreCamp();
		const TArray<ANomadsUnit*> Nomads = GetNomads(/*bAliveOnly*/ true);
		bAnyoneAlive = !Nomads.IsEmpty();''')
s, n = load(j), nl(j)
files[j] = s.replace('#include "Campsite/NomadsCampsite.h"' + n, '#include "Campsite/NomadsCampsite.h"' + n + '#include "Resources/NomadsLooseResource.h"' + n, 1)

# --- Campsite ---
edit(ch, '	/** Seconds to pick up one unit.', '''	/** A heap exactly where it was, for a map the tribe comes back to. */
	ANomadsResource* RestoreLoose(ENomadsResourceType Type, int32 Count, const FVector& Location, UStaticMesh* PileLook, const FVector& PileScale);
	/** The map is being left: takes every site, heap and painted cell away. The journey has written down what stays. */
	void ClearMap();

	/** Seconds to pick up one unit.''')
edit(cc, 'float UNomadsCampsite::GetPickUpSecondsPerUnit(', '''ANomadsResource* UNomadsCampsite::RestoreLoose(ENomadsResourceType Type, int32 Count, const FVector& Location, UStaticMesh* PileLook, const FVector& PileScale)
{
	return SpawnLoose(Type, Count, Location, PileLook, PileScale);
}

void UNomadsCampsite::ClearMap()
{
	const TArray<ANomadsSite*> Gone = GetSites();
	Sites.Reset();
	Painted.Clear();
	for (ANomadsSite* Site : Gone)
	{
		AActor* Built = Site->GetFinishedActor();
		if (Cast<ANomadsResourcePatch>(Built))
		{
			// A stockpile doesn't take its piles along.
			for (TActorIterator<ANomadsResourcePile> It(GetWorld()); It; ++It)
			{
				if (It->GetOwner() == Built)
				{
					It->Destroy();
				}
			}
		}
		if (Built)
		{
			Built->Destroy();
		}
		Site->Destroy();
	}
	for (TActorIterator<ANomadsLooseResource> It(GetWorld()); It; ++It)
	{
		It->Destroy();
	}
	ZoneChanged();
}

float UNomadsCampsite::GetPickUpSecondsPerUnit(''')

# --- Heap remembers its look ---
edit(lh, '	/** More of the same, dropped on the same spot. */', '''	/** For the map record: the stored pile's mesh and size it was made with (null = none). */
	UStaticMesh* GetPileLook() const { return PileMesh; }
	FVector GetPileScale() const { return PileSize; }

	/** More of the same, dropped on the same spot. */''')
edit(lh, '	void AddUnits(int32 Count);\n};', '''	void AddUnits(int32 Count);

private:
	UPROPERTY() TObjectPtr<UStaticMesh> PileMesh;
	FVector PileSize = FVector::OneVector;
};''')
edit(lc, '	Amount = Count;\n', '	Amount = Count;\n	PileMesh = PileLook;\n	PileSize = PileScale;\n')

for p, t in files.items():
    open(p, 'w', encoding='utf-8', newline='').write(t)
print('applied', len(files))
