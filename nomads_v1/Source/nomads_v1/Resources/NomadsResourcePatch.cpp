#include "NomadsResourcePatch.h"
#include "NomadsResourcePile.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ANomadsResourcePatch::ANomadsResourcePatch()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// The root sits on the ground; the disc lies just above it.
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Disc = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disc"));
	Disc->SetupAttachment(Root);
	Disc->SetStaticMesh(CylinderMesh.Object);
	Disc->SetMaterial(0, ShapeMaterial.Object);
	Disc->SetCastShadow(false);
	// Walk-through: only the Visibility channel (mouse clicks) hits it; the NavMesh ignores it.
	Disc->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Disc->SetCollisionResponseToAllChannels(ECR_Ignore);
	Disc->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Disc->SetCanEverAffectNavigation(false);

	PreviewDiscMesh = CylinderMesh.Object;
	PlaceholderDiscMaterial = ShapeMaterial.Object;
	PreviewPileMesh = SphereMesh.Object;
	PileClass = ANomadsResourcePile::StaticClass();
}

const ANomadsResourcePile* ANomadsResourcePatch::GetPileDefaults() const
{
	// The pile Blueprint's default values (Max Diameter, Max Amount...), read without spawning a pile.
	return PileClass ? PileClass->GetDefaultObject<ANomadsResourcePile>() : GetDefault<ANomadsResourcePile>();
}

void ANomadsResourcePatch::RearrangeSlots()
{
	Modify(); // lets Ctrl+Z undo the button
	SpreadSlotsOnRing();
	// Called from the Details button: rebuild the look straight away.
#if WITH_EDITOR // RerunConstructionScripts() only exists in Editor builds (packaged Game target)
	RerunConstructionScripts();
#endif
}

void ANomadsResourcePatch::SpreadSlotsOnRing()
{
	const float PileDiameter = GetPileDefaults()->GetMaxDiameter();
	const int32 Count = FMath::Max(1, SlotCount);

	// Neighbours on a ring of radius R are 2 * R * sin(180deg / Count) apart. Solve for R so that gap is
	// one full pile width plus SlotGap. A single slot sits in the middle.
	const float RingRadius = Count == 1 ? 0.0f : (PileDiameter + SlotGap) / (2.0f * FMath::Sin(PI / Count));

	SlotOffsets.Reset(Count);
	for (int32 Slot = 0; Slot < Count; ++Slot)
	{
		const float Angle = 2.0f * PI * Slot / Count;
		SlotOffsets.Add(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f) * RingRadius);
	}
	Radius = FMath::Max(50.0f, RingRadius + PileDiameter * 0.5f + SlotGap);
}

void ANomadsResourcePatch::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// New patch or Slot Count changed: spread the slots. Otherwise keep the (possibly dragged) positions.
	if (SlotOffsets.Num() != SlotCount)
	{
		SpreadSlotsOnRing();
	}

	if (DiscDisplayMesh)
	{
		// Final art: scaled sideways so its radius matches Radius (height unchanged), own materials and vertex colours.
		Disc->SetStaticMesh(DiscDisplayMesh);
		Disc->SetMaterial(0, nullptr); // use the art's own material (the placeholder's override would hide its vertex colours)
		const FBoxSphereBounds ArtBounds = DiscDisplayMesh->GetBounds();
		const float ArtRadius = FMath::Max(1.0f, FMath::Max(ArtBounds.BoxExtent.X, ArtBounds.BoxExtent.Y));
		const float Side = Radius / ArtRadius;
		Disc->SetRelativeScale3D(FVector(Side, Side, 1.0f));
		Disc->SetRelativeLocation(FVector(0.0f, 0.0f, DiscDisplayHeight));
	}
	else
	{
		// Engine cylinder: 100 cm across and tall, pivot in the middle. Make a 2 cm thick disc of the patch's size.
		if (Disc->GetStaticMesh() != PreviewDiscMesh)
		{
			// Disc Display Mesh was cleared: back to the placeholder.
			Disc->SetStaticMesh(PreviewDiscMesh);
			Disc->SetMaterial(0, PlaceholderDiscMaterial);
		}
		Disc->SetRelativeScale3D(FVector(Radius * 2.0f / 100.0f, Radius * 2.0f / 100.0f, 0.02f));
		Disc->SetRelativeLocation(FVector(0.0f, 0.0f, 1.0f));
		if (UMaterialInstanceDynamic* MID = Disc->CreateDynamicMaterialInstance(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), DiscColor);
		}
	}

	BuildSlotPreviews();
}

