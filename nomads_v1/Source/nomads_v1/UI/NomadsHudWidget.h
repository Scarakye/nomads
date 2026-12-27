#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Status/NomadsStatusTypes.h"
#include "NomadsPortraitSettings.h"
#include "NomadsHudWidget.generated.h"

class ANomadsPortraitStudio;
class ANomadsResource;
class ANomadsTimeWeather;
class ANomadsUnit;
class UButton;
class UImage;
class UCanvasPanel;
class UGridPanel;
class UNomadsBarsWidget;
class UNomadsBuildMenuWidget;
class UNomadsSitePanelWidget;
class UNomadsJourneyWidget;
class UNomadsWorldMapWidget;
class UNomadsListRowWidget;
class UBorder;
class UScrollBox;
class USlider;
class UTextBlock;
class UVerticalBox;
class UWidget;

/** Range of one slider on the Time & Weather cheat panel: lowest value, highest value, and the step it snaps to. */
USTRUCT()
struct FNomadsPanelRange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) float Min = 0.0f;
	UPROPERTY(EditAnywhere) float Max = 1.0f;
	UPROPERTY(EditAnywhere) float Step = 0.01f;

	FNomadsPanelRange() {}
	FNomadsPanelRange(float InMin, float InMax, float InStep) : Min(InMin), Max(InMax), Step(InStep) {}
};

/**
 * The whole in-game HUD as one UMG widget (created by ANomadsHUD):
 *  - top-left "Nomads" button: toggles the Nomads list (left edge, scrolls; the dead greyed at the bottom). Click a name = select that
 *    nomad + camera glide to it (a dead one: glide only).
 *  - right edge (bottom): info panel for ONE nomad (the last one in the selection): its name, then every INomadsSidePanelSource
 *    section sorted by order (Knowledge 100, Genetics 200). Capped at MaxInfoLines.
 *  - top-right: Character Panel: portrait (live 3D, ANomadsPortraitStudio), name, current task, stamina + status effect bars, hauling/supply.
 *  - bottom-right: the info panel (grows upward).
 *  - floating above a nomad that is selected, hovered or in urgent need: name, task, stamina + effect bars (UNomadsBarsWidget).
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

	/** Camera glide to the body when a dead nomad's name is clicked in the list. */
	UPROPERTY(EditAnywhere, Category = "HUD", meta = (ClampMin = 0, Units = "s"))
	float DeadFocusSeconds = 0.5f;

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

	/** Overhead bars show only above nomads that are selected, under the cursor or in urgent need. On = above every nomad (cheat "All bars"). */
	UPROPERTY(EditAnywhere, Category = "HUD|Overhead")
	bool bAllOverheadBars = false;

	/** How close (px) the cursor must be to a nomad for its bars to show. The nearest one counts. */
	UPROPERTY(EditAnywhere, Category = "HUD|Overhead", meta = (ClampMin = 0))
	float OverheadHoverRadius = 30.0f;

	/** Overhead bars: height above the top of the capsule (cm), bar size (px), font size. */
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

	/** Cheat area (Cheats button, its panel and the time scale panel) visible at start. Default: shown in the Editor, hidden
	 *  in a packaged build. F12 shows/hides it at runtime (ANomadsRTSController::OnCheatsKey). Notes/build-manager.md. */
	UPROPERTY(EditAnywhere, Category = "HUD|Cheats")
	bool bCheatsStartOpen = (WITH_EDITOR != 0);

public:
	/** F12: show/hide the whole cheat area. */
	void ToggleCheatsVisible();

	/** Esc: the Continue / Main menu / Quit panel (journeys only). */
	UFUNCTION(BlueprintCallable, Category = "HUD")
	void ToggleEscapeMenu();

