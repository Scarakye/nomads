#include "NomadsPortraitStudio.h"
#include "nomads_v1.h"
#include "NomadsUnit.h"
#include "NomadGeneticsComponent.h"
#include "Appearance/NomadBipedLookup.h"
#include "Appearance/NomadBipedAppearanceComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

// File-local helpers. Unity builds glue several .cpp files into one, so every name here starts with "Portrait" to stay unique.
namespace
{
	// Fixed studio layout. The tunable values are in FNomadsPortraitSettings.
	constexpr float PortraitLightDistance = 200.0f; // cm from the picture centre; the light Intensity values are tuned for this
	constexpr float PortraitLightReach = 600.0f;    // cm: covers the copy, never reaches the map 1 km below
	constexpr float PortraitLightSize = 40.0f;      // cm: a large light source gives soft highlights
	constexpr float PortraitBackdropGap = 300.0f;   // cm behind the picture centre
	const FName PortraitBackdropColorParameter(TEXT("Color"));

	/** Short text fingerprint of a gene list ("part.slot.trait.headSet;..."). When it changes, the copy is rebuilt. */
	FString PortraitGeneFingerprint(const TArray<FNomadGene>& Genes)
	{
		FString Out;
		for (const FNomadGene& Gene : Genes)
		{
			Out += FString::Printf(TEXT("%d.%d.%s.%s;"), static_cast<int32>(Gene.BodyPart), Gene.SlotIndex,
				*Gene.TraitId.ToString(), *Gene.HeadAccessoryId.ToString());
		}
		return Out;
	}

	/** View lighting channel 1 only: the studio lights reach only the portrait capture, and the capture sees only those lights. */
	FViewLightingChannels PortraitViewChannel()
	{
		FViewLightingChannels Channels;
		Channels.bViewChannel0 = false;
		Channels.bViewChannel1 = true;
		return Channels;
	}

	/** Keeps a studio part out of the game: no collision, navigation, shadows or world lighting effects, drawn by captures only. */
	void MakePortraitStudioOnly(UPrimitiveComponent* Comp)
	{
		Comp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Comp->SetCanEverAffectNavigation(false);
		Comp->SetCastShadow(false);
		Comp->bAffectDistanceFieldLighting = false;
		Comp->bAffectDynamicIndirectLighting = false;
		Comp->SetVisibleInSceneCaptureOnly(true); // the gameplay camera never draws it
	}
}

ANomadsPortraitStudio::ANomadsPortraitStudio()
{
	PrimaryActorTick.bCanEverTick = false;

	StudioRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StudioRoot"));
	RootComponent = StudioRoot;

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(StudioRoot);

	ResourceRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ResourceRoot"));
	ResourceRoot->SetupAttachment(StudioRoot);

	Capture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Capture"));
	Capture->SetupAttachment(StudioRoot);
	Capture->bCaptureEveryFrame = false; // on only while a nomad is shown (ShowNomad)
	Capture->bCaptureOnMovement = false;
	Capture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR; // finished picture (graded + tonemapped), like the game view
	Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList; // only the studio's own parts (BeginPlay)
	Capture->ViewLightingChannels = PortraitViewChannel(); // the level's sun does not light the portrait

	Backdrop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Backdrop"));
	Backdrop->SetupAttachment(Capture);
	MakePortraitStudioOnly(Backdrop);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		Backdrop->SetStaticMesh(PlaneMesh.Object);
	}

	auto MakeLight = [this](const TCHAR* Name)
	{
		UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(Name);
		Light->SetupAttachment(StudioRoot);
		Light->Mobility = EComponentMobility::Movable;
		Light->CastShadows = false;
		Light->bAffectTranslucentLighting = false;
		Light->bAffectGlobalIllumination = false;
		Light->IndirectLightingIntensity = 0.0f;
		Light->VolumetricScatteringIntensity = 0.0f;
		Light->IntensityUnits = ELightUnits::Candelas;
		Light->AttenuationRadius = PortraitLightReach;
		Light->SourceRadius = PortraitLightSize;
		Light->SoftSourceRadius = PortraitLightSize;
		Light->ViewLightingChannels = PortraitViewChannel(); // lights only the portrait capture, never the gameplay view
		return Light;
	};
	KeyLightComponent = MakeLight(TEXT("KeyLight"));
	FillLightComponent = MakeLight(TEXT("FillLight"));
}

