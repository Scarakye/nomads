#pragma once

// Editor-only: the window lives in the Editor, never in a shipping game (Blutility/UnrealEd are Editor modules).
#if WITH_EDITOR

#include "CoreMinimal.h"
#include "EditorUtilityWidget.h"
#include "NomadGeneticsTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "NomadGenToolWidget.generated.h"

class UNomadGenSession;
class SBox;
class SNomadPreviewViewport;

/**
 * C++ base of the Nomad Generation Tool window (Editor Utility Widget).
 * The whole layout is built in code (RebuildWidget), like the HUD's default layout; the widget asset
 * /Game/Nomads/Tools/EUW_NomadGenTool is an empty child of this class. All logic is in UNomadGenSession.
 * How to open it and how Claude drives the same logic from Python: Notes/nomad-gen-tool.md.
 */
UCLASS()
class NOMADS_V1_API UNomadGenToolWidget : public UEditorUtilityWidget
{
	GENERATED_BODY()

public:
	/** The nomad being designed + config access. Strong pointer, not a UPROPERTY: UHT forbids UPROPERTY inside WITH_EDITOR. */
	TStrongObjectPtr<UNomadGenSession> Session;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	TSharedRef<SWidget> BuildSlotsPanel();
	TSharedRef<SWidget> BuildPoolPanel();
	TSharedRef<SWidget> BuildProbabilityPanel();

	/** Redraws slots + pool (after any change to the nomad). */
	void RefreshNomadPanels();
	void RefreshProbabilityPanel();
	void ShowMessage(const FString& Text, bool bError);

	TSharedPtr<SBox> SlotsBox;
	TSharedPtr<SBox> PoolBox;
	TSharedPtr<SBox> ProbabilityBox;
	TSharedPtr<SNomadPreviewViewport> PreviewViewport;

	/** Slot clicked in the list (-1 = none). */
	ENomadBodyPart SelectedPart = ENomadBodyPart::Head;
	int32 SelectedSlot = -1;

	FText MessageText;
	FLinearColor MessageColor = FLinearColor::White;
};

#endif // WITH_EDITOR
