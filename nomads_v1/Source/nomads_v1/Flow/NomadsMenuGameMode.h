#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NomadsMenuGameMode.generated.h"

class UNomadsMenuWidget;

/** The game mode of Lvl_Menu (T24): no pawn, no HUD, a mouse cursor and the main menu. Set in that level's World Settings. */
UCLASS()
class NOMADS_V1_API ANomadsMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANomadsMenuGameMode();

	UFUNCTION(BlueprintPure, Category = "Menu")
	UNomadsMenuWidget* GetMenuWidget() const { return MenuWidget; }

protected:
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	/** Empty = the plain C++ menu. A Blueprint child restyles it. */
	UPROPERTY(EditAnywhere, Category = "Menu")
	TSubclassOf<UNomadsMenuWidget> MenuWidgetClass;

private:
	UPROPERTY()
	TObjectPtr<UNomadsMenuWidget> MenuWidget;
};
