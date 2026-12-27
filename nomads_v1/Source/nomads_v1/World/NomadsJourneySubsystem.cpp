#include "World/NomadsJourneySubsystem.h"

#include "Campsite/NomadsCampSettings.h"
#include "Campsite/NomadsCampsite.h"
#include "Resources/NomadsLooseResource.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Environment/NomadsTimeWeather.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Memory/NomadsMemoryComponent.h"
#include "NavigationSystem.h"
#include "NomadsGameMode.h"
#include "NomadsResource.h"
#include "NomadsResourcePatch.h"
#include "NomadsUnit.h"
#include "World/NomadsMap.h"
#include "World/NomadsWorldData.h"
#include "World/NomadsWorldGameMode.h"
#include "nomads_v1.h"

namespace NomadsJourneyPrivate
{
	const TCHAR* const WorldLevel = TEXT("/Game/Maps/Lvl_World");
	const TCHAR* const MenuLevel = TEXT("/Game/Maps/Lvl_Menu");

	/** How far from a wanted point the NavMesh is searched. */
	const FVector SnapExtent(200.0, 200.0, 400.0);

	FAutoConsoleCommandWithWorldAndArgs GoToMapCommand(
		TEXT("nomads.Map"),
		TEXT("nomads.Map <north> <east>: take the tribe straight to that map of the world (0 0 = south-west)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(World);
			if (Journey && Args.Num() == 2)
			{
				Journey->CheatGoToMap(FIntPoint(FCString::Atoi(*Args[0]), FCString::Atoi(*Args[1])));
			}
		}));
}

// ---------------------------------------------------------------------------
// Start and end
// ---------------------------------------------------------------------------

UNomadsJourneySubsystem* UNomadsJourneySubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World && World->GetAuthGameMode<ANomadsGameMode>() ? World->GetSubsystem<UNomadsJourneySubsystem>() : nullptr;
}

bool UNomadsJourneySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UNomadsJourneySubsystem::StartJourney(const UObject* WorldContext, int32 Seed)
{
	// Without the option the game mode's own Fixed World Seed counts.
	UGameplayStatics::OpenLevel(WorldContext, NomadsJourneyPrivate::WorldLevel, true, Seed != 0 ? FString::Printf(TEXT("Seed=%d"), Seed) : FString());
}

void UNomadsJourneySubsystem::ReturnToMenu(const UObject* WorldContext)
{
	UGameplayStatics::OpenLevel(WorldContext, NomadsJourneyPrivate::MenuLevel);
}

void UNomadsJourneySubsystem::Prepare(const UNomadsWorldData* NewData, int32 Seed)
{
	Data = NewData;
	if (!Data)
	{
		UE_LOG(LogNomads, Warning, TEXT("Journey: World Data is empty in the game mode. The maps will be bare."));
		Data = NewObject<UNomadsWorldData>(this);
	}
	WorldSeed = Seed;
	if (WorldSeed == 0)
	{
		FRandomStream Fresh;
		Fresh.GenerateNewSeed();
		WorldSeed = FMath::Max(1, Fresh.GetCurrentSeed() & MAX_int32);
	}
	bJourney = true;
	CurrentMap = TravelTarget = Data->StartMap;
	SetPhase(ENomadsJourneyPhase::Loading);
	UE_LOG(LogNomads, Log, TEXT("Journey: world seed %d, starts on map (%d, %d)"), WorldSeed, CurrentMap.X, CurrentMap.Y);
}

void UNomadsJourneySubsystem::Begin()
{
	bFirstMap = true;
	ChangeStarted = FPlatformTime::Seconds();
	BuildMap(CurrentMap);
	ArrivalPoint = MapActor->GetLayout().Camp;
	Step = EChangeStep::Settle;
	FramesLeft = 3;
}

void UNomadsJourneySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bJourney)
	{
		return;
	}
	if (Step != EChangeStep::None)
	{
		UpdateChange();
		return;
	}
	SecondsSinceBodies += DeltaTime;
	if (SecondsSinceBodies >= 1.0f)
	{
		SecondsSinceBodies = 0.0f;
		UpdateBodies();
	}
	if (Phase == ENomadsJourneyPhase::Packing || Phase == ENomadsJourneyPhase::Walking)
	{
		UpdateLeaving(DeltaTime);
	}
}