void ANomadsResourcePatch::BuildSlotPreviews()
{
	for (UPrimitiveComponent* Old : SlotPreviews)
	{
		if (IsValid(Old))
		{
			Old->DestroyComponent();
		}
	}
	SlotPreviews.Reset();

	// Previews are Editor-only: never build them in a running game (including Play In Editor).
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld())
	{
		return;
	}

	const ANomadsResourcePile* PileDefaults = GetPileDefaults();
	const FVector FullScale = PileDefaults->GetMeshScaleFor(PileDefaults->GetMaxAmount());

	// Each preview part is created like a construction-script component, so the Editor cleans it up on rebuild.
	auto AddPart = [this](UPrimitiveComponent* Part, const FVector& Location)
	{
		Part->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Part->bIsEditorOnly = true;
		Part->SetHiddenInGame(true);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetupAttachment(Root);
		Part->SetRelativeLocation(Location);
		Part->RegisterComponent();
		SlotPreviews.Add(Part);
	};

	for (int32 Slot = 0; Slot < SlotOffsets.Num(); ++Slot)
	{
		const FVector Offset = SlotOffsets[Slot];

		UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		if (bPreviewFullPiles)
		{
			Shape->SetStaticMesh(PreviewPileMesh);
			Shape->SetRelativeScale3D(FullScale);
		}
		else
		{
			// Footprint: a thin disc as wide as a full pile, just above the patch disc.
			Shape->SetStaticMesh(PreviewDiscMesh);
			Shape->SetRelativeScale3D(FVector(FullScale.X, FullScale.Y, 0.02f));
		}
		AddPart(Shape, Offset + FVector(0.0f, 0.0f, bPreviewFullPiles ? 0.0f : 3.0f));
		if (UMaterialInstanceDynamic* MID = Shape->CreateDynamicMaterialInstance(0, Disc->GetMaterial(0)))
		{
			MID->SetVectorParameterValue(TEXT("Color"), SlotPreviewColor);
		}

		// Slot number, lying flat and readable from above.
		UTextRenderComponent* Number = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transient);
		Number->SetText(FText::AsNumber(Slot + 1));
		Number->SetHorizontalAlignment(EHTA_Center);
		Number->SetVerticalAlignment(EVRTA_TextCenter);
		Number->SetWorldSize(40.0f);
		Number->SetTextRenderColor(FColor::White);
		Number->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
		const float NumberHeight = bPreviewFullPiles ? FullScale.Z * 50.0f + 5.0f : 5.0f;
		AddPart(Number, Offset + FVector(0.0f, 0.0f, NumberHeight));
	}
}

void ANomadsResourcePatch::BeginPlay()
{
	Super::BeginPlay();
	SlotPiles.SetNum(SlotOffsets.Num());

	// Show any stock typed in before play as piles (re-deposit it through the normal slot rules).
	const TMap<ENomadsResourceType, int32> Starting = Stock;
	Stock.Reset();
	for (const TPair<ENomadsResourceType, int32>& Entry : Starting)
	{
		Deposit(Entry.Key, Entry.Value);
	}
}

FVector ANomadsResourcePatch::GetSlotLocation(int32 Slot) const
{
	return GetActorTransform().TransformPosition(SlotOffsets[Slot]);
}

