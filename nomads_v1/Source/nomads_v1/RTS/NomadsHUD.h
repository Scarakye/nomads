#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NomadsHUD.generated.h"

/**
 * Draws the drag-selection box (the RTS controller tells it where) and the left-edge side panel.
 *
 * Side panel: for the SELECTED nomads only, stacked top to bottom in sections. A section is any component on a nomad
 * that implements INomadsSidePanelSource (SidePanel/NomadsSidePanelSource.h), ordered by its GetSidePanelOrder().
 * Selecting several nomads just lists each one under each section (capped by MaxNomadsListed).
 */
UCLASS()
class NOMADS_V1_API ANomadsHUD : public AHUD
{
	GENERATED_BODY()

public:
	void SetSelectionBox(const FVector2D& Start, const FVector2D& End, bool bVisible);

protected:
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, Category = "Selection")
	FLinearColor BoxFillColor = FLinearColor(0.1f, 1.0f, 0.2f, 0.15f);

	UPROPERTY(EditAnywhere, Category = "Selection")
	FLinearColor BoxLineColor = FLinearColor(0.1f, 1.0f, 0.2f, 0.9f);

	// --- Side panel (left edge) ---

	UPROPERTY(EditAnywhere, Category = "Side Panel")
	bool bShowSidePanel = true;

	/** Distance from the left and top edge of the screen (pixels). */
	UPROPERTY(EditAnywhere, Category = "Side Panel")
	FVector2D SidePanelMargin = FVector2D(16.0f, 100.0f);

	UPROPERTY(EditAnywhere, Category = "Side Panel", meta = (ClampMin = 0.5))
	float SidePanelTextScale = 1.0f;

	/** Most selected nomads listed per section; the rest show as "+N more". */
	UPROPERTY(EditAnywhere, Category = "Side Panel", meta = (ClampMin = 1))
	int32 MaxNomadsListed = 3;

	UPROPERTY(EditAnywhere, Category = "Side Panel")
	FLinearColor SidePanelBackground = FLinearColor(0.0f, 0.0f, 0.0f, 0.45f);

	UPROPERTY(EditAnywhere, Category = "Side Panel")
	FColor SidePanelTitleColor = FColor(255, 210, 90);

	UPROPERTY(EditAnywhere, Category = "Side Panel")
	FColor SidePanelNomadColor = FColor(140, 200, 255);

private:
	void DrawSidePanel();

	bool bDrawBox = false;
	FVector2D BoxStart = FVector2D::ZeroVector;
	FVector2D BoxEnd = FVector2D::ZeroVector;
};