void UNomadsJourneySubsystem::SetPhase(ENomadsJourneyPhase NewPhase)
{
	if (Phase != NewPhase)
	{
		const ENomadsJourneyPhase OldPhase = Phase;
		Phase = NewPhase;
		OnPhaseChanged.Broadcast(OldPhase, NewPhase);
	}
}

// ---------------------------------------------------------------------------
// Questions
// ---------------------------------------------------------------------------

FIntPoint UNomadsJourneySubsystem::GetWorldSize() const
{
	return Data ? Data->WorldSize : FIntPoint(1, 1);
}

FBox UNomadsJourneySubsystem::GetMapBounds() const
{
	return FBox(FVector(NomadsMap::MapMin(), 0.0), FVector(NomadsMap::MapMin() + NomadsMap::MapSize(), 2.0 * NomadsMap::Tier));
}

ENomadsPackMode UNomadsJourneySubsystem::GetPackMode() const
{
	return Data ? Data->PackMode : ENomadsPackMode::AsMuchAsPossible;
}

ANomadsResourcePatch* UNomadsJourneySubsystem::GetStockpile() const
{
	if (ANomadsResourcePatch* Placed = MapActor ? MapActor->GetStockpile() : nullptr)
	{
		return Placed;
	}
	// Generated maps come without one (MS4): the first stockpile the tribe has built.
	if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		for (const ANomadsSite* Site : Camp->GetSites())
		{
			if (ANomadsResourcePatch* Built = Cast<ANomadsResourcePatch>(Site->GetFinishedActor()))
			{
				return Built;
			}
		}
	}
	return nullptr;
}

bool UNomadsJourneySubsystem::IsOnThisMap(const ANomadsUnit* Nomad) const
{
	const FDeath* Death = Nomad ? Deaths.Find(TObjectKey<ANomadsUnit>(Nomad)) : nullptr;
	return Nomad && (!Death || Death->Map == CurrentMap);
}

double UNomadsJourneySubsystem::GetDay() const
{
	const TActorIterator<ANomadsTimeWeather> Clock(GetWorld());
	return Clock ? Clock->GetDaysElapsed() : 0.0;
}

ANomadsWorldGameMode* UNomadsJourneySubsystem::GetGameMode() const
{
	return GetWorld()->GetAuthGameMode<ANomadsWorldGameMode>();
}

TArray<ANomadsUnit*> UNomadsJourneySubsystem::GetNomads(bool bAliveOnly) const
{
	TArray<ANomadsUnit*> Nomads;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		if (!bAliveOnly || !It->IsDead())
		{
			Nomads.Add(*It);
		}
	}
	Nomads.Sort([](const ANomadsUnit& A, const ANomadsUnit& B) { return A.GetNomadNumber() < B.GetNomadNumber(); });
	return Nomads;
}

FNomadsMapInfo UNomadsJourneySubsystem::GetMapInfo(FIntPoint Map) const
{
	FNomadsMapInfo Info;
	const FMapRecord* Record = Records.Find(Map);
	Info.bVisited = Record != nullptr;
	Info.bCurrent = bJourney && Map == CurrentMap;
	Info.bCanTravel = CanTravel(Map, Info.WhyNot);
	FindEdgeTo(Map, Info.Edge);
	if (Record && !Info.bCurrent)
	{
		Info.DaysAway = static_cast<float>(FMath::Max(0.0, GetDay() - Record->LeftOnDay));
	}
	return Info;
}

FNomadsJourneyStats UNomadsJourneySubsystem::GetStats() const
{
	FNomadsJourneyStats Stats;
	Stats.Days = FMath::FloorToInt32(EndDay >= 0.0 ? EndDay : GetDay());
	Stats.MapsVisited = Records.Num();
	Stats.Gathered = Gathered;

	// The dead come from the notes made at their death, so their bodies don't have to exist any more.
	TArray<TPair<int32, FNomadsJourneyNomad>> Numbered;
	for (const TPair<TObjectKey<ANomadsUnit>, FDeath>& Pair : Deaths)
	{
		FNomadsJourneyNomad Dead;
		Dead.Name = Pair.Value.Name;
		Dead.bDead = true;
		Dead.Cause = Pair.Value.Cause;
		Dead.DeathDay = Pair.Value.Day;
		Numbered.Emplace(Pair.Value.Number, Dead);
	}
	for (const ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		FNomadsJourneyNomad Alive;
		Alive.Name = Nomad->GetNomadName();
		Numbered.Emplace(Nomad->GetNomadNumber(), Alive);
	}
	Numbered.Sort([](const TPair<int32, FNomadsJourneyNomad>& A, const TPair<int32, FNomadsJourneyNomad>& B) { return A.Key < B.Key; });
	for (const TPair<int32, FNomadsJourneyNomad>& Entry : Numbered)
	{
		Stats.Nomads.Add(Entry.Value);
	}
	return Stats;
}