bool ANomadsResourcePatch::CanAccept(ENomadsResourceType Type) const
{
	for (int32 Slot = 0; Slot < SlotOffsets.Num(); ++Slot)
	{
		const ANomadsResourcePile* Pile = SlotPiles.IsValidIndex(Slot) ? SlotPiles[Slot].Get() : nullptr;
		if (!IsValid(Pile) || (Pile->GetResourceType() == Type && !Pile->IsFull()))
		{
			return true; // a free slot, or a pile of this type with room
		}
	}
	return false;
}

int32 ANomadsResourcePatch::Deposit(ENomadsResourceType Type, int32 Count)
{
	if (Count <= 0 || !PileClass)
	{
		return 0;
	}
	SlotPiles.SetNum(SlotOffsets.Num());
	int32 Left = Count;

	// 1) Top up piles of this type that still have room, in slot order.
	for (ANomadsResourcePile* Pile : SlotPiles)
	{
		if (Left > 0 && IsValid(Pile) && Pile->GetResourceType() == Type && !Pile->IsFull())
		{
			const int32 Added = FMath::Min(Left, Pile->GetMaxAmount() - Pile->GetAmount());
			Pile->SetAmount(Pile->GetAmount() + Added);
			Left -= Added;
		}
	}

	// 2) Start new piles in the first free slots.
	for (int32 Slot = 0; Slot < SlotPiles.Num() && Left > 0; ++Slot)
	{
		if (IsValid(SlotPiles[Slot]))
		{
			continue;
		}
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ANomadsResourcePile* Pile = GetWorld()->SpawnActor<ANomadsResourcePile>(PileClass, GetSlotLocation(Slot), GetActorRotation(), Params);
		if (!Pile)
		{
			break;
		}
		const int32 Added = FMath::Min(Left, Pile->GetMaxAmount());
		Pile->SetContents(Type, Added);
		SlotPiles[Slot] = Pile;
		Left -= Added;
	}

	const int32 Accepted = Count - Left;
	if (Accepted > 0)
	{
		int32& Stored = Stock.FindOrAdd(Type);
		Stored += Accepted;
		OnStockChanged(Type, Stored);
	}
	return Accepted;
}

int32 ANomadsResourcePatch::Withdraw(ENomadsResourceType Type, int32 Count)
{
	if (Count <= 0)
	{
		return 0;
	}
	int32 Left = Count;

	// Empty the last slots first, so earlier piles stay put.
	for (int32 Slot = SlotPiles.Num() - 1; Slot >= 0 && Left > 0; --Slot)
	{
		ANomadsResourcePile* Pile = SlotPiles[Slot];
		if (!IsValid(Pile) || Pile->GetResourceType() != Type)
		{
			continue;
		}
		const int32 Taken = FMath::Min(Left, Pile->GetAmount());
		Left -= Taken;
		if (Taken >= Pile->GetAmount())
		{
			Pile->Destroy();
			SlotPiles[Slot] = nullptr; // slot is free again
		}
		else
		{
			Pile->SetAmount(Pile->GetAmount() - Taken);
		}
	}

	const int32 Withdrawn = Count - Left;
	if (Withdrawn > 0)
	{
		int32& Stored = Stock.FindOrAdd(Type);
		Stored = FMath::Max(0, Stored - Withdrawn);
		OnStockChanged(Type, Stored);
	}
	return Withdrawn;
}

FVector ANomadsResourcePatch::GetPileLocation(ENomadsResourceType Type) const
{
	for (int32 Slot = SlotPiles.Num() - 1; Slot >= 0; --Slot)
	{
		if (IsValid(SlotPiles[Slot]) && SlotPiles[Slot]->GetResourceType() == Type)
		{
			return SlotPiles[Slot]->GetActorLocation();
		}
	}
	return GetActorLocation();
}

int32 ANomadsResourcePatch::GetStoredAmount(ENomadsResourceType Type) const
{
	const int32* Stored = Stock.Find(Type);
	return Stored ? *Stored : 0;
}
