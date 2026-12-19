#include "NomadsHUD.h"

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
