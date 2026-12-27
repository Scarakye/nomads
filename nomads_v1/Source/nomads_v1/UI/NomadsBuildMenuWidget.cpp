#include "NomadsBuildMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "NomadsRTSController.h"
#include "UObject/ConstructorHelpers.h"
#include "World/NomadsJourneySubsystem.h"

namespace
{
	const FLinearColor IdleColor(0.45f, 0.45f, 0.50f, 1.0f);
	const FLinearColor ActiveColor(0.10f, 0.55f, 0.15f, 1.0f);
}

UNomadsBuildMenuWidget::UNomadsBuildMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	TextSize = 14;
	// "Optional" = silent while Codex's icons aren't imported yet.
	static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Build(TEXT("/Game/Nomads/UI/MS4/Build/T_Build.T_Build"));
	static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Campfire(TEXT("/Game/Nomads/UI/MS4/Build/T_Campfire.T_Campfire"));
	static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Stockpile(TEXT("/Game/Nomads/UI/MS4/Build/T_Stockpile.T_Stockpile"));
	static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Zone(TEXT("/Game/Nomads/UI/MS4/Build/T_CampsiteZone.T_CampsiteZone"));
	static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Erase(TEXT("/Game/Nomads/UI/MS4/Build/T_Erase.T_Erase"));
	BuildIcon = Build.Get();
	CampfireIcon = Campfire.Get();
	StockpileIcon = Stockpile.Get();
	ZoneIcon = Zone.Get();
	EraseIcon = Erase.Get();
}

UButton* UNomadsBuildMenuWidget::AddIconButton(UVerticalBox* Column, const TCHAR* Name, const TCHAR* Caption, UTexture2D* Icon)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
	Button->SetBackgroundColor(IdleColor);
	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (Icon)
	{
		UImage* Image = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		Image->SetBrushFromTexture(Icon);
		Image->SetDesiredSizeOverride(FVector2D(IconSize, IconSize));
		if (UHorizontalBoxSlot* IconSlot = Content->AddChildToHorizontalBox(Image))
		{
			IconSlot->SetPadding(FMargin(0, 0, 8, 0));
			IconSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	if (UHorizontalBoxSlot* TextSlot = Content->AddChildToHorizontalBox(MakeLine(Caption, TextSize, FColor::White)))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
	Button->AddChild(Content);
	if (UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button))
	{
		ButtonSlot->SetPadding(FMargin(0, 3, 0, 0));
	}
	return Button;
}

void UNomadsBuildMenuWidget::BuildScreens(UCanvasPanel* Canvas)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BuildColumn"));

	// The options sit above the button, so they unroll upwards from the bottom edge.
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BuildOptions"));
	Panel->SetBrushColor(PanelColor);
	Panel->SetPadding(FMargin(6.0f));
	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BuildList"));
	Panel->SetContent(List);
	Options = Panel;

	UVerticalBox* Brush = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BuildBrushList"));
	BrushOptions = Brush;
	PaintButton = AddIconButton(Brush, TEXT("BuildPaintButton"), TEXT("Paint"), ZoneIcon);
	EraseButton = AddIconButton(Brush, TEXT("BuildEraseButton"), TEXT("Erase"), EraseIcon);
	List->AddChildToVerticalBox(Brush);

	CampfireButton = AddIconButton(List, TEXT("BuildCampfireButton"), TEXT("Campfire"), CampfireIcon);
	StockpileButton = AddIconButton(List, TEXT("BuildStockpileButton"), TEXT("Stockpile"), StockpileIcon);
	ZoneButton = AddIconButton(List, TEXT("BuildZoneButton"), TEXT("Campsite zone"), ZoneIcon);
	Column->AddChildToVerticalBox(Panel);
	BuildButton = AddIconButton(Column, TEXT("BuildButton"), TEXT("Build"), BuildIcon);

	BuildButton->OnClicked.AddDynamic(this, &UNomadsBuildMenuWidget::HandleBuild);
	CampfireButton->OnClicked.AddDynamic(this, &UNomadsBuildMenuWidget::HandleCampfire);
	StockpileButton->OnClicked.AddDynamic(this, &UNomadsBuildMenuWidget::HandleStockpile);
	ZoneButton->OnClicked.AddDynamic(this, &UNomadsBuildMenuWidget::HandleZone);
	PaintButton->OnClicked.AddDynamic(this, &UNomadsBuildMenuWidget::HandlePaint);
	EraseButton->OnClicked.AddDynamic(this, &UNomadsBuildMenuWidget::HandleErase);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Column))
	{
		CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(0.0f, -16.0f));
		CanvasSlot->SetAutoSize(true);
	}
	Options->SetVisibility(ESlateVisibility::Collapsed);
}

void UNomadsBuildMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	const ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>();
	if (!Controller || !Options)
	{
		return;
	}

	// No building while the tribe packs and walks to the next map.
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	const bool bMoving = Journey && Journey->IsJourney() && Journey->GetPhase() != ENomadsJourneyPhase::OnMap;
	BuildButton->SetIsEnabled(!bMoving);
	if (bMoving && Controller->IsBuildMenuOpen())
	{
		GetOwningPlayer<ANomadsRTSController>()->SetBuildMenuOpen(false);
	}

	const ENomadsBuildTool Tool = Controller->GetBuildTool();
	const bool bBrush = Tool == ENomadsBuildTool::PaintZone || Tool == ENomadsBuildTool::EraseZone;
	Options->SetVisibility(Controller->IsBuildMenuOpen() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	BrushOptions->SetVisibility(bBrush ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	CampfireButton->SetBackgroundColor(Tool == ENomadsBuildTool::Campfire ? ActiveColor : IdleColor);
	StockpileButton->SetBackgroundColor(Tool == ENomadsBuildTool::Stockpile ? ActiveColor : IdleColor);
	ZoneButton->SetBackgroundColor(bBrush ? ActiveColor : IdleColor);
	PaintButton->SetBackgroundColor(Tool == ENomadsBuildTool::PaintZone ? ActiveColor : IdleColor);
	EraseButton->SetBackgroundColor(Tool == ENomadsBuildTool::EraseZone ? ActiveColor : IdleColor);
}

void UNomadsBuildMenuWidget::HandleBuild()
{
	if (ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>())
	{
		Controller->SetBuildMenuOpen(!Controller->IsBuildMenuOpen());
	}
}

void UNomadsBuildMenuWidget::HandleCampfire()
{
	if (ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>())
	{
		Controller->StartBuildTool(ENomadsBuildTool::Campfire);
	}
}

void UNomadsBuildMenuWidget::HandleStockpile()
{
	if (ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>())
	{
		Controller->StartBuildTool(ENomadsBuildTool::Stockpile);
	}
}

void UNomadsBuildMenuWidget::HandleZone() { HandlePaint(); }

void UNomadsBuildMenuWidget::HandlePaint()
{
	if (ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>())
	{
		Controller->StartBuildTool(ENomadsBuildTool::PaintZone);
	}
}

void UNomadsBuildMenuWidget::HandleErase()
{
	if (ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>())
	{
		Controller->StartBuildTool(ENomadsBuildTool::EraseZone);
	}
}
