#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Status/NomadsStatusTypes.h"
#include "NomadsPortraitSettings.h"
#include "NomadsHudWidget.generated.h"

class ANomadsPortraitStudio;
class ANomadsUnit;
class UButton;
class UImage;
class UCanvasPanel;
class UNomadsBarsWidget;
class UNomadsListRowWidget;
class UScrollBox;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * The whole in-game HUD as one UMG widget (created by ANomadsHUD):
 *  - top-left "Nomads" button: toggles the Nomads list (left edge, scrolls). Click a name = select that nomad + camera glide to it.
 *  - right edge (bottom): info panel for ONE nomad (the last one in the selection): its name, then every INomadsSidePanelSource
 *    section sorted by order (Knowledge 100, Genetics 200). Capped at MaxInfoLines.
 *  - top-right: Character Panel: portrait (live 3D, ANomadsPortraitStudio), name, current task, stamina + status effect bars, hauling/supply.
 *  - bottom-right: the info panel (grows upward).
 *  - floating above EVERY nomad: name, task, stamina + effect bars (UNomadsBarsWidget), projected to the screen each frame.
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
	virtual void NativeDestruct() override;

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

	/** The whole Character Panel (top-right; hidden when nothing is selected). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StatusPanel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PortraitImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PortraitNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TaskText;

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

	/** Live 3D portrait in the Character Panel: camera, turn, lights, backdrop, exposure (Notes/portrait.md). Restart PIE to see changes. */
	UPROPERTY(EditAnywhere, Category = "HUD|Portrait")
	FNomadsPortraitSettings Portrait;

	UPROPERTY(EditAnywhere, Category = "HUD|Look", meta = (ClampMin = 6))
	int32 FontSize = 14;

	/** Overhead bars (above every nomad): height above the top of the capsule (cm), bar size (px), font size. */
	UPROPERTY(EditAnywhere, Category = "HUD|Overhead", meta = (Units = "cm"))
	float OverheadHeight = 25.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Overhead", meta = (ClampMin = 10))
	float OverheadBarWidth = 70.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Overhead", meta = (ClampMin = 2))
	float OverheadBarHeight = 7.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Overhead", meta = (ClampMin = 6))
	int32 OverheadFontSize = 11;

	/** Character Panel bar size (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Look", meta = (ClampMin = 10))
	float PanelBarWidth = 120.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Look", meta = (ClampMin = 2))
	float PanelBarHeight = 12.0f;

	/** Extra width of the Character Panel text column for the "45%/100%" labels (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Look", meta = (ClampMin = 0))
	float PanelPercentWidth = 80.0f;

	/** Activity log panel (bottom-left): size (px). Shows the log of the shown nomad, newest line at the bottom. */
	UPROPERTY(EditAnywhere, Category = "HUD|Log", meta = (ClampMin = 100))
	float LogWidth = 600.0f;

	/** Log font size = FontSize + this (negative = smaller than the rest of the HUD). */
	UPROPERTY(EditAnywhere, Category = "HUD|Log")
	int32 LogFontOffset = -3;

	UPROPERTY(EditAnywhere, Category = "HUD|Log", meta = (ClampMin = 50))
	float LogHeight = 260.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Log")
	bool bLogStartsOpen = true;

	UPROPERTY(EditAnywhere, Category = "HUD|Cheats")
	bool bCheatsStartOpen = true;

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
	/** Portrait square: live 3D picture from the portrait studio, else the nomad's texture, else a plain colour square. */
	void RefreshPortrait(ANomadsUnit* Active);

	/** Every frame: one bars widget per nomad, moved to its screen position. Every refresh: contents + add/remove. */
	void UpdateOverheadPositions();
	void SyncOverheadWidgets();

	/** The nomad the HUD shows: the LAST one in the player's selection, or null. */
	ANomadsUnit* GetActiveUnit() const;

	UFUNCTION()
	void HandleNomadsButtonClicked();

	// Activity log (bottom-left)
	void BuildLogPanel(class UCanvasPanel* Canvas);
	void RefreshLog(ANomadsUnit* Active);
	UFUNCTION()
	void HandleLogToggleClicked();

	// Cheat panel (centre-left): applies to every selected nomad.
	void BuildCheatPanel(class UCanvasPanel* Canvas);
	class UButton* MakeCheatButton(class UVerticalBox* Column, const TCHAR* Caption);
	void SetStaminaForSelected(bool bFull);
	void SetStatusForSelected(ENomadsStatusEffect Effect, bool bFull);
	UFUNCTION() void HandleCheatToggleClicked();
	UFUNCTION() void HandleStaminaMin();
	UFUNCTION() void HandleStaminaMax();
	UFUNCTION() void HandleHungryMin();
	UFUNCTION() void HandleHungryMax();
	UFUNCTION() void HandleThirstyMin();
	UFUNCTION() void HandleThirstyMax();
	UFUNCTION() void HandleLabelsToggle();
	/** Hold still / Freeze status: toggle for all selected nomads (new value = opposite of the last selected nomad's). */
	void ToggleHeldForSelected();
	void ToggleFrozenForSelected();
	UFUNCTION() void HandleHoldToggle();
	UFUNCTION() void HandleFreezeToggle();

	void HandleRowClicked(ANomadsUnit* Unit);
	static void SetTextIfChanged(UTextBlock* Block, const FText& NewText);

	UPROPERTY()
	TArray<TObjectPtr<UNomadsListRowWidget>> Rows;

	TArray<TWeakObjectPtr<ANomadsUnit>> ListedUnits;

	/** Layer the overhead widgets live on (behind the panels). Null with a restyled Blueprint root = no overhead bars. */
	UPROPERTY()
	TObjectPtr<UCanvasPanel> OverheadLayer;

	/** Bars inside the Character Panel (code layout only). */
	UPROPERTY()
	TObjectPtr<UNomadsBarsWidget> PanelBars;

	UPROPERTY()
	TArray<TObjectPtr<UNomadsBarsWidget>> OverheadWidgets;

	// Activity log widgets (code layout only)
	UPROPERTY()
	TObjectPtr<UWidget> LogPanel;
	UPROPERTY()
	TObjectPtr<UScrollBox> LogScroll;
	UPROPERTY()
	TObjectPtr<UTextBlock> LogText;
	TWeakObjectPtr<ANomadsUnit> LoggedUnit;
	int32 LoggedVersion = -1;
	bool bLogOpen = true;
	bool bLogScrollPending = false;

	// Cheat widgets
	UPROPERTY()
	TObjectPtr<UWidget> CheatPanel;
	UPROPERTY()
	TObjectPtr<UTextBlock> LabelsToggleText;
	bool bCheatsOpen = true;
	bool bOverheadLabels = false; // overhead bar labels start OFF (cheat button turns them on)
	FString LastInfoSignature;
	bool bListOpen = true;
	float RefreshTimer = 0.0f;

	/** Hidden studio that renders the live portrait (spawned on first use, destroyed with the HUD). */
	TWeakObjectPtr<ANomadsPortraitStudio> PortraitStudio;
};
