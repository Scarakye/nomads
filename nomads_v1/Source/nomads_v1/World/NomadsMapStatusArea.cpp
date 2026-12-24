#include "World/NomadsMapStatusArea.h"

#include "Components/BoxComponent.h"

void ANomadsMapStatusArea::Setup(ENomadsStatusEffect NewEffect, const FVector2D& HalfSize)
{
	Effect = NewEffect;
	Box->SetBoxExtent(FVector(HalfSize, Box->GetUnscaledBoxExtent().Z));
}
