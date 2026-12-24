#include "Environment/NomadsTimeWeather.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/Level.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Resources/NomadsEnvProp.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
struct FWeatherProfile
{
	float Sun;
	float Sky;
	float Fog;
	float Rain;
	float Snow;
	float Dust;
	FLinearColor Haze;
};

const FWeatherProfile Profiles[] = {
	{1.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.00f, FLinearColor::Black},
	{0.50f, 0.85f, 0.22f, 0.65f, 0.00f, 0.00f, {0.30f, 0.37f, 0.44f}},
	{0.60f, 0.95f, 0.26f, 0.00f, 0.80f, 0.00f, {0.57f, 0.66f, 0.75f}},
	{0.25f, 0.70f, 0.30f, 1.00f, 0.00f, 0.00f, {0.19f, 0.25f, 0.32f}},
	{0.75f, 0.88f, 0.24f, 0.00f, 0.00f, 0.85f, {0.62f, 0.39f, 0.19f}},
};
const FName RoughnessParameter(TEXT("Roughness"));
const FName TerrainColors[] = {TEXT("TopColor"), TEXT("FaceColor"), TEXT("ToeColor"), TEXT("CrestColor")};
const FName GlobalLightTag(TEXT("NomadsGlobalLight"));

float Ease(float Alpha)
{
	Alpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	return Alpha * Alpha * (3.0f - 2.0f * Alpha);
}

float WrapHour(float Hour)
{
	const float Wrapped = FMath::Fmod(Hour, 24.0f);
	return Wrapped < 0 ? Wrapped + 24 : Wrapped;
}

template <typename T>
T* ResolveRigActor(UWorld* World, T* Authored, bool& bAmbiguous)
{
	if (IsValid(Authored))
	{
		return Authored;
	}

	T* Single = nullptr;
	T* Tagged = nullptr;
	int32 Count = 0;
	int32 TaggedCount = 0;
	for (TActorIterator<T> It(World); It; ++It)
	{
		Single = *It;
		++Count;
		if (It->ActorHasTag(GlobalLightTag))
		{
			Tagged = *It;
			++TaggedCount;
		}
	}

	if (TaggedCount == 1)
	{
		return Tagged;
	}
	bAmbiguous |= Count > 1;
	return Count == 1 ? Single : nullptr;
}

// Widest side of a campfire mesh at a given scale (cm).
float CampfireWidth(const UStaticMesh& Mesh, const FVector& Scale)
{
	const FVector Extent = Mesh.GetBounds().BoxExtent * Scale.GetAbs();
	return 2.0f * static_cast<float>(FMath::Max(Extent.X, Extent.Y));
}

// Size of a fire compared to the Medium campfire (1 = Medium, or no campfire mesh), and the world box of its campfire
// meshes. Static meshes only: particle effects on the actor would inflate its bounds.
float MeasureCampfire(const AActor& Fire, FBox& OutBounds)
{
	float Width = 0;
	TInlineComponentArray<UStaticMeshComponent*> Meshes(&Fire);
	for (const UStaticMeshComponent* Component : Meshes)
	{
		const UStaticMesh* Mesh = Component->GetStaticMesh();
		if (Mesh && Mesh->GetName().StartsWith(TEXT("SM_Campfire_")))
		{
			Width = FMath::Max(Width, CampfireWidth(*Mesh, Component->GetComponentScale()));
			OutBounds += Component->Bounds.GetBox();
		}
	}
	const UStaticMesh* Medium = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Nomads/Environment/Campfire/SM_Campfire_Medium.SM_Campfire_Medium"));
	const float MediumWidth = Medium ? CampfireWidth(*Medium, FVector::OneVector) : 182.0f;
	return (Width > 0 && MediumWidth > 0) ? Width / MediumWidth : 1.0f;
}

// Warm or cold haze blends by optical contribution so Clear can have zero added density.
FWeatherProfile EvaluateWeather(const float* Weights)
{
	FWeatherProfile Result{0, 0, 0, 0, 0, 0, FLinearColor::Black};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Profiles); ++Index)
	{
		const FWeatherProfile& Profile = Profiles[Index];
		const float Weight = Weights[Index];
		Result.Sun += Weight * Profile.Sun;
		Result.Sky += Weight * Profile.Sky;
		Result.Fog += Weight * Profile.Fog;
		Result.Rain += Weight * Profile.Rain;
		Result.Snow += Weight * Profile.Snow;
		Result.Dust += Weight * Profile.Dust;
		Result.Haze += Profile.Haze * (Weight * Profile.Fog);
	}
	if (Result.Fog > UE_SMALL_NUMBER)
	{
		Result.Haze /= Result.Fog;
	}
	return Result;
}

void UpdateInstances(UInstancedStaticMeshComponent& Mesh, const TArray<FTransform>& Transforms)
{
	if (Mesh.GetInstanceCount() != Transforms.Num())
	{
		Mesh.ClearInstances();
		Mesh.AddInstances(Transforms, false, true, false);
	}
	else if (!Transforms.IsEmpty())
	{
		Mesh.BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	}
}

FAutoConsoleCommandWithWorldAndArgs TimeCommand(
	TEXT("nomads.Time"),
	TEXT("nomads.Time <hour> [hold=1]. Use hold=0 to resume the cycle."),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		float NewHour = 0;
		if (!World || Args.IsEmpty() || !LexTryParseString(NewHour, *Args[0]) || !FMath::IsFinite(NewHour))
		{
			return;
		}
		for (TActorIterator<ANomadsTimeWeather> It(World); It; ++It)
		{
			It->bHoldClock = Args.Num() < 2 || Args[1] != TEXT("0");
			It->SetHour(NewHour);
			break;
		}
	}));

