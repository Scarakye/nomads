#include "Campsite/NomadsPaintedArea.h"

// Empty for now (first header build).

bool FNomadsPaintedArea::Paint(const FVector& Point, float Radius) { return false; }
bool FNomadsPaintedArea::Erase(const FVector& Point, float Radius) { return false; }
bool FNomadsPaintedArea::Contains(const FVector& Point) const { return false; }
void FNomadsPaintedArea::Clear() { Cells.Reset(); }
