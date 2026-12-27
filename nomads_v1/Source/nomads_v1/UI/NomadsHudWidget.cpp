#include "NomadsHudWidget.h"
#include "nomads_v1.h"
#include "NomadsBarsWidget.h"
#include "NomadsListRowWidget.h"
#include "NomadsPortraitStudio.h"
#include "NomadsCameraPawn.h"
#include "NomadsRTSController.h"
#include "NomadsUnit.h"
#include "NomadsCheats.h"
#include "NomadsIdButton.h"
#include "NomadsFlowWidgets.h"
#include "NomadsWorldMapWidget.h"
#include "NomadsBuildMenuWidget.h"
#include "NomadsSitePanelWidget.h"
#include "World/NomadsJourneySubsystem.h"
#include "Resources/NomadsResource.h"
#include "Resources/NomadsResourcePatch.h"
#include "Knowledge/NomadsKnowledgeComponent.h"
#include "Knowledge/NomadsKnowledgeTags.h"
#include "NomadsSidePanelSource.h"
#include "Status/NomadsStatusComponent.h"
#include "Survival/NomadsSurvivalComponent.h"
#include "Appearance/NomadBipedAppearanceComponent.h"
#include "Log/NomadsActivityLogComponent.h"
#include "Environment/NomadsTimeWeather.h"
#include "Discovery/NomadsDiscovery.h"
#include "Memory/NomadsMemoryComponent.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/Slider.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"

// Cheat toggle buttons: caption "Name: ON/OFF" and a green (ON) / red (OFF) tint. Tune the colours here.
static const FLinearColor ToggleOnColor(0.10f, 0.55f, 0.15f, 1.0f);
static const FLinearColor ToggleOffColor(0.65f, 0.12f, 0.12f, 1.0f);

// Tabs of the info panel. A side panel section appears in the tab named like its title.
static const TCHAR* const InfoTabNames[] = { TEXT("Memories"), TEXT("Knowledge"), TEXT("Personality"), TEXT("Genetics") };

static void StyleToggleButton(UButton* Button, const TCHAR* Name, bool bOn)
{
	if (!Button)
	{
		return;
	}
	Button->SetBackgroundColor(bOn ? ToggleOnColor : ToggleOffColor);
	if (UTextBlock* Caption = Cast<UTextBlock>(Button->GetChildAt(0)))
	{
		const FText NewText = FText::FromString(FString::Printf(TEXT("%s: %s"), Name, bOn ? TEXT("ON") : TEXT("OFF")));
		if (!Caption->GetText().EqualTo(NewText))
		{
			Caption->SetText(NewText);
		}
	}
}

// Hold still / Freeze status buttons show the state of the nomad shown in the panel (the last selected one).
static void RefreshToggleButtons(UWidgetTree* Tree, const ANomadsUnit* Active, const ANomadsTimeWeather* TW, bool bAllBars)
{
	if (!Tree)
	{
		return;
	}
	const bool bHeld = Active && Active->IsHeldStill();
	const bool bFrozen = Active && Active->GetStatus() && Active->GetStatus()->IsFrozen();
	StyleToggleButton(Tree->FindWidget<UButton>(TEXT("HoldStillButton")), TEXT("Hold still"), bHeld);
	StyleToggleButton(Tree->FindWidget<UButton>(TEXT("FreezeStatusButton")), TEXT("Freeze status"), bFrozen);
	const ANomadsDiscovery* Discovery = ANomadsDiscovery::Get(Tree);
	StyleToggleButton(Tree->FindWidget<UButton>(TEXT("RevealMapButton")), TEXT("Show whole map"), !Discovery || Discovery->IsRevealAll());
	StyleToggleButton(Tree->FindWidget<UButton>(TEXT("MoonlightButton")), TEXT("Moonlight"), TW && TW->bMoonlight);
	StyleToggleButton(Tree->FindWidget<UButton>(TEXT("AllBarsButton")), TEXT("All bars"), bAllBars);
}

UNomadsHudWidget::UNomadsHudWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	RowWidgetClass = UNomadsListRowWidget::StaticClass();
}

void UNomadsHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// The widget itself must never swallow clicks meant for the world: only its buttons and panels do.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	// Start-open flags BEFORE the layout is built: the log, cheat and time panels read them while being built.
	bListOpen = bListStartsOpen;
	bLogOpen = bLogStartsOpen;
	bCheatsOpen = true;
	bCheatsVisible = bCheatsStartOpen;
	bTimePanelOpen = bTimePanelStartsOpen;
	bWeatherPanelOpen = bWeatherPanelStartsOpen;

	if (!NomadsButton && !NomadListBox && !InfoLinesBox && WidgetTree)
	{
		BuildDefaultLayout();
	}
	else if (!WidgetTree)
	{
		UE_LOG(LogNomads, Warning, TEXT("%s has no WidgetTree: no HUD."), *GetName());
	}

	if (NomadListPanel)
	{
		NomadListPanel->SetVisibility(bListOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (NomadsButton)
	{
		NomadsButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleNomadsButtonClicked);
	}
	if (bTimePanelOpen)
	{
		ApplyTimeScale(); // time panel set to start open: run at its default speed from the start
	}
	CreateJourneyWidgets();
}

void UNomadsHudWidget::CreateJourneyWidgets()
{
	APlayerController* Player = GetOwningPlayer();
	if (!Player)
	{
		return;
	}
	// Build menu and site panel: in every level, above the HUD and under the journey's screens.
	BuildMenuWidget = CreateWidget<UNomadsBuildMenuWidget>(Player, UNomadsBuildMenuWidget::StaticClass());
	if (BuildMenuWidget)
	{
		BuildMenuWidget->AddToViewport(5);
	}
	SitePanelWidget = CreateWidget<UNomadsSitePanelWidget>(Player, UNomadsSitePanelWidget::StaticClass());
	if (SitePanelWidget)
	{
		SitePanelWidget->AddToViewport(5);
	}
	// Both sit above the HUD and show nothing outside a journey.
	WorldMapWidget = CreateWidget<UNomadsWorldMapWidget>(Player, UNomadsWorldMapWidget::StaticClass());
	if (WorldMapWidget)
	{
		WorldMapWidget->AddToViewport(10);
	}
	JourneyWidget = CreateWidget<UNomadsJourneyWidget>(Player, UNomadsJourneyWidget::StaticClass());
	if (JourneyWidget)
	{
		JourneyWidget->AddToViewport(100);
	}
}

void UNomadsHudWidget::ToggleEscapeMenu()
{
	if (JourneyWidget)
	{
		JourneyWidget->ToggleEscapeMenu();
	}
}

void UNomadsHudWidget::NativeDestruct()
{
	if (bTimePanelOpen)
	{
		SetTimePanelOpen(false); // never leave the game sped up, slowed or paused once its panel is gone
	}
	if (JourneyWidget)
	{
		JourneyWidget->RemoveFromParent();
	}
	if (WorldMapWidget)
	{
		WorldMapWidget->RemoveFromParent();
	}
	if (BuildMenuWidget)
	{
		BuildMenuWidget->RemoveFromParent();
	}
	if (SitePanelWidget)
	{
		SitePanelWidget->RemoveFromParent();
	}
	if (ANomadsPortraitStudio* Studio = PortraitStudio.Get())
	{
		Studio->Destroy(); // the portrait studio belongs to this HUD
	}
	PortraitStudio.Reset();
	Super::NativeDestruct();
}

UTextBlock* UNomadsHudWidget::MakeText(const TCHAR* WidgetName, const FString& Text, const FColor& Color) const
{
	// Empty name = let Unreal pick a unique one. A repeated name would reuse an old widget object instead of making a new one.
	const FName Name = (WidgetName && *WidgetName) ? FName(WidgetName) : NAME_None;
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
	Block->SetText(FText::FromString(Text));
	Block->SetColorAndOpacity(FSlateColor(FLinearColor(Color)));
	FSlateFontInfo Font = Block->GetFont();
	Font.Size = FontSize;
	Block->SetFont(Font);
	return Block;
}

