#pragma once

#include "CoreMinimal.h"
#include "Status/NomadsStatusArea.h"
#include "NomadsMapStatusArea.generated.h"

/** A status area on a generated map: its effect and size come from the map's layout instead of the Details panel. */
UCLASS(Blueprintable)
class NOMADS_V1_API ANomadsMapStatusArea : public ANomadsStatusArea
{
	GENERATED_BODY()

public:
	/** Between SpawnActorDeferred and FinishSpawning. */
	void Setup(ENomadsStatusEffect NewEffect, const FVector2D& HalfSize);
};
