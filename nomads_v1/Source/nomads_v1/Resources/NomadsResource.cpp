#include "NomadsResource.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ANomadsResource::ANomadsResource()
{
	PrimaryActorTick.bCanEverTick = true;

	// --- Placeholder: a squashed grey sphere (a "rock"). Swap the mesh in BP_NomadsResource or per instance. ---
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(SphereMesh.Object);
	Mesh->SetMaterial(0, ShapeMaterial.Object);
	Mesh->SetRelativeScale3D(FVector(1.6f, 1.6f, 1.0f));
	// BlockAll: blocks walking, blocks the Visibility channel (so the mouse can click it) and cuts the NavMesh.
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	InspectLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InspectLabel"));
	InspectLabel->SetupAttachment(Mesh);
	InspectLabel->SetUsingAbsoluteScale(true); // keep text size independent of the mesh scale
	InspectLabel->SetHorizontalAlignment(EHTA_Center);
	InspectLabel->SetVerticalAlignment(EVRTA_TextBottom);
	InspectLabel->SetWorldSize(28.0f);
	InspectLabel->SetTextRenderColor(FColor(255, 220, 120));
	InspectLabel->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	InspectLabel->SetCastShadow(false);
	InspectLabel->SetVisibility(false);

	// Final art (optional): visible only when DisplayMesh is set. Own scale, never blocks movement.
	DisplayVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DisplayVisual"));
	DisplayVisual->SetupAttachment(Mesh);
	DisplayVisual->SetUsingAbsoluteScale(true);
	DisplayVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DisplayVisual->SetCanEverAffectNavigation(false);
	DisplayVisual->SetVisibility(false);

	for (const ENomadsResourceType Type : TEnumRange<ENomadsResourceType>())
	{
		TypeColors.Add(Type, GetDefaultTypeColor(Type));
	}
}

FLinearColor ANomadsResource::GetDefaultTypeColor(ENomadsResourceType Type)
{
	switch (Type)
	{
	case ENomadsResourceType::Plants: return FLinearColor(0.15f, 0.55f, 0.15f);
	case ENomadsResourceType::Wood:   return FLinearColor(0.35f, 0.2f, 0.08f);
	case ENomadsResourceType::Water:  return FLinearColor(0.1f, 0.3f, 0.8f);
	case ENomadsResourceType::Rock:   return FLinearColor(0.35f, 0.35f, 0.38f);
	default:                          return FLinearColor::Gray;
	}
}

FString ANomadsResource::GetResourceTypeName(ENomadsResourceType Type)
{
	return UEnum::GetDisplayValueAsText(Type).ToString();
}

void ANomadsResource::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Runs when placed or edited, so the type colour, collision and label height show in the Editor too.
	ApplyCollisionMode();
	ApplyTypeColor();
	ApplyDisplayVisual();
	PlaceLabel();
}

