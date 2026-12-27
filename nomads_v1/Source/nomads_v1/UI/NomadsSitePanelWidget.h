#pragma once

#include "CoreMinimal.h"
#include "NomadsFlowWidgets.h"
#include "NomadsSitePanelWidget.generated.h"

class ANomadsSite;
class UTextBlock;
class UWidget;

/**
 * MS4 T12: the panel of the selected site, at the top right (where the Character Panel is; never both, because
 * selecting a site clears the nomads). Name, state, what is missing, progress, nomads with - and +, Remove.
 */
UCLASS()
class NOMADS_V1_API UNomadsSitePanelWidget : public UNomadsFlowWidget
{
	GENERATED_BODY()

protected:
	virtual void BuildScreens(UCanvasPanel* Canvas) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	ANomadsSite* GetSite() const;

	UFUNCTION() void HandleMinus();
	UFUNCTION() void HandlePlus();
	UFUNCTION() void HandleRemove();

	UPROPERTY() TObjectPtr<UWidget> Panel;
	UPROPERTY() TObjectPtr<UTextBlock> NameText;
	UPROPERTY() TObjectPtr<UTextBlock> StateText;
	UPROPERTY() TObjectPtr<UTextBlock> NomadsText;
};
