#include "NomadBipedAppearanceComponent.h"
#include "nomads_v1.h"
#include "NomadBipedLookup.h"
#include "NomadGeneticsComponent.h"
#include "RTS/NomadsUnit.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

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
	Rig.Apply(Genetics->GetGenes(), Missing);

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

void UNomadBipedAppearanceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (Rig.IsBuilt() && GetOwner())
	{
		// Movement supplies all travel; the animation only plays at a rate matching it (no root motion).
		Rig.UpdateMotion(GetOwner()->GetVelocity().Size2D());
	}
}
