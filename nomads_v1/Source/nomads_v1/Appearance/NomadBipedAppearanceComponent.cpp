#include "NomadBipedAppearanceComponent.h"
#include "nomads_v1.h"
#include "NomadBipedLookup.h"
#include "NomadGeneticsComponent.h"
#include "RTS/NomadsUnit.h"
#include "RTS/NomadsRTSController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"

namespace
{
	/** nomads.Morph.Set <Palette|Original> [Marking]: explicit morph choice for the pilot (no random roll). */
	void SetMorphFromConsole(const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 1)
		{
			UE_LOG(LogNomads, Display, TEXT("Usage: nomads.Morph.Set <Palette|Original> [Marking]  (selected nomads, or all nomads when none are selected)"));
			return;
		}
		const FName Palette = Args[0].Equals(TEXT("Original"), ESearchCase::IgnoreCase) ? NAME_None : FName(*Args[0]);
		const FName Marking = Args.Num() > 1 ? FName(*Args[1]) : NAME_None;

		TArray<ANomadsUnit*> Units;
		if (const ANomadsRTSController* Controller = Cast<ANomadsRTSController>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			Units = Controller->GetSelectedUnits();
		}
		if (Units.Num() == 0)
		{
			for (TActorIterator<ANomadsUnit> It(World); It; ++It)
			{
				Units.Add(*It);
			}
		}
		int32 Count = 0;
		for (ANomadsUnit* Unit : Units)
		{
			if (UNomadBipedAppearanceComponent* Look = Unit ? Unit->GetAppearance() : nullptr)
			{
				Look->SetMorph(Palette, Marking);
				++Count;
			}
		}
		UE_LOG(LogNomads, Display, TEXT("Morph: %s / %s set on %d nomads"), *Palette.ToString(), *Marking.ToString(), Count);
	}

	FAutoConsoleCommandWithWorldAndArgs GMorphSetCommand(
		TEXT("nomads.Morph.Set"),
		TEXT("nomads.Morph.Set <Palette|Original> [Marking]: one palette + marking for the selected nomads (all nomads when none are selected)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SetMorphFromConsole));
}

UNomadBipedAppearanceComponent::UNomadBipedAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UNomadBipedAppearanceComponent::BeginPlay()
{
	Super::BeginPlay();

	ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	if (!Unit || !Lookup)
	{
		return; // no lookup assigned: the unit keeps its placeholder look
	}

	UCapsuleComponent* Capsule = Unit->GetCapsuleComponent();
	// The meshes' feet sit at the bottom of the capsule.
	const FTransform ToFeet(FVector(0.0f, 0.0f, -Capsule->GetUnscaledCapsuleHalfHeight()));
	Rig.Build(Unit, Lookup, ToFeet, [Capsule, Unit](USkeletalMeshComponent* Comp, const FTransform& Relative)
	{
		Comp->SetupAttachment(Capsule);
		Comp->SetRelativeTransform(Relative);
		Comp->RegisterComponent();
		Unit->AddInstanceComponent(Comp);
	});
	Unit->SetPlaceholderBodyVisible(false);

	// Both ways in: genes rolled later, and genes that already exist (this component may begin play after Genetics).
	if (UNomadGeneticsComponent* Genetics = Unit->GetGenetics())
	{
		Genetics->OnGenesGenerated.AddDynamic(this, &UNomadBipedAppearanceComponent::HandleGenesGenerated);
	}
	RefreshAppearance();
}

void UNomadBipedAppearanceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner()))
	{
		if (UNomadGeneticsComponent* Genetics = Unit->GetGenetics())
		{
			Genetics->OnGenesGenerated.RemoveDynamic(this, &UNomadBipedAppearanceComponent::HandleGenesGenerated);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UNomadBipedAppearanceComponent::HandleGenesGenerated()
{
	RefreshAppearance();
}

void UNomadBipedAppearanceComponent::RefreshAppearance()
{
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	const UNomadGeneticsComponent* Genetics = Unit ? Unit->GetGenetics() : nullptr;
	if (!Rig.IsBuilt() || !Genetics)
	{
		return;
	}

	TArray<FString> Missing;
	Rig.Apply(Genetics->GetGenes(), Missing, Morph);

	// Name every missing mesh by part + trait, once per combination (50 units would otherwise repeat the same line).
	static TSet<FString> Reported;
	for (const FString& Entry : Missing)
	{
		bool bAlready = false;
		Reported.Add(Entry, &bAlready);
		if (!bAlready)
		{
			UE_LOG(LogNomads, Warning, TEXT("Biped: no mesh in the lookup for %s"), *Entry);
		}
	}
}

void UNomadBipedAppearanceComponent::SetMorph(FName PaletteId, FName MarkingId)
{
	Morph.PaletteId = PaletteId;
	Morph.MarkingId = MarkingId;
	Morph.Version = 1;
	RefreshAppearance(); // same genes, so only the coat (and painted copies) change
}

void UNomadBipedAppearanceComponent::RandomiseMorph()
{
	FRandomStream Stream;
	Stream.GenerateNewSeed();
	RandomiseMorphFromStream(Stream);
}

void UNomadBipedAppearanceComponent::RandomiseMorphSeeded(int32 Seed)
{
	FRandomStream Stream(static_cast<int32>(static_cast<uint32>(Seed) ^ NomadMorph::SeedDomain));
	RandomiseMorphFromStream(Stream);
}

void UNomadBipedAppearanceComponent::RandomiseMorphFromStream(FRandomStream& Stream)
{
	const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
	const UNomadGeneticsComponent* Genetics = Unit ? Unit->GetGenetics() : nullptr;
	if (!Lookup || !Genetics)
	{
		return; // no biped body on this unit: nothing to colour
	}
	const FNomadMorphAppearance Rolled = NomadMorph::Roll(Genetics->GetGenes(), Lookup, Genetics->GetConfig(), Stream);
	SetMorph(Rolled.PaletteId, Rolled.MarkingId); // redraws; the portrait notices the new record by its fingerprint
}

void UNomadBipedAppearanceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Rig.IsBuilt() && GetOwner())
	{
		// Movement supplies all travel; the animation only plays at a rate matching it (no root motion).
		// Resting still: the unit's rest animation plays once and holds its last frame (none set = stays standing).
		const ANomadsUnit* Unit = Cast<ANomadsUnit>(GetOwner());
		// Collapsed or dead: the collapse pose, played the same way (once, held).
		UAnimSequence* RestAnim = nullptr;
		if (Unit && Unit->IsDown())
		{
			RestAnim = Unit->GetCollapsedAnimation();
		}
		else if (Unit && Unit->IsSittingToRest())
		{
			RestAnim = Unit->GetRestingAnimation();
		}
		// Really gathering: the unit's gather animation loops (none set = stays standing).
		UAnimSequence* GatherAnim = (Unit && Unit->IsGatheringInPlace()) ? Unit->GetGatherAnimation() : nullptr;
		Rig.UpdateMotion(GetOwner()->GetVelocity().Size2D(), RestAnim, GatherAnim);
	}
}
