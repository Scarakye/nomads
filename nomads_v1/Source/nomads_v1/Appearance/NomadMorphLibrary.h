#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NomadGeneticsTypes.h"
#include "NomadBipedLookup.h"
#include "NomadMorphLibrary.generated.h"

class USkeletalMesh;
class UTexture2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UNomadGeneticsConfig;

/**
 * A nomad's morph record: ONE palette and ONE marking for its whole assembled body (all seven parts).
 * Empty palette = Original: the art's own colours, exactly as before morphs existed. Notes/morph-pilot.md.
 */
USTRUCT(BlueprintType)
struct NOMADS_V1_API FNomadMorphAppearance
{
	GENERATED_BODY()

	/** Palette ID from DA_NomadMorphs (e.g. Lagoon). None = Original. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	FName PaletteId;

	/** Marking ID from DA_NomadMorphs (e.g. Star). None = Plain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	FName MarkingId;

	/** Record format (1 = palette + marking). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	int32 Version = 1;

	bool IsOriginal() const { return PaletteId.IsNone(); }
};

/** Four colour roles, authored as sRGB swatches. Converted to linear once, when the shared material instance is made. */
USTRUCT(BlueprintType)
struct NOMADS_V1_API FNomadMorphPalette
{
	GENERATED_BODY()

	/** Stable ID that nomads store (never rename once used). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FName Id;

	/** Artist label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FString Label;

	/** Bump when the colours change, so portraits and saved nomads notice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette", meta = (ClampMin = 1))
	int32 Revision = 1;

	/** Main fur and joint borders (black in the mask). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Coat = FColor::White;

	/** Muzzle, bib, paws and tail tip (red in the mask). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Light = FColor::White;

	/** Ear edges, stripes and marking borders (green in the mask). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Deep = FColor::White;

	/** Ear insets, crown, cheek and cuff details (blue in the mask). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palette")
	FColor Accent = FColor::White;
};

/** One marking: a packed role mask laid out on the shared coat atlas (UV2). */
USTRUCT(BlueprintType)
struct NOMADS_V1_API FNomadMorphMarking
{
	GENERATED_BODY()

	/** Stable ID that nomads store. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Marking")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Marking")
	FString Label;

	/** The atlas layout this mask was painted for. Must equal the library's Atlas Id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Marking")
	FName AtlasId;

	/** Packed role mask, sRGB off: red = Light, green = Deep, blue = Accent, black = Coat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Marking")
	TObjectPtr<UTexture2D> Mask;
};

/** Paint data of one painted mesh copy, keyed to the existing lookup row (body part + trait). */
USTRUCT(BlueprintType)
struct NOMADS_V1_API FNomadMorphMeshProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	ENomadBodyPart BodyPart = ENomadBodyPart::Head;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	FName TraitId;

	/** Painted copy of the lookup's mesh: same skeleton, colours, UV0 and UV1, plus UV2 CoatUV and UV3 lock code. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	TObjectPtr<USkeletalMesh> Mesh;

	/** Atlas layout of this mesh's CoatUV. Must equal the library's Atlas Id. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	FName AtlasId;

	/** UV channel holding CoatUV (the material reads the library's index). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile", meta = (ClampMin = 0, ClampMax = 3))
	int32 CoatUVIndex = 2;

	/** UV channel holding the lock code (U per face: 0.125 paintable, 0.5 ink, 0.875 eye glint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile", meta = (ClampMin = 0, ClampMax = 3))
	int32 LockUVIndex = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	int32 LockEncodingVersion = 1;

	/** Markings checked on this mesh. If any visible part lacks the requested one, the whole nomad shows Plain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	TArray<FName> SupportedMarkings;

	/** Detail levels checked. A mesh with more LODs than this keeps the original art. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile", meta = (ClampMin = 1))
	int32 ValidatedLodCount = 1;
};

/** What the resolver decided for one assembled nomad (not a UObject: lives only during an Apply). */
struct FNomadMorphResult
{
	bool bActive = false;                 // false = original meshes and their own materials
	FNomadMorphAppearance Shown;          // palette + marking on screen (empty = Original)
	TArray<USkeletalMesh*> Meshes;        // per part, NomadBiped::GetParts order: painted copy, or null for a hidden part
	UMaterialInterface* Material = nullptr; // the shared instance for slot 0
	FString Status;                       // "Lagoon / Star", "Lagoon / Plain (fallback: ...)", "Original (...)"
};

/**
 * THE morph data for the pilot: palettes, markings, painted part profiles and the parent material.
 * Linked from DA_NomadBipedLookup > Morph Library, so map units, gen tool and portrait read the same data.
 */
UCLASS(BlueprintType)
class NOMADS_V1_API UNomadMorphLibrary : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Parent material (M_Nomad_Morph). Each palette + marking gets one shared instance of it, made once and never changed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Material")
	TObjectPtr<UMaterialInterface> BaseMaterial;

