#include "NomadsHUD.h"
#include "NomadsHudWidget.h"
#include "NomadsRTSController.h"
#include "Campsite/NomadsCampsite.h"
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

	if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(this))
	{
		Camp->DrawZoneEdge(*this);
	}
	DrawBrush();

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

void ANomadsHUD::DrawBrush()
{
	const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayerController());
	FVector Centre;
	float Radius = 0.0f;
	bool bErase = false;
	if (!Controller || !Controller->GetBrush(Centre, Radius, bErase))
	{
		return;
	}
	// A circle on the ground, drawn as straight pieces on the screen.
	constexpr int32 Pieces = 48;
	const FLinearColor Color = bErase ? BrushEraseColor : BrushPaintColor;
	FVector Previous = Project(Centre + FVector(Radius, 0, 10));
	for (int32 i = 1; i <= Pieces; ++i)
	{
		const float Angle = i * UE_TWO_PI / Pieces;
		const FVector Next = Project(Centre + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 10));
		if (Previous.Z > 0 && Next.Z > 0) // both in front of the camera
		{
			DrawLine(Previous.X, Previous.Y, Next.X, Next.Y, Color, 3.0f);
		}
		Previous = Next;
	}
}

void ANomadsHUD::HandleEscapeKey()
{
	// Esc puts a Build tool away first; without one it opens the Esc panel.
	if (ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayerController());
		Controller && Controller->GetBuildTool() != ENomadsBuildTool::None)
	{
		Controller->StopBuildTool();
		return;
	}
	if (HudWidget)
	{
		HudWidget->ToggleEscapeMenu();
	}
}
