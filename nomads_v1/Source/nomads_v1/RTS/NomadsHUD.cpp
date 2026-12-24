#include "NomadsHUD.h"
#include "NomadsHudWidget.h"
#include "Blueprint/UserWidget.h"
#include "Components/InputComponent.h"

void ANomadsHUD::BeginPlay()
{
	Super::BeginPlay();

	// Only the local player's HUD gets the widget.
	if (APlayerController* Controller = GetOwningPlayerController())
	{
		UClass* WidgetClass = HudWidgetClass ? HudWidgetClass.Get() : UNomadsHudWidget::StaticClass();
		HudWidget = CreateWidget<UNomadsHudWidget>(Controller, WidgetClass);
		if (HudWidget)
		{
			HudWidget->AddToViewport();
		}

		// Esc (in the Editor Esc stops Play, so it only reaches the game in a build or with -game).
		EnableInput(Controller);
		if (InputComponent)
		{
			InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ANomadsHUD::HandleEscapeKey).bExecuteWhenPaused = true;
		}
	}
}

void ANomadsHUD::SetSelectionBox(const FVector2D& Start, const FVector2D& End, bool bVisible)
{
	BoxStart = Start;
	BoxEnd = End;
	bDrawBox = bVisible;
}

void ANomadsHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!bDrawBox)
	{
		return;
	}

	const FVector2D Min(FMath::Min(BoxStart.X, BoxEnd.X), FMath::Min(BoxStart.Y, BoxEnd.Y));
	const FVector2D Max(FMath::Max(BoxStart.X, BoxEnd.X), FMath::Max(BoxStart.Y, BoxEnd.Y));

	DrawRect(BoxFillColor, Min.X, Min.Y, Max.X - Min.X, Max.Y - Min.Y);
	DrawLine(Min.X, Min.Y, Max.X, Min.Y, BoxLineColor);
	DrawLine(Max.X, Min.Y, Max.X, Max.Y, BoxLineColor);
	DrawLine(Max.X, Max.Y, Min.X, Max.Y, BoxLineColor);
	DrawLine(Min.X, Max.Y, Min.X, Min.Y, BoxLineColor);
}

void ANomadsHUD::HandleEscapeKey()
{
	if (HudWidget)
	{
		HudWidget->ToggleEscapeMenu();
	}
}
