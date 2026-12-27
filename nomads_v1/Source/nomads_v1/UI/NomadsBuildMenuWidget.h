#pragma once

#include "CoreMinimal.h"
#include "NomadsFlowWidgets.h"
#include "NomadsBuildMenuWidget.generated.h"

class UButton;
class UTexture2D;
class UVerticalBox;
class UWidget;

/**
 * MS4 T1: the "Build" button at the bottom centre and the options that unroll above it: Campfire, Stockpile,
 * Campsite zone (with Paint / Erase while painting). It only shows the controller's state and passes clicks on.
 */
UCLASS()
class NOMADS_V1_API UNomadsBuildMenuWidget : public UNomadsFlowWidget
{
	GENERATED_BODY()

public:
	UNomadsBuildMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void BuildScreens(UCanvasPanel* Canvas) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// --- Look: white icons on a transparent background (Codex, T11). Empty = the text only. ---

	UPROPERTY(EditAnywhere, Category = "Look") TObjectPtr<UTexture2D> BuildIcon;
	UPROPERTY(EditAnywhere, Category = "Look") TObjectPtr<UTexture2D> CampfireIcon;
	UPROPERTY(EditAnywhere, Category = "Look") TObjectPtr<UTexture2D> StockpileIcon;
	UPROPERTY(EditAnywhere, Category = "Look") TObjectPtr<UTexture2D> ZoneIcon;
	UPROPERTY(EditAnywhere, Category = "Look") TObjectPtr<UTexture2D> EraseIcon;

	UPROPERTY(EditAnywhere, Category = "Look", meta = (ClampMin = 8))
	float IconSize = 32.0f;

private:
	/** A button with an icon (if there is one) left of its text. */
	UButton* AddIconButton(UVerticalBox* Column, const TCHAR* Name, const TCHAR* Caption, UTexture2D* Icon);

	UFUNCTION() void HandleBuild();
	UFUNCTION() void HandleCampfire();
	UFUNCTION() void HandleStockpile();
	UFUNCTION() void HandleZone();
	UFUNCTION() void HandlePaint();
	UFUNCTION() void HandleErase();

	UPROPERTY() TObjectPtr<UButton> BuildButton;
	UPROPERTY() TObjectPtr<UButton> CampfireButton;
	UPROPERTY() TObjectPtr<UButton> StockpileButton;
	UPROPERTY() TObjectPtr<UButton> ZoneButton;
	UPROPERTY() TObjectPtr<UButton> PaintButton;
	UPROPERTY() TObjectPtr<UButton> EraseButton;
	UPROPERTY() TObjectPtr<UWidget> Options;
	UPROPERTY() TObjectPtr<UWidget> BrushOptions;
};
