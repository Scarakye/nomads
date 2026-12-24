#include "NomadBipedLookup.h"
#include "NomadMorphLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "Math/RandomStream.h"

namespace
{
	const FName BareHeadSet(TEXT("Bare"));
	const FName CrescentHeadSet(TEXT("Crescent"));
	const FName LeafCrescentHeadSet(TEXT("LeafCrescent"));
	const FName LegacyHeadSet(TEXT("Legacy"));

	FName NativeHeadSet(FName Head)
	{
		return FName(*(Head.ToString() + TEXT("_Native")));
	}

	FName BareHeadProfile(FName Head)
	{
		return FName(*(Head.ToString() + TEXT("_Bare")));
	}

	bool IsHeadSetMeshCompatible(const USkeletalMesh* Mesh, const USkeletalMesh* Torso)
	{
		static const FName HeadBone(TEXT("Head"));
		return Mesh && Torso && Torso->GetSkeleton() && Mesh->GetSkeleton() == Torso->GetSkeleton()
			&& Mesh->GetRefSkeleton().FindBoneIndex(HeadBone) != INDEX_NONE;
	}
}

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

	int32 FindPrimaryGeneIndex(const TArray<FNomadGene>& Genes, ENomadBodyPart Part)
	{
		int32 Index = INDEX_NONE;
		for (int32 i = 0; i < Genes.Num(); ++i)
		{
			if (Genes[i].BodyPart == Part && (Index == INDEX_NONE || Genes[i].SlotIndex < Genes[Index].SlotIndex))
			{
				Index = i;
			}
		}
		return Index;
	}

	void Resolve(const TArray<FNomadGene>& Genes, const UNomadBipedLookup* Lookup, TArray<FNomadBipedChoice>& OutChoices, TArray<FString>& OutMissing, bool bIncludeHeadSet)
	{
		OutChoices.Reset();
		OutMissing.Reset();
		for (const ENomadBodyPart Part : GetParts())
		{
			FNomadBipedChoice Choice;
			Choice.Part = Part;
			// The proof uses one slot per part: the lowest filled slot decides.
			const int32 Index = FindPrimaryGeneIndex(Genes, Part);
			if (Index != INDEX_NONE)
			{
				Choice.TraitId = Genes[Index].TraitId;
				Choice.Mesh = Lookup ? Lookup->FindMesh(Part, Choice.TraitId) : nullptr;
				if (!Choice.Mesh)
				{
					OutMissing.Add(FString::Printf(TEXT("%s / %s"),
						*StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Part)).ToString(), *Choice.TraitId.ToString()));
				}
			}
			OutChoices.Add(Choice);
		}
		if (!bIncludeHeadSet)
		{
			return;
		}

		FNomadBipedChoice& Head = OutChoices[GetParts().IndexOfByKey(ENomadBodyPart::Head)];
		FNomadBipedChoice Set;
		Set.Part = ENomadBodyPart::HeadAccessory;
		const int32 HeadIndex = FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
		const FName Requested = HeadIndex == INDEX_NONE ? NAME_None : Genes[HeadIndex].HeadAccessoryId;
		if (!Requested.IsNone() && Requested != LegacyHeadSet)
		{
			USkeletalMesh* Clean = nullptr;
			if (Lookup && Lookup->ResolveHeadSet(Genes, Requested, Clean, Set.Mesh))
			{
				Head.Mesh = Clean;
				Head.TraitId = BareHeadProfile(Head.TraitId);
				Set.TraitId = Requested;
				// The gene stays shared. Each fitted set doubles as its painted mesh.
				// Older lookups still use the shared profile, even with an updated library.
				if (Lookup->MorphLibrary && (Requested == CrescentHeadSet || Requested == LeafCrescentHeadSet))
				{
					const FName FamilyProfile(*(Genes[HeadIndex].TraitId.ToString() + TEXT("_") + Requested.ToString()));
					const FNomadMorphMeshProfile* Profile = Lookup->MorphLibrary->FindProfile(Set.Part, FamilyProfile);
					if (Profile && Profile->Mesh.Get() == Set.Mesh)
					{
						Set.TraitId = FamilyProfile;
					}
				}
			}
			else
			{
				OutMissing.Add(FString::Printf(TEXT("Ears / horns %s on %s (showing Legacy)"),
					*Requested.ToString(), *Head.TraitId.ToString()));
			}
		}
		OutChoices.Add(Set);
	}
}

bool UNomadBipedLookup::ResolveHeadSet(const TArray<FNomadGene>& Genes, FName Id, USkeletalMesh*& OutClean, USkeletalMesh*& OutSet) const
{
	OutClean = OutSet = nullptr;
	const int32 HeadIndex = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
	const int32 TorsoIndex = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Torso);
	if (HeadIndex == INDEX_NONE || TorsoIndex == INDEX_NONE)
	{
		return false;
	}
	const FName HeadId = Genes[HeadIndex].TraitId;
	const FNomadBipedHeadSetRow* Row = HeadSets.Find(HeadId);
	USkeletalMesh* Baked = FindMesh(ENomadBodyPart::Head, HeadId);
	USkeletalMesh* Torso = FindMesh(ENomadBodyPart::Torso, Genes[TorsoIndex].TraitId);
	if (!Row || !IsHeadSetMeshCompatible(Baked, Torso) || Row->CleanHead.Get() == Baked
		|| !IsHeadSetMeshCompatible(Row->CleanHead.Get(), Torso))
	{
		return false;
	}
	USkeletalMesh* Set = nullptr;
	if (Id == NativeHeadSet(HeadId))
	{
		Set = Row->Native.Get();
	}
	else if (Id == CrescentHeadSet)
	{
		Set = Row->Crescent.Get();
	}
	else if (Id == LeafCrescentHeadSet)
	{
		Set = Row->LeafCrescent.Get();
	}
	if (Id != BareHeadSet && (!IsHeadSetMeshCompatible(Set, Torso) || Set == Baked || Set == Row->CleanHead.Get()))
	{
		return false;
	}
	OutClean = Row->CleanHead.Get();
	OutSet = Set;
	return true;
}

TArray<FName> UNomadBipedLookup::GetHeadSetOptions(const TArray<FNomadGene>& Genes) const
{
	TArray<FName> Options;
	const int32 HeadIndex = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
	if (HeadIndex != INDEX_NONE)
	{
		// Version 1 order follows the proof fixture, independent of asset map order.
		for (FName Id : { BareHeadSet, NativeHeadSet(Genes[HeadIndex].TraitId), CrescentHeadSet, LeafCrescentHeadSet })
		{
			USkeletalMesh* Clean = nullptr;
			USkeletalMesh* Set = nullptr;
			if (ResolveHeadSet(Genes, Id, Clean, Set))
			{
				Options.Add(Id);
			}
		}
	}
	return Options;
}

void UNomadBipedLookup::RollHeadSet(TArray<FNomadGene>& Genes, FRandomStream& Stream) const
{
	const int32 HeadIndex = NomadBiped::FindPrimaryGeneIndex(Genes, ENomadBodyPart::Head);
	if (HeadIndex != INDEX_NONE)
	{
		const TArray<FName> Options = GetHeadSetOptions(Genes);
		Genes[HeadIndex].HeadAccessoryId = Options.IsEmpty() ? NAME_None : Options[Stream.RandHelper(Options.Num())];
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