protected:

	/** Cheat slider "Camera speed": lowest, highest, snap step (x normal pan, zoom, turn and glide). */
	UPROPERTY(EditAnywhere, Category = "HUD|Cheats")
	FNomadsPanelRange CameraSpeedRange = FNomadsPanelRange(0.25f, 1.5f, 0.05f);

	/** How long the "not possible now" note under the action cheats stays. */
	UPROPERTY(EditAnywhere, Category = "HUD|Cheats", meta = (ClampMin = 0, Units = "s"))
	float ActionNoteSeconds = 2.5f;

	/** Time scale cheat panel (bottom, right of the activity log; cheats menu "Time scale panel"). Notes/timescale-cheat.md.
	 *  Speed bar with left/right arrows: the speed (x normal) each time the panel opens. The step nearest to it is used. 1 = normal. */
	UPROPERTY(EditAnywhere, Category = "HUD|Time Scale", meta = (ClampMin = "0.01"))
	float TimeScaleDefault = 1.0f;

	/** The speeds the arrows step through, slowest first (x normal). The arrows move one step. The engine caps game speed at 20 (World Settings -> Max Global Time Dilation). */
	UPROPERTY(EditAnywhere, Category = "HUD|Time Scale")
	TArray<float> TimeScaleSteps = { 0.25f, 0.5f, 1.0f, 1.5f, 2.0f, 4.0f, 8.0f, 16.0f };

	/** Panel position: X = gap to the right of the activity log, Y = height above the bottom edge margin (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Time Scale")
	FVector2D TimePanelOffset = FVector2D(16.0f, 0.0f);

	/** Half the smallest width of the speed button (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Time Scale", meta = (ClampMin = 24))
	float TimeBarCellWidth = 52.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Time Scale")
	bool bTimePanelStartsOpen = false;

	/** Time & weather cheat panel (top, right of the cheats menu; cheats menu "Time & weather panel"). Notes/weather-panel.md.
	 *  Every control applies the moment it changes. Position: X = gap to the right of the cheats menu, Y = extra gap below the top margin (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel")
	FVector2D WeatherPanelOffset = FVector2D(390.0f, 0.0f); // clear of the two cheat columns

	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel", meta = (ClampMin = 200))
	float WeatherPanelWidth = 440.0f;

	/** The panel scrolls when its content is taller than this (px). */
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel", meta = (ClampMin = 100))
	float WeatherPanelMaxHeight = 700.0f;

	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel")
	bool bWeatherPanelStartsOpen = false;

	/** Quick time buttons (hour of day, 0-24). */
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel", meta = (ClampMin = 0, ClampMax = 24))
	float DawnHour = 6.0f;
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel", meta = (ClampMin = 0, ClampMax = 24))
	float NoonHour = 12.0f;
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel", meta = (ClampMin = 0, ClampMax = 24))
	float DuskHour = 18.0f;
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel", meta = (ClampMin = 0, ClampMax = 24))
	float MidnightHour = 0.0f;

	/** Slider ranges (lowest, highest, snap step). Values outside a range on the actor still work; the slider just shows its end. */
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange HourRange = FNomadsPanelRange(0.0f, 24.0f, 0.05f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange DayLengthRange = FNomadsPanelRange(10.0f, 1800.0f, 10.0f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange ClockRateRange = FNomadsPanelRange(0.0f, 20.0f, 0.1f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange NightBrightnessRange = FNomadsPanelRange(-2.0f, 8.0f, 0.1f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange WeatherIntensityRange = FNomadsPanelRange(0.0f, 1.0f, 0.05f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange WindStrengthRange = FNomadsPanelRange(0.0f, 800.0f, 10.0f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange WindDirectionRange = FNomadsPanelRange(0.0f, 360.0f, 5.0f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange DryTimeRange = FNomadsPanelRange(1.0f, 120.0f, 1.0f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange MeltTimeRange = FNomadsPanelRange(1.0f, 180.0f, 1.0f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange CampfireRadiusRange = FNomadsPanelRange(0.0f, 3000.0f, 50.0f);
	UPROPERTY(EditAnywhere, Category = "HUD|Weather Panel|Ranges")
	FNomadsPanelRange CampfireIntensityRange = FNomadsPanelRange(0.0f, 10000.0f, 50.0f);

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
	void RefreshPortrait(ANomadsUnit* Active, const ANomadsResource* Resource);
	/** The selected resource or work site, only while no nomad is shown (else null). */
	const ANomadsResource* GetSelectedResource(const ANomadsUnit* Active) const;
	/** Character Panel text for a resource: type, amount left, knowledge gained by working it. */
	void RefreshResourceText(const ANomadsResource& Resource);

	/** Every frame: one bars widget per nomad, moved to its screen position. Every refresh: contents + add/remove. */
	void UpdateOverheadPositions();
	void SyncOverheadWidgets();

	/** The nomad the HUD shows: the LAST living one in the player's selection, or null. */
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
	void ApplyCheatsVisible();
	UFUNCTION() void HandleStaminaMin();
	UFUNCTION() void HandleStaminaMax();
	UFUNCTION() void HandleHungryMin();
	UFUNCTION() void HandleHungryMax();
	UFUNCTION() void HandleThirstyMin();
	UFUNCTION() void HandleThirstyMax();
	UFUNCTION() void HandleLabelsToggle();
	UFUNCTION() void HandleRevealToggle();
	UFUNCTION() void HandleMoonlightToggle();
	UFUNCTION() void HandleAllBarsToggle();
	/** Hold still / Freeze status: toggle for all selected nomads (new value = opposite of the last selected nomad's). */
	void ToggleHeldForSelected();
	void ToggleFrozenForSelected();
	UFUNCTION() void HandleHoldToggle();
	UFUNCTION() void HandleFreezeToggle();

	// Camera speed slider (cheat panel) and the second cheat column "Actions" (T6, applies to every selected nomad).
	void BuildCameraSpeedRow(class UVerticalBox* Column);
	void RefreshCameraSpeed();
	UFUNCTION() void HandleCameraSpeed(float Value);
	void BuildActionColumn(class UHorizontalBox* Columns);
	void HandleCheatAction(int32 ActionIndex);
	UPROPERTY()
	TObjectPtr<USlider> CameraSpeedSlider;
	UPROPERTY()
	TObjectPtr<UTextBlock> CameraSpeedText;
	UPROPERTY()
	TObjectPtr<UTextBlock> ActionNoteText;
	float ActionNoteTimeLeft = 0.0f;

	/** Info panel lines that come as columns (memories). */
	UPROPERTY()
	TObjectPtr<UGridPanel> InfoColumnsGrid;

	// Journey screens (black screen, game over, Esc panel) and the world map: each polls the journey itself.
	void CreateJourneyWidgets();
	UPROPERTY()
	TObjectPtr<UNomadsJourneyWidget> JourneyWidget;
	UPROPERTY()
	TObjectPtr<UNomadsWorldMapWidget> WorldMapWidget;

	// Time scale cheat panel (bottom, right of the activity log). Game speed = the world's time dilation (console "slomo").
	void BuildTimePanel(class UCanvasPanel* Canvas);
	/** Show/hide the panel. Opening starts at TimeScaleDefault; hiding returns the game to normal speed. Pause goes OFF. */
	void SetTimePanelOpen(bool bOpen);
	/** Sets the world's time dilation (panel off: 1; paused: 0.0001; else the spin bar's speed) and restyles Pause. */
	void ApplyTimeScale();
	/** bOn: the player controller and its camera pawn tick at real speed whatever the time scale. false = back to 1. */
	void KeepPlayerRealTime(bool bOn);
	/** Every refresh while the panel is open: session time text + KeepPlayerRealTime. */
	void RefreshTimePanel();
	UFUNCTION() void HandleTimePanelToggle();
	UFUNCTION() void HandlePauseToggle();
	/** Time bar arrows: one step slower / faster. */
	UFUNCTION() void HandleSpeedDown();
	UFUNCTION() void HandleSpeedUp();
	/** Moves the bar to a step (clamped), highlights it and, unless paused, applies it. */
	void SetSpeedIndex(int32 NewIndex);
	/** Writes the speed on its button (red while paused) and greys the arrow that has nowhere to go. */
	void StyleSpeedBar();
	/** Index of the step nearest to Speed (0 when there are no steps). */
	int32 NearestSpeedIndex(float Speed) const;

	// Tabs of the info panel (bottom-right). Code layout only.
	void SetInfoTab(int32 NewTab);
	UFUNCTION() void HandleTabMemories();
	UFUNCTION() void HandleTabKnowledge();
	UFUNCTION() void HandleTabPersonality();
	UFUNCTION() void HandleTabGenetics();
	UPROPERTY()
	TArray<TObjectPtr<UButton>> InfoTabButtons;
	UPROPERTY()
	TObjectPtr<UTextBlock> InfoNameText;
	int32 InfoTab = 1; // Knowledge; stays when another nomad is selected

	// Time & weather cheat panel (top, right of the cheats menu). Edits the level's ANomadsTimeWeather live.
	void BuildWeatherPanel(class UCanvasPanel* Canvas);
	void SetWeatherPanelOpen(bool bOpen);
	/** The level's time/weather actor (found once, then remembered). Null when the level has none. */
	ANomadsTimeWeather* GetTimeWeather();
	/** Every refresh while the panel is open: moves sliders/buttons to the actor's live values, shows "No time/weather" if missing. */
	void RefreshWeatherPanel();
	/** Slider number -> value on the actor, and back. Id is an index into WeatherSliders (see EWeatherSlider in the .cpp). */
	float ReadWeatherValue(int32 Id, const ANomadsTimeWeather& TW) const;
	void WriteWeatherValue(int32 Id, float Value);
	/** Called by every slider handler below: applies the new value, updates its label. */
	void OnWeatherSlider(int32 Id, float Value);
	void SetWeatherChoice(int32 WeatherIndex);
	void SetHourChoice(float Hour);
	UFUNCTION() void HandleWeatherPanelToggle();
	UFUNCTION() void HandleWPHour(float Value);
	UFUNCTION() void HandleWPDayLength(float Value);
	UFUNCTION() void HandleWPClockRate(float Value);
	UFUNCTION() void HandleWPNightEV(float Value);
	UFUNCTION() void HandleWPIntensity(float Value);
	UFUNCTION() void HandleWPWindStrength(float Value);
	UFUNCTION() void HandleWPWindDirection(float Value);
	UFUNCTION() void HandleWPDry(float Value);
	UFUNCTION() void HandleWPMelt(float Value);
	UFUNCTION() void HandleWPCampRadius(float Value);
	UFUNCTION() void HandleWPCampIntensity(float Value);
	UFUNCTION() void HandleWPDawn();
	UFUNCTION() void HandleWPNoon();
	UFUNCTION() void HandleWPDusk();
	UFUNCTION() void HandleWPMidnight();
	UFUNCTION() void HandleWPClear();
	UFUNCTION() void HandleWPRain();
	UFUNCTION() void HandleWPSnow();
	UFUNCTION() void HandleWPStorm();
	UFUNCTION() void HandleWPSand();
	UFUNCTION() void HandleWPHold();
	UFUNCTION() void HandleWPReduced();
	UFUNCTION() void HandleWPFunnel();
	UFUNCTION() void HandleWPReset();

	// Cheat: random morph for every selected nomad (a new random palette + marking each press).
	void RandomMorphForSelected();
	UFUNCTION() void HandleRandomMorph();

	void HandleRowClicked(ANomadsUnit* Unit);
	static void SetTextIfChanged(UTextBlock* Block, const FText& NewText);

	// MS4: the Build menu (bottom centre) and the selected site's panel (top right).
	UPROPERTY()
	TObjectPtr<UNomadsBuildMenuWidget> BuildMenuWidget;
	UPROPERTY()
	TObjectPtr<UNomadsSitePanelWidget> SitePanelWidget;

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
	UPROPERTY()
	TObjectPtr<UWidget> CheatColumnWidget; // Cheats button + panel (everything the F12 key hides)
	bool bCheatsVisible = true;
	bool bOverheadLabels = false; // overhead bar labels start OFF (cheat button turns them on)

	// Time scale widgets + state
	UPROPERTY()
	TObjectPtr<UWidget> TimePanel;
	UPROPERTY()
	TObjectPtr<UButton> TimePanelToggleButton;
	UPROPERTY()
	TObjectPtr<UButton> SpeedDownButton;
	UPROPERTY()
	TObjectPtr<UButton> SpeedUpButton;
	UPROPERTY()
	TObjectPtr<UTextBlock> ClockText; // in-game clock, as on the weather panel
	TArray<float> SpeedSteps;                // sanitised copy of TimeScaleSteps, built with the panel
	int32 SpeedIndex = 0;
	UPROPERTY()
	TObjectPtr<UButton> PauseButton;
	UPROPERTY()
	TObjectPtr<UTextBlock> SessionTimeText;
	bool bTimePanelOpen = false;
	bool bTimePaused = false;
	float SpeedValue = 1.0f; // the time bar's speed (kept while paused)

	// Time & weather panel widgets + state
	UPROPERTY()
	TObjectPtr<UWidget> WeatherPanel;
	UPROPERTY()
	TObjectPtr<UButton> WeatherPanelToggleButton;
	UPROPERTY()
	TObjectPtr<UWidget> WeatherContent;      // all the rows; hidden when the level has no time/weather actor
	UPROPERTY()
	TObjectPtr<UTextBlock> WeatherMissingText;
	UPROPERTY()
	TObjectPtr<UTextBlock> WeatherNowText;   // "Now: 13:30 - Rain 100%"
	UPROPERTY()
	TArray<TObjectPtr<USlider>> WeatherSliders;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> WeatherValueTexts;
	UPROPERTY()
	TArray<TObjectPtr<UButton>> WeatherButtons; // Clear, Rain, Snow, Storm, Sand (the active one is green)
	UPROPERTY()
	TObjectPtr<UButton> WPHoldButton;
	UPROPERTY()
	TObjectPtr<UButton> WPReducedButton;
	TWeakObjectPtr<ANomadsTimeWeather> WeatherActor;
	bool bWeatherPanelOpen = false;

	FString LastInfoSignature;
	bool bListOpen = true;
	float RefreshTimer = 0.0f;

	/** Hidden studio that renders the live portrait (spawned on first use, destroyed with the HUD). */
	TWeakObjectPtr<ANomadsPortraitStudio> PortraitStudio;
};
