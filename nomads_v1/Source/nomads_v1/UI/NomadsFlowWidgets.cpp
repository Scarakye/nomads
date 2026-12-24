#include "NomadsFlowWidgets.h"
#include "nomads_v1.h"
#include "NomadsCameraPawn.h"
#include "Resources/NomadsResource.h"
#include "World/NomadsJourneySubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"

// ---------------------------------------------------------------------------
// Base
// ---------------------------------------------------------------------------

void UNomadsFlowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// The widget itself lets clicks through; its shown panels don't. Always "visible", so it keeps ticking.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WidgetTree->RootWidget = Canvas;
		BuildScreens(Canvas);
	}
}

// A click that reaches one of these came through a shown panel: it ends here.
FReply UNomadsFlowWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}

FReply UNomadsFlowWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}

FReply UNomadsFlowWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}

FReply UNomadsFlowWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Handled();
}

UVerticalBox* UNomadsFlowWidget::AddFullScreen(UCanvasPanel* Canvas, const TCHAR* Name, const FLinearColor& Color,
	TObjectPtr<UWidget>& OutScreen)
{
	UBorder* Screen = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
	Screen->SetBrushColor(Color);
	Screen->SetHorizontalAlignment(HAlign_Center);
	Screen->SetVerticalAlignment(VAlign_Center);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Screen->SetContent(Column);
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Screen))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CanvasSlot->SetOffsets(FMargin(0.0f));
	}
	OutScreen = Screen;
	return Column;
}

UTextBlock* UNomadsFlowWidget::MakeLine(const FString& Text, int32 Size, const FColor& Color) const
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(FText::FromString(Text));
	Block->SetColorAndOpacity(FSlateColor(FLinearColor(Color)));
	Block->SetJustification(ETextJustify::Center);
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = Size;
	Block->SetFont(Font);
	return Block;
}

UTextBlock* UNomadsFlowWidget::AddLine(UVerticalBox* Column, const FString& Text, int32 Size, const FColor& Color)
{
	UTextBlock* Block = MakeLine(Text, Size, Color);
	if (UVerticalBoxSlot* LineSlot = Column->AddChildToVerticalBox(Block))
	{
		LineSlot->SetHorizontalAlignment(HAlign_Center);
		LineSlot->SetPadding(FMargin(0.0f, 4.0f));
	}
	return Block;
}

UButton* UNomadsFlowWidget::AddButton(UVerticalBox* Column, const TCHAR* Name, const FString& Caption)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
	Button->AddChild(MakeLine(Caption, TextSize, FColor::White));
	if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
		ButtonSlot->SetPadding(FMargin(0.0f, 6.0f));
	}
	return Button;
}

// ---------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------

void UNomadsMenuWidget::BuildScreens(UCanvasPanel* Canvas)
{
	TObjectPtr<UWidget> Screen;
	UVerticalBox* Column = AddFullScreen(Canvas, TEXT("MenuScreen"), FLinearColor(0.01f, 0.01f, 0.012f, 1.0f), Screen);
	AddLine(Column, TEXT("NOMADS"), TitleSize, TitleColor);
	AddButton(Column, TEXT("StartJourneyButton"), TEXT("Start Journey"))->OnClicked.AddDynamic(this, &UNomadsMenuWidget::StartJourney);
	AddButton(Column, TEXT("QuitButton"), TEXT("Quit"))->OnClicked.AddDynamic(this, &UNomadsMenuWidget::Quit);
}

void UNomadsMenuWidget::StartJourney()
{
	UNomadsJourneySubsystem::StartJourney(this);
}

void UNomadsMenuWidget::Quit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

// ---------------------------------------------------------------------------
// Journey screens
// ---------------------------------------------------------------------------

void UNomadsJourneyWidget::BuildScreens(UCanvasPanel* Canvas)
{
	// Order = drawing order: the game over screen and the Esc panel lie over the black one.
	AddFullScreen(Canvas, TEXT("BlackScreen"), FLinearColor::Black, BlackScreen);

	UVerticalBox* Over = AddFullScreen(Canvas, TEXT("GameOverScreen"), PanelColor, GameOverScreen);
	AddLine(Over, TEXT("The tribe is gone"), TitleSize, TitleColor);
	SummaryText = AddLine(Over, TEXT(""), TextSize, FColor::White);
	AddButton(Over, TEXT("GameOverMenuButton"), TEXT("Main menu"))->OnClicked.AddDynamic(this, &UNomadsJourneyWidget::HandleMainMenu);

	UVerticalBox* Escape = AddFullScreen(Canvas, TEXT("EscapeScreen"), FLinearColor(0.0f, 0.0f, 0.0f, 0.5f), EscapeScreen);
	AddButton(Escape, TEXT("ContinueButton"), TEXT("Continue"))->OnClicked.AddDynamic(this, &UNomadsJourneyWidget::HandleContinue);
	AddButton(Escape, TEXT("EscapeMenuButton"), TEXT("Main menu"))->OnClicked.AddDynamic(this, &UNomadsJourneyWidget::HandleMainMenu);
	AddButton(Escape, TEXT("EscapeQuitButton"), TEXT("Quit"))->OnClicked.AddDynamic(this, &UNomadsJourneyWidget::HandleQuit);

	BlackScreen->SetVisibility(ESlateVisibility::Collapsed);
	GameOverScreen->SetVisibility(ESlateVisibility::Collapsed);
	EscapeScreen->SetVisibility(ESlateVisibility::Collapsed);
}

void UNomadsJourneyWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime); // InDeltaTime is real time: game speed and pause don't matter

	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	if (!Journey || !Journey->IsJourney())
	{
		return;
	}
	const ENomadsJourneyPhase Phase = Journey->GetPhase();
	const bool bBlack = Phase == ENomadsJourneyPhase::Loading || Phase == ENomadsJourneyPhase::ChangingMap;
	const bool bOver = Phase == ENomadsJourneyPhase::Over;
	const ENomadsJourneyPhase Before = static_cast<ENomadsJourneyPhase>(LastPhase); // starts as Loading
	const bool bWasBlack = Before == ENomadsJourneyPhase::Loading || Before == ENomadsJourneyPhase::ChangingMap;
	LastPhase = static_cast<uint8>(Phase);

	if (BlackScreen)
	{
		BlackScreen->SetVisibility(bBlack ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if ((bBlack || bOver) && bEscapeOpen)
	{
		SetEscapeOpen(false);
	}

	if (bBlack)
	{
		ChangingSeconds += InDeltaTime;
		if (ChangingSeconds > BlackScreenWarnSeconds && !bChangeWarned)
		{
			bChangeWarned = true;
			UE_LOG(LogNomads, Error, TEXT("Journey: the screen has been black for %.0f s."), ChangingSeconds);
		}
	}
	else
	{
		ChangingSeconds = 0.0f;
		bChangeWarned = false;
		const APlayerController* Player = GetOwningPlayer();
		ANomadsCameraPawn* Camera = Player ? Player->GetPawn<ANomadsCameraPawn>() : nullptr;
		if (bWasBlack && Camera)
		{
			Camera->FocusOnLocation(Journey->GetArrivalPoint(), 0.0f); // the new map appears on the tribe
		}
	}

	if (bOver && GameOverScreen && !GameOverScreen->IsVisible())
	{
		OverSeconds += InDeltaTime;
		if (OverSeconds >= GameOverDelaySeconds)
		{
			ShowGameOver();
		}
	}

	SetCameraLocked(bBlack || bEscapeOpen || (GameOverScreen && GameOverScreen->IsVisible()));
}

void UNomadsJourneyWidget::ToggleEscapeMenu()
{
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	if (!Journey || !Journey->IsJourney())
	{
		return;
	}
	// Not while turning the camera or dragging a box: the paused game could miss the button's release,
	// which would leave the cursor pinned.
	const APlayerController* Player = GetOwningPlayer();
	if (!bEscapeOpen && Player
		&& (Player->IsInputKeyDown(EKeys::MiddleMouseButton) || Player->IsInputKeyDown(EKeys::LeftMouseButton)))
	{
		return;
	}
	const ENomadsJourneyPhase Phase = Journey->GetPhase();
	if (Phase != ENomadsJourneyPhase::Loading && Phase != ENomadsJourneyPhase::ChangingMap && Phase != ENomadsJourneyPhase::Over)
	{
		SetEscapeOpen(!bEscapeOpen);
	}
}

void UNomadsJourneyWidget::SetEscapeOpen(bool bOpen)
{
	bEscapeOpen = bOpen;
	if (EscapeScreen)
	{
		EscapeScreen->SetVisibility(bOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (APlayerController* Player = GetOwningPlayer())
	{
		if (bPauseWhileEscapeMenu)
		{
			Player->SetPause(bOpen);
		}
	}
	SetCameraLocked(bOpen);
}

/** The game over summary. Days are counted from 1 for the player. */
static FString DescribeJourney(const FNomadsJourneyStats& Stats)
{
	// Enum names, not DisplayName metadata: that doesn't exist in a packaged build.
	const UEnum* Types = StaticEnum<ENomadsResourceType>();
	TArray<FString> Gathered;
	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		if (const int32* Count = Stats.Gathered.Find(Type))
		{
			Gathered.Add(FString::Printf(TEXT("%s %d"),
				*FName::NameToDisplayString(Types->GetNameStringByValue(static_cast<int64>(Type)), false), *Count));
		}
	}

	FString Text = FString::Printf(TEXT("Days survived: %d\nMaps visited: %d\nGathered: %s\n"), Stats.Days, Stats.MapsVisited,
		Gathered.IsEmpty() ? TEXT("nothing") : *FString::Join(Gathered, TEXT(", ")));
	for (const FNomadsJourneyNomad& Nomad : Stats.Nomads)
	{
		Text += Nomad.bDead
			? FString::Printf(TEXT("\n%s: %s, day %d"), *Nomad.Name.ToString(), *Nomad.Cause.ToString(), Nomad.DeathDay + 1)
			: FString::Printf(TEXT("\n%s: alive"), *Nomad.Name.ToString());
	}
	return Text;
}

void UNomadsJourneyWidget::ShowGameOver()
{
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	if (Journey && SummaryText)
	{
		SummaryText->SetText(FText::FromString(DescribeJourney(Journey->GetStats())));
	}
	if (GameOverScreen)
	{
		GameOverScreen->SetVisibility(ESlateVisibility::Visible);
	}
}

void UNomadsJourneyWidget::SetCameraLocked(bool bLocked) const
{
	const APlayerController* Player = GetOwningPlayer();
	if (ANomadsCameraPawn* Camera = Player ? Player->GetPawn<ANomadsCameraPawn>() : nullptr)
	{
		Camera->SetInputLocked(bLocked);
	}
}

void UNomadsJourneyWidget::HandleContinue()
{
	SetEscapeOpen(false);
}

void UNomadsJourneyWidget::HandleMainMenu()
{
	SetEscapeOpen(false); // unpauses first
	UNomadsJourneySubsystem::ReturnToMenu(this);
}

void UNomadsJourneyWidget::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
