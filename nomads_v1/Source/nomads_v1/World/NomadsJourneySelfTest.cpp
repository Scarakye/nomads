// The game plays one whole journey by itself and judges it (MS3 T27), so a packaged .exe can be tested without mouse or desktop:
//   nomads_v1.exe -ExecCmds="nomads.JourneyTest"        (starts in Lvl_Menu)
// It uses the player's own way through the game: the real buttons and the world map's cells. Per step it logs
//   JourneyTest: PASS <step> <details>   or   JourneyTest: FAIL <step> <why>
// takes a screenshot (Saved/Screenshots/.../JourneyTest_<n>_<step>.png), then logs JourneyTest: DONE <passed>/<total> and quits.
// The first FAIL ends the test. Not in a Shipping build. Read by Notes/build-tests/Test-Build.ps1.

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "NomadsCheats.h"
#include "NomadsUnit.h"
#include "UI/NomadsFlowWidgets.h"
#include "UI/NomadsWorldMapWidget.h"
#include "UnrealClient.h"
#include "World/NomadsJourneySubsystem.h"
#include "World/NomadsMapLayout.h"
#include "nomads_v1.h"

namespace NomadsJourneySelfTest
{
	constexpr int32 TribeSize = 6;
	/** Game speed on the walk to the next map. Lane B's flow test walks at the same speed. */
	constexpr float TravelSpeed = 8.0f;
	/** The tribe arrives in rows at the edge: nobody may be further from there than this (cm). */
	constexpr double ArrivalReach = 2000.0;

	enum class EResult : uint8 { Waiting, Passed, Failed };
	enum class EStage : uint8 { Working, Settling, Screenshot, Quitting };

	struct FStepInfo
	{
		const TCHAR* Name;
		/** Real seconds. All together stay below the 600 s of Test-Build.ps1. */
		double Limit;
	};
	const FStepInfo Steps[] = { { TEXT("menu"), 60.0 }, { TEXT("start"), 90.0 }, { TEXT("travel"), 220.0 }, { TEXT("gameover"), 20.0 }, { TEXT("back"), 120.0 } };
	constexpr int32 NumSteps = UE_ARRAY_COUNT(Steps);

	bool bRunning = false;