FAutoConsoleCommandWithWorldAndArgs WeatherCommand(
	TEXT("nomads.Weather"),
	TEXT("nomads.Weather <clear|rain|snow|storm|sand> [intensity] [blend seconds]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.IsEmpty())
		{
			return;
		}
		const UEnum* WeatherEnum = StaticEnum<ENomadsWeather>();
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Profiles); ++Index)
		{
			if (Args[0].Equals(WeatherEnum->GetNameStringByValue(Index), ESearchCase::IgnoreCase))
			{
				for (TActorIterator<ANomadsTimeWeather> It(World); It; ++It)
				{
					It->SetWeather(static_cast<ENomadsWeather>(Index),
						Args.Num() > 1 ? FCString::Atof(*Args[1]) : 1.0f,
						Args.Num() > 2 ? FCString::Atof(*Args[2]) : -1.0f);
					break;
				}
				break;
			}
		}
	}));

FAutoConsoleCommandWithWorldAndArgs FunnelCommand(
	TEXT("nomads.SandFunnel"),
	TEXT("nomads.SandFunnel <x> <y> <z> [radius cm] [duration seconds]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (!World || Args.Num() < 3)
		{
			return;
		}
		for (TActorIterator<ANomadsTimeWeather> It(World); It; ++It)
		{
			It->StartSandFunnel({FCString::Atod(*Args[0]), FCString::Atod(*Args[1]), FCString::Atod(*Args[2])},
				Args.Num() > 3 ? FCString::Atof(*Args[3]) : 275.0f,
				Args.Num() > 4 ? FCString::Atof(*Args[4]) : 30.0f);
			break;
		}
	}));
}

ANomadsTimeWeather::ANomadsTimeWeather()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	HeldExposure = CreateDefaultSubobject<UPostProcessComponent>(TEXT("HeldExposure"));
	HeldExposure->SetupAttachment(RootComponent);
	HeldExposure->bUnbound = true;
	HeldExposure->Priority = 1000;
	HeldExposure->BlendWeight = 0;

	NightGrade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("NightExposure"));
	NightGrade->SetupAttachment(RootComponent);
	NightGrade->bUnbound = true;
	NightGrade->Priority = 1000;
	NightGrade->BlendWeight = 0;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	RainMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Rain"));
	SnowMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Snow"));
	DustMeshes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Dust"));
	for (UInstancedStaticMeshComponent* Mesh : {RainMeshes.Get(), SnowMeshes.Get(), DustMeshes.Get()})
	{
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->bVisibleInRayTracing = false;
		Mesh->SetStaticMesh(Mesh == RainMeshes.Get() ? Cylinder.Object.Get() : Sphere.Object.Get());
	}

	// The last number (EV100) is what the automatic exposure used to settle on at that hour, measured 2026-12-23 (Notes/hud-world.md).
	ClockKeys = {
		{0,    0,    0,     36, -178, {1, 1, 1}, {1, 1, 1}, -3.0f},
		{5.5f, 0.40f, 0.75f, 36,  -98, {1, 0.80f, 0.75f}, {1, 0.90f, 1.05f}, -1.5f},
		{8,    0.85f, 0.96f, 17,  -60, {1, 0.96f, 0.90f}, {0.98f, 1, 1}, 0.0f},
		{12,   1,    1,      0,    0, {1, 1, 1}, {1, 1, 1}, 0.35f},
		{16,   0.90f, 0.93f, 18,   60, {1, 0.95f, 0.82f}, {1.02f, 0.97f, 0.90f}, 0.0f},
		{18.5f,0.55f, 0.63f, 36,   98, {1, 0.70f, 0.50f}, {0.95f, 0.80f, 0.95f}, -1.65f},
		{20,   0,    0,     42,  120, {1, 0.70f, 0.50f}, {0.95f, 0.80f, 0.95f}, -5.0f},
	};
	WeatherEV100 = {
		{ENomadsWeather::Clear, 0.0f}, {ENomadsWeather::Rain, -0.4f}, {ENomadsWeather::Snow, 0.15f},
		{ENomadsWeather::Storm, -0.8f}, {ENomadsWeather::Sand, -0.05f},
	};
}