void UNomadsHudWidget::BuildDefaultLayout()
{
	// Root canvas: reuse the Blueprint's own if it has one.
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		WidgetTree->RootWidget = Canvas;
	}

	// Overhead layer first, so it is drawn behind the panels. Full-screen, never blocks clicks.
	OverheadLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("OverheadLayer"));
	OverheadLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* LayerSlot = Canvas->AddChildToCanvas(OverheadLayer))
	{
		LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		LayerSlot->SetOffsets(FMargin(0.0f));
	}

	// ---- Top-left: "Nomads" button, with the list under it ----
	UVerticalBox* LeftBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LeftBox"));

	NomadsButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("NomadsButton"));
	NomadsButton->AddChild(MakeText(TEXT("NomadsButtonText"), TEXT("Nomads"), FColor::White));
	LeftBox->AddChildToVerticalBox(NomadsButton);

	UBorder* ListBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("NomadListPanel"));
	ListBorder->SetBrushColor(PanelColor);
	ListBorder->SetPadding(FMargin(6.0f));
	USizeBox* ListSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("NomadListSize"));
	ListSize->SetMinDesiredWidth(ListMinWidth);
	ListSize->SetMaxDesiredHeight(ListMaxHeight);
	NomadListBox = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("NomadListBox"));
	ListSize->AddChild(NomadListBox);
	ListBorder->SetContent(ListSize);
	NomadListPanel = ListBorder;
	if (UVerticalBoxSlot* ListSlot = LeftBox->AddChildToVerticalBox(ListBorder))
	{
		ListSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(LeftBox))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(EdgeMargin, EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}

	// ---- Right edge: info panel ----
	UBorder* InfoBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InfoPanel"));
	InfoBorder->SetBrushColor(PanelColor);
	InfoBorder->SetPadding(FMargin(8.0f));
	USizeBox* InfoSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("InfoSize"));
	InfoSize->SetMinDesiredWidth(InfoPanelMinWidth);
	InfoLinesBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InfoLinesBox"));
	// Name, then the tabs, then the open tab's lines.
	UVerticalBox* InfoColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InfoColumn"));
	InfoNameText = MakeText(TEXT("InfoNameText"), TEXT(""), NomadNameColor);
	InfoColumn->AddChildToVerticalBox(InfoNameText);
	UHorizontalBox* TabBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("InfoTabBar"));
	InfoTabButtons.Reset();
	for (int32 i = 0; i < UE_ARRAY_COUNT(InfoTabNames); ++i)
	{
		UButton* Tab = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("InfoTab%s"), InfoTabNames[i]));
		UTextBlock* Caption = MakeText(TEXT(""), InfoTabNames[i], FColor::White);
		FSlateFontInfo Font = Caption->GetFont();
		Font.Size = FMath::Max(6, FontSize - 3);
		Caption->SetFont(Font);
		Tab->AddChild(Caption);
		if (UHorizontalBoxSlot* TabSlot = TabBar->AddChildToHorizontalBox(Tab))
		{
			TabSlot->SetPadding(FMargin(i == 0 ? 0.0f : 2.0f, 0.0f, 0.0f, 0.0f));
		}
		InfoTabButtons.Add(Tab);
	}
	InfoTabButtons[0]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleTabMemories);
	InfoTabButtons[1]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleTabKnowledge);
	InfoTabButtons[2]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleTabPersonality);
	InfoTabButtons[3]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleTabGenetics);
	SetInfoTab(InfoTab);
	if (UVerticalBoxSlot* TabBarSlot = InfoColumn->AddChildToVerticalBox(TabBar))
	{
		TabBarSlot->SetPadding(FMargin(0.0f, 4.0f));
	}
	InfoColumn->AddChildToVerticalBox(InfoLinesBox);
	InfoColumnsGrid = WidgetTree->ConstructWidget<UGridPanel>(UGridPanel::StaticClass(), TEXT("InfoColumnsGrid"));
	InfoColumn->AddChildToVerticalBox(InfoColumnsGrid);
	InfoSize->AddChild(InfoColumn);
	InfoBorder->SetContent(InfoSize);
	InfoPanel = InfoBorder;
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(InfoBorder))
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 1.0f, 1.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(-EdgeMargin, -EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}

	// ---- Top-right: Character Panel (portrait | task + bars + inventory) ----
	UBorder* StatusBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StatusPanel"));
	StatusBorder->SetBrushColor(PanelColor);
	StatusBorder->SetPadding(FMargin(8.0f));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("StatusRow"));

	UVerticalBox* PortraitColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PortraitColumn"));
	USizeBox* PortraitSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PortraitSize"));
	PortraitSizeBox->SetWidthOverride(PortraitSize);
	PortraitSizeBox->SetHeightOverride(PortraitSize);
	PortraitImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("PortraitImage"));
	PortraitSizeBox->AddChild(PortraitImage);
	PortraitColumn->AddChildToVerticalBox(PortraitSizeBox);
	PortraitNameText = MakeText(TEXT("PortraitNameText"), TEXT(""), NomadNameColor);
	if (UVerticalBoxSlot* NameSlot = PortraitColumn->AddChildToVerticalBox(PortraitNameText))
	{
		NameSlot->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
		NameSlot->SetHorizontalAlignment(HAlign_Center);
	}
	Row->AddChildToHorizontalBox(PortraitColumn);

	UVerticalBox* TextColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TextColumn"));
	TaskText = MakeText(TEXT("TaskText"), TEXT(""), SectionTitleColor);
	TextColumn->AddChildToVerticalBox(TaskText);
	PanelBars = CreateWidget<UNomadsBarsWidget>(this, UNomadsBarsWidget::StaticClass());
	if (PanelBars)
	{
		PanelBars->Setup(false, PanelBarWidth, PanelBarHeight, FontSize - 2, true);
		if (UVerticalBoxSlot* BarsSlot = TextColumn->AddChildToVerticalBox(PanelBars))
		{
			BarsSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		}
	}
	InventoryText = MakeText(TEXT("InventoryText"), TEXT(""), FColor(190, 230, 160));
	if (UVerticalBoxSlot* InventorySlot = TextColumn->AddChildToVerticalBox(InventoryText))
	{
		InventorySlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
	USizeBox* TextSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("StatusTextSize"));
	TextSize->SetMinDesiredWidth(PanelBarWidth + FontSize * 4.0f + PanelPercentWidth);
	TextSize->AddChild(TextColumn);
	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(TextSize))
	{
		TextSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
	}

	StatusBorder->SetContent(Row);
	StatusPanel = StatusBorder;
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(StatusBorder))
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(-EdgeMargin, EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}

	BuildLogPanel(Canvas);
	BuildCheatPanel(Canvas);
	BuildTimePanel(Canvas);
	BuildWeatherPanel(Canvas);
}

// ---------------------------------------------------------------------------
// Activity log (bottom-left) + cheat panel (centre-left)
// ---------------------------------------------------------------------------

void UNomadsHudWidget::BuildLogPanel(UCanvasPanel* Canvas)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LogColumn"));

	// Panel (above the button): scroll box with ONE multi-line text block. Newest line is last; the scroll bar is the box's own.
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("LogPanel"));
	Border->SetBrushColor(PanelColor);
	Border->SetPadding(FMargin(6.0f));
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LogSize"));
	Size->SetWidthOverride(LogWidth);
	Size->SetHeightOverride(LogHeight);
	LogScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("LogScroll"));
	LogText = MakeText(TEXT("LogText"), TEXT(""), FColor(220, 220, 220));
	LogText->SetAutoWrapText(true);
	{
		FSlateFontInfo LogFont = LogText->GetFont();
		LogFont.Size = FMath::Max(6, FontSize + LogFontOffset);
		LogText->SetFont(LogFont);
	}
	LogScroll->AddChild(LogText);
	Size->AddChild(LogScroll);
	Border->SetContent(Size);
	LogPanel = Border;
	Border->SetVisibility(bLogOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Column->AddChildToVerticalBox(Border);

	UButton* Toggle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("LogToggleButton"));
	Toggle->AddChild(MakeText(TEXT("LogToggleText"), TEXT("Activity log"), FColor::White));
	Toggle->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleLogToggleClicked);
	if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(Toggle))
	{
		S->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
		S->SetHorizontalAlignment(HAlign_Left);
	}

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Column))
	{
		CanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(EdgeMargin, -EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}
}

UButton* UNomadsHudWidget::MakeCheatButton(UVerticalBox* Column, const TCHAR* Caption)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Button->AddChild(MakeText(TEXT(""), Caption, FColor::White));
	if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(Button))
	{
		S->SetPadding(FMargin(0.0f, 2.0f));
	}
	return Button;
}

void UNomadsHudWidget::BuildCheatPanel(UCanvasPanel* Canvas)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CheatColumn"));

	UButton* Toggle = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CheatToggleButton"));
	Toggle->AddChild(MakeText(TEXT("CheatToggleText"), TEXT("Cheats"), FColor::White));
	Toggle->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleCheatToggleClicked);
	Column->AddChildToVerticalBox(Toggle);

	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CheatPanel"));
	Border->SetBrushColor(PanelColor);
	Border->SetPadding(FMargin(6.0f));
	UVerticalBox* Buttons = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CheatButtons"));
	MakeCheatButton(Buttons, TEXT("Min Stamina"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleStaminaMin);
	MakeCheatButton(Buttons, TEXT("Max Stamina"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleStaminaMax);
	MakeCheatButton(Buttons, TEXT("Min Hungry"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleHungryMin);
	MakeCheatButton(Buttons, TEXT("Max Hungry"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleHungryMax);
	MakeCheatButton(Buttons, TEXT("Min Thirsty"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleThirstyMin);
	MakeCheatButton(Buttons, TEXT("Max Thirsty"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleThirstyMax);
	UButton* HoldButton = MakeCheatButton(Buttons, TEXT("Hold still: OFF"));
	HoldButton->Rename(TEXT("HoldStillButton"), WidgetTree); // named so RefreshToggleButtons can find it
	HoldButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleHoldToggle);
	UButton* FreezeButton = MakeCheatButton(Buttons, TEXT("Freeze status: OFF"));
	FreezeButton->Rename(TEXT("FreezeStatusButton"), WidgetTree);
	FreezeButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleFreezeToggle);
	MakeCheatButton(Buttons, TEXT("Random morph"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleRandomMorph);
	UButton* LabelsButton = MakeCheatButton(Buttons, TEXT("Bar labels: OFF"));
	LabelsButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleLabelsToggle);
	LabelsToggleText = Cast<UTextBlock>(LabelsButton->GetChildAt(0));
	UButton* AllBarsButton = MakeCheatButton(Buttons, TEXT("All bars: OFF"));
	AllBarsButton->Rename(TEXT("AllBarsButton"), WidgetTree);
	AllBarsButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleAllBarsToggle);
	UButton* RevealButton = MakeCheatButton(Buttons, TEXT("Show whole map: OFF"));
	RevealButton->Rename(TEXT("RevealMapButton"), WidgetTree); // named so RefreshToggleButtons and scripts can find it
	RevealButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleRevealToggle);
	UButton* MoonlightButton = MakeCheatButton(Buttons, TEXT("Moonlight: OFF"));
	MoonlightButton->Rename(TEXT("MoonlightButton"), WidgetTree);
	MoonlightButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleMoonlightToggle);
	TimePanelToggleButton = MakeCheatButton(Buttons, TEXT("Time scale panel: OFF"));
	TimePanelToggleButton->Rename(TEXT("TimePanelToggleButton"), WidgetTree); // named for scripts
	TimePanelToggleButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleTimePanelToggle);
	WeatherPanelToggleButton = MakeCheatButton(Buttons, TEXT("Time & weather panel: OFF"));
	WeatherPanelToggleButton->Rename(TEXT("WeatherPanelToggleButton"), WidgetTree); // named for scripts
	WeatherPanelToggleButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWeatherPanelToggle);
	BuildCameraSpeedRow(Buttons);
	StyleToggleButton(HoldButton, TEXT("Hold still"), false);
	StyleToggleButton(FreezeButton, TEXT("Freeze status"), false);
	StyleToggleButton(LabelsButton, TEXT("Bar labels"), bOverheadLabels);
	StyleToggleButton(TimePanelToggleButton, TEXT("Time scale panel"), bTimePanelOpen);
	StyleToggleButton(WeatherPanelToggleButton, TEXT("Time & weather panel"), bWeatherPanelOpen);
	// Two columns: the cheats so far, and the actions of MS3 T6.
	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CheatColumns"));
	Columns->AddChildToHorizontalBox(Buttons);
	BuildActionColumn(Columns);
	Border->SetContent(Columns);
	CheatPanel = Border;
	Border->SetVisibility(bCheatsOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(Border))
	{
		S->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}

	CheatColumnWidget = Column;
	Column->SetVisibility(bCheatsVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Column))
	{
		// Top-left, to the right of the Nomads list (list width + its 12 px border padding + a gap).
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(EdgeMargin + ListMinWidth + 12.0f + 16.0f, EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}
}

