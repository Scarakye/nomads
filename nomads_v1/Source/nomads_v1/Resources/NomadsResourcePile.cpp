#include "NomadsResourcePile.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ANomadsResourcePile::ANomadsResourcePile()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// The root sits on the ground; the sphere's centre is at the root, so only its top half shows.
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetStaticMesh(SphereMesh.Object);
	Mesh->SetMaterial(0, ShapeMaterial.Object);
	// Walk-through: only the Visibility channel (mouse clicks) hits it; the NavMesh ignores it.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh->SetCanEverAffectNavigation(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Root);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextBottom);
	Label->SetWorldSize(26.0f);
	Label->SetTextRenderColor(FColor(255, 220, 120));
	Label->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Label->SetCastShadow(false);
}

void ANomadsResourcePile::BeginPlay()
{
	Super::BeginPlay();
	UpdateLook();
}

void ANomadsResourcePile::SetContents(ENomadsResourceType NewType, int32 NewAmount)
{
	ResourceType = NewType;
	SetAmount(NewAmount);
}

void ANomadsResourcePile::SetAmount(int32 NewAmount)
{
	Amount = FMath::Max(0, NewAmount);
	UpdateLook();
	OnAmountChanged(Amount);
}

FVector ANomadsResourcePile::GetMeshScaleFor(int32 Count) const
{
	// Grow from MinDiameter (1 unit) to MaxDiameter (Max Amount units).
	const float Alpha = FMath::Clamp((Count - 1.0f) / FMath::Max(1, AmountForMaxSize - 1), 0.0f, 1.0f);
	const float Diameter = FMath::Lerp(MinDiameter, MaxDiameter, Alpha);
	// Engine sphere is 100 cm across. Z scale is doubled because only the top half is above ground.
	return FVector(Diameter / 100.0f, Diameter / 100.0f, Diameter * HeightRatio * 2.0f / 100.0f);
}

void ANomadsResourcePile::UpdateLook()
{
	const FVector Scale = GetMeshScaleFor(Amount);
	const float VisibleHeight = Scale.Z * 50.0f;
	Mesh->SetRelativeScale3D(Scale);
	Label->SetRelativeLocation(FVector(0.0f, 0.0f, VisibleHeight + LabelOffset));
	Label->SetText(FText::FromString(FString::Printf(TEXT("%s: %d"), *ANomadsResource::GetResourceTypeName(ResourceType), Amount)));

	if (bColorByType)
	{
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
		if (!MID)
		{
			MID = Mesh->CreateDynamicMaterialInstance(0);
		}
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), ANomadsResource::GetDefaultTypeColor(ResourceType));
		}
	}
}

void ANomadsResourcePile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Text render components are flat: turn the label to face the player's camera.
	if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		Label->SetWorldRotation((Camera->GetCameraLocation() - Label->GetComponentLocation()).Rotation());
	}
}