void ANomadsTimeWeather::BeginPlay()
{
	Super::BeginPlay();
	ClockKeys.RemoveAll([](const FNomadsClockKey& Key) { return !(Key.Hour >= 0 && Key.Hour < 24); });
	ClockKeys.StableSort([](const FNomadsClockKey& A, const FNomadsClockKey& B) { return A.Hour < B.Hour; });
	if (!SurfaceParameters)
	{
		// LOAD_NoWarn + LOAD_Quiet: a missing collection is fine, then nothing is sent.
		SurfaceParameters = LoadObject<UMaterialParameterCollection>(nullptr,
			TEXT("/Game/Nomads/Environment/Campfire/MS2/MPC_FireTrial.MPC_FireTrial"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	BindRig();
	for (ULevel* Level : GetWorld()->GetLevels())
	{
		RegisterLevelArt(Level, GetWorld());
	}
	for (UInstancedStaticMeshComponent* Mesh : {RainMeshes.Get(), SnowMeshes.Get(), DustMeshes.Get()})
	{
		if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0))
		{
			const FLinearColor Color = Mesh == DustMeshes.Get() ? FLinearColor(0.50f, 0.29f, 0.12f)
				: Mesh == RainMeshes.Get() ? FLinearColor(0.20f, 0.36f, 0.46f) : FLinearColor(0.75f, 0.84f, 0.92f);
			Material->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
	LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &ThisClass::RegisterLevelArt);
	SetHour(StartHour);
	HoursElapsed = 0;
	SetWeather(StartWeather, StartWeatherIntensity, 0);

	// Remember the start values so the cheat panel's Reset can restore them.
	StartSettings = { Hour, DaySeconds, ClockRate, bHoldClock, NightEV100, TargetWeather, TargetIntensity, Wind,
		bReducedEffects, DrySeconds, MeltSeconds, CampfireRadius, CampfireIntensity };
	bStartSettingsSaved = true;
}

void ANomadsTimeWeather::BindRig()
{
	bool bLightsAmbiguous = false;
	Sun = ResolveRigActor(GetWorld(), Sun.Get(), bLightsAmbiguous);
	Sky = ResolveRigActor(GetWorld(), Sky.Get(), bLightsAmbiguous);
	bool bFogAmbiguous = false;
	Fog = ResolveRigActor(GetWorld(), Fog.Get(), bFogAmbiguous);
	if (bLightsAmbiguous)
	{
		UE_LOG(LogTemp, Warning, TEXT("Nomads time/weather: multiple global lights. Assign the rig or tag one of each NomadsGlobalLight."));
		return;
	}
	if (bFogAmbiguous)
	{
		UE_LOG(LogTemp, Warning, TEXT("Nomads time/weather: multiple fog actors. Assign the rig or tag one NomadsGlobalLight."));
	}

	if (!Fog && !bFogAmbiguous)
	{
		FActorSpawnParameters Spawn;
		Spawn.ObjectFlags |= RF_Transient;
		Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(Spawn);
		bOwnsFog = IsValid(Fog);
		if (bOwnsFog)
		{
			Fog->GetComponent()->SetFogDensity(0);
		}
	}
	if (Sun)
	{
		const UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
		SunRotation = Sun->GetActorRotation();
		SunIntensity = Light->Intensity;
		SunColor = Light->GetLightColor();
		SunAngle = Light->LightSourceAngle;
		bSunWasAtmospheric = Light->IsUsedAsAtmosphereSunLight();
	}
	if (Sky)
	{
		SkyIntensity = Sky->GetLightComponent()->Intensity;
		SkyColor = Sky->GetLightComponent()->GetLightColor();
	}
	if (Fog)
	{
		const UExponentialHeightFogComponent* Component = Fog->GetComponent();
		FogDensity = Component->FogDensity;
		FogOpacity = Component->FogMaxOpacity;
		FogStart = Component->StartDistance;
		FogColor = Component->FogInscatteringLuminance;
		bFogWasVolumetric = Component->bEnableVolumetricFog;
	}
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It)
	{
		for (const FWeightedBlendable& Entry : It->Settings.WeightedBlendables.Array)
		{
			if (GetNameSafe(Entry.Object) == TEXT("MI_NomadBand"))
			{
				Outlines.Add({*It, Entry.Object.Get(), Entry.Weight});
			}
		}
	}

	// Lowest = highest brightness switches the engine's adaptation off (UpdateEnvironment sets the value).
	FPostProcessSettings& Exposure = HeldExposure->Settings;
	Exposure.bOverride_AutoExposureMinBrightness = true;
	Exposure.bOverride_AutoExposureMaxBrightness = true;
	Exposure.bOverride_AutoExposureBias = true;
	Exposure.AutoExposureBias = 0;
	HeldExposure->BlendWeight = 1;

	FPostProcessSettings& Grade = NightGrade->Settings;
	Grade.bOverride_LocalExposureShadowContrastScale = true;
	Grade.bOverride_LocalExposureHighlightContrastScale = true;
	Grade.bOverride_LocalExposureDetailStrength = true;
	Grade.bOverride_ColorOffset = true;
	Grade.bOverride_DynamicGlobalIlluminationMethod = true;
	Grade.bOverride_ReflectionMethod = true;
	Grade.bOverride_ScreenSpaceReflectionIntensity = true;
	Grade.bOverride_AmbientCubemapIntensity = true;
	Grade.LocalExposureShadowContrastScale = 1;
	Grade.LocalExposureHighlightContrastScale = 1;
	Grade.LocalExposureDetailStrength = 1;
	Grade.ColorOffset = FVector4(0, 0, 0, 0);
	Grade.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
	Grade.ReflectionMethod = EReflectionMethod::None;
	Grade.ScreenSpaceReflectionIntensity = 0;
	Grade.AmbientCubemapIntensity = 0;
	bRigBound = true;
}

void ANomadsTimeWeather::EndPlay(const EEndPlayReason::Type Reason)
{
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);
	for (const FCampfireLight& Fire : CampfireLights)
	{
		if (Fire.Light.IsValid())
		{
			Fire.Light->DestroyComponent();
		}
	}
	if (Reason == EEndPlayReason::Destroyed)
	{
		RestoreTerrain();
	}
	if (bRigBound && Reason == EEndPlayReason::Destroyed)
	{
		if (IsValid(Sun))
		{
			UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
			Sun->SetActorRotation(SunRotation);
			Light->SetIntensity(SunIntensity);
			Light->SetLightColor(SunColor);
			Light->SetLightSourceAngle(SunAngle);
			Light->SetAtmosphereSunLight(bSunWasAtmospheric);
		}
		if (IsValid(Sky))
		{
			Sky->GetLightComponent()->SetIntensity(SkyIntensity);
			Sky->GetLightComponent()->SetLightColor(SkyColor);
		}
		if (IsValid(Fog) && bOwnsFog)
		{
			Fog->Destroy();
		}
		else if (IsValid(Fog))
		{
			UExponentialHeightFogComponent* Component = Fog->GetComponent();
			Component->SetFogDensity(FogDensity);
			Component->SetFogMaxOpacity(FogOpacity);
			Component->SetFogInscatteringColor(FogColor);
			Component->SetStartDistance(FogStart);
			Component->SetVolumetricFog(bFogWasVolumetric);
		}
		for (const FOutlineBinding& Binding : Outlines)
		{
			if (APostProcessVolume* Volume = Binding.Volume.Get())
			{
				for (FWeightedBlendable& Entry : Volume->Settings.WeightedBlendables.Array)
				{
					if (Entry.Object.Get() == Binding.Material.Get())
					{
						Entry.Weight = Binding.Weight;
					}
				}
			}
		}
		if (SurfaceParameters)
		{
			UMaterialParameterCollectionInstance* Instance = GetWorld()->GetParameterCollectionInstance(SurfaceParameters);
			Instance->SetScalarParameterValue(TEXT("Wetness"), 0);
			Instance->SetScalarParameterValue(TEXT("SettledSnow"), 0);
			Instance->SetVectorParameterValue(TEXT("Wind"), FLinearColor(0, 0, 0));
		}
	}
	Super::EndPlay(Reason);
}

