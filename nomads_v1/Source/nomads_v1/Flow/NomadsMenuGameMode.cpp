#include "NomadsMenuGameMode.h"
#include "UI/NomadsFlowWidgets.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"

ANomadsMenuGameMode::ANomadsMenuGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = nullptr;
}

void ANomadsMenuGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);

	if (!NewPlayer || !NewPlayer->IsLocalController() || MenuWidget)
	{
		return;
	}
	UClass* WidgetClass = MenuWidgetClass ? MenuWidgetClass.Get() : UNomadsMenuWidget::StaticClass();
	MenuWidget = CreateWidget<UNomadsMenuWidget>(NewPlayer, WidgetClass);
	if (MenuWidget)
	{
		MenuWidget->AddToViewport();
		NewPlayer->bShowMouseCursor = true;
		NewPlayer->SetInputMode(FInputModeUIOnly());
	}
}
