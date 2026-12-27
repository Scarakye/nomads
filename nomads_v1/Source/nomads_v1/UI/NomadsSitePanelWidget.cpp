#include "NomadsSitePanelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Campsite/NomadsSite.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "NomadsRTSController.h"

void UNomadsSitePanelWidget::BuildScreens(UCanvasPanel* Canvas)
{
	TextSize = 14;
	UBorder* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("SitePanel"));
	Border->SetBrushColor(PanelColor);
	Border->SetPadding(FMargin(10.0f));
	Panel = Border;
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SitePanelSize"));
	Size->SetMinDesiredWidth(220.0f);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("SiteColumn"));
	Size->AddChild(Column);
	Border->SetContent(Size);

	NameText = AddLine(Column, TEXT(""), TextSize + 4, TitleColor);
	StateText = AddLine(Column, TEXT(""), TextSize, FColor::White);
	NomadsText = AddLine(Column, TEXT(""), TextSize, FColor::White);
	AddButton(Column, TEXT("SiteMinusButton"), TEXT("-"))->OnClicked.AddDynamic(this, &UNomadsSitePanelWidget::HandleMinus);
	AddButton(Column, TEXT("SitePlusButton"), TEXT("+"))->OnClicked.AddDynamic(this, &UNomadsSitePanelWidget::HandlePlus);
	AddButton(Column, TEXT("SiteRemoveButton"), TEXT("Remove"))->OnClicked.AddDynamic(this, &UNomadsSitePanelWidget::HandleRemove);

	if (UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Border))
	{
		CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		CanvasSlot->SetPosition(FVector2D(-16.0f, 16.0f));
		CanvasSlot->SetAutoSize(true);
	}
	Panel->SetVisibility(ESlateVisibility::Collapsed);
}

ANomadsSite* UNomadsSitePanelWidget::GetSite() const
{
	const ANomadsRTSController* Controller = GetOwningPlayer<ANomadsRTSController>();
	return Controller ? Controller->GetSelectedSite() : nullptr;
}

void UNomadsSitePanelWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Panel)
	{
		return;
	}
	const ANomadsSite* Site = GetSite();
	Panel->SetVisibility(Site ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!Site)
	{
		return;
	}

	const bool bFire = Site->GetKind() == ENomadsSiteKind::Campfire;
	NameText->SetText(FText::FromString(bFire ? TEXT("Campfire") : TEXT("Stockpile")));

	// What the site still wants, for example "Missing: 1 rock, 2 wood".
	TArray<FString> Missing;
	for (const ENomadsResourceType Type : { ENomadsResourceType::Rock, ENomadsResourceType::Wood })
	{
		if (const int32 Count = Site->GetMissing(Type); Count > 0)
		{
			Missing.Add(FString::Printf(TEXT("%d %s"), Count, Type == ENomadsResourceType::Rock ? TEXT("rock") : TEXT("wood")));
		}
	}

	FString State;
	if (!Site->IsFinished())
	{
		State = FString::Printf(TEXT("Being built: %d %%"), FMath::FloorToInt(Site->GetProgress() * 100.0f));
	}
	else if (bFire)
	{
		State = Site->IsBurning() ? FString::Printf(TEXT("Burning: %.1f days of wood"), Site->GetFuel()) : FString(TEXT("Out"));
	}
	else
	{
		State = TEXT("Finished");
	}
	if (Missing.Num() > 0)
	{
		State += TEXT("\nMissing: ") + FString::Join(Missing, TEXT(", "));
	}
	StateText->SetText(FText::FromString(State));
	NomadsText->SetText(FText::FromString(FString::Printf(TEXT("Nomads: %d / %d"), Site->GetNomadCount(), Site->GetMaxNomads())));
}

void UNomadsSitePanelWidget::HandleMinus()
{
	if (ANomadsSite* Site = GetSite())
	{
		Site->SetMaxNomads(Site->GetMaxNomads() - 1);
	}
}

void UNomadsSitePanelWidget::HandlePlus()
{
	if (ANomadsSite* Site = GetSite())
	{
		Site->SetMaxNomads(Site->GetMaxNomads() + 1);
	}
}

void UNomadsSitePanelWidget::HandleRemove()
{
	if (ANomadsSite* Site = GetSite())
	{
		GetOwningPlayer<ANomadsRTSController>()->SelectSite(nullptr);
		Site->Remove();
	}
}