void ANomadsTimeWeather::SetHour(float NewHour)
{
	if (FMath::IsFinite(NewHour))
	{
		const float OldHour = Hour;
		Hour = WrapHour(NewHour);
		HoursElapsed += Hour - OldHour; // stays the same day
		UpdateEnvironment();
	}
}

void ANomadsTimeWeather::SkipDays(float Days)
{
	if (FMath::IsFinite(Days) && Days > 0)
	{
		HoursElapsed += Days * 24.0;
		Hour = WrapHour(Hour + FMath::Fmod(Days * 24.0f, 24.0f));
		UpdateEnvironment();
	}
}

void ANomadsTimeWeather::SetWeather(ENomadsWeather Target, float Intensity, float BlendSeconds)
{
	const int32 Profile = static_cast<int32>(Target);
	if (!ensure(Profile >= 0 && Profile < ProfileCount) || !FMath::IsFinite(Intensity) || !FMath::IsFinite(BlendSeconds))
	{
		return;
	}
	Intensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
	TargetWeather = Target;
	TargetIntensity = Intensity;
	FMemory::Memcpy(From, Weights, sizeof(From));
	FMemory::Memzero(To, sizeof(To));
	To[0] = 1 - Intensity;
	To[Profile] += Intensity;
	BlendElapsed = 0;
	BlendDuration = FMath::Max(0.0f, BlendSeconds < 0 ? DefaultBlendSeconds : BlendSeconds);
	if (BlendDuration == 0)
	{
		FMemory::Memcpy(Weights, To, sizeof(Weights));
		UpdateEnvironment();
	}
}

void ANomadsTimeWeather::SetWeatherInstant(ENomadsWeather Target, float Intensity)
{
	SetWeather(Target, Intensity, 0); // no blend: the sky, fog and particles switch at once
	// The ground normally eases toward these targets in Tick (wet in ~4 s, snow ~12 s, dry/melt slowly).
	// Jump to them now, using the same formulas as Tick, so the full ground effect shows immediately.
	SettledSnow = Weights[2];
	Wetness = FMath::Clamp(Weights[1] * 0.8f + Weights[3] + SettledSnow * 0.25f, 0.0f, 1.0f);
}

void ANomadsTimeWeather::ApplyCampfireSettings()
{
	for (const FCampfireLight& Fire : CampfireLights)
	{
		if (UPointLightComponent* Light = Fire.Light.Get())
		{
			Light->SetIntensity(CampfireIntensity * FMath::Square(Fire.Size) * GetCampfireExposureScale());
			Light->SetAttenuationRadius(CampfireRadius * Fire.Size);
		}
	}
}

void ANomadsTimeWeather::ResetToStartSettings()
{
	if (!bStartSettingsSaved)
	{
		return;
	}
	DaySeconds = StartSettings.DaySeconds;
	ClockRate = StartSettings.ClockRate;
	bHoldClock = StartSettings.bHoldClock;
	NightEV100 = StartSettings.NightEV100;
	Wind = StartSettings.Wind;
	bReducedEffects = StartSettings.bReducedEffects;
	DrySeconds = StartSettings.DrySeconds;
	MeltSeconds = StartSettings.MeltSeconds;
	CampfireRadius = StartSettings.CampfireRadius;
	CampfireIntensity = StartSettings.CampfireIntensity;
	ApplyCampfireSettings();
	SetHour(StartSettings.Hour);
	SetWeatherInstant(StartSettings.Weather, StartSettings.Intensity);
}

void ANomadsTimeWeather::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bHoldClock && DaySeconds > 0 && FMath::IsFinite(DaySeconds) && FMath::IsFinite(ClockRate))
	{
		const double Hours = 24.0 * DeltaSeconds * ClockRate / DaySeconds;
		Hour = WrapHour(Hour + FMath::Fmod(Hours, 24.0));
		HoursElapsed += Hours;
	}
	if (BlendDuration > 0 && BlendElapsed < BlendDuration)
	{
		BlendElapsed = FMath::Min(BlendElapsed + DeltaSeconds, BlendDuration);
		const float Alpha = Ease(BlendElapsed / BlendDuration);
		for (int32 Index = 0; Index < ProfileCount; ++Index)
		{
			Weights[Index] = FMath::Lerp(From[Index], To[Index], Alpha);
		}
	}

	const float WetTarget = FMath::Clamp(Weights[1] * 0.8f + Weights[3] + SettledSnow * 0.25f, 0.0f, 1.0f);
	Wetness = FMath::Lerp(Wetness, WetTarget, 1 - FMath::Exp(-DeltaSeconds / FMath::Max(0.01f, WetTarget > Wetness ? 4.0f : DrySeconds)));
	SettledSnow = FMath::Lerp(SettledSnow, Weights[2], 1 - FMath::Exp(-DeltaSeconds / FMath::Max(0.01f, Weights[2] > SettledSnow ? 12.0f : MeltSeconds)));
	if (SurfaceParameters)
	{
		UMaterialParameterCollectionInstance* Instance = GetWorld()->GetParameterCollectionInstance(SurfaceParameters);
		Instance->SetScalarParameterValue(TEXT("Wetness"), Wetness);
		Instance->SetScalarParameterValue(TEXT("SettledSnow"), SettledSnow);
		Instance->SetVectorParameterValue(TEXT("Wind"), FLinearColor(Wind.X, Wind.Y, Wind.Z));
	}
	UpdateEnvironment();
	UpdateTerrain();
	UpdateWeatherFX(DeltaSeconds);
	UpdateCampfireFlicker();
}

