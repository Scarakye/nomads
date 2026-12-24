#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "NomadsDiscovery.generated.h"

class ANomadsTimeWeather;
class ANomadsUnit;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UTexture2D;

/** A round part of the map that isn't covered by the fog, seen from above. */
struct FNomadsFogCircle
{
	FVector2D Centre = FVector2D::ZeroVector;
	float Radius = 0.0f;
};

/**
 * Fog of war. The map is dark except around living nomads (seen now) and around places a living nomad remembers (dimmed).
 *   - The list of circles (Seen, Remembered) is the truth: the picture AND the mouse use it, so what you can see you can click.
 *   - The picture: the circles are painted into a small visibility texture of the map, and the material M_FogOfWar on the
 *     player's camera darkens every pixel with it. No material = no fog (everything visible, one warning).
 *   - It also gives each nomad its look around (UNomadsMemoryComponent::Look).
 * Spawned at play start by UNomadsDiscoverySubsystem on maps with the Nomads game mode. Notes: Notes/discovery-memory.md.
 */
UCLASS(Blueprintable, Config = Game)
class NOMADS_V1_API ANomadsDiscovery : public AActor
{
	GENERATED_BODY()

public:
	ANomadsDiscovery();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** The fog of this world, or null if the map has none. */
	UFUNCTION(BlueprintPure, Category = "Discovery", meta = (WorldContext = "WorldContext"))
	static ANomadsDiscovery* Get(const UObject* WorldContext);

	/** Can the player see this spot: seen now, remembered, or no fog at all. Height is ignored. */
	UFUNCTION(BlueprintPure, Category = "Discovery", meta = (WorldContext = "WorldContext"))
	static bool CanSeePoint(const UObject* WorldContext, FVector Point);

	/** Can the player see any part of this actor. */
	UFUNCTION(BlueprintPure, Category = "Discovery", meta = (WorldContext = "WorldContext"))
	static bool CanSeeActor(const UObject* WorldContext, const AActor* Actor);

	/** A living nomad sees this spot right now (memories and the cheat don't count). */
	UFUNCTION(BlueprintPure, Category = "Discovery")
	bool IsSeenNow(FVector Point) const;

	/** How far this nomad sees at this moment (cm): less at night, unless it stands in a light. */
	UFUNCTION(BlueprintPure, Category = "Discovery")
	float GetVisionRadius(const ANomadsUnit* Nomad) const;

	/** Cheat: show the whole map. Nomads still only remember what they see themselves. */
	UFUNCTION(BlueprintCallable, Category = "Discovery")
	void SetRevealAll(bool bNewRevealAll);

	UFUNCTION(BlueprintPure, Category = "Discovery")
	bool IsRevealAll() const { return bRevealAll; }

protected:
	/** By day, and at night inside a light. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Vision", meta = (ClampMin = 0, Units = "cm"))
	float VisionRadius = 1500.0f;

	/** At night outside every light. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Vision", meta = (ClampMin = 0, Units = "cm"))
	float NightVisionRadius = 400.0f;

	/** Circle that stays visible around a remembered place. Things larger than this use their own size. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Vision", meta = (ClampMin = 0, Units = "cm"))
	float MemoryRadius = 500.0f;

	/** Seconds (real time) between two looks. Lower = smoother edges while walking, more work. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Vision", meta = (ClampMin = 0.02, Units = "s"))
	float LookInterval = 0.1f;

	/** Brightness of remembered places (0 = black, 1 = as if seen). */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Fog", meta = (ClampMin = 0, ClampMax = 1))
	float RememberedBrightness = 0.28f;

	/** How much colour dimmed places lose (0 = none, 1 = grey). */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Fog", meta = (ClampMin = 0, ClampMax = 1))
	float RememberedGrey = 1.0f;

	/** Width of the fade inside a sight or memory circle, capped at 60% of its radius. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Fog", meta = (ClampMin = 1, Units = "cm"))
	float EdgeSoftness = 710.0f;

	/** Where moonlit colour finishes fading. Cannot extend a nomad's actual vision. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Fog", meta = (ClampMin = 0, Units = "cm"))
	float MoonColourRadius = 300.0f;

	/** Seconds (real time) to go from dark to bright or back. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadWrite, Category = "Fog", meta = (ClampMin = 0, Units = "s"))
	float FadeSeconds = 0.4f;

	/** Size on the ground of one pixel of the fog picture. Read once, at play start. */
	UPROPERTY(EditAnywhere, Config, Category = "Fog", meta = (ClampMin = 10, Units = "cm"))
	float CellSize = 32.0f;

	/** Made by Content/Python/NomadsDiscovery/setup_fog.py. */
	UPROPERTY(EditAnywhere, Category = "Fog")
	TObjectPtr<UMaterialInterface> FogMaterial;

	/** Cheat: everything visible. */
	UPROPERTY(EditAnywhere, Config, BlueprintReadOnly, Category = "Cheat")
	bool bRevealAll = false;

private:
	void CreatePicture();
	void LookAround();
	void PaintPicture();
	void PaintCircle(const FNomadsFogCircle& Circle, bool bMemory, float MoonFade);
	UFUNCTION()
	void ClearMapPicture(FIntPoint Map);
	void FadePicture(float Seconds);
	void UploadPicture();
	void AttachToCamera();

	TArray<FNomadsFogCircle> Seen;
	TArray<FNomadsFogCircle> Remembered;
	float SecondsToNextLook = 0.0f;
	mutable TWeakObjectPtr<ANomadsTimeWeather> TimeWeather;

	// R = original visibility (also used by the map edge), G = ordinary sight, B = moonlit colour.
	// Rebuilt from the living nomads at each look. Only the fade between looks is retained.
	FVector2D MapMin = FVector2D::ZeroVector;
	FIntPoint Cells = FIntPoint::ZeroValue;
	float UsedCellSize = 50.0f;
	TArray<FVector3f> Wanted;
	TArray<FVector3f> Shown;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Picture;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FogMID;

	TWeakObjectPtr<UCameraComponent> FogCamera;
};

/** Spawns the fog on maps that use the Nomads game mode (unless one is already placed in the level). */
UCLASS()
class NOMADS_V1_API UNomadsDiscoverySubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	ANomadsDiscovery* GetDiscovery() const { return Discovery.Get(); }

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& World) override;

private:
	TWeakObjectPtr<ANomadsDiscovery> Discovery;
};
