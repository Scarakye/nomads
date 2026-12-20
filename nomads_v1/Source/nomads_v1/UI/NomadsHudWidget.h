#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NomadsHudWidget.generated.h"

class ANomadsUnit;
class UButton;
class UImage;
class UNomadsListRowWidget;
class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * The whole in-game HUD as one UMG widget (created by ANomadsHUD):
 *  - top-left "Nomads" button: toggles the Nomads list (left edge, scrolls). Click a name = select that nomad + camera glide to it.
 *  - right edge: info panel for ONE nomad (the last one in the selection): its name, then every INomadsSidePanelSource
 *    section sorted by order (Knowledge 100, Genetics 200). Capped at MaxInfoLines.
 *  - bottom-right: status widget: portrait, name, current task, status effects with %.
 *
 * It polls every RefreshInterval seconds (no event wiring): the selection, the nomad list and the texts.
 *
 * Restyling: the default layout is built in code. In a Blueprint child (WBP_NomadsHud) add your own widgets named like the
 * BindWidgetOptional members below (NomadsButton, NomadListBox, InfoLinesBox, PortraitImage...) and the code will fill them
 * and skip its default layout. Panels that block clicks must have visibility Visible; empty containers SelfHitTestInvisible.
 */
UCLASS()
class NOMADS_V1_API UNomadsHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UNomadsHudWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// --- Optional designer widgets (names must match) ---

	/** The "Nomads" toggle button. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NomadsButton;

	/** The container shown/hidden by the Nomads button (list background + scroll box). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> NomadListPanel;

	/** Rows (one per nomad) are added here. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UScrollBox> NomadListBox;

	/** The whole right-edge info panel (hidden when nothing is selected). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InfoPanel;

	/** Text lines of the info panel are added here. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UVerticalBox> InfoLinesBox;

	/** The whole bottom-right status widget (hidden when nothing is selected). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StatusPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PortraitImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PortraitNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TaskText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EffectsText;

	/** Haul (hauling bag) and personal supply of the shown nomad. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InventoryText;

	// --- Tuning (all placeholders) ---

	/** Widget class used for each list row. Leave as is, or point at a restyled Blueprint child. */
	UPROPERTY(EditAnywhere, Category = "HUD")
	TSubclassOf<UNomadsListRowWidget> RowWidgetClass;

	/** Seconds between refreshes of the list, info panel and status widget. */
	UPROPERTY(EditAnywhere, Category = "HUD", meta = (ClampMin = 0.02, Units = "s"))
	float RefreshInterval = 0.1f;

	UPROPERTY(EditAnywhere, Category = "HUD")
	bool bListStartsOpen = true;

	/** Distance (px) of the panels from the screen edges. */
	UPROPERTY(EditAnywhere, Category = "HUD|Layout", meta = (ClampMin = 0))
	float EdgeMargin = 16.0f;

	/** The Nomads list scrolls when it would be taller than this (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Layout", meta = (ClampMin = 50))
	float ListMaxHeight = 420.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Layout", meta = (ClampMin = 50))
	float ListMinWidth = 150.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Layout", meta = (ClampMin = 50))
	float InfoPanelMinWidth = 240.0f;

	/** Safety net: the info panel never shows more lines than this ("+N more lines" replaces the rest). */
	UPROPERTY(EditAnywhere, Category = "HUD|Layout", meta = (ClampMin = 5))
	int32 MaxInfoLines = 30;

	UPROPERTY(EditAnywhere, Category = "HUD|Layout", meta = (ClampMin = 32))
	float PortraitSize = 96.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Look", meta = (ClampMin = 6))
	int32 FontSize = 14;

	UPROPERTY(EditAnywhere, Category = "HUD|Look")
	FLinearColor PanelColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);

	UPROPERTY(EditAnywhere, Category = "HUD|Look")
	FColor SectionTitleColor = FColor(255, 210, 90);

	UPROPERTY(EditAnywhere, Category = "HUD|Look")
	FColor NomadNameColor = FColor(140, 200, 255);

private:
	void BuildDefaultLayout();
	UTextBlock* MakeText(const TCHAR* WidgetName, const FString& Text, const FColor& Color) const;

	void RefreshList(ANomadsUnit* Active);
	void RefreshInfo(ANomadsUnit* Active);
	void RefreshStatus(ANomadsUnit* Active);

	/** The nomad the HUD shows: the LAST one in the player's selection, or null. */
	ANomadsUnit* GetActiveUnit() const;

	UFUNCTION()
	void HandleNomadsButtonClicked();

	void HandleRowClicked(ANomadsUnit* Unit);
	static void SetTextIfChanged(UTextBlock* Block, const FText& NewText);

	UPROPERTY()
	TArray<TObjectPtr<UNomadsListRowWidget>> Rows;

	TArray<TWeakObjectPtr<ANomadsUnit>> ListedUnits;
	FString LastInfoSignature;
	bool bListOpen = true;
	bool bPortraitHasTexture = false;
	float RefreshTimer = 0.0f;
};