float ANomadsTimeWeather::GetCampfireExposureScale() const
{
	// One EV lower doubles the brightness on screen, so the light has to halve.
	return FMath::Min(1.0f, FMath::Pow(2.0f, HeldEV100 - NightEV100)) * FMath::Lerp(CampfireDayShare, 1.0f, Dark);
}

void ANomadsTimeWeather::UpdateCampfireFlicker()
{
	// Real time, not game time: at 16x speed the flames would strobe.
	const double Time = GetWorld()->GetRealTimeSeconds();
	const float Amount = bReducedEffects ? 0.0f : CampfireFlicker;
	const float Brightness = CampfireIntensity * GetCampfireExposureScale();
	for (const FCampfireLight& Fire : CampfireLights)
	{
		UPointLightComponent* Light = Fire.Light.Get();
		if (!Light || !Light->GetOwner())
		{
			continue;
		}
		// Each fire gets its own fixed offset from its name, so fires don't pulse together.
		const double Phase = (GetTypeHash(Light->GetOwner()->GetFName()) % 1000) * (UE_DOUBLE_TWO_PI / 1000.0);
		const double Wave = 0.055 * FMath::Sin(11.0 * Time + Phase) + 0.025 * FMath::Sin(19.0 * Time + Phase);
		// Always from the setting, never from the last frame's value, so it can't drift.
		Light->SetIntensity(FMath::Max(0.0f, Brightness * FMath::Square(Fire.Size) * static_cast<float>(1.0 + Amount * Wave)));
	}
}

float ANomadsTimeWeather::GetMoonlightFade() const
{
	return bMoonlight && MoonStrength > 0.0f ? 1.0f - Ease(Daylight / 0.35f) : 0.0f;
}

void ANomadsTimeWeather::UpdateEnvironment()
{
	if (!bRigBound || ClockKeys.IsEmpty())
	{
		return;
	}

	// Virtual end keys wrap to the neighbouring day. Smoothing keeps the slope continuous.
	const int32 Next = ClockKeys.IndexOfByPredicate([this](const FNomadsClockKey& Key) { return Key.Hour > Hour; });
	const FNomadsClockKey& A = Next <= 0 ? ClockKeys.Last() : ClockKeys[Next - 1];
	const FNomadsClockKey& B = Next == INDEX_NONE ? ClockKeys[0] : ClockKeys[Next];
	const float Start = A.Hour - (Next == 0 ? 24.0f : 0.0f);
	const float End = B.Hour + (Next == INDEX_NONE ? 24.0f : 0.0f);
	const float Alpha = Ease((Hour - Start) / FMath::Max(End - Start, UE_SMALL_NUMBER));
	const float SunScale = FMath::Max(0.0f, FMath::Lerp(A.Sun, B.Sun, Alpha));
	const float SkyScale = FMath::Max(0.0f, FMath::Lerp(A.Sky, B.Sky, Alpha));
	const FWeatherProfile Weather = EvaluateWeather(Weights);
	Daylight = FMath::Clamp(FMath::Max(SunScale, SkyScale), 0.0f, 1.0f);

	if (IsValid(Sun))
	{
		UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
		FRotator Rotation = SunRotation;
		Rotation.Pitch = FMath::Clamp(Rotation.Pitch + FMath::Lerp(A.PitchOffset, B.PitchOffset, Alpha), -89.0f, -3.0f);
		Rotation.Yaw += A.YawOffset + FMath::FindDeltaAngleDegrees(A.YawOffset, B.YawOffset) * Alpha;
		// Moonlight is the same light, dim, blue and steeper. It fades out as daylight comes, and doesn't count as daylight.
		const float Moon = MoonStrength * GetMoonlightFade();
		const float MoonShare = Moon / FMath::Max(SunScale + Moon, UE_SMALL_NUMBER);
		Rotation.Pitch = FMath::Lerp(Rotation.Pitch, static_cast<double>(MoonPitch), static_cast<double>(MoonShare));
		Sun->SetActorRotation(Rotation);
		const FLinearColor SunTint = FMath::Lerp(A.SunTint, B.SunTint, Alpha);
		Light->SetIntensity(SunIntensity * (SunScale + Moon) * Weather.Sun);
		Light->SetLightColor(SunColor * FMath::Lerp(SunTint, MoonTint, MoonShare));
		Light->SetLightSourceAngle(SunAngle + (1 - Weather.Sun) * 4);
		Light->SetAtmosphereSunLight(bSunWasAtmospheric && SunScale > UE_SMALL_NUMBER);
	}
	if (IsValid(Sky))
	{
		Sky->GetLightComponent()->SetIntensity(SkyIntensity * SkyScale * Weather.Sky);
		Sky->GetLightComponent()->SetLightColor(SkyColor * FMath::Lerp(A.SkyTint, B.SkyTint, Alpha));
	}
	if (IsValid(Fog))
	{
		UExponentialHeightFogComponent* Component = Fog->GetComponent();
		const float WeatherBlend = FMath::Clamp(Weather.Fog / 0.30f, 0.0f, 1.0f);
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		const APlayerCameraManager* Camera = Player ? Player->PlayerCameraManager : nullptr;
		const float WeatherStart = Camera && Pawn
			? FMath::Clamp(FVector::Dist(Camera->GetCameraLocation(), Pawn->GetActorLocation()) * 0.85, 400.0, 5000.0)
			: 2100.0;
		Component->SetFogDensity((FogDensity + 0.03f * Weather.Fog) * Daylight);
		Component->SetFogMaxOpacity(FMath::Lerp(FogOpacity, Weather.Fog, WeatherBlend) * Daylight);
		Component->SetFogInscatteringColor(FMath::Lerp(FogColor, Weather.Haze, WeatherBlend));
		Component->SetStartDistance(FMath::Lerp(FogStart, WeatherStart, WeatherBlend));
		Component->SetVolumetricFog(bFogWasVolumetric && Daylight >= 1.0f && WeatherBlend == 0);
	}

	// The exposure follows the clock and the weather, never the picture: an automatic one made the screen flicker while
	// panning (MS2 T1) and opened up at dawn until the campfires went white (T7).
	Dark = 1 - Ease(Daylight / 0.55f);
	float DayEV100 = FMath::Lerp(A.EV100, B.EV100, Alpha);
	for (const TPair<ENomadsWeather, float>& Pair : WeatherEV100)
	{
		const int32 Index = static_cast<int32>(Pair.Key);
		DayEV100 += Index < ProfileCount ? Weights[Index] * Pair.Value : 0.0f;
	}
	HeldEV100 = FMath::Lerp(DayEV100, NightEV100, Dark);
	HeldExposure->Settings.AutoExposureMinBrightness = HeldEV100;
	HeldExposure->Settings.AutoExposureMaxBrightness = HeldEV100;

	// Disable indirect bounce and reflections only as full darkness approaches to bound local light pools.
	NightGrade->BlendWeight = Dark;
	NightGrade->Settings.bOverride_DynamicGlobalIlluminationMethod = Daylight <= 0.025f;
	NightGrade->Settings.bOverride_ReflectionMethod = Daylight <= 0.025f;
	for (const FOutlineBinding& Binding : Outlines)
	{
		if (APostProcessVolume* Volume = Binding.Volume.Get())
		{
			for (FWeightedBlendable& Entry : Volume->Settings.WeightedBlendables.Array)
			{
				if (Entry.Object.Get() == Binding.Material.Get())
				{
					Entry.Weight = Binding.Weight * Ease(Daylight / 0.35f);
				}
			}
		}
	}
}