// ---------------------------------------------------------------------------
// What happens on the way
// ---------------------------------------------------------------------------

void UNomadsJourneySubsystem::NotifyGathered(ENomadsResourceType Type, int32 Count)
{
	if (bJourney && Count > 0)
	{
		Gathered.FindOrAdd(Type) += Count;
	}
}

void UNomadsJourneySubsystem::NotifyDied(ANomadsUnit* Nomad, const FText& Cause)
{
	if (!bJourney || !Nomad || Deaths.Contains(TObjectKey<ANomadsUnit>(Nomad)))
	{
		return;
	}
	const double Today = GetDay();
	FDeath& Death = Deaths.Add(TObjectKey<ANomadsUnit>(Nomad));
	Death.Name = Nomad->GetNomadName();
	Death.Number = Nomad->GetNomadNumber();
	Death.Cause = Cause;
	Death.Day = FMath::FloorToInt32(Today);
	Death.DiedOn = Today;
	Death.Map = CurrentMap;
	Death.Body = Nomad;
	// Not GetSimpleCollisionHalfHeight(): it is 0 here, because a dead nomad has no collision.
	Death.Ground = Nomad->GetActorLocation() - FVector(0.0, 0.0, Nomad->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	Death.Yaw = Nomad->GetActorRotation().Yaw;

	if (GetNomads(/*bAliveOnly*/ true).IsEmpty())
	{
		EndDay = Today;
		if (Step == EChangeStep::None) // else FinishChange does it, after OnMapReady
		{
			SetPhase(ENomadsJourneyPhase::Over);
			OnTribeDied.Broadcast();
		}
	}
}

// ---------------------------------------------------------------------------
// Leaving
// ---------------------------------------------------------------------------

bool UNomadsJourneySubsystem::FindEdgeTo(FIntPoint Map, ENomadsMapEdge& OutEdge) const
{
	for (const ENomadsMapEdge Edge : { ENomadsMapEdge::North, ENomadsMapEdge::East, ENomadsMapEdge::South, ENomadsMapEdge::West })
	{
		if (CurrentMap + NomadsMap::Step(Edge) == Map)
		{
			OutEdge = Edge;
			return true;
		}
	}
	return false;
}

bool UNomadsJourneySubsystem::CanTravel(FIntPoint Map, FText& OutWhyNot) const
{
	const FIntPoint Size = GetWorldSize();
	ENomadsMapEdge Edge;
	const TCHAR* Reason = nullptr;
	if (!bJourney)
	{
		Reason = TEXT("There is nowhere to go from here");
	}
	else if (Phase == ENomadsJourneyPhase::Over)
	{
		Reason = TEXT("Nobody is left");
	}
	else if (Phase == ENomadsJourneyPhase::Loading || Phase == ENomadsJourneyPhase::ChangingMap)
	{
		Reason = TEXT("The tribe is between two maps");
	}
	else if (Map == CurrentMap)
	{
		Reason = TEXT("The tribe is here");
	}
	else if (Map.X < 0 || Map.Y < 0 || Map.X >= Size.X || Map.Y >= Size.Y)
	{
		Reason = TEXT("The world ends here");
	}
	else if (Phase != ENomadsJourneyPhase::OnMap)
	{
		Reason = TEXT("The tribe is already leaving");
	}
	else if (!FindEdgeTo(Map, Edge))
	{
		Reason = TEXT("Too far: only a neighbouring map can be reached");
	}
	OutWhyNot = Reason ? FText::FromString(Reason) : FText::GetEmpty();
	return Reason == nullptr;
}

bool UNomadsJourneySubsystem::RequestTravel(FIntPoint Map, FText& OutWhyNot)
{
	ENomadsMapEdge Edge;
	if (!CanTravel(Map, OutWhyNot) || !FindEdgeTo(Map, Edge))
	{
		return false;
	}
	TravelTarget = Map;
	GiveLeaveSpots(Edge);
	SecondsSinceCheck = 0.0f;
	SetPhase(ENomadsJourneyPhase::Packing);
	for (ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		Nomad->BeginJourney();
	}
	return true;
}

bool UNomadsJourneySubsystem::CancelTravel()
{
	if (Phase != ENomadsJourneyPhase::Packing && Phase != ENomadsJourneyPhase::Walking)
	{
		return false;
	}
	TravelTarget = CurrentMap;
	SetPhase(ENomadsJourneyPhase::OnMap);
	for (ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		Nomad->EndJourney(/*bArrived*/ false);
	}
	return true;
}

TArray<FVector> UNomadsJourneySubsystem::MakeRows(const FVector& Front, const FVector& Inward, int32 Count) const
{
	constexpr int32 PerRow = 6;
	const FVector Across(-Inward.Y, Inward.X, 0.0);
	TArray<FVector> Places;
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 InThisRow = FMath::Min(PerRow, Count - i / PerRow * PerRow);
		Places.Add(Front + (Across * (i % PerRow - (InThisRow - 1) * 0.5) + Inward * (i / PerRow)) * Data->LeaveSpacing);
	}
	return Places;
}

