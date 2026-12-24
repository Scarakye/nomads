#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "NomadsTimeWeather.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class ASkyLight;
class UInstancedStaticMeshComponent;
class UMaterialParameterCollection;
class UPostProcessComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ENomadsWeather : uint8
{
	Clear, Rain, Snow, Storm, Sand
};

USTRUCT(BlueprintType)
struct FNomadsClockKey
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Hour = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Sun = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Sky = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PitchOffset = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float YawOffset = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor SunTint = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor SkyTint = FLinearColor::White;
	/** Exposure held at this hour in clear weather (EV100). One step higher = half as bright on screen. At night NightEV100 takes over. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EV100 = 0;
};

UCLASS(Blueprintable, Config=Game)
class NOMADS_V1_API ANomadsTimeWeather : public AActor
{
	GENERATED_BODY()

public:
	ANomadsTimeWeather();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UPROPERTY(EditAnywhere, Category="Rig") TObjectPtr<ADirectionalLight> Sun;
	UPROPERTY(EditAnywhere, Category="Rig") TObjectPtr<ASkyLight> Sky;
	UPROPERTY(EditAnywhere, Category="Rig") TObjectPtr<AExponentialHeightFog> Fog;

	UPROPERTY(EditAnywhere, Config, Category="Clock", meta=(ClampMin="0", ClampMax="24"))
	float StartHour = 12;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock", meta=(ClampMin="0"))
	float DaySeconds = 1200;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock")
	float ClockRate = 1;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock")
	bool bHoldClock = false;
	UPROPERTY(EditAnywhere, Category="Clock") TArray<FNomadsClockKey> ClockKeys;
	UPROPERTY(EditAnywhere, Config, Category="Clock")
	float NightEV100 = 1;
	/** Added to the clock's EV100 by day, per weather: negative = the camera opens up, because less light comes through. */
	UPROPERTY(EditAnywhere, Category="Weather")
	TMap<ENomadsWeather, float> WeatherEV100;
	/** Moonlight at night on / off (cheat button "Moonlight"). Off = black outside the campfires. Not part of the panel's Reset. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock")
	bool bMoonlight = true;
	/** Moonlight brightness, as a share of the noon sun. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock", meta=(ClampMin="0"))
	float MoonStrength = 0.15f;
	/** How steeply moonlight falls (degrees, -90 = straight down). The night's own sun angle is too flat to light the ground. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock", meta=(ClampMin="-89", ClampMax="-3"))
	float MoonPitch = -50;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock")
	FLinearColor MoonTint = FLinearColor(0.45f, 0.60f, 1.0f);

	/** "Dark" for nomads: daylight (0 = night, 1 = noon; follows the clock, not the weather) below this value.
	 *  0.5 = from about 19:00 to 03:30. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Light", meta=(ClampMin="0", ClampMax="1"))
	float DarkDaylight = 0.5f;
	/** Share of a light's reach (attenuation radius) that counts as lit: the outer rim of a light is nearly black. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Light", meta=(ClampMin="0", ClampMax="1"))
	float LitRadiusScale = 0.7f;

	UPROPERTY(EditAnywhere, Config, Category="Weather")
	ENomadsWeather StartWeather = ENomadsWeather::Clear;
	UPROPERTY(EditAnywhere, Config, Category="Weather", meta=(ClampMin="0", ClampMax="1"))
	float StartWeatherIntensity = 1;
	UPROPERTY(EditAnywhere, Config, Category="Weather", meta=(ClampMin="0"))
	float DefaultBlendSeconds = 8;
	UPROPERTY(EditAnywhere, Config, Category="Weather", meta=(ClampMin="0.01"))
	float DrySeconds = 20;
	UPROPERTY(EditAnywhere, Config, Category="Weather", meta=(ClampMin="0.01"))
	float MeltSeconds = 45;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Weather")
	FVector Wind = FVector(240, 130, 0);
	UPROPERTY(EditAnywhere, Config, Category="Weather")
	int32 WeatherSeed = 12491;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Weather")
	bool bReducedEffects = false;
	/** Materials read Wind, Wetness and SettledSnow from here. Empty = MPC_FireTrial (the particle campfire), if that exists. */
	UPROPERTY(EditAnywhere, Category="Weather")
	TObjectPtr<UMaterialParameterCollection> SurfaceParameters;

	/** Light radius of a MEDIUM campfire. Other sizes scale with the width of their mesh (Small ~0.6x, Large ~1.5x). */
	UPROPERTY(EditAnywhere, Config, Category="Campfire", meta=(ClampMin="0"))
	float CampfireRadius = 950;
	/** Brightness of a MEDIUM campfire. Other sizes get it x size squared, so a bigger circle is lit to its edge too. */
	UPROPERTY(EditAnywhere, Config, Category="Campfire", meta=(ClampMin="0"))
	float CampfireIntensity = 1250;
	/** Strength of the flame flicker on campfire lights: 1 = brightness moves between 92 % and 108 %, 0 = steady.
	 *  Off while bReducedEffects is on. The light's radius never changes. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Campfire", meta=(ClampMin="0"))
	float CampfireFlicker = 1;
	/** How bright campfire light looks on screen in daylight, as a share of the night: it adds to the sunlit ground, and at 1 it washes the ground out. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Campfire", meta=(ClampMin="0", ClampMax="1"))
	float CampfireDayShare = 0.25f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Clock") float Hour = 12;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weather") float Wetness = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weather") float SettledSnow = 0;

	UFUNCTION(BlueprintCallable, Category="Clock") void SetHour(float NewHour);
	/** Days on the game clock since the level started: 1.5 = a day and a half. Setting the hour moves it along, forward or back. */
	UFUNCTION(BlueprintPure, Category="Clock") float GetDaysElapsed() const { return static_cast<float>(FMath::Max(0.0, HoursElapsed) / 24.0); }
	/** Lets this many days pass at once, for tests and cheats. The hour changes by the part of a day only. */
	UFUNCTION(BlueprintCallable, Category="Clock") void SkipDays(float Days);
	UFUNCTION(BlueprintCallable, Category="Weather")
	void SetWeather(ENomadsWeather Target, float Intensity = 1, float BlendSeconds = -1);
	UFUNCTION(BlueprintCallable, Category="Weather")
	void StartSandFunnel(FVector Position, float Radius = 275, float Duration = 30);
	UFUNCTION(BlueprintCallable, Category="Campfire")
	void RegisterCampfire(AActor* Fire);

	// ---- The light question (night behaviour, Notes/hud-world.md). Uses the registered campfires' lights. ----
	/** Share of the moon effect at this hour. Affects the light and its colour fade in fog only. */
	float GetMoonlightFade() const;
	/** True when daylight is below DarkDaylight. */
	UFUNCTION(BlueprintPure, Category="Light") bool IsDark() const { return Daylight < DarkDaylight; }
	/** True when Location is inside a light (measured flat, height ignored). Says nothing about daylight. */
	UFUNCTION(BlueprintPure, Category="Light") bool IsLit(const FVector& Location) const;
	/** The light closest to Origin: a point on the ground at the light, and its lit radius (cm). False = no light on the map. */
	UFUNCTION(BlueprintCallable, Category="Light")
	bool FindNearestLight(const FVector& Origin, FVector& OutLocation, float& OutRadius) const;

	// ---- Runtime hooks for the cheat panel (UI/NomadsHudWidget, Notes/weather-panel.md) ----
	/** Like SetWeather with no blend, AND the ground jumps straight to its final wet / snowy state (normal weather
	 *  changes still build wetness and snow up slowly). Clear dries the ground at once. */
	UFUNCTION(BlueprintCallable, Category="Weather")
	void SetWeatherInstant(ENomadsWeather Target, float Intensity = 1);
	/** The weather and intensity last asked for with SetWeather (what the panel highlights). */
	UFUNCTION(BlueprintPure, Category="Weather") ENomadsWeather GetWeatherTarget() const { return TargetWeather; }
	UFUNCTION(BlueprintPure, Category="Weather") float GetWeatherIntensity() const { return TargetIntensity; }
	/** The exposure held right now (EV100): follows the clock and the weather, never what is on screen. */
	UFUNCTION(BlueprintPure, Category="Clock") float GetHeldEV100() const { return HeldEV100; }
	/** Campfire lights are dimmed by this: 1 = full, at night. By day it evens out the more open exposure, times CampfireDayShare. */
	UFUNCTION(BlueprintPure, Category="Campfire") float GetCampfireExposureScale() const;
	/** Pushes CampfireRadius / CampfireIntensity onto the campfire lights that already exist (they were only read
	 *  when each light was created). Lights authored on the campfire actor itself are not touched. */
	UFUNCTION(BlueprintCallable, Category="Campfire")
	void ApplyCampfireSettings();
	/** Puts every setting the panel can change back to what it was when play started (hour, clock, weather, wind, campfire). */
	UFUNCTION(BlueprintCallable, Category="Clock")
	void ResetToStartSettings();