void UNomadsHudWidget::BuildCameraSpeedRow(UVerticalBox* Column)
{
	CameraSpeedText = MakeText(TEXT("CameraSpeedText"), TEXT("Camera speed"), FColor::White);
	if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(CameraSpeedText))
	{
		S->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
	CameraSpeedSlider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("CameraSpeedSlider"));
	CameraSpeedSlider->SetMinValue(CameraSpeedRange.Min);
	CameraSpeedSlider->SetMaxValue(CameraSpeedRange.Max);
	CameraSpeedSlider->SetStepSize(CameraSpeedRange.Step);
	CameraSpeedSlider->MouseUsesStep = true;
	CameraSpeedSlider->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleCameraSpeed);
	Column->AddChildToVerticalBox(CameraSpeedSlider);
}

/** The slider follows the camera (it may not exist yet when the HUD is built). */
void UNomadsHudWidget::RefreshCameraSpeed()
{
	const APlayerController* Player = GetOwningPlayer();
	const ANomadsCameraPawn* Camera = Player ? Player->GetPawn<ANomadsCameraPawn>() : nullptr;
	if (!Camera || !CameraSpeedSlider || !CameraSpeedText)
	{
		return;
	}
	CameraSpeedSlider->SetValue(Camera->GetSpeedScale());
	SetTextIfChanged(CameraSpeedText, FText::FromString(FString::Printf(TEXT("Camera speed: %.2f"), Camera->GetSpeedScale())));
}

void UNomadsHudWidget::HandleCameraSpeed(float Value)
{
	const APlayerController* Player = GetOwningPlayer();
	if (ANomadsCameraPawn* Camera = Player ? Player->GetPawn<ANomadsCameraPawn>() : nullptr)
	{
		Camera->SetSpeedScale(Value);
		RefreshCameraSpeed();
	}
}

void UNomadsHudWidget::BuildActionColumn(UHorizontalBox* Columns)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ActionButtons"));
	Column->AddChildToVerticalBox(MakeText(TEXT("ActionTitleText"), TEXT("Actions"), SectionTitleColor));

	// One button per value of ENomadsCheat: a new cheat shows up here by itself.
	const UEnum* Cheats = StaticEnum<ENomadsCheat>();
	for (int32 i = 0; i < Cheats->NumEnums() - 1; ++i) // the last value is the generated _MAX
	{
		UNomadsIdButton* Button = WidgetTree->ConstructWidget<UNomadsIdButton>(UNomadsIdButton::StaticClass());
		Button->AddChild(MakeText(TEXT(""), FName::NameToDisplayString(Cheats->GetNameStringByIndex(i), false), FColor::White));
		Button->Init(static_cast<int32>(Cheats->GetValueByIndex(i)));
		Button->OnIdClicked.BindUObject(this, &UNomadsHudWidget::HandleCheatAction);
		if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(Button))
		{
			S->SetPadding(FMargin(0.0f, 1.0f));
		}
	}

	ActionNoteText = MakeText(TEXT("ActionNoteText"), TEXT(""), FColor(255, 140, 120));
	Column->AddChildToVerticalBox(ActionNoteText);

	if (UHorizontalBoxSlot* S = Columns->AddChildToHorizontalBox(Column))
	{
		S->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f));
	}
}

void UNomadsHudWidget::HandleCheatAction(int32 ActionIndex)
{
	const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer());
	if (!Controller)
	{
		return;
	}
	const ENomadsCheat Cheat = static_cast<ENomadsCheat>(ActionIndex);
	// From the value's own name: DisplayName metadata doesn't exist in a packaged build.
	const FString Name = FName::NameToDisplayString(StaticEnum<ENomadsCheat>()->GetNameStringByValue(ActionIndex), false);

	int32 Asked = 0;
	int32 Refused = 0;
	for (ANomadsUnit* Unit : Controller->GetSelectedUnits()) // a copy: Kill drops the nomad from the selection
	{
		if (Unit && !Unit->IsDead())
		{
			++Asked;
			Refused += Unit->DoCheat(Cheat) ? 0 : 1;
		}
	}

	FString Note;
	if (Asked == 0)
	{
		Note = TEXT("Select a nomad first");
	}
	else if (Refused > 0)
	{
		Note = Asked == 1 ? FString::Printf(TEXT("%s: not possible now"), *Name)
			: FString::Printf(TEXT("%s: not possible for %d of %d"), *Name, Refused, Asked);
	}
	if (ActionNoteText)
	{
		ActionNoteText->SetText(FText::FromString(Note));
		ActionNoteTimeLeft = ActionNoteSeconds;
	}
}

void UNomadsHudWidget::RefreshLog(ANomadsUnit* Active)
{
	if (!LogText || !LogScroll)
	{
		return;
	}
	const UNomadsActivityLogComponent* Log = Active ? Active->GetActivityLog() : nullptr;
	if (!Log)
	{
		if (LoggedUnit.IsValid())
		{
			LoggedUnit.Reset();
			LoggedVersion = -1;
			LogText->SetText(FText::GetEmpty());
		}
		return;
	}

	const bool bNewUnit = LoggedUnit.Get() != Active;
	if (bNewUnit || Log->GetVersion() != LoggedVersion)
	{
		LoggedUnit = Active;
		LoggedVersion = Log->GetVersion();

		// GetLines() is newest FIRST; the panel wants newest LAST.
		const TArray<FString> Lines = Log->GetLines();
		FString All;
		for (int32 i = Lines.Num() - 1; i >= 0; --i)
		{
			All += Lines[i];
			if (i > 0)
			{
				All += TEXT("\n");
			}
		}
		LogText->SetText(FText::FromString(All));
		// Always follow the newest line. Scroll now AND once more on the next refresh: the first call
		// runs before the scroll box has measured the longer text, so it lands short of the real end.
		LogScroll->ScrollToEnd();
		bLogScrollPending = true;
	}
	else if (bLogScrollPending)
	{
		LogScroll->ScrollToEnd();
		bLogScrollPending = false;
	}
}