bool UNomadsJourneySubsystem::FindGround(const FVector& Around, FVector& OutGround) const
{
	const UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	FNavLocation Found;
	if (NavSys && NavSys->ProjectPointToNavigation(Around, Found, NomadsJourneyPrivate::SnapExtent))
	{
		OutGround = Found.Location;
		return true;
	}
	return false;
}

void UNomadsJourneySubsystem::GiveLeaveSpots(ENomadsMapEdge Edge)
{
	LeaveSpots.Reset();
	Walks.Reset();
	const TArray<ANomadsUnit*> Nomads = GetNomads(/*bAliveOnly*/ true);
	const FVector Gate = MapActor->GetLayout().Gates[static_cast<uint8>(Edge)];
	const FVector Inward = FVector(FVector2D(NomadsMap::Step(NomadsMap::Opposite(Edge))), 0.0);
	const TArray<FVector> Places = MakeRows(Gate, Inward, Nomads.Num());
	for (int32 i = 0; i < Nomads.Num(); ++i)
	{
		FVector Spot = Places[i];
		FindGround(Places[i], Spot);
		LeaveSpots.Add(TObjectKey<ANomadsUnit>(Nomads[i]), Spot);
	}
}

FVector UNomadsJourneySubsystem::GetLeaveSpot(const ANomadsUnit* Nomad) const
{
	const FVector* Spot = LeaveSpots.Find(TObjectKey<ANomadsUnit>(Nomad));
	return Spot ? *Spot : (Nomad ? Nomad->GetActorLocation() : FVector::ZeroVector);
}

bool UNomadsJourneySubsystem::IsAtLeaveEdge(const ANomadsUnit* Nomad) const
{
	return Nomad && LeaveSpots.Contains(TObjectKey<ANomadsUnit>(Nomad))
		&& FVector::Dist2D(Nomad->GetActorLocation(), GetLeaveSpot(Nomad)) <= Data->LeaveReach;
}

void UNomadsJourneySubsystem::GetReadyCount(int32& OutReady, int32& OutAlive) const
{
	OutReady = 0;
	OutAlive = 0;
	for (const ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		++OutAlive;
		OutReady += Nomad->IsReadyToLeave() ? 1 : 0;
	}
}

