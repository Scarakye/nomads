#pragma once

#include "CoreMinimal.h"
#include "NomadsFlowWidgets.h"
#include "NomadsWorldMapWidget.generated.h"

class UButton;
class UNomadsIdButton;
class UTextBlock;
class UUniformGridPanel;

/**
 * T22: the "World map" button and its panel: the 3 x 3 maps (north up), neighbours can be clicked; while the tribe
 * leaves, "Packing 4/6" and Cancel. Reads the journey itself and hides outside one.
 */
UCLASS()
class NOMADS_V1_API UNomadsWorldMapWidget : public UNomadsFlowWidget
{
	GENERATED_BODY()

public:
	/** Open or close the panel (the button's click). */
	UFUNCTION(BlueprintCallable, Category = "World Map")
	void TogglePanel();

	/** Ask to move the tribe to this map (a cell's click): 0 = south-west, row by row eastwards. */
	UFUNCTION(BlueprintCallable, Category = "World Map")
	void ChooseCell(int32 CellIndex);

	/** Stop leaving (the Cancel button). */
	UFUNCTION(BlueprintCallable, Category = "World Map")
	void CancelTravel();

protected:
	virtual void BuildScreens(UCanvasPanel* Canvas) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Width and height of one map's cell (px). */
	UPROPERTY(EditAnywhere, Category = "World Map", meta = (ClampMin = 40))
	float CellSize = 110.0f;

	/** How long a refusal ("why not") stays on the panel. */
	UPROPERTY(EditAnywhere, Category = "World Map", meta = (ClampMin = 0, Units = "s"))
	float NoteSeconds = 4.0f;

private:
	void Refresh();

	UPROPERTY()
	TObjectPtr<UWidget> Root;          // button + panel: everything shown only during a journey
	UPROPERTY()
	TObjectPtr<UWidget> Panel;
	UPROPERTY()
	TObjectPtr<UUniformGridPanel> Grid;
	UPROPERTY()
	TArray<TObjectPtr<UNomadsIdButton>> Cells;
	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> CellTexts;
	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;
	UPROPERTY()
	TObjectPtr<UButton> CancelButton;

	float NoteTimeLeft = 0.0f;
	bool bPanelOpen = false;
};