void UNomadsHudWidget::HandleLogToggleClicked()
{
	bLogOpen = !bLogOpen;
	if (LogPanel)
	{
		LogPanel->SetVisibility(bLogOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UNomadsHudWidget::HandleCheatToggleClicked()
{
	bCheatsOpen = !bCheatsOpen;
	if (CheatPanel)
	{
		CheatPanel->SetVisibility(bCheatsOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UNomadsHudWidget::ToggleCheatsVisible()
{
	bCheatsVisible = !bCheatsVisible;
	ApplyCheatsVisible();
}

void UNomadsHudWidget::ApplyCheatsVisible()
{
	if (CheatColumnWidget)
	{
		CheatColumnWidget->SetVisibility(bCheatsVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (TimePanel)
	{
		// The time scale panel hides with the cheat area (its speed setting, if any, stays applied).
		TimePanel->SetVisibility((bCheatsVisible && bTimePanelOpen) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (WeatherPanel)
	{
		// Same for the time & weather panel (its chosen settings stay in place).
		WeatherPanel->SetVisibility((bCheatsVisible && bWeatherPanelOpen) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UNomadsHudWidget::SetStaminaForSelected(bool bFull)
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		for (ANomadsUnit* Unit : Controller->GetSelectedUnits())
		{
			if (Unit)
			{
				// AddStamina clamps to 0..Max, so a Max-sized step either way fills or empties the bar.
				// (true = works even while the unit's status is frozen: this is a cheat, not gameplay)
				Unit->AddStamina(bFull ? Unit->GetMaxStamina() : -Unit->GetMaxStamina(), true);
			}
		}
	}
}

void UNomadsHudWidget::SetStatusForSelected(ENomadsStatusEffect Effect, bool bFull)
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		for (ANomadsUnit* Unit : Controller->GetSelectedUnits())
		{
			if (UNomadsStatusComponent* Status = Unit ? Unit->GetStatus() : nullptr)
			{
				Status->SetAmount(Effect, bFull ? 100.0f : 0.0f);
			}
		}
	}
}

void UNomadsHudWidget::HandleStaminaMin() { SetStaminaForSelected(false); }
void UNomadsHudWidget::HandleStaminaMax() { SetStaminaForSelected(true); }
void UNomadsHudWidget::HandleHungryMin() { SetStatusForSelected(ENomadsStatusEffect::Hungry, false); }
void UNomadsHudWidget::HandleHungryMax() { SetStatusForSelected(ENomadsStatusEffect::Hungry, true); }
void UNomadsHudWidget::HandleThirstyMin() { SetStatusForSelected(ENomadsStatusEffect::Thirsty, false); }
void UNomadsHudWidget::HandleThirstyMax() { SetStatusForSelected(ENomadsStatusEffect::Thirsty, true); }

void UNomadsHudWidget::ToggleHeldForSelected()
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		const TArray<ANomadsUnit*> Selected = Controller->GetSelectedUnits();
		if (Selected.IsEmpty() || !Selected.Last())
		{
			return;
		}
		const bool bNewValue = !Selected.Last()->IsHeldStill();
		for (ANomadsUnit* Unit : Selected)
		{
			if (Unit)
			{
				Unit->SetHeldStill(bNewValue);
			}
		}
	}
}

void UNomadsHudWidget::ToggleFrozenForSelected()
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		const TArray<ANomadsUnit*> Selected = Controller->GetSelectedUnits();
		if (Selected.IsEmpty() || !Selected.Last() || !Selected.Last()->GetStatus())
		{
			return;
		}
		const bool bNewValue = !Selected.Last()->GetStatus()->IsFrozen();
		for (ANomadsUnit* Unit : Selected)
		{
			if (UNomadsStatusComponent* Status = Unit ? Unit->GetStatus() : nullptr)
			{
				Status->SetFrozen(bNewValue);
			}
		}
	}
}

void UNomadsHudWidget::RandomMorphForSelected()
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		for (ANomadsUnit* Unit : Controller->GetSelectedUnits())
		{
			// New random palette + marking per nomad; SetMorph redraws the body, and the portrait re-applies on its next refresh.
			if (UNomadBipedAppearanceComponent* Look = Unit ? Unit->GetAppearance() : nullptr)
			{
				Look->RandomiseMorph();
			}
		}
	}
}

void UNomadsHudWidget::HandleRandomMorph() { RandomMorphForSelected(); }

void UNomadsHudWidget::HandleHoldToggle() { ToggleHeldForSelected(); RefreshToggleButtons(WidgetTree, GetActiveUnit(), GetTimeWeather(), bAllOverheadBars); }
void UNomadsHudWidget::HandleFreezeToggle() { ToggleFrozenForSelected(); RefreshToggleButtons(WidgetTree, GetActiveUnit(), GetTimeWeather(), bAllOverheadBars); }

void UNomadsHudWidget::HandleMoonlightToggle()
{
	if (ANomadsTimeWeather* TW = GetTimeWeather())
	{
		TW->bMoonlight = !TW->bMoonlight; // read every tick
	}
}

void UNomadsHudWidget::HandleAllBarsToggle()
{
	bAllOverheadBars = !bAllOverheadBars; // read every frame
}

void UNomadsHudWidget::HandleRevealToggle()
{
	if (ANomadsDiscovery* Discovery = ANomadsDiscovery::Get(this))
	{
		Discovery->SetRevealAll(!Discovery->IsRevealAll());
	}
}

void UNomadsHudWidget::HandleLabelsToggle()
{
	bOverheadLabels = !bOverheadLabels;
	if (LabelsToggleText)
	{
		StyleToggleButton(Cast<UButton>(LabelsToggleText->GetParent()), TEXT("Bar labels"), bOverheadLabels);
	}
	for (UNomadsBarsWidget* Bars : OverheadWidgets)
	{
		if (Bars)
		{
			Bars->SetLabelsVisible(bOverheadLabels);
		}
	}
}

// ---------------------------------------------------------------------------
// Time scale cheat panel (bottom, right of the activity log). Notes/timescale-cheat.md
// ---------------------------------------------------------------------------

// Pause = the engine's lowest time dilation, NOT a real game pause: a real pause stops the camera manager (camera
// grading), most player input and component ticks such as the portrait capture. At this value ~0.36 s of game time
// passes per real hour, so nomads, needs, AI, animation and timers are effectively still.
static constexpr float PausedTimeScale = 0.0001f;

// Also used by the time & weather panel, so both clocks always read the same.
namespace
{
	FString FormatHour(float Hour)
	{
		const int32 Minutes = FMath::FloorToInt32(FMath::Fmod(FMath::Max(0.0f, Hour), 24.0f) * 60.0f + 0.5f) % (24 * 60);
		return FString::Printf(TEXT("%02d:%02d"), Minutes / 60, Minutes % 60);
	}
}

void UNomadsHudWidget::BuildTimePanel(UCanvasPanel* Canvas)
{
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TimeScalePanel"));
	Border->SetBrushColor(PanelColor);
	Border->SetPadding(FMargin(6.0f));

	// Speed bar: [<] [0.25x][0.5x][1x][1.5x][2x][4x][8x][16x] [>]. The arrows move one step; the current step is highlighted.
	// Speeds the engine will not accept (World Settings -> Min/Max Global Time Dilation, 0.0001..20 by default) are dropped.
	const UWorld* World = GetWorld();
	const AWorldSettings* WS = World ? World->GetWorldSettings(false, false) : nullptr;
	const float EngineMin = WS ? WS->MinGlobalTimeDilation : PausedTimeScale;
	const float EngineMax = WS ? WS->MaxGlobalTimeDilation : 20.0f;
	SpeedSteps.Reset();
	for (const float Step : TimeScaleSteps)
	{
		if (Step >= EngineMin && Step <= EngineMax)
		{
			SpeedSteps.Add(Step);
		}
	}
	if (SpeedSteps.IsEmpty())
	{
		SpeedSteps.Add(1.0f); // a mis-edited list never leaves the bar empty
	}
	SpeedIndex = NearestSpeedIndex(TimeScaleDefault);
	SpeedValue = SpeedSteps[SpeedIndex];

	// One row: [<] [1x] [>]   Session 3:05   12:00. Clicking the speed pauses and resumes.
	UHorizontalBox* Bar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SpeedBar"));
	auto Add = [Bar](UWidget* Widget, float LeftGap)
	{
		if (UHorizontalBoxSlot* S = Bar->AddChildToHorizontalBox(Widget))
		{
			S->SetPadding(FMargin(LeftGap, 0.0f, 0.0f, 0.0f));
			S->SetVerticalAlignment(VAlign_Center);
		}
	};
	auto MakeButton = [this](const TCHAR* ButtonName, const TCHAR* Caption) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName);
		Button->AddChild(MakeText(TEXT(""), Caption, FColor::White));
		return Button;
	};
	SpeedDownButton = MakeButton(TEXT("SpeedDownButton"), TEXT("<"));
	SpeedDownButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleSpeedDown);
	Add(SpeedDownButton, 0.0f);

	PauseButton = MakeButton(TEXT("PauseButton"), TEXT("1x"));
	PauseButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandlePauseToggle);
	USizeBox* SpeedBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SpeedBox->SetMinDesiredWidth(TimeBarCellWidth * 2.0f); // wide enough for "0.25x II", so the arrows don't move
	SpeedBox->AddChild(PauseButton);
	Add(SpeedBox, 4.0f);

	SpeedUpButton = MakeButton(TEXT("SpeedUpButton"), TEXT(">"));
	SpeedUpButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleSpeedUp);
	Add(SpeedUpButton, 4.0f);

	SessionTimeText = MakeText(TEXT("SessionTimeText"), TEXT("Session 0:00"), FColor::White);
	Add(SessionTimeText, 14.0f);
	ClockText = MakeText(TEXT("ClockText"), TEXT(""), SectionTitleColor);
	Add(ClockText, 14.0f);
	StyleSpeedBar();

	Border->SetContent(Bar);
	TimePanel = Border;
	Border->SetVisibility(bTimePanelOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Border))
	{
		// Bottom of the screen, to the right of the activity log (log width + its 12 px border padding + the offset).
		CanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(EdgeMargin + LogWidth + 12.0f + TimePanelOffset.X, -EdgeMargin - TimePanelOffset.Y));
		CanvasSlot->SetAutoSize(true);
	}
}

void UNomadsHudWidget::HandleTimePanelToggle()
{
	SetTimePanelOpen(!bTimePanelOpen);
}

