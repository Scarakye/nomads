#include "NomadsHUD.h"
#include "NomadsRTSController.h"
#include "NomadsUnit.h"
#include "NomadsSidePanelSource.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"

void ANomadsHUD::SetSelectionBox(const FVector2D& Start, const FVector2D& End, bool bVisible)
{
	BoxStart = Start;
	BoxEnd = End;
	bDrawBox = bVisible;
}

void ANomadsHUD::DrawHUD()
{
	Super::DrawHUD();

	if (bShowSidePanel)
	{
		DrawSidePanel();
	}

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

void ANomadsHUD::DrawSidePanel()
{
	const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(GetOwningPlayerController());
	if (!Controller)
	{
		return;
	}
	const TArray<ANomadsUnit*> Selected = Controller->GetSelectedUnits();
	if (Selected.IsEmpty())
	{
		return;
	}

	// 1) Collect the sections: every component on a listed nomad that implements INomadsSidePanelSource.
	const int32 Listed = FMath::Min(Selected.Num(), MaxNomadsListed);
	struct FSource { const ANomadsUnit* Unit; const INomadsSidePanelSource* Source; };
	struct FSection { int32 Order; FText Title; TArray<FSource> Sources; };
	TArray<FSection> Sections;

	for (int32 Index = 0; Index < Listed; ++Index)
	{
		const ANomadsUnit* Unit = Selected[Index];
		TInlineComponentArray<UActorComponent*> Components(Unit);
		for (UActorComponent* Component : Components)
		{
			if (const INomadsSidePanelSource* Source = Cast<INomadsSidePanelSource>(Component))
			{
				FSection* Section = Sections.FindByPredicate([Source](const FSection& S) { return S.Order == Source->GetSidePanelOrder(); });
				if (!Section)
				{
					Section = &Sections.AddDefaulted_GetRef();
					Section->Order = Source->GetSidePanelOrder();
					Section->Title = Source->GetSidePanelTitle();
				}
				Section->Sources.Add({ Unit, Source });
			}
		}
	}
	Sections.Sort([](const FSection& A, const FSection& B) { return A.Order < B.Order; });

	// 2) Turn them into text lines.
	struct FDrawLine { FString Text; FColor Color; };
	TArray<FDrawLine> Lines;
	for (const FSection& Section : Sections)
	{
		if (!Lines.IsEmpty())
		{
			Lines.Add({ FString(), FColor::White }); // gap between sections
		}
		Lines.Add({ FString::Printf(TEXT("== %s =="), *Section.Title.ToString()), SidePanelTitleColor });
		for (const FSource& Entry : Section.Sources)
		{
			TArray<FNomadsPanelLine> UnitLines;
			Entry.Source->GetSidePanelLines(UnitLines);
			if (UnitLines.IsEmpty())
			{
				continue;
			}
			Lines.Add({ Entry.Unit->GetActorNameOrLabel(), SidePanelNomadColor });
			for (const FNomadsPanelLine& Line : UnitLines)
			{
				Lines.Add({ TEXT("  ") + Line.Text, Line.Color });
			}
		}
		if (Selected.Num() > Listed)
		{
			Lines.Add({ FString::Printf(TEXT("+%d more selected"), Selected.Num() - Listed), FColor(160, 160, 160) });
		}
	}
	if (Lines.IsEmpty())
	{
		return;
	}

	// 3) Draw: dark box sized to the text, then the lines. Everything flows downwards so the sections never overlap.
	UFont* Font = GEngine->GetSmallFont();
	float LineHeight = 0.0f;
	float MaxWidth = 0.0f;
	for (const FDrawLine& Line : Lines)
	{
		float W = 0.0f, H = 0.0f;
		GetTextSize(Line.Text.IsEmpty() ? TEXT(" ") : Line.Text, W, H, Font, SidePanelTextScale);
		LineHeight = FMath::Max(LineHeight, H);
		MaxWidth = FMath::Max(MaxWidth, W);
	}
	const float Pad = 6.0f;
	DrawRect(SidePanelBackground, SidePanelMargin.X - Pad, SidePanelMargin.Y - Pad, MaxWidth + Pad * 2.0f, LineHeight * Lines.Num() + Pad * 2.0f);

	float Y = SidePanelMargin.Y;
	for (const FDrawLine& Line : Lines)
	{
		if (!Line.Text.IsEmpty())
		{
			DrawText(Line.Text, FLinearColor(Line.Color), SidePanelMargin.X, Y, Font, SidePanelTextScale);
		}
		Y += LineHeight;
	}
}
