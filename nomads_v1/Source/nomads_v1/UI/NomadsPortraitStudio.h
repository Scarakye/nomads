#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Appearance/NomadBipedRig.h"
#include "NomadsPortraitSettings.h"
#include "NomadsPortraitStudio.generated.h"

class ANomadsUnit;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UStaticMeshComponent;
class UTextureRenderTarget2D;

/**
 * The hidden "photo studio" behind the Character Panel portrait (Notes/portrait.md).
 * Holds a copy of ONE nomad's biped body (FNomadBipedRig: the same 7-part assembly the units use, built from that nomad's genes,
 * standing pose), a plain backdrop, a key and a fill light, and a scene capture camera that redraws RenderTarget every frame
 * while a nomad is shown. The HUD draws RenderTarget in the portrait square.
 * Spawned by UNomadsHudWidget far above the map. Its parts are drawn by scene captures only, its capture draws only its own
 * parts, and its lights only reach the capture's view (view lighting channel 1), so the gameplay view is untouched.
 */
UCLASS(NotPlaceable, Transient)
class NOMADS_V1_API ANomadsPortraitStudio : public AActor
{
	GENERATED_BODY()

public:
	ANomadsPortraitStudio();

	/** Takes the tuning (camera, lights, backdrop, exposure). Applied at once if the studio is already running. */
	void SetSettings(const FNomadsPortraitSettings& InSettings);

	/**
	 * Shows this nomad (null = nobody: the capture pauses). Rebuilds the copy only when the nomad or its genes changed.
	 * Returns false when it cannot (no genes or no biped body): the HUD then shows its old colour square.
	 */
	bool ShowNomad(const ANomadsUnit* Unit);

	/**
	 * Shows a resource instead: copies its visible static meshes, scaled to fit the picture when first shown, so it still
	 * shrinks in the picture as it is gathered. Returns false when the resource has no visible mesh.
	 */
	bool ShowResource(const AActor* Resource);

	/** The live picture (null before BeginPlay). */
	UTextureRenderTarget2D* GetRenderTarget() const { return RenderTarget; }

protected:
	virtual void BeginPlay() override;
#if WITH_EDITOR
	/** Live tuning: edit Settings on this actor in the PIE Outliner and the picture updates at once. */
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	/** Copied from WBP_NomadsHud (HUD|Portrait) when the HUD spawns the studio. */
	UPROPERTY(EditAnywhere, Category = "Portrait")
	FNomadsPortraitSettings Settings;

private:
	/** Puts camera, body turn, backdrop and lights where Settings says, and sets the picture size and exposure. */
	void ApplySettings();

	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<USceneComponent> StudioRoot;

	/** The body copy hangs here (its origin = the feet); turned by Settings.Turn. */
	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<USceneComponent> BodyRoot;

	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<USceneCaptureComponent2D> Capture;

	/** Plain plane behind the nomad. It hangs on the camera, so it always fills the picture. */
	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<UStaticMeshComponent> Backdrop;

	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<UPointLightComponent> KeyLightComponent;

	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<UPointLightComponent> FillLightComponent;

	/** The resource copy hangs here, at the picture centre; turned by Settings.Turn. */
	UPROPERTY(VisibleAnywhere, Category = "Portrait")
	TObjectPtr<USceneComponent> ResourceRoot;

	/** Reused mesh components for the resource copy (one per mesh of the resource). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> ResourceParts;

	/** Which of the two subjects the capture sees. */
	void SetSubjectHidden(bool bHideBody, bool bHideResource);

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> RenderTarget;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BackdropMaterialInstance;

	FNomadBipedRig Rig;

	/** What the copy shows now: the nomad, and a text fingerprint of its genes (a change = rebuild). */
	TWeakObjectPtr<const ANomadsUnit> ShownUnit;
	FString ShownGenes;

	/** The resource copy shows this, fitted with this centre (in the resource's own space) and scale. */
	TWeakObjectPtr<const AActor> ShownResource;
	FVector FitCentre = FVector::ZeroVector;
	float FitScale = 1.0f;
};
