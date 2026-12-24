#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NomadGeneticsTypes.h"
#include "NomadBipedLookup.generated.h"

class USkeletalMesh;
class UAnimSequence;
class UNomadMorphLibrary;
struct FRandomStream;

/** One choice: "this body part with this trait looks like this mesh". */
USTRUCT(BlueprintType)
struct FNomadBipedMeshRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Row")
	ENomadBodyPart BodyPart = ENomadBodyPart::Head;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Row", meta = (GetOptions = "GetTraitIdOptions"))
	FName TraitId;

	/** Skeletal mesh on the shared biped skeleton. Empty = reported as missing, the slot stays empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Row")
	TObjectPtr<USkeletalMesh> Mesh;
};

/** Fitted assets for one baked head on the shared biped rig. Each set is a single mesh. */
USTRUCT(BlueprintType)
struct FNomadBipedHeadSetRow
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Head Sets")
	TObjectPtr<USkeletalMesh> CleanHead;

	UPROPERTY(EditAnywhere, Category = "Head Sets")
	TObjectPtr<USkeletalMesh> Native;

	UPROPERTY(EditAnywhere, Category = "Head Sets")
	TObjectPtr<USkeletalMesh> Crescent;

	UPROPERTY(EditAnywhere, Category = "Head Sets")
	TObjectPtr<USkeletalMesh> LeafCrescent;
};

UENUM()
enum class ENomadDogFanDemo : uint8
{
	Disabled,
	Folded,
	Spread,
	Cycle
};

/** One authored fit for the Dog Fan study mix. Use a duplicate lookup for the demo. */
USTRUCT()
struct FNomadDogFanFit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Dog Fan")
	ENomadDogFanDemo Demo = ENomadDogFanDemo::Disabled;

	/** The audited original Dog torso from Rows. Painted copies follow the same Chest frame. */
	UPROPERTY(EditAnywhere, Category = "Dog Fan")
	TObjectPtr<USkeletalMesh> HostTorso;

	UPROPERTY(EditAnywhere, Category = "Dog Fan")
	TObjectPtr<USkeletalMesh> PairMesh;

	UPROPERTY(EditAnywhere, Category = "Dog Fan")
	TObjectPtr<UAnimSequence> FoldSpreadAnimation;

	/** Import-axis and fit correction relative to the host Chest bone. */
	UPROPERTY(EditAnywhere, Category = "Dog Fan")
	FTransform ChestRelativeTransform = FTransform::Identity;
};

/** A genetic pair has its own joints. Each supported torso supplies a local Chest mount. */
USTRUCT(BlueprintType)
struct FNomadWingSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Wings")
	TObjectPtr<USkeletalMesh> PairMesh;

	/** Held at its first frame (folded). */
	UPROPERTY(EditAnywhere, Category = "Wings")
	TObjectPtr<UAnimSequence> FoldSpreadAnimation;

	UPROPERTY(EditAnywhere, Category = "Wings")
	TMap<FName, FTransform> ChestMounts;
};

/** What the assembler decided for one body part. */
struct FNomadBipedChoice
{
	ENomadBodyPart Part = ENomadBodyPart::Head;
	FName TraitId;               // NAME_None = no gene on this part
	USkeletalMesh* Mesh = nullptr; // null = nothing to show (no gene, or no mesh mapped)
};

/**
 * THE editable lookup for the biped proof: (body part + trait Id) -> skeletal mesh, seven parts x three choices,
 * plus the settings of the shared rig (walk, standing pose, placement). Used by the gen tool preview and map units alike.
 * Create: Content Browser > Miscellaneous > Data Asset > NomadBipedLookup, then press "Populate Proof Rows".
 */