void ANomadsResource::ApplyDisplayVisual()
{
	const bool bUse = DisplayMesh != nullptr;
	if (DisplayVisual->GetStaticMesh() != DisplayMesh)
	{
		DisplayVisual->SetStaticMesh(DisplayMesh);
	}
	DisplayVisual->SetVisibility(bUse);
	Mesh->SetVisibility(!(bUse && bHideBaseMesh));
	if (!bUse)
	{
		DisplayVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	if (bDisplayClickable)
	{
		// Mouse trace only: no walking into it, no NavMesh effect.
		DisplayVisual->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		DisplayVisual->SetCollisionResponseToAllChannels(ECR_Ignore);
		DisplayVisual->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
	else
	{
		DisplayVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Display meshes have their pivot at the bottom centre: put it on the placeholder's lowest point.
	// (Called at full size: construction and BeginPlay, before any shrinking.)
	const FBoxSphereBounds Bounds = Mesh->CalcBounds(Mesh->GetComponentTransform());
	const FVector Base(Bounds.Origin.X, Bounds.Origin.Y, Bounds.Origin.Z - Bounds.BoxExtent.Z);
	DisplayVisual->SetWorldLocation(Base + GetActorRotation().RotateVector(DisplayOffset));
	DisplayVisual->SetRelativeScale3D(DisplayScale); // absolute scale: not multiplied by the placeholder's
}

void ANomadsResource::PlaceLabel()
{
	const FBoxSphereBounds Bounds = Mesh->CalcBounds(Mesh->GetComponentTransform());
	float Top = Bounds.Origin.Z + Bounds.BoxExtent.Z;
	if (DisplayMesh)
	{
		// The label sits above the visible art (a tree's crown), not just the placeholder trunk.
		const FBoxSphereBounds Art = DisplayVisual->CalcBounds(DisplayVisual->GetComponentTransform());
		Top = FMath::Max(Top, Art.Origin.Z + Art.BoxExtent.Z);
	}
	InspectLabel->SetWorldLocation(FVector(Bounds.Origin.X, Bounds.Origin.Y, Top + LabelOffset));
}

void ANomadsResource::BeginPlay()
{
	Super::BeginPlay();
	// Remember the full size: shrinking is always worked out from this, so it never drifts.
	StartAmount = FMath::Max(1, Amount);
	FullScale = Mesh->GetRelativeScale3D();
	FullLocation = Mesh->GetRelativeLocation();
	ApplyTypeColor();
	ApplyDisplayVisual();
	UpdateLabel();
}

void ANomadsResource::UpdateDepletionLook()
{
	if (!bShrinkWhenDepleted || Amount <= 0)
	{
		return;
	}
	// Linear: full size at StartAmount, MinShrinkScale at 1 unit left. (Later: swap this line for size thresholds.)
	const float Left = FMath::Clamp((Amount - 1.0f) / FMath::Max(1, StartAmount - 1), 0.0f, 1.0f);
	const float Size = FMath::Lerp(MinShrinkScale, 1.0f, Left);

	// Only the chosen axes shrink: an axis set to 0 keeps its full size.
	const FVector Factor(
		FMath::Lerp(1.0f, Size, ShrinkAxes.X),
		FMath::Lerp(1.0f, Size, ShrinkAxes.Y),
		FMath::Lerp(1.0f, Size, ShrinkAxes.Z));
	const FVector NewScale = FullScale * Factor;

	// The display mesh shrinks the same way. Its pivot is at its base, so its bottom stays on the ground.
	if (DisplayMesh)
	{
		DisplayVisual->SetRelativeScale3D(DisplayScale * Factor);
	}

	// Keep the bottom where it was. Meshes scale around their pivot; a sphere's pivot is its middle, so a shrinking
	// rock would float. Move it down by how much its lowest point rose.
	float MeshBottom = 0.0f;
	if (const UStaticMesh* StaticMesh = Mesh->GetStaticMesh())
	{
		MeshBottom = StaticMesh->GetBounds().GetBox().Min.Z;
	}
	const FVector NewLocation = FullLocation + FVector(0.0f, 0.0f, MeshBottom * (FullScale.Z - NewScale.Z));

	Mesh->SetRelativeLocationAndRotation(NewLocation, Mesh->GetRelativeRotation());
	Mesh->SetRelativeScale3D(NewScale);
	PlaceLabel();
}

void ANomadsResource::ApplyCollisionMode()
{
	if (bBlocksMovement)
	{
		Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Mesh->SetCanEverAffectNavigation(true);
		// Treat the space under it as solid for the NavMesh: no walkable patches on top of rocks, trees or water.
		Mesh->bFillCollisionUnderneathForNavmesh = true;
	}
	else
	{
		// Walk-through: ignore everything except the Visibility channel the mouse-click trace uses.
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->bFillCollisionUnderneathForNavmesh = false;
	}
}

FVector ANomadsResource::GetClosestPointTo(const FVector& Point) const
{
	// Exact: ask the physics shape. Returns a negative distance if the mesh has no usable collision.
	// Measured at the height of the mesh's middle: its widest outline. From chest height the nearest point of a low, round
	// rock lies on its top, further in than its edge, so a nomad beside it seemed too far away (MS2 T2).
	const FVector AtMiddle(Point.X, Point.Y, Mesh->Bounds.Origin.Z);
	FVector Closest;
	if (Mesh->GetClosestPointOnCollision(AtMiddle, Closest) >= 0.0f)
	{
		return Closest;
	}
	// Fallback: the mesh's box, turned with the actor (works for rotated boxes too).
	const FTransform& Xform = Mesh->GetComponentTransform();
	const FBox LocalBox = Mesh->CalcBounds(FTransform::Identity).GetBox();
	return Xform.TransformPosition(LocalBox.GetClosestPointTo(Xform.InverseTransformPosition(Point)));
}

void ANomadsResource::ApplyTypeColor()
{
	if (!bColorByType)
	{
		return;
	}
	if (const FLinearColor* Color = TypeColors.Find(ResourceType))
	{
		if (UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), *Color);
		}
	}
}

void ANomadsResource::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Text render components are flat: turn the label to face the player's camera while it shows.
	if (bInspected)
	{
		if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector ToCamera = Camera->GetCameraLocation() - InspectLabel->GetComponentLocation();
			InspectLabel->SetWorldRotation(ToCamera.Rotation());
		}
	}
}

void ANomadsResource::UpdateLabel()
{
	FString Text = bWorkSite
		? WorkSiteName
		: FString::Printf(TEXT("%s\n%d left"), *GetResourceTypeName(ResourceType), Amount);
	// One line per status boost, e.g. "Poisoned +25% x2".
	for (const FNomadsStatusModifier& Mod : StatusModifiers)
	{
		Text += FString::Printf(TEXT("\n%s +%d%% chance, x%.1f time"), *UEnum::GetDisplayValueAsText(Mod.Effect).ToString(),
			FMath::RoundToInt(Mod.BonusChance * 100.0f), Mod.TimeMultiplier);
	}
	InspectLabel->SetText(FText::FromString(Text));
}

void ANomadsResource::SetInspected(bool bNewInspected)
{
	if (bInspected == bNewInspected)
	{
		return;
	}
	bInspected = bNewInspected;
	UpdateLabel();
	InspectLabel->SetVisibility(bInspected);
	OnInspectedChanged(bInspected);
}

float ANomadsResource::GetFootprintRadius() const
{
	const FBoxSphereBounds Bounds = Mesh->CalcBounds(Mesh->GetComponentTransform());
	return FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y);
}

float ANomadsResource::GetGroundZ() const
{
	return Mesh ? Mesh->Bounds.Origin.Z - Mesh->Bounds.BoxExtent.Z : GetActorLocation().Z;
}

int32 ANomadsResource::TakeUnits(int32 Count)
{
	const int32 Taken = FMath::Clamp(Count, 0, Amount);
	if (Taken == 0)
	{
		return 0;
	}
	Amount -= Taken;
	UpdateLabel();
	UpdateDepletionLook();
	OnAmountChanged(Amount);

	if (Amount <= 0)
	{
		OnDepleted();
		// Removing the actor also updates the NavMesh (runtime generation is Dynamic), so the gap becomes walkable.
		Destroy();
	}
	return Taken;
}

void ANomadsResource::SetAmountLeft(int32 NewAmount)
{
	Amount = FMath::Clamp(NewAmount, 0, FMath::Max(StartAmount, 1));
	if (Amount <= 0)
	{
		Destroy();
		return;
	}
	UpdateLabel();
	UpdateDepletionLook();
}
