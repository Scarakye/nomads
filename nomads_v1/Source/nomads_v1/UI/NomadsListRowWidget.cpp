#include "NomadsListRowWidget.h"
#include "nomads_v1.h"
#include "NomadsUnit.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UNomadsListRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// No designer-made widgets: build the default look (a button with the nomad's name).
	if (!RowButton && WidgetTree)
	{
		RowButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RowButton"));
		NameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NameText"));
		RowButton->AddChild(NameText);
		WidgetTree->RootWidget = RowButton;
	}
	else if (!RowButton)
	{
		UE_LOG(LogNomads, Warning, TEXT("%s has no WidgetTree: no list row look."), *GetName());
	}

	if (NameText)
	{
		FSlateFontInfo Font = NameText->GetFont();
		Font.Size = FontSize;
		NameText->SetFont(Font);
	}
	if (RowButton)
	{
		RowButton->OnClicked.AddDynamic(this, &UNomadsListRowWidget::HandleClicked);
		RowButton->SetBackgroundColor(NormalColor);
	}
}

void UNomadsListRowWidget::SetUnit(ANomadsUnit* InUnit)
{
	Unit = InUnit;
	RefreshName();
}

void UNomadsListRowWidget::RefreshName()
{
	if (NameText && Unit.IsValid())
	{
		const FText Name = Unit->IsDead()
			? FText::FromString(Unit->GetNomadName().ToString() + TEXT(" \u00B7 Dead"))
			: Unit->GetNomadName();
		if (!NameText->GetText().EqualTo(Name))
		{
			NameText->SetText(Name);
			if (Unit->IsDead())
			{
				NameText->SetColorAndOpacity(FSlateColor(DeadTextColor));
			}
		}
	}
}

void UNomadsListRowWidget::SetHighlighted(bool bHighlighted)
{
	if (bHighlighted != bIsHighlighted && RowButton)
	{
		bIsHighlighted = bHighlighted;
		RowButton->SetBackgroundColor(bHighlighted ? HighlightColor : NormalColor);
	}
}

void UNomadsListRowWidget::HandleClicked()
{
	OnRowClicked.ExecuteIfBound(Unit.Get());
}