private:
	/** Calls Visit(ground point, lit radius) for every light of a registered campfire that is switched on. */
	void ForEachLight(TFunctionRef<void(const FVector&, float)> Visit) const;
	/** Every tick: campfire light brightness = its size-scaled CampfireIntensity x GetCampfireExposureScale x a small wave on real time. */
	void UpdateCampfireFlicker();
	void BindRig();
	void UpdateEnvironment();
	void UpdateWeatherFX(float DeltaSeconds);
	void RegisterLevelArt(ULevel* Level, UWorld* World);
	void RegisterTerrain(UStaticMeshComponent* Mesh);
	void UpdateTerrain();
	void RestoreTerrain();

	UPROPERTY() TObjectPtr<UPostProcessComponent> HeldExposure; // always on: no automatic exposure, day or night
	UPROPERTY() TObjectPtr<UPostProcessComponent> NightGrade;   // fades in with the dark
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> RainMeshes;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SnowMeshes;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> DustMeshes;

	struct FOutlineBinding
	{
		TWeakObjectPtr<class APostProcessVolume> Volume;
		TWeakObjectPtr<UObject> Material;
		float Weight = 0;
	};
	TArray<FOutlineBinding> Outlines;

	struct FTerrainSlot
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		int32 Index = 0;
		TWeakObjectPtr<UMaterialInterface> Original;
		TWeakObjectPtr<UMaterialInstanceDynamic> WeatherMaterial;
	};
	TArray<FTerrainSlot> TerrainSlots;
	UPROPERTY() TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInstanceDynamic>> TerrainMaterials;
	float AppliedWetness = -1;
	float AppliedSnow = -1;
	FDelegateHandle LevelAddedHandle;
	/** A light made by this class, with its fire's size compared to a Medium campfire (1 = Medium). */
	struct FCampfireLight
	{
		TWeakObjectPtr<class UPointLightComponent> Light;
		float Size = 1;
	};
	TArray<FCampfireLight> CampfireLights;
	TArray<TWeakObjectPtr<AActor>> Campfires;

	// What the panel's Reset restores: a copy of the settings taken at the end of BeginPlay.
	struct FStartSettings
	{
		float Hour = 12;
		float DaySeconds = 1200;
		float ClockRate = 1;
		bool bHoldClock = false;
		float NightEV100 = 1;
		ENomadsWeather Weather = ENomadsWeather::Clear;
		float Intensity = 1;
		FVector Wind = FVector::ZeroVector;
		bool bReducedEffects = false;
		float DrySeconds = 20;
		float MeltSeconds = 45;
		float CampfireRadius = 950;
		float CampfireIntensity = 1250;
	};
	FStartSettings StartSettings;
	bool bStartSettingsSaved = false;
	double HoursElapsed = 0; // on the game clock, since the level started
	ENomadsWeather TargetWeather = ENomadsWeather::Clear;
	float TargetIntensity = 1;

	FRotator SunRotation;
	FLinearColor SunColor = FLinearColor::White;
	FLinearColor SkyColor = FLinearColor::White;
	float SunIntensity = 0;
	float SkyIntensity = 0;
	float SunAngle = 0;
	bool bSunWasAtmospheric = false;
	bool bRigBound = false;
	bool bOwnsFog = false;
	float FogDensity = 0;
	float FogOpacity = 0;
	float FogStart = 0;
	FLinearColor FogColor = FLinearColor::Black;
	bool bFogWasVolumetric = false;

	static constexpr int32 ProfileCount = 5;
	float Weights[ProfileCount] = {1, 0, 0, 0, 0};
	float From[ProfileCount] = {1, 0, 0, 0, 0};
	float To[ProfileCount] = {1, 0, 0, 0, 0};
	float BlendElapsed = 0;
	float BlendDuration = 0;
	float VisualTime = 0;
	float Daylight = 1;
	float HeldEV100 = 0;
	float Dark = 0; // 1 = full night, 0 = day: fades the night's exposure, grade and campfire brightness
	float FXElapsed = 0;
	FVector FunnelOrigin = FVector::ZeroVector;
	float FunnelRadius = 0;
	float FunnelAge = 0;
	float FunnelDuration = 0;
};

UCLASS()
class NOMADS_V1_API UNomadsTimeWeatherSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& World) override;
};
