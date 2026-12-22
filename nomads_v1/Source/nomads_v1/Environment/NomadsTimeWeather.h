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
	float DaySeconds = 600;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock")
	float ClockRate = 1;
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category="Clock")
	bool bHoldClock = false;
	UPROPERTY(EditAnywhere, Category="Clock") TArray<FNomadsClockKey> ClockKeys;
	UPROPERTY(EditAnywhere, Config, Category="Clock")
	float NightEV100 = 1;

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
	UPROPERTY(EditAnywhere, Category="Weather")
	TObjectPtr<UMaterialParameterCollection> SurfaceParameters;

	UPROPERTY(EditAnywhere, Config, Category="Campfire", meta=(ClampMin="0"))
	float CampfireRadius = 950;
	UPROPERTY(EditAnywhere, Config, Category="Campfire", meta=(ClampMin="0"))
	float CampfireIntensity = 1250;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Clock") float Hour = 12;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weather") float Wetness = 0;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weather") float SettledSnow = 0;

	UFUNCTION(BlueprintCallable, Category="Clock") void SetHour(float NewHour);
	UFUNCTION(BlueprintCallable, Category="Weather")
	void SetWeather(ENomadsWeather Target, float Intensity = 1, float BlendSeconds = -1);
	UFUNCTION(BlueprintCallable, Category="Weather")
	void StartSandFunnel(FVector Position, float Radius = 275, float Duration = 30);
	UFUNCTION(BlueprintCallable, Category="Campfire")
	void RegisterCampfire(AActor* Fire);

private:
	void BindRig();
	void UpdateEnvironment();
	void UpdateWeatherFX(float DeltaSeconds);
	void RegisterLevelArt(ULevel* Level, UWorld* World);
	void RegisterTerrain(UStaticMeshComponent* Mesh);
	void UpdateTerrain();
	void RestoreTerrain();

	UPROPERTY() TObjectPtr<UPostProcessComponent> NightGrade;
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
	TArray<TWeakObjectPtr<class UPointLightComponent>> CampfireLights;
	TArray<TWeakObjectPtr<AActor>> Campfires;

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
