#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NomadsHUD.generated.h"

/** Draws the drag-selection box. The RTS controller tells it where. */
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

private:
	bool bDrawBox = false;
	FVector2D BoxStart = FVector2D::ZeroVector;
	FVector2D BoxEnd = FVector2D::ZeroVector;
};