void UNomadsHudWidget::SetTimePanelOpen(bool bOpen)
{
	bTimePanelOpen = bOpen;
	bTimePaused = false;
	if (TimePanel)
	{
		TimePanel->SetVisibility(bOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (bOpen && !SpeedSteps.IsEmpty())
	{
		// Each opening starts at the default speed (1 = normal), so opening the panel never jumps to an old speed.
		SpeedIndex = NearestSpeedIndex(TimeScaleDefault);
		SpeedValue = SpeedSteps[SpeedIndex];
		StyleSpeedBar();
	}
	ApplyTimeScale(); // open: the bar's speed; off: normal speed
	StyleToggleButton(TimePanelToggleButton, TEXT("Time scale panel"), bOpen);
}

void UNomadsHudWidget::ApplyTimeScale()
{
	UWorld* World = GetWorld();
	if (AWorldSettings* WS = (World && !World->bIsTearingDown) ? World->GetWorldSettings(false, false) : nullptr)
	{
		// Panel off = normal speed; on = the spin bar's speed, or the engine's lowest while paused.
		// Same as the console command "slomo": the engine clamps it to World Settings Min/Max Global Time Dilation.
		WS->SetTimeDilation(!bTimePanelOpen ? 1.0f : (bTimePaused ? PausedTimeScale : SpeedValue));
	}
	KeepPlayerRealTime(bTimePanelOpen);
	StyleSpeedBar();
}

void UNomadsHudWidget::KeepPlayerRealTime(bool bOn)
{
	// Camera pan runs in the controller's PlayerTick, zoom + glide in the camera pawn's Tick. The engine multiplies an
	// actor's tick time (and its components') by the world's time dilation AND the actor's CustomTimeDilation, so
	// 1 / world dilation gives those two actors real time: the camera feels the same at 20x and while paused.
	UWorld* World = GetWorld();
	const AWorldSettings* WS = World ? World->GetWorldSettings(false, false) : nullptr;
	APlayerController* PC = GetOwningPlayer();
	if (!WS || !IsValid(PC))
	{
		return;
	}
	const float WorldScale = WS->GetEffectiveTimeDilation();
	const float Custom = (bOn && WorldScale > 0.0f) ? 1.0f / WorldScale : 1.0f;
	PC->CustomTimeDilation = Custom;
	if (APawn* Pawn = PC->GetPawn())
	{
		Pawn->CustomTimeDilation = Custom;
	}
}

void UNomadsHudWidget::RefreshTimePanel()
{
	if (!bTimePanelOpen)
	{
		return;
	}
	KeepPlayerRealTime(true); // also follows a console "slomo" or a new camera pawn
	if (const UWorld* World = GetWorld())
	{
		// Game time since play started: the activity log's clock (runs faster above 1x, stops while paused).
		const int32 Total = FMath::Max(0, FMath::FloorToInt32(World->GetTimeSeconds()));
		const FString Clock = Total >= 3600
			? FString::Printf(TEXT("%d:%02d:%02d"), Total / 3600, (Total / 60) % 60, Total % 60)
			: FString::Printf(TEXT("%d:%02d"), Total / 60, Total % 60);
		SetTextIfChanged(SessionTimeText, FText::FromString(TEXT("Session ") + Clock));
	}
	const ANomadsTimeWeather* TW = GetTimeWeather(); // no time/weather in the level = no in-game clock
	SetTextIfChanged(ClockText, FText::FromString(TW ? FormatHour(TW->Hour) : FString()));
}

void UNomadsHudWidget::HandlePauseToggle()
{
	bTimePaused = !bTimePaused; // OFF resumes the spin bar's speed
	ApplyTimeScale();
}

int32 UNomadsHudWidget::NearestSpeedIndex(float Speed) const
{
	int32 Best = 0;
	for (int32 i = 1; i < SpeedSteps.Num(); ++i)
	{
		if (FMath::Abs(SpeedSteps[i] - Speed) < FMath::Abs(SpeedSteps[Best] - Speed))
		{
			Best = i;
		}
	}
	return Best;
}

void UNomadsHudWidget::SetSpeedIndex(int32 NewIndex)
{
	if (SpeedSteps.IsEmpty())
	{
		return;
	}
	SpeedIndex = FMath::Clamp(NewIndex, 0, SpeedSteps.Num() - 1);
	SpeedValue = SpeedSteps[SpeedIndex];
	StyleSpeedBar();
	if (!bTimePaused)
	{
		ApplyTimeScale(); // while paused the new speed waits for Pause OFF
	}
}

void UNomadsHudWidget::StyleSpeedBar()
{
	if (PauseButton && SpeedSteps.IsValidIndex(SpeedIndex))
	{
		// The speed, green while running, red with a pause mark while paused.
		PauseButton->SetBackgroundColor(bTimePaused ? ToggleOffColor : ToggleOnColor);
		SetTextIfChanged(Cast<UTextBlock>(PauseButton->GetChildAt(0)), FText::FromString(
			FString::SanitizeFloat(SpeedSteps[SpeedIndex], 0) + (bTimePaused ? TEXT("x  II") : TEXT("x"))));
	}
	if (SpeedDownButton)
	{
		SpeedDownButton->SetIsEnabled(SpeedIndex > 0); // nowhere slower to go
	}
	if (SpeedUpButton)
	{
		SpeedUpButton->SetIsEnabled(SpeedIndex < SpeedSteps.Num() - 1);
	}
}

void UNomadsHudWidget::HandleSpeedDown() { SetSpeedIndex(SpeedIndex - 1); }
void UNomadsHudWidget::HandleSpeedUp() { SetSpeedIndex(SpeedIndex + 1); }

// ---------------------------------------------------------------------------
// Time & weather cheat panel (top, right of the cheats menu). Notes/weather-panel.md.
// Every control edits the level's ANomadsTimeWeather the moment it changes (weather with NO blend).
// ---------------------------------------------------------------------------

namespace
{
	// Index of each slider in WeatherSliders / WeatherValueTexts.
	enum EWeatherSlider : int32
	{
		WS_Hour, WS_DayLength, WS_ClockRate, WS_NightEV, WS_Intensity, WS_WindStrength, WS_WindDirection,
		WS_Dry, WS_Melt, WS_CampRadius, WS_CampIntensity, WS_Count
	};

	// True while the live refresh moves the sliders. USlider::SetValue fires the slider's change event (engine behaviour), so
	// without this the refresh would re-apply values to the actor (e.g. snap the ground during a normal weather blend).
	bool bSyncingWeatherSliders = false;

	const TCHAR* const WeatherNames[5] = { TEXT("Clear"), TEXT("Rain"), TEXT("Snow"), TEXT("Storm"), TEXT("Sand") };

	// The text shown next to a slider.
	FString FormatWeatherValue(int32 Id, float V)
	{
		switch (Id)
		{
		case WS_Hour:          return FormatHour(V);
		case WS_DayLength:
		case WS_Dry:
		case WS_Melt:          return FString::Printf(TEXT("%.0f s"), V);
		case WS_ClockRate:     return FString::Printf(TEXT("%.1fx"), V);
		case WS_NightEV:       return FString::Printf(TEXT("%.1f"), V);
		case WS_Intensity:     return FString::Printf(TEXT("%.2f"), V);
		case WS_WindDirection: return FString::Printf(TEXT("%.0f deg"), V);
		default:               return FString::Printf(TEXT("%.0f"), V); // wind strength, campfire radius / intensity
		}
	}
}

void UNomadsHudWidget::BuildWeatherPanel(UCanvasPanel* Canvas)
{
	constexpr float LabelWidth = 130.0f; // px: the text left of each slider
	constexpr float ValueWidth = 64.0f;  // px: the value text right of each slider

	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WeatherPanel"));
	Border->SetBrushColor(PanelColor);
	Border->SetPadding(FMargin(6.0f));
	// Width fixed; height grows with the content up to WeatherPanelMaxHeight, then the scroll box takes over.
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("WeatherPanelSize"));
	Size->SetWidthOverride(WeatherPanelWidth);
	Size->SetMaxDesiredHeight(WeatherPanelMaxHeight);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("WeatherPanelScroll"));
	UVerticalBox* Root = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WeatherPanelRoot"));
	Scroll->AddChild(Root);
	Size->AddChild(Scroll);
	Border->SetContent(Size);

	Root->AddChildToVerticalBox(MakeText(TEXT("WeatherTitle"), TEXT("Time & weather"), SectionTitleColor));
	WeatherMissingText = MakeText(TEXT("WeatherMissingText"), TEXT("No time/weather in this level"), FColor(255, 170, 120));
	WeatherMissingText->SetVisibility(ESlateVisibility::Collapsed);
	Root->AddChildToVerticalBox(WeatherMissingText);

	// Everything else lives in one box, so it can be hidden when the level has no time/weather actor.
	UVerticalBox* C = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WeatherContent"));
	WeatherContent = C;
	Root->AddChildToVerticalBox(C);

	WeatherSliders.SetNum(WS_Count);
	WeatherValueTexts.SetNum(WS_Count);

	auto AddHeader = [this, C](const TCHAR* Text)
	{
		if (UVerticalBoxSlot* S = C->AddChildToVerticalBox(MakeText(TEXT(""), Text, SectionTitleColor)))
		{
			S->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 2.0f));
		}
	};
	// One row: label | slider | value text. Returns the slider so the caller can bind its handler.
	auto AddSlider = [this, C](int32 Id, const TCHAR* Label, const FNomadsPanelRange& Range) -> USlider*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		LabelBox->SetWidthOverride(LabelWidth);
		LabelBox->AddChild(MakeText(TEXT(""), Label, FColor::White));
		Row->AddChildToHorizontalBox(LabelBox);

		USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass(), *FString::Printf(TEXT("WPSlider%d"), Id));
		Slider->SetMinValue(Range.Min);
		Slider->SetMaxValue(FMath::Max(Range.Max, Range.Min + 0.001f));
		Slider->SetStepSize(Range.Step);
		Slider->SetValue(Range.Min);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(Slider))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetVerticalAlignment(VAlign_Center);
		}

		USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ValueBox->SetWidthOverride(ValueWidth);
		UTextBlock* Value = MakeText(TEXT(""), FormatWeatherValue(Id, Range.Min), FColor::White);
		Value->SetJustification(ETextJustify::Right);
		ValueBox->AddChild(Value);
		Row->AddChildToHorizontalBox(ValueBox);

		WeatherSliders[Id] = Slider;
		WeatherValueTexts[Id] = Value;
		if (UVerticalBoxSlot* S = C->AddChildToVerticalBox(Row))
		{
			S->SetPadding(FMargin(0.0f, 2.0f));
		}
		return Slider;
	};
	// A row of equal-width buttons (quick times, weather choices).
	auto AddButtonRow = [this, C]() -> UHorizontalBox*
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* S = C->AddChildToVerticalBox(Row))
		{
			S->SetPadding(FMargin(0.0f, 2.0f));
		}
		return Row;
	};
	auto AddRowButton = [this](UHorizontalBox* Row, const TCHAR* ButtonName, const TCHAR* Caption) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), (ButtonName && *ButtonName) ? FName(ButtonName) : NAME_None);
		Button->AddChild(MakeText(TEXT(""), Caption, FColor::White));
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(Button))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(1.0f, 0.0f));
		}
		return Button;
	};

	WeatherNowText = MakeText(TEXT("WeatherNowText"), TEXT("Now:"), FColor::White);
	C->AddChildToVerticalBox(WeatherNowText);

	// ---- Time ----
	AddHeader(TEXT("Time"));
	AddSlider(WS_Hour, TEXT("Hour"), HourRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPHour);
	{
		UHorizontalBox* Row = AddButtonRow();
		AddRowButton(Row, TEXT("WPDawn"), TEXT("Dawn"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPDawn);
		AddRowButton(Row, TEXT("WPNoon"), TEXT("Noon"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPNoon);
		AddRowButton(Row, TEXT("WPDusk"), TEXT("Dusk"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPDusk);
		AddRowButton(Row, TEXT("WPMidnight"), TEXT("Midnight"))->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPMidnight);
	}
	WPHoldButton = MakeCheatButton(C, TEXT("Hold clock: OFF"));
	WPHoldButton->Rename(TEXT("WPHoldButton"), WidgetTree);
	WPHoldButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPHold);
	StyleToggleButton(WPHoldButton, TEXT("Hold clock"), false);
	AddSlider(WS_DayLength, TEXT("Day length"), DayLengthRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPDayLength);
	AddSlider(WS_ClockRate, TEXT("Clock rate"), ClockRateRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPClockRate);
	AddSlider(WS_NightEV, TEXT("Night brightness"), NightBrightnessRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPNightEV);

	// ---- Weather ----
	AddHeader(TEXT("Weather"));
	{
		UHorizontalBox* Row = AddButtonRow();
		WeatherButtons.Reset();
		WeatherButtons.Add(AddRowButton(Row, TEXT("WPClear"), WeatherNames[0]));
		WeatherButtons.Add(AddRowButton(Row, TEXT("WPRain"), WeatherNames[1]));
		WeatherButtons.Add(AddRowButton(Row, TEXT("WPSnow"), WeatherNames[2]));
		WeatherButtons.Add(AddRowButton(Row, TEXT("WPStorm"), WeatherNames[3]));
		WeatherButtons.Add(AddRowButton(Row, TEXT("WPSand"), WeatherNames[4]));
		WeatherButtons[0]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPClear);
		WeatherButtons[1]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPRain);
		WeatherButtons[2]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPSnow);
		WeatherButtons[3]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPStorm);
		WeatherButtons[4]->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPSand);
	}
	AddSlider(WS_Intensity, TEXT("Intensity"), WeatherIntensityRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPIntensity);
	AddSlider(WS_WindStrength, TEXT("Wind strength"), WindStrengthRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPWindStrength);
	AddSlider(WS_WindDirection, TEXT("Wind direction"), WindDirectionRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPWindDirection);
	WPReducedButton = MakeCheatButton(C, TEXT("Reduced effects: OFF"));
	WPReducedButton->Rename(TEXT("WPReducedButton"), WidgetTree);
	WPReducedButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPReduced);
	StyleToggleButton(WPReducedButton, TEXT("Reduced effects"), false);
	{
		UButton* Funnel = MakeCheatButton(C, TEXT("Start sand funnel"));
		Funnel->Rename(TEXT("WPFunnel"), WidgetTree);
		Funnel->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPFunnel);
	}
	AddSlider(WS_Dry, TEXT("Dry time"), DryTimeRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPDry);
	AddSlider(WS_Melt, TEXT("Melt time"), MeltTimeRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPMelt);

	// ---- Campfire ----
	AddHeader(TEXT("Campfire"));
	AddSlider(WS_CampRadius, TEXT("Medium radius"), CampfireRadiusRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPCampRadius);
	AddSlider(WS_CampIntensity, TEXT("Medium intensity"), CampfireIntensityRange)->OnValueChanged.AddDynamic(this, &UNomadsHudWidget::HandleWPCampIntensity);

	{
		UButton* Reset = MakeCheatButton(C, TEXT("Reset to level start"));
		Reset->Rename(TEXT("WPReset"), WidgetTree);
		Reset->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleWPReset);
	}

	WeatherPanel = Border;
	Border->SetVisibility((bWeatherPanelOpen && bCheatsVisible) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Border))
	{
		// Top, to the right of the cheats menu (same left edge as the cheats menu + WeatherPanelOffset.X).
		CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(EdgeMargin + ListMinWidth + 12.0f + 16.0f + WeatherPanelOffset.X, EdgeMargin + WeatherPanelOffset.Y));
		CanvasSlot->SetAutoSize(true);
	}
}

void UNomadsHudWidget::HandleWeatherPanelToggle()
{
	SetWeatherPanelOpen(!bWeatherPanelOpen);
}

