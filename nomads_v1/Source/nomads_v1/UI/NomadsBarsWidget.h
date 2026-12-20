#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NomadsBarsWidget.generated.h"

class ANomadsUnit;
class UProgressBar;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * A stack of progress bars for ONE nomad: Stamina first, then one bar per status effect that is on (amount >= the status
 * component's MinShownAmount). Each bar has a small label ("Stamina", "Hungry"...).
 * Optionally has a header (name + current task) above the bars.
 *
 * Used twice by the HUD:
 *  - floating above every nomad (header on, small) — replaces the old debug text;
 *  - inside the Character Panel (header off) — replaces the "Hungry 2%" text.
 *
 * Call Setup() once right after CreateWidget (it builds the layout), then SetUnit() and Refresh() whenever you like.
 */
UCLASS()
class NOMADS_V1_API UNomadsBarsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Builds the layout. bHeader = show name + task above the bars. Call once. */
	void Setup(bool bHeader, float InBarWidth, float InBarHeight, int32 InFontSize, bool bInShowPercent = false);

	/** Shows/hides the text labels in front of the bars ("Stamina", "Hungry"...). Safe to call before or after Setup. */
	void SetLabelsVisible(bool bVisible);

	void SetUnit(ANomadsUnit* InUnit) { Unit = InUnit; }
	ANomadsUnit* GetUnit() const { return Unit.Get(); }

	/** Reads the nomad and updates texts and bars (cheap: only changes what differs). */
	void Refresh();

private:
	struct FBarRow
	{
		UWidget* Root = nullptr;
		UWidget* LabelBox = nullptr;   // fixed-width box around Label (hidden by SetLabelsVisible)
		UTextBlock* Percent = nullptr; // "45%/100%" after the bar (only when bShowPercent)
		UTextBlock* Label = nullptr;
		UProgressBar* Bar = nullptr;
	};

	FBarRow MakeRow(const FString& LabelText, const FLinearColor& FillColor);
	void SetRow(FBarRow& Row, float Fraction, bool bVisible);

	TWeakObjectPtr<ANomadsUnit> Unit;

	UPROPERTY()
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY()
	TObjectPtr<UTextBlock> TaskText;

	// Row widgets are owned by the WidgetTree; these raw pointers are only valid between Setup and destruction.
	FBarRow StaminaRow;
	TArray<FBarRow> EffectRows; // index = (int32)ENomadsStatusEffect

	float BarWidth = 90.0f;
	float BarHeight = 10.0f;
	int32 FontSize = 12;
	bool bBuilt = false;
	bool bShowPercent = false;
	bool bLabelsVisible = true;
};
