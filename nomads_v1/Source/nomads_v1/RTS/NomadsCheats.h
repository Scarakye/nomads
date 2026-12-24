#pragma once

#include "CoreMinimal.h"
#include "NomadsCheats.generated.h"

/**
 * The cheat buttons for a selected nomad (MS3 T6). Run one with ANomadsUnit::DoCheat: false = not possible now.
 * The display names are the button texts.
 */
UENUM(BlueprintType)
enum class ENomadsCheat : uint8
{
	Kill       UMETA(DisplayName = "Kill"),
	Collapse   UMETA(DisplayName = "Collapse"),
	Exhausted  UMETA(DisplayName = "Exhausted"),
	Tired      UMETA(DisplayName = "Tired"),
	Bored      UMETA(DisplayName = "Bored"),
	Eat        UMETA(DisplayName = "Eat"),
	Drink      UMETA(DisplayName = "Drink"),
	Call       UMETA(DisplayName = "Call"),
	Help       UMETA(DisplayName = "Help"),
	Give       UMETA(DisplayName = "Give"),
	Take       UMETA(DisplayName = "Take"),
	DropOff    UMETA(DisplayName = "Drop off"),
	Rest       UMETA(DisplayName = "Rest"),
	WalkLoaded UMETA(DisplayName = "Walk loaded"),
	WalkTired  UMETA(DisplayName = "Walk tired"),
	GetUp      UMETA(DisplayName = "Get up")
};