void UNomadsHudWidget::SetWeatherPanelOpen(bool bOpen)
{
	bWeatherPanelOpen = bOpen;
	if (WeatherPanel)
	{
		WeatherPanel->SetVisibility((bOpen && bCheatsVisible) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	StyleToggleButton(WeatherPanelToggleButton, TEXT("Time & weather panel"), bOpen);
	// Closing leaves every chosen setting in place: nothing is reset here.
	if (bOpen)
	{
		RefreshWeatherPanel(); // show the live values straight away instead of after the next refresh
	}
}

ANomadsTimeWeather* UNomadsHudWidget::GetTimeWeather()
{
	if (!WeatherActor.IsValid())
	{
		WeatherActor.Reset();
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ANomadsTimeWeather> It(World); It; ++It)
			{
				WeatherActor = *It;
				break;
			}
		}
	}
	return WeatherActor.Get();
}

float UNomadsHudWidget::ReadWeatherValue(int32 Id, const ANomadsTimeWeather& TW) const
{
	switch (Id)
	{
	case WS_Hour:          return TW.Hour;
	case WS_DayLength:     return TW.DaySeconds;
	case WS_ClockRate:     return TW.ClockRate;
	case WS_NightEV:       return TW.NightEV100;
	case WS_Intensity:     return TW.GetWeatherIntensity();
	case WS_WindStrength:  return FVector2D(TW.Wind.X, TW.Wind.Y).Size();
	case WS_WindDirection:
	{
		const float Degrees = FMath::RadiansToDegrees(FMath::Atan2(TW.Wind.Y, TW.Wind.X));
		return Degrees < 0.0f ? Degrees + 360.0f : Degrees;
	}
	case WS_Dry:           return TW.DrySeconds;
	case WS_Melt:          return TW.MeltSeconds;
	case WS_CampRadius:    return TW.CampfireRadius;
	case WS_CampIntensity: return TW.CampfireIntensity;
	default:               return 0.0f;
	}
}

void UNomadsHudWidget::WriteWeatherValue(int32 Id, float Value)
{
	ANomadsTimeWeather* TW = GetTimeWeather();
	if (!TW)
	{
		return;
	}
	switch (Id)
	{
	case WS_Hour:      TW->SetHour(Value); break;
	case WS_DayLength: TW->DaySeconds = FMath::Max(1.0f, Value); break;
	case WS_ClockRate: TW->ClockRate = Value; break;
	case WS_NightEV:   TW->NightEV100 = Value; break;
	case WS_Intensity: TW->SetWeatherInstant(TW->GetWeatherTarget(), Value); break; // re-apply the active weather, no blend
	case WS_WindStrength:
	case WS_WindDirection:
	{
		// Wind is one vector: strength + direction come from the two sliders (the one just moved uses its new value).
		const float Strength = (Id == WS_WindStrength || !WeatherSliders[WS_WindStrength]) ? Value : WeatherSliders[WS_WindStrength]->GetValue();
		const float Degrees = (Id == WS_WindDirection || !WeatherSliders[WS_WindDirection]) ? Value : WeatherSliders[WS_WindDirection]->GetValue();
		const float Radians = FMath::DegreesToRadians(Degrees);
		TW->Wind = FVector(FMath::Cos(Radians) * Strength, FMath::Sin(Radians) * Strength, TW->Wind.Z);
		break;
	}
	case WS_Dry:  TW->DrySeconds = FMath::Max(0.01f, Value); break;
	case WS_Melt: TW->MeltSeconds = FMath::Max(0.01f, Value); break;
	case WS_CampRadius:
		TW->CampfireRadius = Value;
		TW->ApplyCampfireSettings(); // the lights were created earlier: push the new value onto them
		break;
	case WS_CampIntensity:
		TW->CampfireIntensity = Value;
		TW->ApplyCampfireSettings();
		break;
	default: break;
	}
}

void UNomadsHudWidget::OnWeatherSlider(int32 Id, float Value)
{
	if (bSyncingWeatherSliders)
	{
		return; // the refresh moved this slider to show the actor's value: nothing to apply
	}
	WriteWeatherValue(Id, Value);
	if (WeatherValueTexts.IsValidIndex(Id))
	{
		SetTextIfChanged(WeatherValueTexts[Id], FText::FromString(FormatWeatherValue(Id, Value)));
	}
}

void UNomadsHudWidget::SetWeatherChoice(int32 WeatherIndex)
{
	if (ANomadsTimeWeather* TW = GetTimeWeather())
	{
		// Keep the current intensity; if it was dragged to 0, restart from full so the choice is visible.
		const float Intensity = TW->GetWeatherIntensity() > 0.01f ? TW->GetWeatherIntensity() : 1.0f;
		TW->SetWeatherInstant(static_cast<ENomadsWeather>(WeatherIndex), Intensity);
		RefreshWeatherPanel();
	}
}

void UNomadsHudWidget::SetHourChoice(float Hour)
{
	if (ANomadsTimeWeather* TW = GetTimeWeather())
	{
		TW->SetHour(Hour);
		RefreshWeatherPanel();
	}
}

void UNomadsHudWidget::RefreshWeatherPanel()
{
	if (!bWeatherPanelOpen || !WeatherContent)
	{
		return;
	}
	ANomadsTimeWeather* TW = GetTimeWeather();
	const ESlateVisibility ContentVis = TW ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;
	if (WeatherContent->GetVisibility() != ContentVis)
	{
		WeatherContent->SetVisibility(ContentVis);
	}
	if (WeatherMissingText)
	{
		const ESlateVisibility MissingVis = TW ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;
		if (WeatherMissingText->GetVisibility() != MissingVis)
		{
			WeatherMissingText->SetVisibility(MissingVis);
		}
	}
	if (!TW)
	{
		return;
	}

	// Sliders follow the live values (the clock moves the hour). A slider under the mouse is left where the player put it.
	const float WindStrength = ReadWeatherValue(WS_WindStrength, *TW);
	for (int32 Id = 0; Id < WS_Count; ++Id)
	{
		USlider* Slider = WeatherSliders.IsValidIndex(Id) ? WeatherSliders[Id].Get() : nullptr;
		if (!Slider)
		{
			continue;
		}
		float Value = ReadWeatherValue(Id, *TW);
		if (Id == WS_WindDirection && WindStrength < 1.0f)
		{
			Value = Slider->GetValue(); // no wind = no direction: keep what the slider shows
		}
		SetTextIfChanged(WeatherValueTexts[Id], FText::FromString(FormatWeatherValue(Id, Value)));
		if (!Slider->IsHovered() && !FMath::IsNearlyEqual(Slider->GetValue(), Value, 0.001f))
		{
			bSyncingWeatherSliders = true;
			Slider->SetValue(Value); // fires the change event: OnWeatherSlider ignores it while the flag is set
			bSyncingWeatherSliders = false;
		}
	}

	// Weather buttons: the active one is green.
	const int32 Active = static_cast<int32>(TW->GetWeatherTarget());
	for (int32 i = 0; i < WeatherButtons.Num(); ++i)
	{
		if (WeatherButtons[i])
		{
			WeatherButtons[i]->SetBackgroundColor(i == Active ? ToggleOnColor : FLinearColor::White);
		}
	}
	StyleToggleButton(WPHoldButton, TEXT("Hold clock"), TW->bHoldClock);
	StyleToggleButton(WPReducedButton, TEXT("Reduced effects"), TW->bReducedEffects);

	const bool bClear = TW->GetWeatherTarget() == ENomadsWeather::Clear;
	SetTextIfChanged(WeatherNowText, FText::FromString(FString::Printf(TEXT("Now: %s   %s%s"), *FormatHour(TW->Hour),
		WeatherNames[FMath::Clamp(Active, 0, 4)],
		bClear ? TEXT("") : *FString::Printf(TEXT(" %.0f%%"), TW->GetWeatherIntensity() * 100.0f))));
}

void UNomadsHudWidget::HandleWPHour(float Value) { OnWeatherSlider(WS_Hour, Value); }
void UNomadsHudWidget::HandleWPDayLength(float Value) { OnWeatherSlider(WS_DayLength, Value); }
void UNomadsHudWidget::HandleWPClockRate(float Value) { OnWeatherSlider(WS_ClockRate, Value); }
void UNomadsHudWidget::HandleWPNightEV(float Value) { OnWeatherSlider(WS_NightEV, Value); }
void UNomadsHudWidget::HandleWPIntensity(float Value) { OnWeatherSlider(WS_Intensity, Value); }
void UNomadsHudWidget::HandleWPWindStrength(float Value) { OnWeatherSlider(WS_WindStrength, Value); }
void UNomadsHudWidget::HandleWPWindDirection(float Value) { OnWeatherSlider(WS_WindDirection, Value); }
void UNomadsHudWidget::HandleWPDry(float Value) { OnWeatherSlider(WS_Dry, Value); }
void UNomadsHudWidget::HandleWPMelt(float Value) { OnWeatherSlider(WS_Melt, Value); }
void UNomadsHudWidget::HandleWPCampRadius(float Value) { OnWeatherSlider(WS_CampRadius, Value); }
void UNomadsHudWidget::HandleWPCampIntensity(float Value) { OnWeatherSlider(WS_CampIntensity, Value); }
void UNomadsHudWidget::HandleWPDawn() { SetHourChoice(DawnHour); }
void UNomadsHudWidget::HandleWPNoon() { SetHourChoice(NoonHour); }
void UNomadsHudWidget::HandleWPDusk() { SetHourChoice(DuskHour); }
void UNomadsHudWidget::HandleWPMidnight() { SetHourChoice(MidnightHour); }
void UNomadsHudWidget::HandleWPClear() { SetWeatherChoice(static_cast<int32>(ENomadsWeather::Clear)); }
void UNomadsHudWidget::HandleWPRain() { SetWeatherChoice(static_cast<int32>(ENomadsWeather::Rain)); }
void UNomadsHudWidget::HandleWPSnow() { SetWeatherChoice(static_cast<int32>(ENomadsWeather::Snow)); }
void UNomadsHudWidget::HandleWPStorm() { SetWeatherChoice(static_cast<int32>(ENomadsWeather::Storm)); }
void UNomadsHudWidget::HandleWPSand() { SetWeatherChoice(static_cast<int32>(ENomadsWeather::Sand)); }

void UNomadsHudWidget::HandleWPHold()
{
	if (ANomadsTimeWeather* TW = GetTimeWeather())
	{
		TW->bHoldClock = !TW->bHoldClock;
		RefreshWeatherPanel();
	}
}

void UNomadsHudWidget::HandleWPReduced()
{
	if (ANomadsTimeWeather* TW = GetTimeWeather())
	{
		TW->bReducedEffects = !TW->bReducedEffects;
		RefreshWeatherPanel();
	}
}

