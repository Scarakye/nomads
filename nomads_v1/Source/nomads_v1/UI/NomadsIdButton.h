#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "NomadsIdButton.generated.h"

/**
 * A button that knows its number, for rows or grids of buttons built from a list (action cheats, world map cells):
 * one handler takes them all. UButton::OnClicked carries no argument, so the button relays it with its Id.
 */
UCLASS()
class NOMADS_V1_API UNomadsIdButton : public UButton
{
	GENERATED_BODY()

public:
	DECLARE_DELEGATE_OneParam(FOnIdClicked, int32);

	FOnIdClicked OnIdClicked;

	/** Call once, right after creating the button. */
	void Init(int32 InId);

	UFUNCTION(BlueprintPure, Category = "Button")
	int32 GetId() const { return Id; }

private:
	UFUNCTION()
	void HandleClicked();

	int32 Id = 0;
};
