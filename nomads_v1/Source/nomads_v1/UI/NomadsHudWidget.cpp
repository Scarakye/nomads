#include "NomadsHudWidget.h"
#include "nomads_v1.h"
#include "NomadsListRowWidget.h"
#include "NomadsRTSController.h"
#include "NomadsUnit.h"
#include "NomadsSidePanelSource.h"
#include "Status/NomadsStatusComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"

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

	if (!NomadsButton && !NomadListBox && !InfoLinesBox && WidgetTree)
	{
		BuildDefaultLayout();
	}
	else if (!WidgetTree)
	{
		UE_LOG(LogNomads, Warning, TEXT("%s has no WidgetTree: no HUD."), *GetName());
	}

	bListOpen = bListStartsOpen;
	if (NomadListPanel)
	{
		NomadListPanel->SetVisibility(bListOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (NomadsButton)
	{
		NomadsButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleNomadsButtonClicked);
	}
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
	InfoSize->AddChild(InfoLinesBox);
	InfoBorder->SetContent(InfoSize);
	InfoPanel = InfoBorder;
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(InfoBorder))
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(-EdgeMargin, EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}

	// ---- Bottom-right: status widget (portrait | task + status effects) ----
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
	EffectsText = MakeText(TEXT("EffectsText"), TEXT(""), FColor::White);
	if (UVerticalBoxSlot* EffectsSlot = TextColumn->AddChildToVerticalBox(EffectsText))
	{
		EffectsSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
	InventoryText = MakeText(TEXT("InventoryText"), TEXT(""), FColor(190, 230, 160));
	if (UVerticalBoxSlot* InventorySlot = TextColumn->AddChildToVerticalBox(InventoryText))
	{
		InventorySlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
	USizeBox* TextSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("StatusTextSize"));
	TextSize->SetMinDesiredWidth(150.0f);
	TextSize->AddChild(TextColumn);
	if (UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(TextSize))
	{
		TextSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
	}

	StatusBorder->SetContent(Row);
	StatusPanel = StatusBorder;
	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(StatusBorder))
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 1.0f, 1.0f, 1.0f));
		CanvasSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		CanvasSlot->SetPosition(FVector2D(-EdgeMargin, -EdgeMargin));
		CanvasSlot->SetAutoSize(true);
	}
}

// ---------------------------------------------------------------------------
// Refresh (polled)
// ---------------------------------------------------------------------------

void UNomadsHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	RefreshTimer += InDeltaTime;
	if (RefreshTimer < RefreshInterval)
	{
		return;
	}
	RefreshTimer = 0.0f;

	ANomadsUnit* Active = GetActiveUnit();
	RefreshList(Active);
	RefreshInfo(Active);
	RefreshStatus(Active);
}

ANomadsUnit* UNomadsHudWidget::GetActiveUnit() const
{
	if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		const TArray<ANomadsUnit*> Selected = Controller->GetSelectedUnits();
		if (!Selected.IsEmpty())
		{
			return Selected.Last(); // only the last selected nomad is shown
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

	// Every nomad in the level, in number order.
	TArray<ANomadsUnit*> Units;
	for (TActorIterator<ANomadsUnit> It(GetWorld()); It; ++It)
	{
		Units.Add(*It);
	}
	Units.Sort([](const ANomadsUnit& A, const ANomadsUnit& B) { return A.GetNomadNumber() < B.GetNomadNumber(); });

	// Rebuild the rows only when nomads were added, removed or renumbered.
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

	struct FInfoLine { FString Text; FColor Color; };
	TArray<FInfoLine> Lines;
	Lines.Add({ Active->GetNomadName().ToString(), NomadNameColor });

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

	for (const FSection& Section : Sections)
	{
		Lines.Add({ FString::Printf(TEXT("== %s =="), *Section.Source->GetSidePanelTitle().ToString()), SectionTitleColor });
		TArray<FNomadsPanelLine> SectionLines;
		Section.Source->GetSidePanelLines(SectionLines);
		if (SectionLines.IsEmpty())
		{
			Lines.Add({ TEXT("  (none yet)"), FColor(150, 150, 150) });
		}
		for (const FNomadsPanelLine& Line : SectionLines)
		{
			Lines.Add({ TEXT("  ") + Line.Text, Line.Color });
		}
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
		if (Lines.IsValidIndex(i))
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
}

void UNomadsHudWidget::RefreshStatus(ANomadsUnit* Active)
{
	if (StatusPanel)
	{
		StatusPanel->SetVisibility(Active ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (!Active)
	{
		return;
	}

	SetTextIfChanged(PortraitNameText, Active->GetNomadName());
	SetTextIfChanged(TaskText, FText::FromString(TEXT("Task: ") + Active->GetTaskText().ToString()));

	FString Effects = TEXT("No status effects");
	if (const UNomadsStatusComponent* Status = Active->GetStatus())
	{
		const FString StatusText = Status->GetStatusText();
		if (!StatusText.IsEmpty())
		{
			Effects = StatusText;
		}
	}
	SetTextIfChanged(EffectsText, FText::FromString(Effects));

	// Inventory: the hauling bag and the personal supply, each as a heading plus indented lines ("-" = empty).
	auto Section = [](const TCHAR* Heading, FString Body)
	{
		return Body.IsEmpty() ? FString::Printf(TEXT("%s: -"), Heading)
		                      : FString::Printf(TEXT("%s:\n  %s"), Heading, *Body.Replace(TEXT("\n"), TEXT("\n  ")));
	};
	SetTextIfChanged(InventoryText, FText::FromString(
		Section(TEXT("Hauling"), Active->GetHauledText()) + TEXT("\n") + Section(TEXT("Supply"), Active->GetSupplyText())));

	if (PortraitImage)
	{
		if (UTexture2D* Texture = Active->GetPortraitTexture())
		{
			PortraitImage->SetBrushFromTexture(Texture);
			PortraitImage->SetColorAndOpacity(FLinearColor::White);
			bPortraitHasTexture = true;
		}
		else
		{
			if (bPortraitHasTexture)
			{
				PortraitImage->SetBrush(FSlateBrush()); // back to the plain square
				bPortraitHasTexture = false;
			}
			PortraitImage->SetColorAndOpacity(Active->GetPortraitColor());
		}
	}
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
	if (ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayer()))
	{
		Controller->SelectAndFocusUnit(Unit);
	}
}