void ANomadsPortraitStudio::BeginPlay()
{
	Super::BeginPlay();

	// The body copy: the same 7-part assembly as the units, from the lookup asset the gen tool also uses (Notes/portrait.md A4).
	const UNomadBipedLookup* Lookup = LoadObject<UNomadBipedLookup>(nullptr, NomadBiped::LookupPath);
	if (!Lookup)
	{
		UE_LOG(LogNomads, Warning, TEXT("Portrait: no biped lookup at %s, so the Character Panel keeps its colour square."), NomadBiped::LookupPath);
	}
	Rig.Build(this, Lookup, FTransform::Identity, [this](USkeletalMeshComponent* Comp, const FTransform& Relative)
	{
		Comp->SetupAttachment(BodyRoot);
		Comp->SetRelativeTransform(Relative);
		MakePortraitStudioOnly(Comp);
		// Only the capture draws it, so the standing pose must not wait for the gameplay view to draw it first.
		Comp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		Comp->RegisterComponent();
		AddInstanceComponent(Comp);
	});

	// The capture draws only this actor's parts and backdrop, with lean settings (still pose, small picture).
	Capture->ShowOnlyActors.Reset();
	Capture->ShowOnlyActors.Add(this);
	static const TCHAR* const FlagsOff[] = { TEXT("Fog"), TEXT("VolumetricFog"), TEXT("Atmosphere"), TEXT("Cloud"), TEXT("AmbientOcclusion"),
	                                         TEXT("DistanceFieldAO"), TEXT("DynamicShadows"), TEXT("TemporalAA"), TEXT("MotionBlur") };
	TArray<FEngineShowFlagsSetting> Off;
	for (const TCHAR* Flag : FlagsOff)
	{
		FEngineShowFlagsSetting Setting;
		Setting.ShowFlagName = Flag;
		Setting.Enabled = false;
		Off.Add(Setting);
	}
	Capture->SetShowFlagSettings(Off);

	ApplySettings();
}

#if WITH_EDITOR
void ANomadsPortraitStudio::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (HasActorBegunPlay())
	{
		ApplySettings();
	}
}
#endif

void ANomadsPortraitStudio::SetSettings(const FNomadsPortraitSettings& InSettings)
{
	Settings = InSettings;
	if (HasActorBegunPlay())
	{
		ApplySettings();
	}
}

