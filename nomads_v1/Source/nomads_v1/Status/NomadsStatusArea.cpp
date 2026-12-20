#include "NomadsStatusArea.h"
#include "NomadsStatusComponent.h"
#include "NomadsUnit.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ANomadsStatusArea::ANomadsStatusArea()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->InitBoxExtent(FVector(300.0f, 300.0f, 150.0f));
	// Only detects pawns (a nomad's capsule). Never blocks, never touches the NavMesh or the mouse-click trace.
	Box->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Box->SetGenerateOverlapEvents(true);
	Box->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	FloorSlab = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorSlab"));
	FloorSlab->SetupAttachment(Box);
	FloorSlab->SetStaticMesh(CubeMesh.Object);
	FloorSlab->SetMaterial(0, ShapeMaterial.Object);
	FloorSlab->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	FloorSlab->SetCanEverAffectNavigation(false);
	FloorSlab->SetCastShadow(false);

	NameLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameLabel"));
	NameLabel->SetupAttachment(Box);
	NameLabel->SetHorizontalAlignment(EHTA_Center);
	NameLabel->SetVerticalAlignment(EVRTA_TextBottom);
	NameLabel->SetWorldSize(60.0f);
	NameLabel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	NameLabel->SetCastShadow(false);
}

FLinearColor ANomadsStatusArea::GetDefaultEffectColor(ENomadsStatusEffect Effect)
{
	switch (Effect)
	{
	case ENomadsStatusEffect::Hungry:   return FLinearColor(0.8f, 0.55f, 0.2f);
	case ENomadsStatusEffect::Thirsty:  return FLinearColor(0.2f, 0.7f, 0.8f);
	case ENomadsStatusEffect::Cold:     return FLinearColor(0.7f, 0.9f, 1.0f);
	case ENomadsStatusEffect::Hot:      return FLinearColor(1.0f, 0.45f, 0.1f);
	case ENomadsStatusEffect::Wet:      return FLinearColor(0.15f, 0.3f, 0.9f);
	case ENomadsStatusEffect::Poisoned: return FLinearColor(0.45f, 0.85f, 0.15f);
	case ENomadsStatusEffect::Burned:   return FLinearColor(0.9f, 0.1f, 0.05f);
	case ENomadsStatusEffect::Insane:   return FLinearColor(0.7f, 0.2f, 0.85f);
	default:                            return FLinearColor::Gray;
	}
}

void ANomadsStatusArea::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyLook(); // runs in the Editor too, so resizing the box moves the slab and label
}

void ANomadsStatusArea::ApplyLook()
{
	const FLinearColor Tint = bColorByEffect ? GetDefaultEffectColor(Effect) : Color;
	const FVector Extent = Box->GetUnscaledBoxExtent();

	Box->ShapeColor = Tint.ToFColor(true);

	// Slab: as wide as the box, 4 cm thick, resting on the box floor. Engine cube is 100 cm.
	FloorSlab->SetVisibility(bShowFloorSlab);
	FloorSlab->SetRelativeLocation(FVector(0.0f, 0.0f, -Extent.Z + 2.0f));
	FloorSlab->SetRelativeScale3D(FVector(Extent.X * 2.0f / 100.0f, Extent.Y * 2.0f / 100.0f, 0.04f));
	if (UMaterialInstanceDynamic* MID = FloorSlab->CreateDynamicMaterialInstance(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Tint);
	}

	NameLabel->SetText(FText::FromString(UNomadsStatusComponent::GetEffectName(Effect) + TEXT(" area")));
	NameLabel->SetTextRenderColor(Tint.ToFColor(true));
	NameLabel->SetRelativeLocation(FVector(0.0f, 0.0f, Extent.Z + LabelOffset));
}

void ANomadsStatusArea::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &ANomadsStatusArea::HandleBeginOverlap);
	Box->OnComponentEndOverlap.AddDynamic(this, &ANomadsStatusArea::HandleEndOverlap);

	// Nomads already inside when play starts: the begin-overlap event may have fired before we listened.
	TArray<AActor*> Inside;
	Box->GetOverlappingActors(Inside, ANomadsUnit::StaticClass());
	for (AActor* Actor : Inside)
	{
		if (UNomadsStatusComponent* Status = Actor->FindComponentByClass<UNomadsStatusComponent>())
		{
			Status->NotifyAreaEntered(this);
		}
	}
}

void ANomadsStatusArea::HandleBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only the capsule counts (the unit has other components too).
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(OtherActor);
	if (Unit && OtherComp == Unit->GetCapsuleComponent())
	{
		if (UNomadsStatusComponent* Status = Unit->FindComponentByClass<UNomadsStatusComponent>())
		{
			Status->NotifyAreaEntered(this);
		}
	}
}

void ANomadsStatusArea::HandleEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(OtherActor);
	if (Unit && OtherComp == Unit->GetCapsuleComponent())
	{
		if (UNomadsStatusComponent* Status = Unit->FindComponentByClass<UNomadsStatusComponent>())
		{
			Status->NotifyAreaExited(this);
		}
	}
}