void UNomadsHudWidget::HandleWPFunnel()
{
	ANomadsTimeWeather* TW = GetTimeWeather();
	if (!TW)
	{
		return;
	}
	// The funnel only draws in sand weather, so switch to full sand first when something else is active.
	if (TW->GetWeatherTarget() != ENomadsWeather::Sand || TW->GetWeatherIntensity() <= 0.01f)
	{
		TW->SetWeatherInstant(ENomadsWeather::Sand, 1.0f);
	}
	// Where: at the shown nomad, else under the camera pawn.
	FVector Where = FVector::ZeroVector;
	if (const ANomadsUnit* Unit = GetActiveUnit())
	{
		Where = Unit->GetActorLocation();
	}
	else if (const APawn* Pawn = GetOwningPlayerPawn())
	{
		Where = Pawn->GetActorLocation();
	}
	TW->StartSandFunnel(Where);
	RefreshWeatherPanel();
}

void UNomadsHudWidget::HandleWPReset()
{
	if (ANomadsTimeWeather* TW = GetTimeWeather())
	{
		TW->ResetToStartSettings();
		RefreshWeatherPanel();
	}
}

// ---------------------------------------------------------------------------
// Refresh (polled)
// ---------------------------------------------------------------------------

void UNomadsHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateOverheadPositions(); // every frame, so the bars stick to moving nomads

	RefreshTimer += InDeltaTime;
	if (RefreshTimer < RefreshInterval)
	{
		return;
	}
	RefreshTimer = 0.0f;

	if (ActionNoteTimeLeft > 0.0f)
	{
		ActionNoteTimeLeft -= RefreshInterval;
		if (ActionNoteTimeLeft <= 0.0f && ActionNoteText)
		{
			ActionNoteText->SetText(FText::GetEmpty());
		}
	}

	RefreshCameraSpeed();
	ANomadsUnit* Active = GetActiveUnit();
	RefreshList(Active);
	RefreshInfo(Active);
	RefreshStatus(Active);
	RefreshToggleButtons(WidgetTree, Active, GetTimeWeather(), bAllOverheadBars);
	RefreshLog(Active);
	RefreshTimePanel();
	RefreshWeatherPanel();
	SyncOverheadWidgets();
}

ANomadsUnit* UNomadsHudWidget::GetActiveUnit() const
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		const TArray<ANomadsUnit*> Selected = Controller->GetSelectedUnits();
		// Only the last selected nomad is shown; dead ones are not shown at all.
		for (int32 i = Selected.Num() - 1; i >= 0; --i)
		{
			if (Selected[i] && !Selected[i]->IsDead())
			{
				return Selected[i];
			}
		}
	}
	return nullptr;
}

void UNomadsHudWidget::SetTextIfChanged(UTextBlock* Block, const FText& NewText)
{
	if (Block && !Block->GetText().EqualTo(NewText))
	{
		Block->SetText(NewText);
	}
}

void UNomadsHudWidget::RefreshList(ANomadsUnit* Active)
{
	if (!NomadListBox || !GetWorld())
	{
		return;
	}

	// Every nomad in the level: the living in number order, then the dead.
	TArray<ANomadsUnit*> Units;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		Units.Add(*It);
	}
	Units.Sort([](const ANomadsUnit& A, const ANomadsUnit& B)
	{
		return A.IsDead() != B.IsDead() ? B.IsDead() : A.GetNomadNumber() < B.GetNomadNumber();
	});

	// Rebuild the rows only when nomads were added, removed, renumbered or moved down by dying.
	bool bSame = Units.Num() == ListedUnits.Num();
	for (int32 i = 0; bSame && i < Units.Num(); ++i)
	{
		bSame = ListedUnits[i].Get() == Units[i];
	}
	if (!bSame)
	{
		NomadListBox->ClearChildren();
		Rows.Reset();
		ListedUnits.Reset();
		for (ANomadsUnit* Unit : Units)
		{
			UNomadsListRowWidget* RowWidget = CreateWidget<UNomadsListRowWidget>(this, RowWidgetClass);
			if (!RowWidget)
			{
				continue;
			}
			RowWidget->SetUnit(Unit);
			RowWidget->OnRowClicked.BindUObject(this, &UNomadsHudWidget::HandleRowClicked);
			if (UPanelSlot* PanelSlot = NomadListBox->AddChild(RowWidget))
			{
				if (UScrollBoxSlot* ScrollSlot = Cast<UScrollBoxSlot>(PanelSlot))
				{
					ScrollSlot->SetPadding(FMargin(0.0f, 2.0f));
				}
			}
			Rows.Add(RowWidget);
		}
		for (ANomadsUnit* Unit : Units)
		{
			ListedUnits.Add(Unit);
		}
	}

	// Names may change later (name generation tool); highlight the nomad shown in the info panel.
	for (UNomadsListRowWidget* RowWidget : Rows)
	{
		RowWidget->RefreshName();
		RowWidget->SetHighlighted(Active && RowWidget->GetUnit() == Active);
	}
}