	/** The level being played right now. Asked for anew every frame, because levels come and go during the test. */
	UWorld* FindGameWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.World();
				if (World && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && World->HasBegunPlay() && !World->bIsTearingDown)
				{
					return World;
				}
			}
		}
		return nullptr;
	}

	template <class T>
	T* FindScreen(UWorld* World)
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Found, T::StaticClass(), /*TopLevelOnly*/ false);
		return Found.IsEmpty() ? nullptr : Cast<T>(Found[0]);
	}

	bool IsShown(const UUserWidget* Screen, const TCHAR* Name)
	{
		const UWidget* Part = Screen ? Screen->GetWidgetFromName(Name) : nullptr;
		return Part && Part->IsVisible();
	}

	/** Does what a click on this button does. False = it isn't there or can't be clicked. */
	bool ClickButton(const UUserWidget* Screen, const TCHAR* Name)
	{
		UButton* Button = Screen ? Cast<UButton>(Screen->GetWidgetFromName(Name)) : nullptr;
		if (!Button || !Button->IsVisible() || !Button->GetIsEnabled())
		{
			return false;
		}
		Button->OnClicked.Broadcast();
		return true;
	}

	void SetGameSpeed(UWorld* World, float Speed)
	{
		if (AWorldSettings* Settings = World ? World->GetWorldSettings() : nullptr)
		{
			Settings->SetTimeDilation(Speed);
		}
	}

	/** Without a window the mouse sits in a corner, and the screen edge pans the camera away from the tribe. Never touches the mouse of a visible game. */
	void KeepMouseOffEdge(UWorld* World)
	{
		static const bool bNoWindow = FParse::Param(FCommandLine::Get(), TEXT("RenderOffscreen"));
		APlayerController* Player = bNoWindow && World ? World->GetFirstPlayerController() : nullptr;
		int32 Width = 0;
		int32 Height = 0;
		if (Player)
		{
			Player->GetViewportSize(Width, Height);
		}
		if (Width > 0 && Height > 0)
		{
			Player->SetMouseLocation(Width / 2, Height / 2);
		}
	}

	TArray<ANomadsUnit*> FindLiving(UWorld* World)
	{
		TArray<ANomadsUnit*> Living;
		for (TActorIterator<ANomadsUnit> It(World); It; ++It)
		{
			if (!It->IsDead())
			{
				Living.Add(*It);
			}
		}
		return Living;
	}

	bool FindNavMesh(UWorld* World, const FVector& Around, FVector& OutPoint)
	{
		const UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(World);
		FNavLocation Found;
		if (NavSys && NavSys->ProjectPointToNavigation(Around, Found, FVector(200.0, 200.0, 250.0)))
		{
			OutPoint = Found.Location;
			return true;
		}
		return false;
	}

	/** Every nomad stands on NavMesh, and it leads from the tribe to every edge that has a neighbour. Empty = fine, else what is wrong. */
	FString FindNavProblem(UWorld* World, const UNomadsJourneySubsystem& Journey)
	{
		FVector Point;
		for (const ANomadsUnit* Nomad : FindLiving(World))
		{
			if (!FindNavMesh(World, Nomad->GetActorLocation() - FVector(0.0, 0.0, Nomad->GetSimpleCollisionHalfHeight()), Point))
			{
				return FString::Printf(TEXT("no NavMesh under %s at %s"), *Nomad->GetNomadName().ToString(), *Nomad->GetActorLocation().ToCompactString());
			}
		}
		FVector From;
		if (!FindNavMesh(World, Journey.GetArrivalPoint(), From))
		{
			return TEXT("no NavMesh where the tribe starts");
		}
		const FIntPoint Size = Journey.GetWorldSize();
		for (const ENomadsMapEdge Edge : { ENomadsMapEdge::North, ENomadsMapEdge::East, ENomadsMapEdge::South, ENomadsMapEdge::West })
		{
			const FIntPoint Neighbour = Journey.GetCurrentMap() + NomadsMap::Step(Edge);
			if (Neighbour.X < 0 || Neighbour.Y < 0 || Neighbour.X >= Size.X || Neighbour.Y >= Size.Y)
			{
				continue;
			}
			FVector To;
			const bool bOnNavMesh = FindNavMesh(World, Journey.GetGatePoint(Edge), To);
			if (bOnNavMesh && FVector::Dist(From, To) < 100.0)
			{
				continue; // the edge the tribe has just come in by: it stands there. A path to the same spot has one point, which Unreal calls invalid
			}
			const UNavigationPath* Path = bOnNavMesh ? UNavigationSystemV1::FindPathToLocationSynchronously(World, From, To) : nullptr;
			if (!Path || !Path->IsValid() || Path->IsPartial())
			{
				return FString::Printf(TEXT("no way to edge %d"), static_cast<int32>(Edge));
			}
		}
		return FString();
	}

	FString PhaseName(const UNomadsJourneySubsystem& Journey)
	{
		return StaticEnum<ENomadsJourneyPhase>()->GetNameStringByValue(static_cast<int64>(Journey.GetPhase()));
	}

	/** The test itself. Holds no game object, except the nomads as weak pointers: every level load throws the old ones away. */
	class FTest
	{
	public:
		/** Once per frame. False = finished. */
		bool Tick()
		{
			UWorld* World = FindGameWorld();
			const double Now = FPlatformTime::Seconds();
			if (Started == 0.0)
			{
				Started = Now;
			}
			KeepMouseOffEdge(World);

			switch (Stage)
			{
			case EStage::Working:
			{
				FString Text = TEXT("no level is running");
				EResult Result = World ? RunStep(World, Text) : EResult::Waiting;
				if (Result == EResult::Waiting && Now - Started >= Steps[Index].Limit)
				{
					Result = EResult::Failed;
					Text = FString::Printf(TEXT("not done after %.0f s: %s"), Steps[Index].Limit, *Text);
				}
				if (Result != EResult::Waiting)
				{
					bFailed = Result == EResult::Failed;
					Passed += bFailed ? 0 : 1;
					UE_LOG(LogNomads, Display, TEXT("JourneyTest: %s %s %s"), bFailed ? TEXT("FAIL") : TEXT("PASS"), Steps[Index].Name, *Text);
					GoTo(EStage::Settling);
				}
				break;
			}

			case EStage::Settling: // the picture should show the step's result, not the frame it began in
				if (Now - Started >= 1.0)
				{
					Picture = FPaths::ConvertRelativePathToFull(FPaths::ScreenShotDir() / FString::Printf(TEXT("JourneyTest_%d_%s.png"), Index + 1, Steps[Index].Name));
					FScreenshotRequest::RequestScreenshot(Picture, /*bInShowUI*/ true, /*bAddFilenameSuffix*/ false);
					GoTo(EStage::Screenshot);
				}
				break;

			case EStage::Screenshot:
			{
				const bool bTaken = !FScreenshotRequest::IsScreenshotRequested();
				if (!bTaken && Now - Started < 5.0)
				{
					break;
				}
				UE_LOG(LogNomads, Display, TEXT("JourneyTest: picture %s %s"), bTaken ? TEXT("taken:") : TEXT("not taken within 5 s:"), *Picture);
				if (bFailed || Index + 1 >= NumSteps)
				{
					SetGameSpeed(World, 1.0f);
					UE_LOG(LogNomads, Display, TEXT("JourneyTest: DONE %d/%d"), Passed, NumSteps);
					GoTo(EStage::Quitting);
				}
				else
				{
					++Index;
					Part = 0;
					GoTo(EStage::Working);
				}
				break;
			}

			case EStage::Quitting:
				if (Now - Started >= 0.5)
				{
					bRunning = false;
					if (!GIsEditor) // in Play mode this would close the whole Editor
					{
						FPlatformMisc::RequestExit(/*Force*/ false, TEXT("nomads.JourneyTest"));
					}
					return false;
				}
				break;
			}
			return true;
		}

	private:
		void GoTo(EStage NewStage)
		{
			Stage = NewStage;
			Started = FPlatformTime::Seconds();
		}

		/** OutText = details of a pass, the reason of a fail, or what it is waiting for. */
		EResult RunStep(UWorld* World, FString& OutText)
		{
			switch (Index)
			{
			case 0: return CheckMenu(World, OutText);
			case 1: return StartJourney(World, OutText);
			case 2: return Travel(World, OutText);
			case 3: return KillTribe(World, OutText);
			default: return GoBack(World, OutText);
			}
		}

		EResult CheckMenu(UWorld* World, FString& OutText) const
		{
			const FString Level = UGameplayStatics::GetCurrentLevelName(World);
			const UNomadsMenuWidget* Menu = FindScreen<UNomadsMenuWidget>(World);
			if (Level != TEXT("Lvl_Menu") || !IsShown(Menu, TEXT("StartJourneyButton")) || !IsShown(Menu, TEXT("QuitButton")))
			{
				OutText = FString::Printf(TEXT("level %s, menu %s"), *Level, Menu ? TEXT("without its buttons") : TEXT("not there"));
				return EResult::Waiting;
			}
			OutText = TEXT("Lvl_Menu with Start Journey and Quit");
			return EResult::Passed;
		}

		EResult StartJourney(UWorld* World, FString& OutText)
		{
			if (Part == 0)
			{
				if (!ClickButton(FindScreen<UNomadsMenuWidget>(World), TEXT("StartJourneyButton")))
				{
					OutText = TEXT("the Start Journey button can't be clicked");
					return EResult::Failed;
				}
				Part = 1;
			}
			return CheckNewJourney(World, OutText);
		}

		/** A journey that has just begun: six living nomads on a finished map, and nothing left over from an earlier one. */
		EResult CheckNewJourney(UWorld* World, FString& OutText) const
		{
			const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(World);
			const UNomadsJourneyWidget* Screens = FindScreen<UNomadsJourneyWidget>(World);
			if (!Journey || !Journey->IsJourney())
			{
				OutText = TEXT("no journey yet, level ") + UGameplayStatics::GetCurrentLevelName(World);
				return EResult::Waiting;
			}
			if (Journey->GetPhase() != ENomadsJourneyPhase::OnMap || !Screens || IsShown(Screens, TEXT("BlackScreen")))
			{
				OutText = FString::Printf(TEXT("phase %s, %s"), *PhaseName(*Journey), Screens ? TEXT("black screen") : TEXT("no journey screens"));
				return EResult::Waiting;
			}

			const int32 Alive = FindLiving(World).Num();
			const FNomadsJourneyStats Stats = Journey->GetStats();
			if (Alive != TribeSize || Stats.Nomads.Num() != TribeSize)
			{
				OutText = FString::Printf(TEXT("%d living nomads and %d in the statistics instead of %d"), Alive, Stats.Nomads.Num(), TribeSize);
				return EResult::Failed;
			}
			if (Stats.Days != 0 || Stats.MapsVisited != 1 || !Stats.Gathered.IsEmpty())
			{
				OutText = FString::Printf(TEXT("not a clean start: day %d, %d maps visited, %d kinds gathered"), Stats.Days, Stats.MapsVisited, Stats.Gathered.Num());
				return EResult::Failed;
			}
			const FString Problem = FindNavProblem(World, *Journey);
			if (!Problem.IsEmpty())
			{
				OutText = Problem;
				return EResult::Failed;
			}
			float Total = 0.0f;
			float NavMesh = 0.0f;
			Journey->GetLastChangeSeconds(Total, NavMesh);
			OutText = FString::Printf(TEXT("%d nomads, world %d, map (%d, %d), ready after %.2f s, NavMesh %.2f s"),
				Alive, Journey->GetWorldSeed(), Journey->GetCurrentMap().X, Journey->GetCurrentMap().Y, Total, NavMesh);
			return EResult::Passed;
		}

		EResult Travel(UWorld* World, FString& OutText)
		{
			UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(World);
			if (!Journey)
			{
				OutText = TEXT("the journey is gone");
				return EResult::Failed;
			}
			if (Part == 0)
			{
				return OrderTravel(World, *Journey, OutText);
			}

			const ENomadsJourneyPhase Phase = Journey->GetPhase();
			if (Phase == ENomadsJourneyPhase::Packing || Phase == ENomadsJourneyPhase::Walking)
			{
				int32 Ready = 0;
				int32 Alive = 0;
				Journey->GetReadyCount(Ready, Alive);
				OutText = FString::Printf(TEXT("%s %d/%d"), *PhaseName(*Journey), Ready, Alive);
				return EResult::Waiting;
			}
			SetGameSpeed(World, 1.0f);
			if (Phase == ENomadsJourneyPhase::Over)
			{
				OutText = TEXT("the whole tribe died on the way");
				return EResult::Failed;
			}
			if (Phase != ENomadsJourneyPhase::OnMap)
			{
				OutText = PhaseName(*Journey);
				return EResult::Waiting;
			}
			return CheckArrival(World, *Journey, OutText);
		}

		EResult OrderTravel(UWorld* World, const UNomadsJourneySubsystem& Journey, FString& OutText)
		{
			UNomadsWorldMapWidget* WorldMap = FindScreen<UNomadsWorldMapWidget>(World);
			if (!WorldMap)
			{
				OutText = TEXT("no world map screen");
				return EResult::Failed;
			}
			const FIntPoint Size = Journey.GetWorldSize();
			Target = FIntPoint(-1, -1);
			for (const ENomadsMapEdge Edge : { ENomadsMapEdge::North, ENomadsMapEdge::East, ENomadsMapEdge::South, ENomadsMapEdge::West })
			{
				const FIntPoint Map = Journey.GetCurrentMap() + NomadsMap::Step(Edge);
				if (Journey.GetMapInfo(Map).bCanTravel)
				{
					Target = Map;
					break;
				}
			}
			if (Target.X < 0)
			{
				OutText = TEXT("no neighbouring map can be travelled to");
				return EResult::Failed;
			}
			Travellers.Reset();
			for (ANomadsUnit* Nomad : FindLiving(World))
			{
				Travellers.Add(Nomad);
			}
			Ordered = FPlatformTime::Seconds();
			WorldMap->ChooseCell(Target.X * Size.Y + Target.Y); // a click on that map's cell
			if (Journey.GetPhase() != ENomadsJourneyPhase::Packing || Journey.GetTravelTarget() != Target)
			{
				OutText = FString::Printf(TEXT("the order to go to map (%d, %d) did nothing"), Target.X, Target.Y);
				return EResult::Failed;
			}
			SetGameSpeed(World, TravelSpeed);
			UE_LOG(LogNomads, Display, TEXT("JourneyTest: travel is the real trip on foot to map (%d, %d), at %.0fx speed"), Target.X, Target.Y, TravelSpeed);
			Part = 1;
			OutText = TEXT("the tribe was told to leave");
			return EResult::Waiting;
		}

		EResult CheckArrival(UWorld* World, const UNomadsJourneySubsystem& Journey, FString& OutText)
		{
			if (Journey.GetCurrentMap() != Target)
			{
				OutText = FString::Printf(TEXT("the trip ended on map (%d, %d) instead of (%d, %d)"), Journey.GetCurrentMap().X, Journey.GetCurrentMap().Y, Target.X, Target.Y);
				return EResult::Failed;
			}
			if (Part == 1) // right after the map change, before anyone wanders off
			{
				Arrived = 0;
				Died = 0;
				for (const TWeakObjectPtr<ANomadsUnit>& Traveller : Travellers)
				{
					const ANomadsUnit* Nomad = Traveller.Get();
					if (!Nomad)
					{
						OutText = TEXT("a nomad has vanished");
						return EResult::Failed;
					}
					if (Nomad->IsDead())
					{
						++Died;
						continue;
					}
					if (FVector::Dist2D(Nomad->GetActorLocation(), Journey.GetArrivalPoint()) > ArrivalReach)
					{
						OutText = FString::Printf(TEXT("%s isn't at the edge but at %s"), *Nomad->GetNomadName().ToString(), *Nomad->GetActorLocation().ToCompactString());
						return EResult::Failed;
					}
					++Arrived;
				}
				const FString Problem = FindNavProblem(World, Journey);
				if (!Problem.IsEmpty())
				{
					OutText = Problem;
					return EResult::Failed;
				}
				TripSeconds = FPlatformTime::Seconds() - Ordered;
				Part = 2;
			}
			if (IsShown(FindScreen<UNomadsJourneyWidget>(World), TEXT("BlackScreen")))
			{
				OutText = TEXT("arrived, but the screen is still black");
				return EResult::Waiting;
			}
			float Total = 0.0f;
			float NavMesh = 0.0f;
			Journey.GetLastChangeSeconds(Total, NavMesh);
			OutText = FString::Printf(TEXT("on foot at %.0fx speed to map (%d, %d) in %.0f s, %d arrived, %d died on the way, map change %.2f s, NavMesh %.2f s"),
				TravelSpeed, Target.X, Target.Y, TripSeconds, Arrived, Died, Total, NavMesh);
			return EResult::Passed;
		}

		EResult KillTribe(UWorld* World, FString& OutText)
		{
			const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(World);
			if (!Journey)
			{
				OutText = TEXT("the journey is gone");
				return EResult::Failed;
			}
			if (Part == 0)
			{
				for (ANomadsUnit* Nomad : FindLiving(World))
				{
					Nomad->DoCheat(ENomadsCheat::Kill);
				}
				Part = 1;
			}
			const UNomadsJourneyWidget* Screens = FindScreen<UNomadsJourneyWidget>(World);
			if (Journey->GetPhase() != ENomadsJourneyPhase::Over || !IsShown(Screens, TEXT("GameOverScreen")))
			{
				OutText = FString::Printf(TEXT("phase %s, %d alive, no game over screen"), *PhaseName(*Journey), FindLiving(World).Num());
				return EResult::Waiting;
			}
			const FNomadsJourneyStats Stats = Journey->GetStats();
			OutText = FString::Printf(TEXT("game over screen after %d days, %d maps visited"), Stats.Days, Stats.MapsVisited);
			return EResult::Passed;
		}

		EResult GoBack(UWorld* World, FString& OutText)
		{
			if (Part == 0)
			{
				if (!ClickButton(FindScreen<UNomadsJourneyWidget>(World), TEXT("GameOverMenuButton")))
				{
					OutText = TEXT("the Main menu button can't be clicked");
					return EResult::Failed;
				}
				Part = 1;
			}
			if (Part == 1)
			{
				if (CheckMenu(World, OutText) != EResult::Passed)
				{
					return EResult::Waiting;
				}
				if (!ClickButton(FindScreen<UNomadsMenuWidget>(World), TEXT("StartJourneyButton")))
				{
					OutText = TEXT("the Start Journey button can't be clicked the second time");
					return EResult::Failed;
				}
				Part = 2;
			}
			const EResult Result = CheckNewJourney(World, OutText);
			if (Result == EResult::Passed)
			{
				OutText = TEXT("menu, then a new journey: ") + OutText;
			}
			return Result;
		}

		EStage Stage = EStage::Working;
		int32 Index = 0;
		/** How far a step is that does several things. */
		int32 Part = 0;
		/** When the stage began, in real time. */
		double Started = 0.0;
		int32 Passed = 0;
		bool bFailed = false;
		FString Picture;

		FIntPoint Target = FIntPoint::ZeroValue;
		TArray<TWeakObjectPtr<ANomadsUnit>> Travellers;
		double Ordered = 0.0;
		double TripSeconds = 0.0;
		int32 Arrived = 0;
		int32 Died = 0;
	};

	FAutoConsoleCommand JourneyTestCommand(
		TEXT("nomads.JourneyTest"),
		TEXT("Plays a whole journey from the main menu by itself, logs PASS or FAIL per step, then quits the game."),
		FConsoleCommandDelegate::CreateLambda([]()
		{
			if (bRunning)
			{
				return;
			}
			bRunning = true;
			// The engine's own ticker: it belongs to no level, so it goes on through every level load.
			FTSTicker::GetCoreTicker().AddTicker(TEXT("NomadsJourneyTest"), 0.0f, [Test = MakeShared<FTest>()](float) { return Test->Tick(); });
		}));
}

#endif // !UE_BUILD_SHIPPING
