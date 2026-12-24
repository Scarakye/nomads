#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NomadsSidePanelSource.generated.h"

/** One line of text for the left-edge panel. */
struct FNomadsPanelLine
{
	FString Text;
	FColor Color = FColor::White;
	/** Optional: the line as columns, lined up with the other column lines. Empty = plain Text. Set Text too (all columns joined). */
	TArray<FString> Columns;
};

UINTERFACE(MinimalAPI)
class UNomadsSidePanelSource : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implement this on an ActorComponent of a nomad to get a section in the left-edge panel
 * that ANomadsHUD draws for SELECTED nomads. The HUD needs no change: it asks every component on
 * each selected unit that implements this interface.
 *
 * Sections are stacked top to bottom by GetSidePanelOrder (low = higher up). Used so far:
 *   100  Knowledge (UNomadKnowledgeComponent)
 *   200  Genetics  (UNomadGeneticsComponent)
 * Since the UMG HUD (UI/NomadsHudWidget) the panel sits at the RIGHT edge and shows only the LAST selected nomad:
 * its name, then each section's title and lines.
 */
class NOMADS_V1_API INomadsSidePanelSource
{
	GENERATED_BODY()

public:
	/** Heading of the section, e.g. "Genetics". */
	virtual FText GetSidePanelTitle() const = 0;

	/** Where the section sits in the stack. Lower = higher up the screen. */
	virtual int32 GetSidePanelOrder() const = 0;

	/** Fill the lines for THIS nomad. Add nothing to skip the nomad in this section. */
	virtual void GetSidePanelLines(TArray<FNomadsPanelLine>& OutLines) const = 0;
};
