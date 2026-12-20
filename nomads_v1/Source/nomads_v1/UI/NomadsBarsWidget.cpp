#include "NomadsBarsWidget.h"
#include "NomadsUnit.h"
#include "Status/NomadsStatusComponent.h"
#include "Status/NomadsStatusTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	// Placeholder bar colours per effect.
	FLinearColor EffectColor(ENomadsStatusEffect Effect)
	{
		switch (Effect)
		{
		case ENomadsStatusEffect::Hungry:   return FLinearColor(1.0f, 0.55f, 0.1f);
		case ENomadsStatusEffect::Thirsty:  return FLinearColor(0.2f, 0.55f, 1.0f);
		case ENomadsStatusEffect::Cold:     return FLinearColor(0.5f, 0.9f, 1.0f);
		case ENomadsStatusEffect::Hot:      return FLinearColor(1.0f, 0.25f, 0.15f);
		case ENomadsStatusEffect::Wet:      return FLinearColor(0.35f, 0.7f, 0.9f);
		case ENomadsStatusEffect::Poisoned: return FLinearColor(0.6f, 0.9f, 0.2f);
		case ENomadsStatusEffect::Burned:   return FLinearColor(0.8f, 0.35f, 0.1f);
		case ENomadsStatusEffect::Insane:   return FLinearColor(0.85f, 0.3f, 0.85f);
		default:                            return FLinearColor::White;
		}
	}
}