void UNomadsJourneySubsystem::UpdateLeaving(float DeltaTime)
{
	SecondsSinceCheck += DeltaTime;
	if (SecondsSinceCheck < 1.0f)
	{
		return;
	}
	const float Passed = SecondsSinceCheck;
	SecondsSinceCheck = 0.0f;

	bool bEveryoneReady = true;
	bool bEveryonePacked = true;
	for (ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		if (Nomad->IsReadyToLeave())
		{
			continue;
		}
		bEveryoneReady = false;
		if (!Nomad->IsWalkingToLeave())
		{
			bEveryonePacked = false; // it packs, rests, eats, helps or lies on the ground: no hurry
			continue;
		}
		// Walking, but no closer than before for too long: something is in the way.
		FWalk& Walk = Walks.FindOrAdd(TObjectKey<ANomadsUnit>(Nomad));
		const FVector Spot = GetLeaveSpot(Nomad);
		const float Distance = static_cast<float>(FVector::Dist2D(Nomad->GetActorLocation(), Spot));
		if (Distance < Walk.Closest - 100.0f)
		{
			Walk.Closest = Distance;
			Walk.Seconds = 0.0f;
			continue;
		}
		Walk.Seconds += Passed;
		if (Walk.Seconds >= Data->StuckSeconds)
		{
			UE_LOG(LogNomads, Warning, TEXT("Journey: %s was stuck at %s and is put at the edge"),
				*Nomad->GetNomadName().ToString(), *Nomad->GetActorLocation().ToCompactString());
			Nomad->AddLogEntry(TEXT("Found no way to the edge and was brought there"));
			PutNomad(*Nomad, Spot, Nomad->GetActorRotation().Yaw);
			Walk = FWalk();
		}
	}

	if (bEveryoneReady)
	{
		BeginChange(TravelTarget);
	}
	else if (bEveryonePacked)
	{
		SetPhase(ENomadsJourneyPhase::Walking);
	}
}

// ---------------------------------------------------------------------------
// Changing map
// ---------------------------------------------------------------------------

bool UNomadsJourneySubsystem::CheatGoToMap(FIntPoint Map)
{
	const FIntPoint Size = GetWorldSize();
	if (!bJourney || Step != EChangeStep::None || Phase == ENomadsJourneyPhase::Over || Map == CurrentMap
		|| Map.X < 0 || Map.Y < 0 || Map.X >= Size.X || Map.Y >= Size.Y)
	{
		return false;
	}
	BeginChange(Map);
	return true;
}

bool UNomadsJourneySubsystem::CheatNewWorld(int32 Seed)
{
	if (!bJourney || Seed == 0 || Step != EChangeStep::None || Phase == ENomadsJourneyPhase::Over)
	{
		return false;
	}
	NextWorldSeed = Seed;
	BeginChange(FIntPoint::ZeroValue);
	return true;
}

void UNomadsJourneySubsystem::CheckLayouts(int32 FirstSeed, int32 Count, int32& OutMaps, TArray<FString>& OutProblems) const
{
	OutMaps = 0;
	OutProblems.Reset();
	const FNomadsMapAmounts Amounts = Data ? Data->Amounts : FNomadsMapAmounts();
	const float StartReach = UNomadsCampSettings::Get(this)->StartFromMiddle;
	int32 MostTries = 0;
	int32 AllTries = 0;
	const FIntPoint Size = GetWorldSize();
	for (int32 Seed = FirstSeed; Seed < FirstSeed + Count; ++Seed)
	{
		TMap<FIntPoint, FNomadsMapLayout> World;
		for (int32 X = 0; X < Size.X; ++X)
		{
			for (int32 Y = 0; Y < Size.Y; ++Y)
			{
				World.Add(FIntPoint(X, Y), FNomadsMapGenerator::Generate(Seed, FIntPoint(X, Y), Amounts, StartReach));
			}
		}
		for (const TPair<FIntPoint, FNomadsMapLayout>& Pair : World)
		{
			const FIntPoint Map = Pair.Key;
			const FNomadsMapLayout& Layout = Pair.Value;
			++OutMaps;
			AllTries += Layout.Tries;
			MostTries = FMath::Max(MostTries, Layout.Tries);
			auto Add = [&](const FString& What) { OutProblems.Add(FString::Printf(TEXT("world %d, map (%d, %d): %s"), Seed, Map.X, Map.Y, *What)); };

			const FString Problem = Layout.FindProblem(Amounts);
			if (!Problem.IsEmpty())
			{
				Add(Problem);
			}
			if (!Layout.IsSameAs(FNomadsMapGenerator::Generate(Seed, Map, Amounts, StartReach)))
			{
				Add(TEXT("the same seed gave another map"));
			}
			for (const ENomadsMapEdge Edge : { ENomadsMapEdge::North, ENomadsMapEdge::East })
			{
				const FNomadsMapLayout* Neighbour = World.Find(Map + NomadsMap::Step(Edge));
				if (Neighbour && !Layout.MatchesNeighbour(*Neighbour, Edge))
				{
					Add(FString::Printf(TEXT("edge %d doesn't match the neighbour"), static_cast<int32>(Edge)));
				}
			}
		}
	}
	UE_LOG(LogNomads, Log, TEXT("Journey: %d maps checked, %d problems. Rolls per map: %.1f on average, %d at most"),
		OutMaps, OutProblems.Num(), OutMaps > 0 ? static_cast<float>(AllTries) / OutMaps : 0.0f, MostTries);
}

