#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NomadGeneticsTypes.h"
#include "NomadBipedLookup.generated.h"

class USkeletalMesh;
class UAnimSequence;
class UNomadMorphLibrary;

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
	/** Where the gen tool looks for the proof data (map units use the assets assigned on BP_NomadsUnit instead). */
	inline const TCHAR* ProofConfigPath = TEXT("/Game/Nomads/Data/DA_NomadGeneticsProof.DA_NomadGeneticsProof");
	inline const TCHAR* LookupPath = TEXT("/Game/Nomads/Data/DA_NomadBipedLookup.DA_NomadBipedLookup");

	NOMADS_V1_API const TArray<ENomadBodyPart>& GetParts();

	/**
	 * THE shared translate function: genes -> one mesh choice per biped part (always 7 entries, in GetParts order).
	 * OutMissing gets one "Part / Trait" line for every gene whose mesh is not mapped, so the tool and the log can name it.
	 */
	NOMADS_V1_API void Resolve(const TArray<FNomadGene>& Genes, const UNomadBipedLookup* Lookup, TArray<FNomadBipedChoice>& OutChoices, TArray<FString>& OutMissing);
}
