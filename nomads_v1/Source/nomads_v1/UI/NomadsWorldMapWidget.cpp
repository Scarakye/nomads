#include "NomadsWorldMapWidget.h"
#include "NomadsIdButton.h"
#include "World/NomadsJourneySubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

static const FLinearColor CellHereColor(0.75f, 0.55f, 0.10f, 1.0f);
static const FLinearColor CellGoingColor(0.10f, 0.55f, 0.15f, 1.0f);
static const FLinearColor CellOpenColor(0.45f, 0.45f, 0.50f, 1.0f);
static const FLinearColor CellOtherColor(0.12f, 0.12f, 0.14f, 1.0f);

void UNomadsWorldMapWidget::BuildScreens(UCanvasPanel* Canvas)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WorldMapColumn"));
	Root = Column;

	UButton* Open = AddButton(Column, TEXT("WorldMapButton"), TEXT("World map"));
	Open->OnClicked.AddDynamic(this, &UNomadsWorldMapWidget::TogglePanel);
	if (UVerticalBoxSlot* OpenSlot = Cast<UVerticalBoxSlot>(Open->Slot))
	{
		OpenSlot->SetHorizontalAlignment(HAlign_Center);
	}

	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("WorldMapPanel"));
	Border->SetBrushColor(PanelColor);
	Border->SetPadding(FMargin(12.0f));
	Panel = Border;
	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("WorldMapContent"));
	Border->SetContent(Content);
	AddLine(Content, TEXT("North is up. Click a neighbouring map."), TextSize - 4, TitleColor);
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("WorldMapGrid"));
	Grid->SetSlotPadding(FMargin(3.0f));
	if (UVerticalBoxSlot* GridSlot = Content->AddChildToVerticalBox(Grid))
	{
		GridSlot->SetHorizontalAlignment(HAlign_Center);
	}
	StatusText = AddLine(Content, TEXT(""), TextSize, FColor::White);
	CancelButton = AddButton(Content, TEXT("CancelTravelButton"), TEXT("Cancel"));
	CancelButton->OnClicked.AddDynamic(this, &UNomadsWorldMapWidget::CancelTravel);
	Column->AddChildToVerticalBox(Border);

	// Top centre.
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Column))
	{
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(0.0f, 16.0f));
		CanvasSlot->SetAutoSize(true);
	}
	Root->SetVisibility(ESlateVisibility::Collapsed);
	Panel->SetVisibility(ESlateVisibility::Collapsed);
}

void UNomadsWorldMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (NoteTimeLeft > 0.0f)
	{
		NoteTimeLeft -= InDeltaTime;
	}
	Refresh();
}

void UNomadsWorldMapWidget::TogglePanel()
{
	bPanelOpen = !bPanelOpen;
	NoteTimeLeft = 0.0f;
	Refresh();
}

void UNomadsWorldMapWidget::ChooseCell(int32 CellIndex)
{
	UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	if (!Journey || !Journey->IsJourney())
	{
		return;
	}
	const int32 Width = FMath::Max(1, Journey->GetWorldSize().Y);
	FText WhyNot;
	if (!Journey->RequestTravel(FIntPoint(CellIndex / Width, CellIndex % Width), WhyNot) && StatusText)
	{
		StatusText->SetText(WhyNot);
		NoteTimeLeft = NoteSeconds;
	}
	Refresh();
}

void UNomadsWorldMapWidget::CancelTravel()
{
	if (UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this))
	{
		Journey->CancelTravel();
		NoteTimeLeft = 0.0f;
		Refresh();
	}
}

void UNomadsWorldMapWidget::Refresh()
{
	if (!Root || !Panel || !Grid || !StatusText || !CancelButton)
	{
		return;
	}
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	const ENomadsJourneyPhase Phase = Journey ? Journey->GetPhase() : ENomadsJourneyPhase::OnMap;
	const bool bShown = Journey && Journey->IsJourney() && Phase != ENomadsJourneyPhase::Loading
		&& Phase != ENomadsJourneyPhase::ChangingMap && Phase != ENomadsJourneyPhase::Over;
	Root->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!bShown)
	{
		bPanelOpen = false; // arriving on a map starts with the panel closed
	}
	Panel->SetVisibility(bPanelOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bPanelOpen)
	{
		return;
	}

	// One cell per map, built when the world's size is first known. Index = north * width + east.
	const FIntPoint Size = Journey->GetWorldSize();
	if (Cells.Num() != Size.X * Size.Y)
	{
		Grid->ClearChildren();
		Cells.Reset();
		CellTexts.Reset();
		for (int32 Index = 0; Index < Size.X * Size.Y; ++Index)
		{
			UNomadsIdButton* Cell = WidgetTree->ConstructWidget<UNomadsIdButton>(UNomadsIdButton::StaticClass());
			Cell->Init(Index);
			Cell->OnIdClicked.BindUObject(this, &UNomadsWorldMapWidget::ChooseCell);
			USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			Box->SetWidthOverride(CellSize);
			Box->SetHeightOverride(CellSize * 0.75f); // the maps are wider (east) than they are deep
			UTextBlock* Text = MakeLine(TEXT(""), TextSize - 4, FColor::White);
			Box->AddChild(Text);
			Cell->AddChild(Box);
			// X counts north, and row 0 is the top one.
			Grid->AddChildToUniformGrid(Cell, Size.X - 1 - Index / Size.Y, Index % Size.Y);
			Cells.Add(Cell);
			CellTexts.Add(Text);
		}
	}

	const bool bLeaving = Phase == ENomadsJourneyPhase::Packing || Phase == ENomadsJourneyPhase::Walking;
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		const FIntPoint Map(Index / Size.Y, Index % Size.Y);
		const FNomadsMapInfo Info = Journey->GetMapInfo(Map);
		const bool bGoing = bLeaving && Map == Journey->GetTravelTarget();

		// A map nobody has visited shows nothing.
		FString Text;
		if (Info.bCurrent)
		{
			Text = TEXT("Here");
		}
		else if (bGoing)
		{
			Text = TEXT("Going");
		}
		else if (Info.bVisited)
		{
			Text = Info.DaysAway < 1.0f ? FString(TEXT("Visited"))
				: FString::Printf(TEXT("Visited\n%d days ago"), FMath::FloorToInt32(Info.DaysAway));
		}
		CellTexts[Index]->SetText(FText::FromString(Text));
		Cells[Index]->SetBackgroundColor(Info.bCurrent ? CellHereColor : bGoing ? CellGoingColor : Info.bCanTravel ? CellOpenColor : CellOtherColor);
		Cells[Index]->SetToolTipText(Info.WhyNot);
	}

	CancelButton->SetVisibility(bLeaving ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bLeaving)
	{
		int32 Ready = 0;
		int32 Alive = 0;
		Journey->GetReadyCount(Ready, Alive);
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s %d/%d"),
			Phase == ENomadsJourneyPhase::Packing ? TEXT("Packing") : TEXT("Walking to the edge"), Ready, Alive)));
	}
	else if (NoteTimeLeft <= 0.0f)
	{
		StatusText->SetText(FText::GetEmpty());
	}
}