FVector UNomadsJourneySubsystem::GetGatePoint(ENomadsMapEdge Edge) const
{
	return MapActor ? MapActor->GetLayout().Gates[static_cast<uint8>(Edge)] : FVector::ZeroVector;
}

void UNomadsJourneySubsystem::GetLastChangeSeconds(float& OutTotal, float& OutNavMesh) const
{
	OutTotal = LastChangeSeconds;
	OutNavMesh = LastNavMeshSeconds;
}

void UNomadsJourneySubsystem::BeginChange(FIntPoint Map)
{
	TravelTarget = Map;
	bFirstMap = false;
	Step = EChangeStep::Blackout;
	StepStarted = ChangeStarted = FPlatformTime::Seconds();
	for (ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		Nomad->SetHeldStill(true, /*bLog*/ false);
	}
	SetPhase(ENomadsJourneyPhase::ChangingMap);
}

void UNomadsJourneySubsystem::UpdateChange()
{
	const double Now = FPlatformTime::Seconds();
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	switch (Step)
	{
	case EChangeStep::Blackout:
		if (Now - StepStarted >= Data->BlackoutSeconds)
		{
			SwapMap();
			Step = EChangeStep::Settle;
			FramesLeft = 3;
		}
		break;

	case EChangeStep::Settle:
		// The navigation system hears about new ground a frame later.
		if (--FramesLeft <= 0)
		{
			StepStarted = Now;
			if (NavSys)
			{
				NavSys->Build(); // everything at once, and it waits until that is done
			}
			Step = EChangeStep::NavMesh;
		}
		break;

	case EChangeStep::NavMesh:
	{
		FVector Ground;
		const bool bDone = NavSys && !UNavigationSystemV1::IsNavigationBeingBuilt(GetWorld()) && FindGround(ArrivalPoint, Ground);
		const float Seconds = static_cast<float>(FPlatformTime::Seconds() - StepStarted);
		if (bDone || Seconds >= Data->NavTimeoutSeconds)
		{
			LastNavMeshSeconds = Seconds;
			FinishChange(bDone);
		}
		break;
	}

	default:
		break;
	}
}

void UNomadsJourneySubsystem::BuildMap(FIntPoint Map)
{
	CurrentMap = Map;
	Records.FindOrAdd(Map);
	MapActor = GetWorld()->SpawnActor<ANomadsMap>();
	MapActor->Build(FNomadsMapGenerator::Generate(WorldSeed, Map, Data->Amounts, UNomadsCampSettings::Get(this)->StartFromMiddle), *Data);
}

void UNomadsJourneySubsystem::SwapMap()
{
	ENomadsMapEdge Edge = ENomadsMapEdge::North;
	// Into another world: nobody walked through an edge, so the tribe starts at the camp.
	const bool bThroughEdge = FindEdgeTo(TravelTarget, Edge) && NextWorldSeed == 0;
	const TArray<ANomadsUnit*> Nomads = GetNomads(/*bAliveOnly*/ true);
	for (ANomadsUnit* Nomad : Nomads)
	{
		// The ground goes away: hang in the air instead of falling.
		Nomad->GetCharacterMovement()->DisableMovement();
		Nomad->SetBase(static_cast<FMovementBaseInterfaceData*>(nullptr));
	}

	SaveMap();
	MapActor->Destroy();
	if (NextWorldSeed != 0)
	{
		WorldSeed = NextWorldSeed;
		NextWorldSeed = 0;
		Records.Reset();
		for (TPair<TObjectKey<ANomadsUnit>, FDeath>& Pair : Deaths)
		{
			Pair.Value.Map = FIntPoint(-1, -1); // left behind in the old world: on no map of this one
		}
	}
	BuildMap(TravelTarget);
	RestoreMap();
	UpdateBodies();

	// Leaving through the north edge means arriving at the south edge, facing north.
	const FNomadsMapLayout& Layout = MapActor->GetLayout();
	ArrivalPoint = bThroughEdge ? Layout.Gates[static_cast<uint8>(NomadsMap::Opposite(Edge))] : Layout.Camp;
	const TArray<FVector> Places = MakeRows(ArrivalPoint, FVector(FVector2D(NomadsMap::Step(Edge)), 0.0), Nomads.Num());
	for (int32 i = 0; i < Nomads.Num(); ++i)
	{
		PutNomad(*Nomads[i], Places[i], NomadsMap::Yaw(Edge));
	}
}

