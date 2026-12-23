#pragma once

#include "CoreMinimal.h"
#include "NomadsPortraitSettings.generated.h"

class UMaterialInterface;

/** One portrait light. Its direction is measured around the nomad, as seen from the portrait camera. */
USTRUCT(BlueprintType)
struct FNomadsPortraitLight
{
	GENERATED_BODY()

	FNomadsPortraitLight() = default;
	FNomadsPortraitLight(float InYaw, float InPitch, float InIntensity, const FLinearColor& InColor)
		: Yaw(InYaw), Pitch(InPitch), Intensity(InIntensity), Color(InColor) {}

	/** Where the light comes from, in degrees: 0 = from the camera, negative = from the left of the picture, positive = from the right. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (UIMin = "-180", UIMax = "180"))
	float Yaw = 0.0f;

	/** Height of the light in degrees: positive = from above. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (ClampMin = "-89", ClampMax = "89"))
	float Pitch = 0.0f;

	/** Brightness in candelas (the light sits 2 m from the picture centre). 0 = off. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (ClampMin = "0"))
	float Intensity = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Portrait")
	FLinearColor Color = FLinearColor::White;
};

/**
 * Tuning for the live 3D portrait in the Character Panel (Notes/portrait.md, "Where to tune").
 * Edited on WBP_NomadsHud (HUD|Portrait -> Portrait). The HUD hands a copy to the portrait studio when it spawns it.
 */
USTRUCT(BlueprintType)
struct FNomadsPortraitSettings
{
	GENERATED_BODY()

	/** Picture size in pixels (square). It is drawn at HUD|Layout -> Portrait Size, so 2-3 times that stays crisp. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (ClampMin = "32", ClampMax = "2048"))
	int32 Resolution = 256;

	/** Lens angle in degrees: smaller = more zoomed in. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (ClampMin = "5", ClampMax = "120"))
	float FieldOfView = 30.0f;

	/** Camera distance from the picture centre. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (Units = "cm", ClampMin = "10"))
	float CameraDistance = 200.0f;

	/** Height of the picture centre above the nomad's feet (about 150 = head and shoulders). */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (Units = "cm"))
	float FocusHeight = 150.0f;

	/** Camera tilt in degrees: negative = looks down at the nomad. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (ClampMin = "-89", ClampMax = "89"))
	float CameraPitch = -8.0f;

	/** Nomad turn in degrees: 0 = faces the camera, 45 = three-quarter view facing left, 90 = left profile, negative = faces right. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (UIMin = "-180", UIMax = "180"))
	float Turn = 45.0f;

	/** Plain backdrop colour (the portrait lights do not change it). */
	UPROPERTY(EditAnywhere, Category = "Portrait")
	FLinearColor BackdropColor = FLinearColor(0.32f, 0.30f, 0.27f);

	/** Main light: from the side the nomad looks to, and above. */
	UPROPERTY(EditAnywhere, Category = "Portrait")
	FNomadsPortraitLight KeyLight = FNomadsPortraitLight(-45.0f, 35.0f, 12.0f, FLinearColor(1.0f, 0.94f, 0.85f));

	/** Softer light from the other side. */
	UPROPERTY(EditAnywhere, Category = "Portrait")
	FNomadsPortraitLight FillLight = FNomadsPortraitLight(60.0f, 5.0f, 4.0f, FLinearColor(0.85f, 0.92f, 1.0f));

	/** Brightness of the whole picture in stops: +1 = twice as bright. Fixed (no auto-exposure), so the backdrop keeps its colour. */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (UIMin = "-8", UIMax = "8"))
	float Exposure = -1.0f;

	/** A selected resource is scaled to fill this share of the picture (measured when it is selected). */
	UPROPERTY(EditAnywhere, Category = "Portrait", meta = (ClampMin = "0.1", ClampMax = "1.5"))
	float ResourceFill = 0.85f;

	/** Backdrop material. Needs a colour parameter named "Color"; an unlit one keeps the backdrop flat. Default = an engine unlit colour material. */
	UPROPERTY(EditAnywhere, Category = "Portrait", AdvancedDisplay)
	TSoftObjectPtr<UMaterialInterface> BackdropMaterial = TSoftObjectPtr<UMaterialInterface>(
		FSoftObjectPath(TEXT("/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial.LevelColorationUnlitMaterial")));

	/** Where the hidden portrait studio sits (far above the map; the gameplay camera never draws it anyway). */
	UPROPERTY(EditAnywhere, Category = "Portrait", AdvancedDisplay)
	FVector StudioLocation = FVector(0.0, 0.0, 100000.0);
};
