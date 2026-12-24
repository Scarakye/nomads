#include "World/NomadsWorldData.h"

#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "World/NomadsMapStatusArea.h"

UNomadsWorldData::UNomadsWorldData()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;
	StatusAreaClass = ANomadsMapStatusArea::StaticClass();
}