void ANomadsTimeWeather::RegisterLevelArt(ULevel* Level, UWorld* World)
{
	if (!Level || World != GetWorld())
	{
		return;
	}

	for (AActor* Actor : Level->Actors)
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		const ANomadsEnvProp* Prop = Cast<ANomadsEnvProp>(Actor);
		if (Prop && Prop->IsLightSource())
		{
			RegisterCampfire(Actor);
		}
		TInlineComponentArray<UStaticMeshComponent*> Meshes(Actor);
		for (UStaticMeshComponent* Component : Meshes)
		{
			RegisterTerrain(Component);
			const UStaticMesh* Mesh = Component->GetStaticMesh();
			if (!Prop && Mesh && Mesh->GetName().StartsWith(TEXT("SM_Campfire_")))
			{
				RegisterCampfire(Actor);
			}
		}
	}
}

void ANomadsTimeWeather::RegisterTerrain(UStaticMeshComponent* Mesh)
{
	for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
	{
		UMaterialInterface* Source = Mesh->GetMaterial(Index);
		if (!Source || GetNameSafe(Source->GetMaterial()) != TEXT("M_TerrainProof"))
		{
			continue;
		}
		if (const UMaterialInstanceDynamic* Dynamic = Cast<UMaterialInstanceDynamic>(Source); Dynamic && Dynamic->GetOuter() == this)
		{
			continue;
		}
		TObjectPtr<UMaterialInstanceDynamic>& Dynamic = TerrainMaterials.FindOrAdd(Source);
		if (!Dynamic)
		{
			Dynamic = UMaterialInstanceDynamic::Create(Source, this);
			AppliedWetness = -1;
		}
		Mesh->SetMaterial(Index, Dynamic);
		TerrainSlots.Add({Mesh, Index, Source, Dynamic.Get()});
	}
}

void ANomadsTimeWeather::UpdateTerrain()
{
	if (FMath::IsNearlyEqual(Wetness, AppliedWetness, 0.001f)
		&& FMath::IsNearlyEqual(SettledSnow, AppliedSnow, 0.001f))
	{
		return;
	}

	const FLinearColor SnowColor(0.64f, 0.72f, 0.79f);
	for (const auto& Pair : TerrainMaterials)
	{
		float Roughness = 0;
		if (Pair.Key->GetScalarParameterValue(FHashedMaterialParameterInfo(RoughnessParameter), Roughness))
		{
			Pair.Value->SetScalarParameterValue(RoughnessParameter,
				FMath::Lerp(FMath::Lerp(Roughness, FMath::Min(Roughness, 0.55f), Wetness), 0.83f, SettledSnow * 0.5f));
		}
		for (const FName& Parameter : TerrainColors)
		{
			FLinearColor Base;
			if (Pair.Key->GetVectorParameterValue(FHashedMaterialParameterInfo(Parameter), Base))
			{
				const float SnowAmount = Parameter == TerrainColors[1] ? 0.0f : SettledSnow * 0.5f;
				const float WetScale = 1.0f - Wetness * 0.16f;
				FLinearColor Color = FMath::Lerp(FLinearColor(Base.R * WetScale, Base.G * WetScale, Base.B * WetScale, Base.A),
					SnowColor, SnowAmount);
				Color.A = Base.A;
				Pair.Value->SetVectorParameterValue(Parameter, Color);
			}
		}
	}
	AppliedWetness = Wetness;
	AppliedSnow = SettledSnow;
}

