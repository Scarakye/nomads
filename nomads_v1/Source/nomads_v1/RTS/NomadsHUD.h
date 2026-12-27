#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NomadsHUD.generated.h"

class UNomadsHudWidget;

/**
 * Draws the drag-selection box (the RTS controller tells it where) and creates the UMG HUD (UNomadsHudWidget:
 * Nomads list, right-edge info panel, bottom-right status widget; see UI/NomadsHudWidget.h).
 * The old Canvas-drawn left-edge panel was replaced by that widget; INomadsSidePanelSource still feeds the info panel.
 */
UCLASS()
class NOMADS_V1_API ANomadsHUD : public AHUD
{
	GENERATED_BODY()

public:
	void SetSelectionBox(const FVector2D& Start, const FVector2D& End, bool bVisible);

	UFUNCTION(BlueprintPure, Category = "HUD")
	UNomadsHudWidget* GetHudWidget() const { return HudWidget; }

protected:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

	/** Esc: passed on to the HUD widget. Bound here so the player controller needs no change. */
	void HandleEscapeKey();

	/** Widget created at BeginPlay. Empty = the plain C++ class (default look). Set a Blueprint child (WBP_NomadsHud) to restyle. */
	UPROPERTY(EditAnywhere, Category = "HUD")
	TSubclassOf<UNomadsHudWidget> HudWidgetClass;

	/** The ring of the paint / erase brush (MS4 T5). */
	UPROPERTY(EditAnywhere, Category = "Build")
	FLinearColor BrushPaintColor = FLinearColor(0.09f, 0.97f, 0.31f, 0.9f);

	UPROPERTY(EditAnywhere, Category = "Build")
	FLinearColor BrushEraseColor = FLinearColor(1.0f, 0.045f, 0.035f, 0.9f);

	UPROPERTY(EditAnywhere, Category = "Selection")
	FLinearColor BoxFillColor = FLinearColor(0.1f, 1.0f, 0.2f, 0.15f);

	UPROPERTY(EditAnywhere, Category = "Selection")
	FLinearColor BoxLineColor = FLinearColor(0.1f, 1.0f, 0.2f, 0.9f);

private:
	void DrawBrush();

	UPROPERTY()
	TObjectPtr<UNomadsHudWidget> HudWidget;

	bool bDrawBox = false;
	FVector2D BoxStart = FVector2D::ZeroVector;
	FVector2D BoxEnd = FVector2D::ZeroVector;
};
