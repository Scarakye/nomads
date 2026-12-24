#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NomadsFlowWidgets.generated.h"

class UButton;
class UCanvasPanel;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * Base of the screens around the game (main menu, black screen, game over, Esc panel, world map), in the HUD's look:
 * dark panels, gold titles. Built in code. Clicks on a shown panel stop there: the world never gets an order through it.
 */
UCLASS(Abstract)
class NOMADS_V1_API UNomadsFlowWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	/** Subclasses add their screens to Canvas here. */
	virtual void BuildScreens(UCanvasPanel* Canvas) {}

	/** A panel over the whole window with a centred column in it. Returns the column; OutScreen is what to show/hide. */
	UVerticalBox* AddFullScreen(UCanvasPanel* Canvas, const TCHAR* Name, const FLinearColor& Color, TObjectPtr<UWidget>& OutScreen);
	UTextBlock* MakeLine(const FString& Text, int32 Size, const FColor& Color) const;
	UTextBlock* AddLine(UVerticalBox* Column, const FString& Text, int32 Size, const FColor& Color);
	UButton* AddButton(UVerticalBox* Column, const TCHAR* Name, const FString& Caption);

	UPROPERTY(EditAnywhere, Category = "Look")
	FLinearColor PanelColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.85f);

	UPROPERTY(EditAnywhere, Category = "Look")
	FColor TitleColor = FColor(255, 210, 90);

	UPROPERTY(EditAnywhere, Category = "Look", meta = (ClampMin = 8))
	int32 TitleSize = 48;

	UPROPERTY(EditAnywhere, Category = "Look", meta = (ClampMin = 6))
	int32 TextSize = 18;
};

/** The main menu (T24): Start Journey, Quit. Shown by ANomadsMenuGameMode in Lvl_Menu. */
UCLASS()
class NOMADS_V1_API UNomadsMenuWidget : public UNomadsFlowWidget
{
	GENERATED_BODY()

public:
	/** Also for scripts: what the buttons do. */
	UFUNCTION(BlueprintCallable, Category = "Menu")
	void StartJourney();

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void Quit();

protected:
	virtual void BuildScreens(UCanvasPanel* Canvas) override;
};

/**
 * Over the HUD during a journey: the black screen while the map changes, the game over screen (T25) and the Esc panel.
 * It reads the journey every frame; nothing has to tell it.
 */
UCLASS()
class NOMADS_V1_API UNomadsJourneyWidget : public UNomadsFlowWidget
{
	GENERATED_BODY()

public:
	/** Esc: open or close Continue / Main menu / Quit. Only during a journey, not over the black or game over screen. */
	UFUNCTION(BlueprintCallable, Category = "Journey")
	void ToggleEscapeMenu();

	UFUNCTION(BlueprintPure, Category = "Journey")
	bool IsEscapeMenuOpen() const { return bEscapeOpen; }

protected:
	virtual void BuildScreens(UCanvasPanel* Canvas) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Seconds between the last death and the game over screen. */
	UPROPERTY(EditAnywhere, Category = "Journey", meta = (ClampMin = 0, Units = "s"))
	float GameOverDelaySeconds = 3.0f;

	/** A map change longer than this is written to the log. */
	UPROPERTY(EditAnywhere, Category = "Journey", meta = (ClampMin = 1, Units = "s"))
	float BlackScreenWarnSeconds = 30.0f;

	/** The game stands still while the Esc panel is open. */
	UPROPERTY(EditAnywhere, Category = "Journey")
	bool bPauseWhileEscapeMenu = true;

private:
	void SetEscapeOpen(bool bOpen);
	void ShowGameOver();
	void SetCameraLocked(bool bLocked) const;

	UFUNCTION()
	void HandleContinue();
	UFUNCTION()
	void HandleMainMenu();
	UFUNCTION()
	void HandleQuit();

	UPROPERTY()
	TObjectPtr<UWidget> BlackScreen;
	UPROPERTY()
	TObjectPtr<UWidget> GameOverScreen;
	UPROPERTY()
	TObjectPtr<UWidget> EscapeScreen;
	UPROPERTY()
	TObjectPtr<UTextBlock> SummaryText;

	uint8 LastPhase = 0;
	float OverSeconds = 0.0f;
	float ChangingSeconds = 0.0f;
	bool bChangeWarned = false;
	bool bEscapeOpen = false;
};