UCLASS(BlueprintType)
class NOMADS_V1_API UNomadBipedLookup : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Part + trait -> mesh. Mesh references live only here, never in the randomiser. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lookup")
	TArray<FNomadBipedMeshRow> Rows;

	/** Keyed by baked Head trait. Only add rows for audited clean heads and fitted sets. */
	UPROPERTY(EditAnywhere, Category = "Head Sets")
	TMap<FName, FNomadBipedHeadSetRow> HeadSets;

	TArray<FName> GetHeadSetOptions(const TArray<FNomadGene>& Genes) const;
	void RollHeadSet(TArray<FNomadGene>& Genes, FRandomStream& Stream) const;

	/** Resolve a complete replacement, or clear both outputs so the caller keeps the baked head. */
	bool ResolveHeadSet(const TArray<FNomadGene>& Genes, FName Id, USkeletalMesh*& OutClean, USkeletalMesh*& OutSet) const;

	UPROPERTY(EditAnywhere, Category = "Dog Fan")
	FNomadDogFanFit DogFan;

	/** Wings trait ID to paired mesh and supported mounts. Empty in older lookups. */
	UPROPERTY(EditAnywhere, Category = "Wings")
	TMap<FName, FNomadWingSet> WingSets;

	/** Looping walk-in-place. Played on the Torso (the leader); the other six parts copy its pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig")
	TObjectPtr<UAnimSequence> WalkAnimation;

	/** Standing frame, shown when the unit is (nearly) still. Empty = the mesh's reference pose. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig")
	TObjectPtr<UAnimSequence> StandingAnimation;

	/** Ground speed (cm/s) the walk cycle was authored at. Playback rate = unit speed / this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig", meta = (ClampMin = 1, Units = "cm/s"))
	float AuthoredWalkSpeed = 400.0f;

	/** Below this ground speed (cm/s) the unit shows the standing frame instead of the walk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig", meta = (ClampMin = 0, Units = "cm/s"))
	float StandingSpeedThreshold = 10.0f;

	/** Where the full-body meshes sit relative to the FEET (cm). Z up; the rig lowers it to the capsule bottom for you. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig")
	FVector MeshOffset = FVector::ZeroVector;

	/** Yaw (degrees) to turn the meshes so their forward matches the unit's forward. UE mannequins usually need -90. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig")
	float MeshYaw = -90.0f;

	/** Coat morphs (palettes, markings, painted part copies): DA_NomadMorphs. Empty = every nomad keeps its original art. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morph")
	TObjectPtr<UNomadMorphLibrary> MorphLibrary;

	/** Mesh for a part + trait, or null. */
	USkeletalMesh* FindMesh(ENomadBodyPart Part, FName TraitId) const;

	/** Fills 7 rows (Head, Torso, arms, legs, Tail) x (Cat, Dog, Rabbit) with empty meshes. Keeps meshes already set on matching rows. */
	UFUNCTION(CallInEditor, Category = "Lookup")
	void PopulateProofRows();

	UFUNCTION()
	TArray<FName> GetTraitIdOptions() const { return { FName("Cat"), FName("Dog"), FName("Rabbit") }; }
};

/** The seven parts the biped is made of, in a fixed order (Torso = leader). */
namespace NomadBiped
{
	/** Separate deterministic domain for the first accessory roll format. */
	inline constexpr uint32 HeadSetSeedDomain = 0x54313901u;

	/** The same lowest filled slot used by the biped assembler. */
	NOMADS_V1_API int32 FindPrimaryGeneIndex(const TArray<FNomadGene>& Genes, ENomadBodyPart Part);

	/** Where the gen tool looks for the proof data (map units use the assets assigned on BP_NomadsUnit instead). */
	inline const TCHAR* ProofConfigPath = TEXT("/Game/Nomads/Data/DA_NomadGeneticsProof.DA_NomadGeneticsProof");
	inline const TCHAR* LookupPath = TEXT("/Game/Nomads/Data/DA_NomadBipedLookup.DA_NomadBipedLookup");

	NOMADS_V1_API const TArray<ENomadBodyPart>& GetParts();

	/**
	 * The seven base choices are in GetParts order. Assembly opts into the appended accessory
	 * choice. Morph generation uses the base choices so its marking eligibility and draws stay stable.
	 * OutMissing gets one "Part / Trait" line for every gene whose mesh is not mapped, so the tool and the log can name it.
	 */
	NOMADS_V1_API void Resolve(const TArray<FNomadGene>& Genes, const UNomadBipedLookup* Lookup, TArray<FNomadBipedChoice>& OutChoices, TArray<FString>& OutMissing, bool bIncludeHeadSet = false);
}
