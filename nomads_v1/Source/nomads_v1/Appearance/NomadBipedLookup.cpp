#include "NomadBipedLookup.h"

namespace NomadBiped
{
	const TArray<ENomadBodyPart>& GetParts()
	{
		// Torso first: it is the leader the other six follow.
		static const TArray<ENomadBodyPart> Parts = {
			ENomadBodyPart::Torso, ENomadBodyPart::Head, ENomadBodyPart::LeftArm, ENomadBodyPart::RightArm,
			ENomadBodyPart::LeftLeg, ENomadBodyPart::RightLeg, ENomadBodyPart::Tail };
		return Parts;
	}

	void Resolve(const TArray<FNomadGene>& Genes, const UNomadBipedLookup* Lookup, TArray<FNomadBipedChoice>& OutChoices, TArray<FString>& OutMissing)
	{
		OutChoices.Reset();
		OutMissing.Reset();
		for (const ENomadBodyPart Part : GetParts())
		{
			FNomadBipedChoice Choice;
			Choice.Part = Part;
			// The proof uses one slot per part: the lowest filled slot decides.
			const FNomadGene* Gene = nullptr;
			for (const FNomadGene& G : Genes)
			{
				if (G.BodyPart == Part && (!Gene || G.SlotIndex < Gene->SlotIndex))
				{
					Gene = &G;
				}
			}
			if (Gene)
			{
				Choice.TraitId = Gene->TraitId;
				Choice.Mesh = Lookup ? Lookup->FindMesh(Part, Gene->TraitId) : nullptr;
				if (!Choice.Mesh)
				{
					OutMissing.Add(FString::Printf(TEXT("%s / %s"),
						*StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Part)).ToString(), *Gene->TraitId.ToString()));
				}
			}
			OutChoices.Add(Choice);
		}
	}
}

USkeletalMesh* UNomadBipedLookup::FindMesh(ENomadBodyPart Part, FName TraitId) const
{
	for (const FNomadBipedMeshRow& Row : Rows)
	{
		if (Row.BodyPart == Part && Row.TraitId == TraitId)
		{
			return Row.Mesh;
		}
	}
	return nullptr;
}

void UNomadBipedLookup::PopulateProofRows()
{
	TArray<FNomadBipedMeshRow> Old = Rows;
	Rows.Reset();
	for (const ENomadBodyPart Part : NomadBiped::GetParts())
	{
		for (const TCHAR* Trait : { TEXT("Cat"), TEXT("Dog"), TEXT("Rabbit") })
		{
			FNomadBipedMeshRow Row;
			Row.BodyPart = Part;
			Row.TraitId = FName(Trait);
			if (const FNomadBipedMeshRow* Prev = Old.FindByPredicate([&](const FNomadBipedMeshRow& R) { return R.BodyPart == Part && R.TraitId == Row.TraitId; }))
			{
				Row.Mesh = Prev->Mesh;
			}
			Rows.Add(Row);
		}
	}
	Modify();
}