void UNomadsBarsWidget::Setup(bool bHeader, float InBarWidth, float InBarHeight, int32 InFontSize, bool bInShowPercent)
{
	if (bBuilt || !WidgetTree)
	{
		return;
	}
	bBuilt = true;
	bShowPercent = bInShowPercent;
	BarWidth = InBarWidth;
	BarHeight = InBarHeight;
	FontSize = InFontSize;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("BarsColumn"));
	WidgetTree->RootWidget = Column;

	auto MakeText = [this](const FLinearColor& Color) -> UTextBlock*
	{
		UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Block->SetColorAndOpacity(FSlateColor(Color));
		FSlateFontInfo Font = Block->GetFont();
		Font.Size = FontSize;
		Block->SetFont(Font);
		Block->SetShadowOffset(FVector2D(1.0f, 1.0f)); // readable over the world
		return Block;
	};

	if (bHeader)
	{
		NameText = MakeText(FLinearColor(0.55f, 0.78f, 1.0f));
		if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(NameText))
		{
			S->SetHorizontalAlignment(HAlign_Center);
		}
		TaskText = MakeText(FLinearColor(1.0f, 0.82f, 0.35f));
		if (UVerticalBoxSlot* S = Column->AddChildToVerticalBox(TaskText))
		{
			S->SetHorizontalAlignment(HAlign_Center);
		}
	}

	StaminaRow = MakeRow(TEXT("Stamina"), FLinearColor(0.35f, 0.85f, 0.35f));
	Column->AddChildToVerticalBox(StaminaRow.Root);

	EffectRows.Reset();
	for (const ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
	{
		FBarRow Row = MakeRow(UNomadsStatusComponent::GetEffectName(Effect), EffectColor(Effect));
		Row.Root->SetVisibility(ESlateVisibility::Collapsed);
		Column->AddChildToVerticalBox(Row.Root);
		EffectRows.Add(Row);
	}

	// Never block clicks meant for the world.
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

UNomadsBarsWidget::FBarRow UNomadsBarsWidget::MakeRow(const FString& LabelText, const FLinearColor& FillColor)
{
	FBarRow Row;

	UHorizontalBox* Box = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());

	// Fixed-width label so the bars line up.
	USizeBox* LabelSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LabelSize->SetWidthOverride(FontSize * 4.6f);
	Row.Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Row.Label->SetText(FText::FromString(LabelText));
	Row.Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	FSlateFontInfo Font = Row.Label->GetFont();
	Font.Size = FontSize;
	Row.Label->SetFont(Font);
	Row.Label->SetShadowOffset(FVector2D(1.0f, 1.0f));
	LabelSize->AddChild(Row.Label);
	Row.LabelBox = LabelSize;
	LabelSize->SetVisibility(bLabelsVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	Box->AddChildToHorizontalBox(LabelSize);

	// Dark backing + the bar itself.
	UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Back->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
	Back->SetPadding(FMargin(1.0f));
	USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BarSize->SetWidthOverride(BarWidth);
	BarSize->SetHeightOverride(BarHeight);
	Row.Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
	Row.Bar->SetFillColorAndOpacity(FillColor);
	Row.Bar->SetPercent(0.0f);
	BarSize->AddChild(Row.Bar);
	Back->SetContent(BarSize);
	if (UHorizontalBoxSlot* S = Box->AddChildToHorizontalBox(Back))
	{
		S->SetVerticalAlignment(VAlign_Center);
	}

	if (bShowPercent)
	{
		// Text after the bar: "current%/max%" (max is always 100%).
		Row.Percent = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Row.Percent->SetText(FText::FromString(TEXT("0%/100%")));
		Row.Percent->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		FSlateFontInfo PercentFont = Row.Percent->GetFont();
		PercentFont.Size = FontSize;
		Row.Percent->SetFont(PercentFont);
		Row.Percent->SetShadowOffset(FVector2D(1.0f, 1.0f));
		if (UHorizontalBoxSlot* PS = Box->AddChildToHorizontalBox(Row.Percent))
		{
			PS->SetPadding(FMargin(6.0f, 0.0f, 0.0f, 0.0f));
			PS->SetVerticalAlignment(VAlign_Center);
		}
	}

	Row.Root = Box;
	return Row;
}

void UNomadsBarsWidget::SetRow(FBarRow& Row, float Fraction, bool bVisible)
{
	if (!Row.Root)
	{
		return;
	}
	const ESlateVisibility Wanted = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (Row.Root->GetVisibility() != Wanted)
	{
		Row.Root->SetVisibility(Wanted);
	}
	if (bVisible && !FMath::IsNearlyEqual(Row.Bar->GetPercent(), Fraction, 0.005f))
	{
		Row.Bar->SetPercent(Fraction);
	}
	if (bVisible && Row.Percent)
	{
		const FText Text = FText::FromString(FString::Printf(TEXT("%d%%/100%%"), FMath::RoundToInt(Fraction * 100.0f)));
		if (!Row.Percent->GetText().EqualTo(Text))
		{
			Row.Percent->SetText(Text);
		}
	}
}

void UNomadsBarsWidget::SetLabelsVisible(bool bVisible)
{
	bLabelsVisible = bVisible;
	const ESlateVisibility Wanted = bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (StaminaRow.LabelBox)
	{
		StaminaRow.LabelBox->SetVisibility(Wanted);
	}
	for (FBarRow& Row : EffectRows)
	{
		if (Row.LabelBox)
		{
			Row.LabelBox->SetVisibility(Wanted);
		}
	}
}

void UNomadsBarsWidget::Refresh()
{
	ANomadsUnit* U = Unit.Get();
	if (!U || !bBuilt)
	{
		return;
	}

	if (NameText && !NameText->GetText().EqualTo(U->GetNomadName()))
	{
		NameText->SetText(U->GetNomadName());
	}
	if (TaskText && !TaskText->GetText().EqualTo(U->GetTaskText()))
	{
		TaskText->SetText(U->GetTaskText());
	}

	const float MaxStamina = U->GetMaxStamina();
	SetRow(StaminaRow, MaxStamina > 0.0f ? FMath::Clamp(U->GetStamina() / MaxStamina, 0.0f, 1.0f) : 0.0f, true);

	const UNomadsStatusComponent* Status = U->GetStatus();
	for (const ENomadsStatusEffect Effect : TEnumRange<ENomadsStatusEffect>())
	{
		const int32 Index = static_cast<int32>(Effect);
		if (!EffectRows.IsValidIndex(Index))
		{
			continue;
		}
		const bool bOn = Status && Status->HasEffect(Effect);
		SetRow(EffectRows[Index], bOn ? Status->GetAmount(Effect) / 100.0f : 0.0f, bOn);
	}
}