void UNomadsHudWidget::RefreshInfo(ANomadsUnit* Active)
{
	if (InfoPanel)
	{
		InfoPanel->SetVisibility(Active ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (!InfoLinesBox || !Active)
	{
		LastInfoSignature.Reset();
		return;
	}

	struct FInfoLine { FString Text; FColor Color; TArray<FString> Columns; };
	TArray<FInfoLine> Lines;
	// With tabs (code layout) only the open tab's section is listed; a restyled layout without them lists every section.
	const bool bTabs = !InfoTabButtons.IsEmpty();
	const FString OpenTab = InfoTabNames[InfoTab];
	if (bTabs)
	{
		SetTextIfChanged(InfoNameText, Active->GetNomadName());
	}
	else
	{
		Lines.Add({ Active->GetNomadName().ToString(), NomadNameColor });
	}

	// Sections: every component of the nomad that implements INomadsSidePanelSource, lowest order first.
	struct FSection { int32 Order; const INomadsSidePanelSource* Source; };
	TArray<FSection> Sections;
	TInlineComponentArray<UActorComponent*> Components(Active);
	for (UActorComponent* Component : Components)
	{
		if (const INomadsSidePanelSource* Source = Cast<INomadsSidePanelSource>(Component))
		{
			Sections.Add({ Source->GetSidePanelOrder(), Source });
		}
	}
	Sections.StableSort([](const FSection& A, const FSection& B) { return A.Order < B.Order; });

	bool bTabHasSection = false;
	for (const FSection& Section : Sections)
	{
		const FString Title = Section.Source->GetSidePanelTitle().ToString();
		if (bTabs && Title != OpenTab) // a section shows in the tab with the same name
		{
			continue;
		}
		bTabHasSection = true;
		if (!bTabs)
		{
			Lines.Add({ FString::Printf(TEXT("== %s =="), *Title), SectionTitleColor });
		}
		TArray<FNomadsPanelLine> SectionLines;
		Section.Source->GetSidePanelLines(SectionLines);
		if (SectionLines.IsEmpty())
		{
			Lines.Add({ TEXT("  (none yet)"), FColor(150, 150, 150) });
		}
		for (const FNomadsPanelLine& Line : SectionLines)
		{
			Lines.Add({ TEXT("  ") + Line.Text, Line.Color, Line.Columns });
		}
	}

	if (bTabs && !bTabHasSection) // Personality (placeholder) and Memories (until the memory feature exists)
	{
		Lines.Add({ TEXT("  Nothing here yet"), FColor(150, 150, 150) });
	}

	// Safety net: never taller than MaxInfoLines.
	if (Lines.Num() > MaxInfoLines)
	{
		const int32 Hidden = Lines.Num() - (MaxInfoLines - 1);
		Lines.SetNum(MaxInfoLines - 1);
		Lines.Add({ FString::Printf(TEXT("+%d more lines"), Hidden), FColor(150, 150, 150) });
	}

	// Only rebuild the text widgets when something changed.
	FString Signature;
	for (const FInfoLine& Line : Lines)
	{
		Signature += FString::Printf(TEXT("%s|%08x\n"), *Line.Text, Line.Color.DWColor());
	}
	if (Signature == LastInfoSignature)
	{
		return;
	}
	LastInfoSignature = Signature;

	// A fixed pool of MaxInfoLines text blocks, created once and reused: set the text of the first N, hide the rest.
	// (Creating fresh widgets on every change drew the lines on top of each other.)
	while (InfoLinesBox->GetChildrenCount() < MaxInfoLines && WidgetTree)
	{
		InfoLinesBox->AddChildToVerticalBox(MakeText(TEXT(""), TEXT(" "), FColor::White));
	}
	for (int32 i = 0; i < InfoLinesBox->GetChildrenCount(); ++i)
	{
		UTextBlock* Block = Cast<UTextBlock>(InfoLinesBox->GetChildAt(i));
		if (!Block)
		{
			continue;
		}
		// Column lines go into the grid below instead (they need widths shared between lines).
		if (Lines.IsValidIndex(i) && (Lines[i].Columns.IsEmpty() || !InfoColumnsGrid))
		{
			Block->SetText(FText::FromString(Lines[i].Text.IsEmpty() ? TEXT(" ") : Lines[i].Text));
			Block->SetColorAndOpacity(FSlateColor(FLinearColor(Lines[i].Color)));
			Block->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Block->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (!InfoColumnsGrid || !WidgetTree)
	{
		return;
	}
	InfoColumnsGrid->ClearChildren();
	int32 Row = 0;
	for (const FInfoLine& Line : Lines)
	{
		if (Line.Columns.IsEmpty())
		{
			continue;
		}
		for (int32 Column = 0; Column < Line.Columns.Num(); ++Column)
		{
			UTextBlock* Cell = MakeText(TEXT(""), Line.Columns[Column], Line.Color);
			Cell->SetVisibility(ESlateVisibility::HitTestInvisible);
			if (UGridSlot* GridSlot = InfoColumnsGrid->AddChildToGrid(Cell, Row, Column))
			{
				GridSlot->SetPadding(FMargin(Column == 0 ? 8.0f : 12.0f, 0.0f, 0.0f, 0.0f));
			}
		}
		++Row;
	}
}

void UNomadsHudWidget::SetInfoTab(int32 NewTab)
{
	InfoTab = FMath::Clamp(NewTab, 0, static_cast<int32>(UE_ARRAY_COUNT(InfoTabNames)) - 1);
	for (int32 i = 0; i < InfoTabButtons.Num(); ++i)
	{
		InfoTabButtons[i]->SetBackgroundColor(i == InfoTab ? ToggleOnColor : FLinearColor(0.12f, 0.12f, 0.12f, 0.9f));
	}
	RefreshInfo(GetActiveUnit());
}

void UNomadsHudWidget::HandleTabMemories() { SetInfoTab(0); }
void UNomadsHudWidget::HandleTabKnowledge() { SetInfoTab(1); }
void UNomadsHudWidget::HandleTabPersonality() { SetInfoTab(2); }
void UNomadsHudWidget::HandleTabGenetics() { SetInfoTab(3); }

void UNomadsHudWidget::RefreshStatus(ANomadsUnit* Active)
{
	const ANomadsResource* Resource = GetSelectedResource(Active);
	if (StatusPanel)
	{
		StatusPanel->SetVisibility((Active || Resource) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	RefreshPortrait(Active, Resource); // before the early return: with nothing shown it pauses the live portrait
	if (PanelBars)
	{
		PanelBars->SetVisibility(Active ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Resource)
	{
		RefreshResourceText(*Resource);
	}
	if (!Active)
	{
		return;
	}

	SetTextIfChanged(PortraitNameText, Active->GetNomadName());
	SetTextIfChanged(TaskText, FText::FromString(TEXT("Task: ") + Active->GetTaskText().ToString()));

	if (PanelBars)
	{
		PanelBars->SetUnit(Active);
		PanelBars->Refresh();
	}

	// Inventory: the hauling bag and the personal supply, each as a heading plus indented lines ("-" = empty).
	auto Section = [](const TCHAR* Heading, FString Body)
	{
		return Body.IsEmpty() ? FString::Printf(TEXT("%s: -"), Heading)
		                      : FString::Printf(TEXT("%s:\n  %s"), Heading, *Body.Replace(TEXT("\n"), TEXT("\n  ")));
	};
	SetTextIfChanged(InventoryText, FText::FromString(
		Section(TEXT("Hauling"), Active->GetHauledText()) + TEXT("\n") + Section(TEXT("Supply"), Active->GetSupplyText())));
}

const ANomadsResource* UNomadsHudWidget::GetSelectedResource(const ANomadsUnit* Active) const
{
	const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer());
	return (!Active && Controller) ? Cast<ANomadsResource>(Controller->GetSelectedEnvironmentActor()) : nullptr;
}

void UNomadsHudWidget::RefreshResourceText(const ANomadsResource& Resource)
{
	const bool bSite = Resource.IsWorkSite();
	const FString Type = ANomadsResource::GetResourceTypeName(Resource.GetResourceType());
	SetTextIfChanged(PortraitNameText, FText::FromString(UNomadsMemoryComponent::GetPointName(Resource))); // "Tree"; its type is below
	SetTextIfChanged(TaskText, FText::FromString(bSite ? FString(TEXT("Nothing to gather")) : TEXT("Resource: ") + Type));

	// The learning rate is a setting on the nomads' knowledge component: ask any nomad, else the C++ default.
	const UNomadKnowledgeComponent* Knowledge = nullptr;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It && !Knowledge; ++It)
	{
		Knowledge = It->FindComponentByClass<UNomadKnowledgeComponent>();
	}
	if (!Knowledge)
	{
		Knowledge = GetDefault<UNomadKnowledgeComponent>();
	}
	const FGameplayTag Tag = bSite ? NomadsKnowledgeTags::Poi_WorkSite.GetTag()
	                               : NomadsKnowledgeTags::ForResourceType(Resource.GetResourceType());
	const FNomadKnowledgeRule* Rule = Knowledge->Rules.Find(Tag);
	const float PerSecond = Rule ? Rule->ExperiencePerSecond : Knowledge->DefaultExperiencePerSecond;
	const FString PerMinute = FString::SanitizeFloat(FMath::RoundToDouble(PerSecond * 6000.0) / 100.0, 0);

	const FString Amount = bSite ? FString() : FString::Printf(TEXT("Amount: %d\n\n"), Resource.GetAmount());
	const FString Activity = bSite ? FString(TEXT("Working here")) : TEXT("Gathering ") + Type;
	SetTextIfChanged(InventoryText, FText::FromString(
		FString::Printf(TEXT("%sKnowledge:\n  %s: %s %% per minute"), *Amount, *Activity, *PerMinute)));
}

void UNomadsHudWidget::RefreshPortrait(ANomadsUnit* Active, const ANomadsResource* Resource)
{
	if (!PortraitImage)
	{
		return; // restyled layout without a portrait square
	}

	// Live 3D portrait (Notes/portrait.md): the hidden studio is spawned on first use, far above the map.
	ANomadsPortraitStudio* Studio = PortraitStudio.Get();
	if (!Studio && (Active || Resource) && GetWorld())
	{
		const FTransform Where(Portrait.StudioLocation);
		Studio = GetWorld()->SpawnActorDeferred<ANomadsPortraitStudio>(ANomadsPortraitStudio::StaticClass(), Where, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Studio)
		{
			Studio->SetSettings(Portrait); // before BeginPlay, so the picture is made at the right size straight away
			Studio->FinishSpawning(Where);
			PortraitStudio = Studio;
		}
	}
	const bool bLive = Studio && (Resource ? Studio->ShowResource(Resource) : Studio->ShowNomad(Active))
		&& Studio->GetRenderTarget();
	if (!Active && !Resource)
	{
		return; // the whole Character Panel is hidden
	}

	// What the square shows: the live picture, else the nomad's portrait texture, else a plain square in its colour.
	UObject* Picture = nullptr;
	FLinearColor Tint = FLinearColor::White;
	if (bLive)
	{
		Picture = Studio->GetRenderTarget();
	}
	else if (Resource)
	{
		Tint = ANomadsResource::GetDefaultTypeColor(Resource->GetResourceType());
	}
	else if (UTexture2D* Texture = Active->GetPortraitTexture())
	{
		Picture = Texture;
	}
	else
	{
		Tint = Active->GetPortraitColor();
	}
	if (PortraitImage->GetBrush().GetResourceObject() != Picture)
	{
		FSlateBrush Brush; // no picture = the plain square
		if (Picture)
		{
			Brush.SetResourceObject(Picture);
			Brush.ImageSize = FVector2D(PortraitSize, PortraitSize);
		}
		PortraitImage->SetBrush(Brush);
	}
	PortraitImage->SetColorAndOpacity(Tint);
}

// ---------------------------------------------------------------------------
// Clicks
// ---------------------------------------------------------------------------

void UNomadsHudWidget::HandleNomadsButtonClicked()
{
	bListOpen = !bListOpen;
	if (NomadListPanel)
	{
		NomadListPanel->SetVisibility(bListOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UNomadsHudWidget::HandleRowClicked(ANomadsUnit* Unit)
{
	// A dead nomad can't be selected: only show where its body lies.
	if (Unit && Unit->IsDead())
	{
		const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
		if (Journey && !Journey->IsOnThisMap(Unit))
		{
			return; // the body lies on another map
		}
		if (ANomadsCameraPawn* CameraPawn = Cast<ANomadsCameraPawn>(GetOwningPlayerPawn()))
		{
			CameraPawn->FocusOnLocation(Unit->GetActorLocation(), DeadFocusSeconds);
		}
		return;
	}
	if (ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		Controller->SelectAndFocusUnit(Unit);
	}
}

// ---------------------------------------------------------------------------
// Overhead bars (above every nomad)
// ---------------------------------------------------------------------------

void UNomadsHudWidget::SyncOverheadWidgets()
{
	if (!OverheadLayer || !GetWorld())
	{
		return;
	}

	// Drop widgets of nomads that no longer exist.
	for (int32 i = OverheadWidgets.Num() - 1; i >= 0; --i)
	{
		const ANomadsUnit* Shown = OverheadWidgets[i] ? OverheadWidgets[i]->GetUnit() : nullptr;
		if (!Shown || Shown->IsDead())
		{
			if (OverheadWidgets[i])
			{
				OverheadWidgets[i]->RemoveFromParent();
			}
			OverheadWidgets.RemoveAtSwap(i);
		}
	}

	// One widget per nomad; new nomads get one here.
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		ANomadsUnit* Unit = *It;
		const bool bHas = OverheadWidgets.ContainsByPredicate([Unit](const UNomadsBarsWidget* W) { return W->GetUnit() == Unit; });
		if (bHas || Unit->IsDead())
		{
			continue;
		}
		UNomadsBarsWidget* Bars = CreateWidget<UNomadsBarsWidget>(this, UNomadsBarsWidget::StaticClass());
		if (!Bars)
		{
			continue;
		}
		Bars->Setup(true, OverheadBarWidth, OverheadBarHeight, OverheadFontSize);
		Bars->SetUnit(Unit);
		Bars->SetLabelsVisible(bOverheadLabels);
		if (UCanvasPanelSlot* BarsSlot = OverheadLayer->AddChildToCanvas(Bars))
		{
			BarsSlot->SetAutoSize(true);
			BarsSlot->SetAlignment(FVector2D(0.5f, 1.0f)); // bottom-centre sits on the nomad's head
		}
		OverheadWidgets.Add(Bars);
	}

	for (UNomadsBarsWidget* Bars : OverheadWidgets)
	{
		Bars->Refresh();
	}
}

void UNomadsHudWidget::UpdateOverheadPositions()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		return;
	}

	// The nomad under the cursor: the nearest one on screen, as when clicking.
	const ANomadsUnit* Hovered = nullptr;
	FVector2D MousePos;
	if (!bAllOverheadBars && PC->GetMousePosition(MousePos.X, MousePos.Y))
	{
		double BestSq = FMath::Square(static_cast<double>(OverheadHoverRadius));
		for (const UNomadsBarsWidget* Bars : OverheadWidgets)
		{
			const ANomadsUnit* Unit = Bars ? Bars->GetUnit() : nullptr;
			FVector2D Screen;
			if (Unit && PC->ProjectWorldLocationToScreen(Unit->GetActorLocation(), Screen, true)
				&& FVector2D::DistSquared(Screen, MousePos) < BestSq)
			{
				BestSq = FVector2D::DistSquared(Screen, MousePos);
				Hovered = Unit;
			}
		}
	}

	for (UNomadsBarsWidget* Bars : OverheadWidgets)
	{
		const ANomadsUnit* Unit = Bars ? Bars->GetUnit() : nullptr;
		if (!Unit)
		{
			continue;
		}
		if (!bAllOverheadBars && Unit != Hovered && !Unit->IsSelected() && !(Unit->GetSurvival() && Unit->GetSurvival()->IsUrgent()))
		{
			Bars->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const FVector Head = Unit->GetActorLocation() + FVector(0.0f, 0.0f, Unit->GetSimpleCollisionHalfHeight() + OverheadHeight);
		FVector2D ScreenPos;
		const bool bOnScreen = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, Head, ScreenPos, false);
		Bars->SetVisibility(bOnScreen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bOnScreen)
		{
			if (UCanvasPanelSlot* BarsSlot = Cast<UCanvasPanelSlot>(Bars->Slot))
			{
				BarsSlot->SetPosition(ScreenPos);
			}
		}
	}
}
