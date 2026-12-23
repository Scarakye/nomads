#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NomadsListRowWidget.generated.h"

class ANomadsUnit;
class UButton;
class UTextBlock;

DECLARE_DELEGATE_OneParam(FNomadsListRowClicked, ANomadsUnit*);

/**
 * One row of the Nomads list: a button showing a nomad's name. Click = tells the list which nomad was picked.
 * Default look is built in code. To restyle: make a Blueprint child, add a Button named "RowButton" and a Text Block
 * named "NameText" in the designer (the code then skips its default look), and set it as RowWidgetClass on the HUD widget.
 */
UCLASS()
class NOMADS_V1_API UNomadsListRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetUnit(ANomadsUnit* InUnit);
	ANomadsUnit* GetUnit() const { return Unit.Get(); }

	/** Highlight colour on (the nomad shown in the info panel) or off. */
	void SetHighlighted(bool bHighlighted);

	/** Re-reads the name from the nomad (call when names may change). A dead nomad also reads "Dead", greyed. */
	void RefreshName();

	/** Fired when the button is clicked. */
	FNomadsListRowClicked OnRowClicked;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RowButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(EditAnywhere, Category = "Look")
	FLinearColor NormalColor = FLinearColor(0.15f, 0.15f, 0.18f, 1.0f);

	UPROPERTY(EditAnywhere, Category = "Look")
	FLinearColor HighlightColor = FLinearColor(0.1f, 0.5f, 0.2f, 1.0f);

	/** Text colour of a dead nomad's row. */
	UPROPERTY(EditAnywhere, Category = "Look")
	FLinearColor DeadTextColor = FLinearColor(0.35f, 0.35f, 0.35f, 1.0f);

	UPROPERTY(EditAnywhere, Category = "Look", meta = (ClampMin = 6))
	int32 FontSize = 14;

private:
	UFUNCTION()
	void HandleClicked();

	TWeakObjectPtr<ANomadsUnit> Unit;
	bool bIsHighlighted = false;
};
