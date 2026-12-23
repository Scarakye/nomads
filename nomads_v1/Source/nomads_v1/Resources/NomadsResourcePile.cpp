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

	WaterSurface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WaterSurface"));
	WaterSurface->SetupAttachment(Mesh);
	WaterSurface->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	WaterSurface->SetCanEverAffectNavigation(false);
	WaterSurface->SetVisibility(false);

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
	// Solid art matches the 100 cm diameter and 50 cm visible height of the original sphere.
	return FVector(Diameter / 100.0f, Diameter / 100.0f, Diameter * HeightRatio * 2.0f / 100.0f);
}

void ANomadsResourcePile::UpdateLook()
{
	UStaticMesh* Art = PileMeshes.FindRef(ResourceType).Get();
	const bool bWater = ResourceType == ENomadsResourceType::Water;
	if (bWater && !WaterSurfaceMesh)
	{
		Art = nullptr;
	}

	if (Art)
	{
		Mesh->SetStaticMesh(Art);
		Mesh->SetMaterial(0, nullptr); // Reveal the mesh's own vertex colours.
	}
	else
	{
		// SetContents can switch from an authored type back to one using the original look.
		const UStaticMeshComponent* Original = CastChecked<UStaticMeshComponent>(Mesh->GetArchetype());
		if (Mesh->GetStaticMesh() != Original->GetStaticMesh())
		{
			Mesh->SetStaticMesh(Original->GetStaticMesh());
			Mesh->SetMaterial(0, Original->GetMaterial(0));
		}
	}

	FVector Scale = GetMeshScaleFor(Amount);
	float VisibleHeight = Scale.Z * 50.0f;
	const bool bBarrel = bWater && Art;
	WaterSurface->SetVisibility(bBarrel && Amount > 0);
	if (bBarrel)
	{
		// Keep the barrel fixed within its slot. Only the child surface moves.
		Scale = FVector(FMath::Min(1.0f, MaxDiameter / 120.0f));
		VisibleHeight = Scale.Z * 100.0f;
		const int32 Capacity = FMath::Max(1, AmountForMaxSize);
		const int32 Bands = FMath::Clamp(WaterBandCount, 1, Capacity);
		// Round up in whole units, so a partial first band is always visible.
		const int64 Units = FMath::Min(Amount, Capacity);
		const int32 Band = static_cast<int32>((Units * Bands + Capacity - 1) / Capacity);
		// Between the barrel floor and lip, in its own centimetres.
		const float Height = 9.0f + 85.0f * Band / Bands;
		WaterSurface->SetStaticMesh(WaterSurfaceMesh);
		WaterSurface->SetRelativeLocation(FVector(0.0f, 0.0f, Height));
	}
	Mesh->SetRelativeScale3D(Scale);
	Label->SetRelativeLocation(FVector(0.0f, 0.0f, VisibleHeight + LabelOffset));
	Label->SetText(FText::FromString(FString::Printf(TEXT("%s: %d"), *ANomadsResource::GetResourceTypeName(ResourceType), Amount)));

	if (!Art && bColorByType)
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