void ANomadsTimeWeather::RestoreTerrain()
{
	for (const FTerrainSlot& Slot : TerrainSlots)
	{
		if (UStaticMeshComponent* Mesh = Slot.Mesh.Get())
		{
			if (Mesh->GetMaterial(Slot.Index) == Slot.WeatherMaterial.Get())
			{
				Mesh->SetMaterial(Slot.Index, Slot.Original.Get());
			}
		}
	}
}

void ANomadsTimeWeather::RegisterCampfire(AActor* Fire)
{
	if (!IsValid(Fire) || Fire->GetWorld() != GetWorld() || Campfires.Contains(TWeakObjectPtr<AActor>(Fire))
		|| !Fire->GetRootComponent() || CampfireRadius <= 0 || CampfireIntensity <= 0)
	{
		return;
	}
	if (const ANomadsEnvProp* Prop = Cast<ANomadsEnvProp>(Fire); Prop && !Prop->IsLightSource())
	{
		return;
	}
	Campfires.Add(Fire);
	// Authored fire lights take precedence over the automatic light for mesh-only fires.
	if (Fire->FindComponentByClass<ULocalLightComponent>())
	{
		return;
	}

	// Place the source above the campfire mesh so larger fires do not shadow their own light.
	FBox FireBounds(ForceInit);
	const float Size = MeasureCampfire(*Fire, FireBounds);
	if (!FireBounds.IsValid)
	{
		FireBounds = Fire->GetComponentsBoundingBox(true);
	}
	FVector LightPosition = Fire->GetActorLocation() + FVector(0, 0, 80);
	if (FireBounds.IsValid)
	{
		LightPosition.Z = FMath::Max(LightPosition.Z, FireBounds.Max.Z + 20.0);
	}
	UPointLightComponent* Light = NewObject<UPointLightComponent>(Fire, NAME_None, RF_Transient);
	Light->SetupAttachment(Fire->GetRootComponent());
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetRelativeLocation(Fire->GetRootComponent()->GetComponentTransform().InverseTransformPosition(LightPosition));
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(CampfireIntensity * FMath::Square(Size) * GetCampfireExposureScale());
	Light->SetAttenuationRadius(CampfireRadius * Size);
	Light->SetLightColor(FLinearColor(1.0f, 0.38f, 0.10f));
	Light->SetCastShadows(true);
	Light->RegisterComponent();
	CampfireLights.Add({ Light, Size });
}

void ANomadsTimeWeather::ForEachLight(TFunctionRef<void(const FVector&, float)> Visit) const
{
	for (const TWeakObjectPtr<AActor>& Weak : Campfires)
	{
		const AActor* Fire = Weak.Get();
		if (!Fire)
		{
			continue;
		}
		// Both our own campfire light and a light authored on the fire actor are components of it.
		TInlineComponentArray<ULocalLightComponent*> Lights(Fire);
		for (const ULocalLightComponent* Light : Lights)
		{
			const float Radius = Light->AttenuationRadius * LitRadiusScale;
			if (Light->IsRegistered() && Light->IsVisible() && Light->Intensity > 0 && Radius > 0)
			{
				const FVector Position = Light->GetComponentLocation();
				Visit(FVector(Position.X, Position.Y, Fire->GetActorLocation().Z), Radius);
			}
		}
	}
}

bool ANomadsTimeWeather::IsLit(const FVector& Location) const
{
	bool bLit = false;
	ForEachLight([&](const FVector& Position, float Radius)
	{
		bLit |= FVector::DistSquared2D(Location, Position) <= FMath::Square(Radius);
	});
	return bLit;
}

bool ANomadsTimeWeather::FindNearestLight(const FVector& Origin, FVector& OutLocation, float& OutRadius) const
{
	double Best = TNumericLimits<double>::Max();
	OutLocation = FVector::ZeroVector;
	OutRadius = 0;
	ForEachLight([&](const FVector& Position, float Radius)
	{
		const double Distance = FVector::DistSquared2D(Origin, Position);
		if (Distance < Best)
		{
			Best = Distance;
			OutLocation = Position;
			OutRadius = Radius;
		}
	});
	return OutRadius > 0;
}

void ANomadsTimeWeather::StartSandFunnel(FVector Position, float Radius, float Duration)
{
	if (Position.ContainsNaN() || !FMath::IsFinite(Radius) || !FMath::IsFinite(Duration))
	{
		return;
	}
	FHitResult Ground;
	const FVector Search(0, 0, 600);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(NomadsSandFunnel), false, this);
	if (GetWorld()->LineTraceSingleByObjectType(Ground, Position + Search, Position - Search,
		FCollisionObjectQueryParams(ECC_WorldStatic), Query))
	{
		FunnelOrigin = Ground.ImpactPoint;
		FunnelRadius = FMath::Clamp(Radius, 50.0f, 600.0f);
		FunnelDuration = FMath::Max(0.0f, Duration);
		FunnelAge = 0;
	}
}