void ANomadsPortraitStudio::ApplySettings()
{
	SetActorLocation(Settings.StudioLocation);

	// The picture: a square render target in a float format WITHOUT an alpha channel. The engine writes alpha 0 into captured
	// pictures, which a HUD image would draw invisible; with no alpha channel it reads as opaque. Linear colour (not sRGB),
	// which is what the capture writes into a float target and what the HUD expects.
	const int32 Size = FMath::Clamp(Settings.Resolution, 32, 2048);
	if (!RenderTarget)
	{
		RenderTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("PortraitPicture"));
		RenderTarget->ClearColor = FLinearColor::Black;
		RenderTarget->InitCustomFormat(Size, Size, PF_FloatR11G11B10, true);
	}
	else if (RenderTarget->SizeX != Size || RenderTarget->SizeY != Size)
	{
		RenderTarget->ResizeTarget(Size, Size);
	}
	Capture->TextureTarget = RenderTarget;
	Capture->FOVAngle = FMath::Clamp(Settings.FieldOfView, 5.0f, 120.0f);

	// Fixed exposure: manual metering without the physical-camera maths; Exposure is the compensation in stops.
	FPostProcessSettings& PostProcess = Capture->PostProcessSettings;
	PostProcess.bOverride_AutoExposureMethod = true;
	PostProcess.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
	PostProcess.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	PostProcess.AutoExposureApplyPhysicalCameraExposure = false;
	PostProcess.bOverride_AutoExposureBias = true;
	PostProcess.AutoExposureBias = Settings.Exposure;

	// Body: feet on the studio origin. Yaw 180 faces the camera; Turn rotates it towards the left of the picture.
	BodyRoot->SetRelativeRotation(FRotator(0.0f, 180.0f + Settings.Turn, 0.0f));

	ResourceRoot->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, Settings.FocusHeight), FRotator(0.0f, 180.0f + Settings.Turn, 0.0f));

	// Camera: looks along +X (so +Y is the right of the picture) at the picture centre, from CameraDistance away.
	const FVector Focus(0.0f, 0.0f, Settings.FocusHeight);
	const FRotator CameraRotation(Settings.CameraPitch, 0.0f, 0.0f);
	Capture->SetRelativeLocationAndRotation(Focus - CameraRotation.Vector() * Settings.CameraDistance, CameraRotation);

	// Backdrop: a plane PortraitBackdropGap behind the picture centre, tipped up to face the camera, a quarter larger than the view.
	const float BackdropDistance = Settings.CameraDistance + PortraitBackdropGap;
	const float VisibleWidth = 2.0f * BackdropDistance * FMath::Tan(FMath::DegreesToRadians(Capture->FOVAngle * 0.5f));
	Backdrop->SetRelativeLocationAndRotation(FVector(BackdropDistance, 0.0f, 0.0f), FRotator(90.0f, 0.0f, 0.0f));
	Backdrop->SetRelativeScale3D(FVector(1.25f * VisibleWidth / 100.0f)); // the engine plane is 100 cm wide

	UMaterialInterface* BaseMaterial = Settings.BackdropMaterial.LoadSynchronous();
	if (!BaseMaterial)
	{
		UE_LOG(LogNomads, Warning, TEXT("Portrait: backdrop material '%s' not found."), *Settings.BackdropMaterial.ToString());
	}
	else if (!BackdropMaterialInstance || BackdropMaterialInstance->Parent != BaseMaterial)
	{
		BackdropMaterialInstance = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		Backdrop->SetMaterial(0, BackdropMaterialInstance);
	}
	if (BackdropMaterialInstance)
	{
		BackdropMaterialInstance->SetVectorParameterValue(PortraitBackdropColorParameter, Settings.BackdropColor);
	}

	// Lights sit PortraitLightDistance from the picture centre. Yaw 0 = from the camera, negative = from the left of the picture.
	auto PlaceLight = [&Focus](UPointLightComponent* Light, const FNomadsPortraitLight& Values)
	{
		const FVector FromCentre = FRotator(Values.Pitch, 180.0f - Values.Yaw, 0.0f).Vector();
		Light->SetRelativeLocation(Focus + FromCentre * PortraitLightDistance);
		Light->SetIntensity(Values.Intensity);
		Light->SetLightColor(Values.Color);
		Light->SetVisibility(Values.Intensity > 0.0f);
	};
	PlaceLight(KeyLightComponent, Settings.KeyLight);
	PlaceLight(FillLightComponent, Settings.FillLight);
}

void ANomadsPortraitStudio::SetSubjectHidden(bool bHideBody, bool bHideResource)
{
	// "Hidden in game", not "visibility": the body rig uses visibility to switch single parts off.
	BodyRoot->SetHiddenInGame(bHideBody, true);
	ResourceRoot->SetHiddenInGame(bHideResource, true);
}