	/** Eyes and nose (lock code 0.5), sRGB. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Material")
	FColor InkColor = FColor(0x28, 0x20, 0x38);

	/** Eye glints (lock code 0.875), sRGB. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Material")
	FColor GlintColor = FColor(0xFF, 0xFC, 0xF3);

	/** Atlas layout the material, masks and painted meshes must all share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contract")
	FName AtlasId;

	/** UV channel the material reads CoatUV from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contract", meta = (ClampMin = 0, ClampMax = 3))
	int32 CoatUVIndex = 2;

	/** UV channel the material reads the lock code from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contract", meta = (ClampMin = 0, ClampMax = 3))
	int32 LockUVIndex = 3;

	/** Lock code format the material decodes (1 = 0.125 / 0.5 / 0.875). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contract")
	int32 LockEncodingVersion = 1;

	/** The marking used when the requested one cannot show on every visible part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morph")
	FName PlainMarkingId = FName(TEXT("Plain"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morph")
	TArray<FNomadMorphPalette> Palettes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morph")
	TArray<FNomadMorphMarking> Markings;

	/** One row per painted mesh copy (body part + trait, like the lookup rows). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morph")
	TArray<FNomadMorphMeshProfile> Profiles;

	const FNomadMorphPalette* FindPalette(FName Id) const;
	const FNomadMorphMarking* FindMarking(FName Id) const;
	const FNomadMorphMeshProfile* FindProfile(ENomadBodyPart Part, FName TraitId) const;

	/** The shared instance for a palette + marking (debug = role colours). Made on first use, then reused; never edited. */
	UMaterialInterface* GetMaterial(const FNomadMorphPalette& Palette, const FNomadMorphMarking& Marking, bool bDebugView);

private:
	/** Shared instances by palette (incl. colours + revision) + marking + view. Runtime only, never saved. */
	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MaterialCache;
};

namespace NomadMorph
{
	/**
	 * THE appearance resolver. Runs after NomadBiped::Resolve (the seven mesh choices) and decides the coat once for the
	 * whole assembly, applying the fallback order: Original <- invalid part profile / palette / material; Plain <- marking
	 * missing or unsupported on any visible part. Hidden parts are ignored. Each failure is logged once.
	 */
	NOMADS_V1_API FNomadMorphResult Resolve(const TArray<FNomadBipedChoice>& Choices, const FNomadMorphAppearance& Record, UNomadMorphLibrary* Library);

	/** Text that changes whenever the shown coat could change (record, palette colours + revision, switches). */
	NOMADS_V1_API FString Fingerprint(const FNomadMorphAppearance& Record, const UNomadMorphLibrary* Library);

	/** nomads.Morph (bit 0) and nomads.Morph.Debug (bit 1) as one number, so a rig notices a flip. */
	NOMADS_V1_API int32 SwitchState();

	/** Seed domain for morph rolls ("MORP"). Same constant as the Gen Tool's morph stream, so tool and game agree. */
	inline constexpr uint32 SeedDomain = 0x4D4F5250u;

	/**
	 * Random palette + marking from the EXISTING library (no inheritance, nothing new). Draw order = the Gen Tool's
	 * RollMorph (palette first, marking second), so the same stream + genes give the same result as the tool.
	 * Chances: Config's MorphPaletteWeights / MorphMarkingWeights when set; with an EMPTY pool every option is equally
	 * likely (palettes: every palette, never Original; markings: Plain + every marking all visible parts support).
	 * Returns an empty record (Original) when there is no library or no palette.
	 */
	NOMADS_V1_API FNomadMorphAppearance Roll(const TArray<FNomadGene>& Genes, const UNomadBipedLookup* Lookup, const UNomadGeneticsConfig* Config, FRandomStream& Stream);
}