void ANomadsTimeWeather::UpdateWeatherFX(float DeltaSeconds)
{
	VisualTime += DeltaSeconds;
	FunnelAge = FMath::Min(FunnelDuration, FunnelAge + DeltaSeconds);
	FXElapsed += DeltaSeconds;
	if (FXElapsed < 1.0f / 30.0f)
	{
		return;
	}
	FXElapsed = 0;
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const APlayerCameraManager* Camera = Player ? Player->PlayerCameraManager : nullptr;
	if (!Pawn || !Camera || !Player->IsLocalController())
	{
		RainMeshes->ClearInstances();
		SnowMeshes->ClearInstances();
		DustMeshes->ClearInstances();
		return;
	}

	const FWeatherProfile Weather = EvaluateWeather(Weights);
	const float Cap = bReducedEffects ? 96.0f : 300.0f;
	const int32 RainCount = FMath::RoundToInt(Cap * Weather.Rain);
	const int32 SnowCount = FMath::RoundToInt(Cap * Weather.Snow);
	const int32 DustCount = FMath::RoundToInt(Cap * 0.35f * Weather.Dust);
	const FVector Focus = Pawn->GetActorLocation();
	const double Width = FMath::Clamp(FVector::Dist(Focus, Camera->GetCameraLocation()) * 2.4, 3200.0, 12500.0);
	const double Height = 1000.0;
	const float Gust = 1 + Weights[3] * 0.75f * FMath::Sin(VisualTime * 2.1f);
	const FVector Velocity = FVector(Wind.X, Wind.Y, 0) * Gust;
	const double LensFade = 280;
	const auto Wrap = [](double Value, double Range)
	{
		return Value - FMath::FloorToDouble(Value / Range) * Range;
	};

	if (RainCount + SnowCount + DustCount == 0 && (FunnelAge >= FunnelDuration || Weather.Dust <= UE_SMALL_NUMBER))
	{
		UpdateInstances(*RainMeshes, {});
		UpdateInstances(*SnowMeshes, {});
		UpdateInstances(*DustMeshes, {});
		return;
	}

	TArray<FTransform> Rain;
	TArray<FTransform> Snow;
	TArray<FTransform> Dust;
	FRandomStream Random(WeatherSeed);
	const auto Fill = [&](TArray<FTransform>& Output, int32 Count, FVector Flow, FVector Scale, double BaseHeight)
	{
		Output.Reserve(Count);
		const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector, -Flow.GetSafeNormal());
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector Phase(Random.GetFraction() * Width, Random.GetFraction() * Width, Random.GetFraction() * Height);
			const FVector Advected = Phase + Flow * VisualTime;
			const FVector Origin = Focus - FVector(Width * 0.5, Width * 0.5, 0);
			const FVector Position(
				Origin.X + Wrap(Advected.X - Origin.X, Width),
				Origin.Y + Wrap(Advected.Y - Origin.Y, Width),
				Focus.Z + BaseHeight + Wrap(Advected.Z, Height));
			const double Distance = FVector::Dist(Position, Camera->GetCameraLocation());
			const float Fade = Ease((Distance - LensFade) / 170.0);
			Output.Emplace(Rotation, Position, Scale * Fade);
		}
	};
	Fill(Rain, RainCount, Velocity + FVector(0, 0, -1150), FVector(0.013, 0.013, 0.55 + Weights[3] * 0.65), -220);
	Fill(Snow, SnowCount, Velocity * 0.45 + FVector(0, 0, -160), FVector(0.042, 0.042, 0.025), -220);
	Fill(Dust, DustCount, Velocity * 1.6 + FVector(0, 0, 30), FVector(0.07, 0.035, 0.025), -230);

	if (FunnelAge < FunnelDuration && Weather.Dust > UE_SMALL_NUMBER)
	{
		const float Fade = Ease(FunnelAge / 2) * Ease((FunnelDuration - FunnelAge) / 2) * Weather.Dust;
		const int32 Count = bReducedEffects ? 46 : 100;
		const float Spin = VisualTime * (bReducedEffects ? 0.8f : 2.0f);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float HeightFraction = static_cast<float>(Index) / Count;
			const float Angle = HeightFraction * 8 * PI + Spin;
			const float WidthFraction = 0.13f + HeightFraction * 0.87f;
			const FVector Radial(FMath::Cos(Angle), FMath::Sin(Angle), 0);
			const FVector Tangent(-Radial.Y, Radial.X, 0);
			const FVector Position = FunnelOrigin + Radial * FunnelRadius * WidthFraction
				+ FVector(0, 0, 15 + 950 * HeightFraction) + Velocity * (0.3 * HeightFraction * HeightFraction);
			const float CameraFade = Ease((FVector::Dist(Position, Camera->GetCameraLocation()) - 180.0) / 450.0);
			Dust.Emplace(Tangent.Rotation(), Position,
				FVector(0.55 + HeightFraction * 0.6, 0.12, 0.10) * Fade * CameraFade);
		}
	}

	UpdateInstances(*RainMeshes, Rain);
	UpdateInstances(*SnowMeshes, Snow);
	UpdateInstances(*DustMeshes, Dust);
}

bool UNomadsTimeWeatherSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UNomadsTimeWeatherSubsystem::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	if (World.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	TActorIterator<ANomadsTimeWeather> It(&World);
	if (It)
	{
		ANomadsTimeWeather* Owner = *It;
		for (++It; It; ++It)
		{
			// Authored worlds should contain a single rig. Keep a stable choice.
			if (It->GetPathName() < Owner->GetPathName())
			{
				Owner = *It;
			}
		}
		for (TActorIterator<ANomadsTimeWeather> Other(&World); Other; ++Other)
		{
			if (*Other != Owner)
			{
				Other->Destroy();
				UE_LOG(LogTemp, Warning, TEXT("Nomads time/weather: duplicate rig discarded for this play session."));
			}
		}
		return;
	}
	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags |= RF_Transient;
	World.SpawnActor<ANomadsTimeWeather>(Spawn);
}