bool ANomadsPortraitStudio::ShowResource(const AActor* Resource)
{
	TArray<const UStaticMeshComponent*> Sources;
	if (Resource)
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(Resource);
		for (const UStaticMeshComponent* Mesh : Meshes)
		{
			if (Mesh->IsVisible() && !Mesh->bHiddenInGame && Mesh->GetStaticMesh())
			{
				Sources.Add(Mesh);
			}
		}
	}
	if (Sources.IsEmpty())
	{
		ShownResource.Reset();
		Capture->bCaptureEveryFrame = false;
		return false;
	}

	// Positions and sizes are read relative to the resource's place and facing (not its scale, which is part of the look).
	const FTransform Pivot(Resource->GetActorRotation(), Resource->GetActorLocation());
	if (ShownResource.Get() != Resource)
	{
		FBox Box(ForceInit);
		for (const UStaticMeshComponent* Source : Sources)
		{
			Box += Source->CalcBounds(Source->GetComponentTransform().GetRelativeTransform(Pivot)).GetBox();
		}
		ShownResource = Resource;
		FitCentre = Box.GetCenter();
		const FVector Extent = Box.GetExtent();
		const double Half = FMath::Max3(Extent.Z, FVector2D(Extent.X, Extent.Y).Size(), 1.0);
		const double HalfView = Settings.CameraDistance * FMath::Tan(FMath::DegreesToRadians(Capture->FOVAngle * 0.5f));
		FitScale = static_cast<float>(HalfView * Settings.ResourceFill / Half);
	}

	while (ResourceParts.Num() < Sources.Num())
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetupAttachment(ResourceRoot);
		Part->SetMobility(EComponentMobility::Movable); // static mesh components start Static, which cannot move at runtime
		MakePortraitStudioOnly(Part);
		Part->RegisterComponent();
		ResourceParts.Add(Part);
	}
	for (int32 i = 0; i < ResourceParts.Num(); ++i)
	{
		UStaticMeshComponent* Part = ResourceParts[i];
		Part->SetVisibility(Sources.IsValidIndex(i));
		if (!Sources.IsValidIndex(i))
		{
			continue;
		}
		const UStaticMeshComponent* Source = Sources[i];
		if (Part->GetStaticMesh() != Source->GetStaticMesh())
		{
			Part->EmptyOverrideMaterials();
			Part->SetStaticMesh(Source->GetStaticMesh());
		}
		for (int32 Slot = 0; Slot < Source->GetNumMaterials(); ++Slot)
		{
			if (Part->GetMaterial(Slot) != Source->GetMaterial(Slot))
			{
				Part->SetMaterial(Slot, Source->GetMaterial(Slot)); // keeps the placeholder's type colour
			}
		}
		FTransform Relative = Source->GetComponentTransform().GetRelativeTransform(Pivot);
		Relative.SetLocation((Relative.GetLocation() - FitCentre) * FitScale);
		Relative.SetScale3D(Relative.GetScale3D() * FitScale);
		Part->SetRelativeTransform(Relative);
	}

	SetSubjectHidden(true, false);
	Capture->bCaptureEveryFrame = true;
	return true;
}

bool ANomadsPortraitStudio::ShowNomad(const ANomadsUnit* Unit)
{
	const UNomadGeneticsComponent* Genetics = Unit ? Unit->GetGenetics() : nullptr;
	bool bShowing = false;
	if (Genetics && Rig.IsBuilt())
	{
		const TArray<FNomadGene>& Genes = Genetics->GetGenes();
		// Same morph record as the unit (no record = Original, exactly as before); the fingerprint also catches colour-only changes.
		const UNomadBipedAppearanceComponent* Look = Unit->GetAppearance();
		const FNomadMorphAppearance Morph = Look ? Look->GetMorph() : FNomadMorphAppearance();
		const FString Fingerprint = PortraitGeneFingerprint(Genes) + Rig.GetMorphFingerprint(Morph);
		if (ShownUnit.Get() != Unit || ShownGenes != Fingerprint)
		{
			TArray<FString> Missing; // ignored: the nomad's own appearance component already reports missing meshes
			Rig.Apply(Genes, Missing, Morph);
			ShownUnit = Unit;
			ShownGenes = Fingerprint;
		}
		const USkeletalMeshComponent* Torso = Rig.GetComponent(ENomadBodyPart::Torso);
		bShowing = Torso && Torso->GetSkeletalMeshAsset();
	}
	SetSubjectHidden(false, true);
	Capture->bCaptureEveryFrame = bShowing; // paused while nobody is shown
	return bShowing;
}