void UNomadsJourneySubsystem::SaveMap()
{
	FMapRecord& Record = Records.FindOrAdd(CurrentMap);
	// Everything is written anew, except the parts of units that are still owed.
	TArray<float> Owed = MoveTemp(Record.Owed);
	TMap<FIntPoint, float> SpoilOwed = MoveTemp(Record.SpoilOwed);
	Record = FMapRecord();
	Record.Owed = MoveTemp(Owed);
	Record.SpoilOwed = MoveTemp(SpoilOwed);
	Record.LeftOnDay = GetDay();

	const TArray<FNomadsMapThing>& Things = MapActor->GetLayout().Things;
	for (int32 i = 0; i < Things.Num(); ++i)
	{
		const bool bRunsOut = Things[i].Kind == ENomadsMapThing::Tree || Things[i].Kind == ENomadsMapThing::Plant || Things[i].Kind == ENomadsMapThing::Rock
			|| Things[i].Kind == ENomadsMapThing::Water || Things[i].Kind == ENomadsMapThing::Reeds;
		const ANomadsResource* Resource = Cast<ANomadsResource>(MapActor->GetThing(i));
		Record.Amounts.Add(Resource ? Resource->GetAmount() : (bRunsOut ? 0 : -1));
	}

	// What the tribe built and left lying. Each gets a thing number after the layout's, for the memories.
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

	for (const ANomadsUnit* Nomad : GetNomads(/*bAliveOnly*/ true))
	{
		if (UNomadsMemoryComponent* Memory = Nomad->GetMemory())
		{
			TMap<int32, FNomadsMemory>& Known = Record.Memories.Add(TObjectKey<ANomadsUnit>(Nomad));
			for (const TPair<TObjectKey<AActor>, FNomadsMemory>& Pair : Memory->TakeMemories())
			{
				const int32 Index = MapActor->FindThing(Pair.Key);
				if (MapActor->GetThing(Index)) // used up by now: forgotten
				{
					Known.Add(Index, Pair.Value);
				}
				else if (const int32* Number = CampNumbers.Find(Pair.Key))
				{
					Known.Add(*Number, Pair.Value);
				}
			}
		}
	}

	if (Camp)
	{
		Camp->ClearMap();
	}
}

void UNomadsJourneySubsystem::RestoreMap()
{
	FMapRecord& Record = Records.FindOrAdd(CurrentMap);
	if (Record.Amounts.IsEmpty())
	{
		return; // new to the tribe
	}
	const double DaysAway = FMath::Max(0.0, GetDay() - Record.LeftOnDay);
	constexpr double Tolerance = 1e-4; // 1.99999 is meant to be 2
	Record.Owed.SetNumZeroed(Record.Amounts.Num());

	const TArray<FNomadsMapThing>& Things = MapActor->GetLayout().Things;
	for (int32 i = 0; i < Things.Num() && i < Record.Amounts.Num(); ++i)
	{
		ANomadsResource* Resource = Cast<ANomadsResource>(MapActor->GetThing(i));
		if (!Resource || Record.Amounts[i] < 0)
		{
			continue;
		}
		const float PerDay = Things[i].Kind == ENomadsMapThing::Rock ? 0.0f : (Things[i].Kind == ENomadsMapThing::Tree ? Data->TreesGrowPerDay : Data->PlantsGrowPerDay);
		const int32 Full = Resource->GetFullAmount();
		// Whole units show now, the rest is kept for the next time.
		const double Total = FMath::Min<double>(Full, Record.Owed[i] + Full * PerDay * DaysAway);
		const int32 Grown = FMath::FloorToInt32(Total + Tolerance);
		const int32 Left = FMath::Min(Full, Record.Amounts[i] + Grown);
		Record.Owed[i] = Left < Full ? static_cast<float>(FMath::Max(0.0, Total - Grown)) : 0.0f;
		if (Left < Full)
		{
			Resource->SetAmountLeft(Left); // 0 takes it off the map
		}
	}

	TArray<AActor*> LayoutThings;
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

void UNomadsJourneySubsystem::UpdateBodies()
{
	const double Today = GetDay();
	for (TPair<TObjectKey<ANomadsUnit>, FDeath>& Pair : Deaths)
	{
		FDeath& Death = Pair.Value;
		const bool bHere = Death.Map == CurrentMap;
		const double Age = Today - Death.DiedOn;
		UStaticMesh* Mesh = nullptr; // empty slot: the stage before it stays
		if (bHere && Age >= Data->DaysToSkeleton)
		{
			Mesh = Data->SkeletonMesh;
		}
		if (bHere && Age >= Data->DaysToDust && Data->DustMesh)
		{
			Mesh = Data->DustMesh;
		}

		if (ANomadsUnit* Body = Death.Body.Get())
		{
			Body->SetActorHiddenInGame(!bHere || Mesh);
		}
		AStaticMeshActor* Remains = Death.Remains.Get();
		if (!Mesh)
		{
			if (Remains)
			{
				Remains->Destroy();
			}
			continue;
		}
		if (!Remains)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Remains = GetWorld()->SpawnActor<AStaticMeshActor>(Death.Ground, FRotator(0.0, Death.Yaw, 0.0), Params);
			if (!Remains)
			{
				continue;
			}
			Remains->SetMobility(EComponentMobility::Movable);
			Remains->SetActorEnableCollision(false);
			Remains->GetStaticMeshComponent()->SetCanEverAffectNavigation(false);
			Death.Remains = Remains;
		}
		if (Remains->GetStaticMeshComponent()->GetStaticMesh() != Mesh)
		{
			Remains->GetStaticMeshComponent()->SetStaticMesh(Mesh);
		}
	}
}

void UNomadsJourneySubsystem::PutNomad(ANomadsUnit& Nomad, const FVector& Ground, float Yaw) const
{
	Nomad.GetCharacterMovement()->StopMovementImmediately();
	Nomad.SetActorLocationAndRotation(Ground + FVector(0.0, 0.0, Nomad.GetSimpleCollisionHalfHeight() + 2.0), FRotator(0.0, Yaw, 0.0),
		/*bSweep*/ false, nullptr, ETeleportType::TeleportPhysics);
}

void UNomadsJourneySubsystem::FinishChange(bool bNavMeshDone)
{
	if (!bNavMeshDone)
	{
		UE_LOG(LogNomads, Error, TEXT("Journey: the NavMesh of map (%d, %d) isn't done after %.0f s. Going on without it."),
			CurrentMap.X, CurrentMap.Y, LastNavMeshSeconds);
	}

	bool bAnyoneAlive = true;
	if (bFirstMap)
	{
		if (ANomadsWorldGameMode* GameMode = GetGameMode())
		{
			GameMode->SpawnTribeAt(ArrivalPoint);
		}
	}
	else
	{
		RestoreCamp();
		const TArray<ANomadsUnit*> Nomads = GetNomads(/*bAliveOnly*/ true);
		bAnyoneAlive = !Nomads.IsEmpty();
		for (ANomadsUnit* Nomad : Nomads)
		{
			FVector Ground;
			const FVector Feet = Nomad->GetActorLocation() - FVector(0.0, 0.0, Nomad->GetSimpleCollisionHalfHeight());
			if (FindGround(Feet, Ground))
			{
				PutNomad(*Nomad, Ground, Nomad->GetActorRotation().Yaw);
			}
			Nomad->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Nomad->EndJourney(/*bArrived*/ true);
			Nomad->SetHeldStill(false, /*bLog*/ false);
		}
	}

	Step = EChangeStep::None;
	LeaveSpots.Reset();
	Walks.Reset();
	TravelTarget = CurrentMap;
	LastChangeSeconds = static_cast<float>(FPlatformTime::Seconds() - ChangeStarted);
	UE_LOG(LogNomads, Log, TEXT("Journey: map (%d, %d) ready after %.2f s, NavMesh %.2f s"), CurrentMap.X, CurrentMap.Y, LastChangeSeconds, LastNavMeshSeconds);

	SetPhase(ENomadsJourneyPhase::OnMap);
	OnMapReady.Broadcast(CurrentMap);
	if (!bAnyoneAlive)
	{
		SetPhase(ENomadsJourneyPhase::Over);
		OnTribeDied.Broadcast();
	}
}
