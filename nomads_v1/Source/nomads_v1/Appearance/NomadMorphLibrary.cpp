#include "NomadMorphLibrary.h"
#include "nomads_v1.h"
#include "NomadGeneticsConfig.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Package.h"

// Coat morph pilot. Plan: Notes/art-morph-implementation.md; decisions and tuning: Notes/morph-pilot.md.
namespace
{
	/** nomads.Morph 1/0: the off switch. 0 = every nomad shows its original art (original meshes and materials). */
	TAutoConsoleVariable<int32> CVarNomadMorph(TEXT("nomads.Morph"), 1,
		TEXT("1 = nomads show their morph palette + marking (DA_NomadMorphs). 0 = every nomad shows its original art."),
		ECVF_Default);

	/** nomads.Morph.Debug 1: diagnostic view, each colour role in a fixed debug colour. */
	TAutoConsoleVariable<int32> CVarNomadMorphDebug(TEXT("nomads.Morph.Debug"), 0,
		TEXT("1 = morphed nomads show each role in a debug colour: Coat grey, Light yellow, Deep blue, Accent magenta, ink red, glint green."),
		ECVF_Default);

	// Material parameter names in M_Nomad_Morph (built by Content/Python/NomadsMorph/morph_pilot.py).
	const FName ParamCoat(TEXT("Coat"));
	const FName ParamLight(TEXT("Light"));
	const FName ParamDeep(TEXT("Deep"));
	const FName ParamAccent(TEXT("Accent"));
	const FName ParamInk(TEXT("InkColor"));
	const FName ParamGlint(TEXT("GlintColor"));
	const FName ParamMask(TEXT("Mask"));

	// Diagnostic colours only (linear), not design values: they just have to be impossible to confuse.
	const FLinearColor DebugCoat(0.2f, 0.2f, 0.2f);
	const FLinearColor DebugLight(1.0f, 1.0f, 0.0f);
	const FLinearColor DebugDeep(0.0f, 0.15f, 1.0f);
	const FLinearColor DebugAccent(1.0f, 0.0f, 1.0f);
	const FLinearColor DebugInk(1.0f, 0.0f, 0.0f);
	const FLinearColor DebugGlint(0.0f, 1.0f, 0.0f);

	FString PartTraitName(const FNomadBipedChoice& Choice)
	{
		return FString::Printf(TEXT("%s / %s"),
			*StaticEnum<ENomadBodyPart>()->GetDisplayNameTextByValue(static_cast<int64>(Choice.Part)).ToString(), *Choice.TraitId.ToString());
	}

	/** One warning per distinct failure (50 nomads with the same problem would otherwise repeat it). */
	void ReportOnce(const FNomadMorphAppearance& Record, const FString& What)
	{
		static TSet<FString> Reported;
		const FString Line = FString::Printf(TEXT("Morph: %s / %s -> %s"), *Record.PaletteId.ToString(), *Record.MarkingId.ToString(), *What);
		bool bAlready = false;
		Reported.Add(Line, &bAlready);
		if (!bAlready)
		{
			UE_LOG(LogNomads, Warning, TEXT("%s"), *Line);
		}
	}

	/** Can this painted copy stand in for the lookup's mesh? Empty Why = yes. */
	FString CheckProfile(const FNomadMorphMeshProfile* Profile, const FNomadBipedChoice& Choice, const UNomadMorphLibrary& Library)
	{
		if (!Profile)
		{
			return TEXT("no paint profile");
		}
		const USkeletalMesh* Mesh = Profile->Mesh;
		if (!Mesh)
		{
			return TEXT("profile has no mesh");
		}
		if (Profile->AtlasId != Library.AtlasId)
		{
			return FString::Printf(TEXT("atlas %s, library uses %s"), *Profile->AtlasId.ToString(), *Library.AtlasId.ToString());
		}
		if (Profile->LockEncodingVersion != Library.LockEncodingVersion)
		{
			return FString::Printf(TEXT("lock encoding v%d, material decodes v%d"), Profile->LockEncodingVersion, Library.LockEncodingVersion);
		}
		if (Profile->CoatUVIndex != Library.CoatUVIndex || Profile->LockUVIndex != Library.LockUVIndex)
		{
			return FString::Printf(TEXT("UV channels %d/%d, material reads %d/%d"), Profile->CoatUVIndex, Profile->LockUVIndex, Library.CoatUVIndex, Library.LockUVIndex);
		}
		if (Choice.Mesh && Mesh->GetSkeleton() != Choice.Mesh->GetSkeleton())
		{
			return TEXT("painted copy uses another skeleton");
		}
		const FSkeletalMeshRenderData* RenderData = Mesh->GetResourceForRendering();
		const int32 Needed = FMath::Max(Library.CoatUVIndex, Library.LockUVIndex) + 1;
		const int32 Have = (RenderData && RenderData->LODRenderData.Num() > 0) ? static_cast<int32>(RenderData->LODRenderData[0].GetNumTexCoords()) : 0;
		if (Have < Needed)
		{
			return FString::Printf(TEXT("mesh has %d UV channels, needs %d"), Have, Needed);
		}
		if (Mesh->GetLODNum() > Profile->ValidatedLodCount)
		{
			return FString::Printf(TEXT("%d detail levels, %d validated"), Mesh->GetLODNum(), Profile->ValidatedLodCount);
		}
		return FString();
	}

	/** The marking if it can show on every visible part, else null with the reason. */
	const FNomadMorphMarking* FindUsableMarking(const UNomadMorphLibrary& Library, FName Id, const TArray<FNomadBipedChoice>& Choices,
		const TArray<const FNomadMorphMeshProfile*>& Profiles, FString& OutWhy)
	{
		const FNomadMorphMarking* Marking = Library.FindMarking(Id);
		if (!Marking)
		{
			OutWhy = FString::Printf(TEXT("marking %s not in the library"), *Id.ToString());
			return nullptr;
		}
		if (!Marking->Mask)
		{
			OutWhy = FString::Printf(TEXT("marking %s has no mask"), *Id.ToString());
			return nullptr;
		}
		if (Marking->AtlasId != Library.AtlasId)
		{
			OutWhy = FString::Printf(TEXT("marking %s painted for atlas %s"), *Id.ToString(), *Marking->AtlasId.ToString());
			return nullptr;
		}
		for (int32 i = 0; i < Profiles.Num(); ++i)
		{
			if (Profiles[i] && !Profiles[i]->SupportedMarkings.Contains(Id))
			{
				OutWhy = FString::Printf(TEXT("%s does not support %s"), *PartTraitName(Choices[i]), *Id.ToString());
				return nullptr;
			}
		}
		return Marking;
	}
}

const FNomadMorphPalette* UNomadMorphLibrary::FindPalette(FName Id) const
{
	return Palettes.FindByPredicate([Id](const FNomadMorphPalette& P) { return P.Id == Id; });
}

const FNomadMorphMarking* UNomadMorphLibrary::FindMarking(FName Id) const
{
	return Markings.FindByPredicate([Id](const FNomadMorphMarking& M) { return M.Id == Id; });
}

const FNomadMorphMeshProfile* UNomadMorphLibrary::FindProfile(ENomadBodyPart Part, FName TraitId) const
{
	return Profiles.FindByPredicate([Part, TraitId](const FNomadMorphMeshProfile& P) { return P.BodyPart == Part && P.TraitId == TraitId; });
}

UMaterialInterface* UNomadMorphLibrary::GetMaterial(const FNomadMorphPalette& Palette, const FNomadMorphMarking& Marking, bool bDebugView)
{
	if (!BaseMaterial)
	{
		return nullptr;
	}
	// The colours are part of the key: editing a swatch makes a new instance instead of changing one other nomads use.
	const FString Key = FString::Printf(TEXT("%s#%d %s %s %s %s|%s %s|%s %s|%d"), *Palette.Id.ToString(), Palette.Revision,
		*Palette.Coat.ToHex(), *Palette.Light.ToHex(), *Palette.Deep.ToHex(), *Palette.Accent.ToHex(),
		*Marking.Id.ToString(), *GetPathNameSafe(Marking.Mask), *InkColor.ToHex(), *GlintColor.ToHex(), bDebugView ? 1 : 0);
	if (const TObjectPtr<UMaterialInstanceDynamic>* Found = MaterialCache.Find(Key))
	{
		return Found->Get();
	}

	const FName Name = MakeUniqueObjectName(GetTransientPackage(), UMaterialInstanceDynamic::StaticClass(),
		FName(*FString::Printf(TEXT("MI_Morph_%s_%s%s"), *Palette.Id.ToString(), *Marking.Id.ToString(), bDebugView ? TEXT("_Debug") : TEXT(""))));
	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(BaseMaterial, GetTransientPackage(), Name);
	if (!Instance)
	{
		return nullptr;
	}
	// FLinearColor(FColor) converts the sRGB swatch to linear once, here.
	Instance->SetVectorParameterValue(ParamCoat, bDebugView ? DebugCoat : FLinearColor(Palette.Coat));
	Instance->SetVectorParameterValue(ParamLight, bDebugView ? DebugLight : FLinearColor(Palette.Light));
	Instance->SetVectorParameterValue(ParamDeep, bDebugView ? DebugDeep : FLinearColor(Palette.Deep));
	Instance->SetVectorParameterValue(ParamAccent, bDebugView ? DebugAccent : FLinearColor(Palette.Accent));
	Instance->SetVectorParameterValue(ParamInk, bDebugView ? DebugInk : FLinearColor(InkColor));
	Instance->SetVectorParameterValue(ParamGlint, bDebugView ? DebugGlint : FLinearColor(GlintColor));
	Instance->SetTextureParameterValue(ParamMask, Marking.Mask);
	MaterialCache.Add(Key, Instance);
	return Instance;
}

namespace NomadMorph
{
	int32 SwitchState()
	{
		return (CVarNomadMorph.GetValueOnGameThread() != 0 ? 1 : 0) | (CVarNomadMorphDebug.GetValueOnGameThread() != 0 ? 2 : 0);
	}

	FNomadMorphResult Resolve(const TArray<FNomadBipedChoice>& Choices, const FNomadMorphAppearance& Record, UNomadMorphLibrary* Library)
	{
		FNomadMorphResult Result;
		auto Original = [&Result, &Record](const FString& Why, bool bLog)
		{
			Result = FNomadMorphResult();
			Result.Status = FString::Printf(TEXT("Original (%s)"), *Why);
			if (bLog)
			{
				ReportOnce(Record, Result.Status);
			}
			return Result;
		};

		if (Record.IsOriginal())
		{
			Result.Status = TEXT("Original");
			return Result;
		}
		if (CVarNomadMorph.GetValueOnGameThread() == 0)
		{
			return Original(TEXT("off: nomads.Morph 0"), false);
		}
		if (!Library)
		{
			return Original(TEXT("no Morph Library on the biped lookup"), true);
		}
		if (!Library->BaseMaterial)
		{
			return Original(TEXT("library has no base material"), true);
		}
		const FNomadMorphPalette* Palette = Library->FindPalette(Record.PaletteId);
		if (!Palette)
		{
			return Original(FString::Printf(TEXT("palette %s not in the library"), *Record.PaletteId.ToString()), true);
		}

		// Every VISIBLE part needs a valid painted copy, or the whole nomad keeps its original art. Hidden parts (no tail) are fine.
		TArray<const FNomadMorphMeshProfile*> Profiles;
		Result.Meshes.Init(nullptr, Choices.Num());
		for (int32 i = 0; i < Choices.Num(); ++i)
		{
			const FNomadBipedChoice& Choice = Choices[i];
			if (!Choice.Mesh)
			{
				Profiles.Add(nullptr);
				continue;
			}
			const FNomadMorphMeshProfile* Profile = Library->FindProfile(Choice.Part, Choice.TraitId);
			const FString Why = CheckProfile(Profile, Choice, *Library);
			if (!Why.IsEmpty())
			{
				return Original(FString::Printf(TEXT("%s: %s"), *PartTraitName(Choice), *Why), true);
			}
			Profiles.Add(Profile);
			Result.Meshes[i] = Profile->Mesh;
		}

		// The marking: the requested one, else Plain across the whole nomad (same palette), else Original.
		const FName Wanted = Record.MarkingId.IsNone() ? Library->PlainMarkingId : Record.MarkingId;
		FString Why;
		FString Note;
		const FNomadMorphMarking* Marking = FindUsableMarking(*Library, Wanted, Choices, Profiles, Why);
		if (!Marking && Wanted != Library->PlainMarkingId)
		{
			Note = FString::Printf(TEXT(" (fallback: %s)"), *Why);
			ReportOnce(Record, TEXT("Plain") + Note);
			Marking = FindUsableMarking(*Library, Library->PlainMarkingId, Choices, Profiles, Why);
		}
		if (!Marking)
		{
			return Original(Why, true);
		}

		Result.Material = Library->GetMaterial(*Palette, *Marking, CVarNomadMorphDebug.GetValueOnGameThread() != 0);
		if (!Result.Material)
		{
			return Original(TEXT("could not make the material instance"), true);
		}
		Result.bActive = true;
		Result.Shown.PaletteId = Palette->Id;
		Result.Shown.MarkingId = Marking->Id;
		Result.Shown.Version = Record.Version;
		Result.Status = FString::Printf(TEXT("%s / %s%s"), *Palette->Id.ToString(), *Marking->Id.ToString(), *Note);
		return Result;
	}

	FString Fingerprint(const FNomadMorphAppearance& Record, const UNomadMorphLibrary* Library)
	{
		const FNomadMorphPalette* Palette = Library ? Library->FindPalette(Record.PaletteId) : nullptr;
		return FString::Printf(TEXT("|morph:%s#%d %s%s%s%s/%s v%d s%d"), *Record.PaletteId.ToString(), Palette ? Palette->Revision : 0,
			Palette ? *Palette->Coat.ToHex() : TEXT(""), Palette ? *Palette->Light.ToHex() : TEXT(""),
			Palette ? *Palette->Deep.ToHex() : TEXT(""), Palette ? *Palette->Accent.ToHex() : TEXT(""),
			*Record.MarkingId.ToString(), Record.Version, SwitchState());
	}

	namespace
	{
		/** Weighted pick, same maths as the Gen Tool (ids sorted so the result never depends on map order). Empty pool = equal chances. */
		FName PickId(const TMap<FName, float>& Weights, TArray<FName> Options, FRandomStream& Stream, FName Fallback)
		{
			Options.Sort(FNameLexicalLess());
			auto WeightOf = [&Weights](FName Id) { return Weights.IsEmpty() ? 1.0 : static_cast<double>(Weights.FindRef(Id)); };
			double Total = 0.0;
			TArray<FName> Ids;
			for (const FName Id : Options)
			{
				const double Weight = WeightOf(Id);
				if (FMath::IsFinite(Weight) && Weight > 0.0 && !Ids.Contains(Id))
				{
					Ids.Add(Id);
					Total += Weight;
				}
			}
			if (Ids.IsEmpty())
			{
				return Fallback;
			}
			double Roll = Stream.GetFraction() * Total;
			for (const FName Id : Ids)
			{
				Roll -= WeightOf(Id);
				if (Roll < 0.0)
				{
					return Id;
				}
			}
			return Ids.Last();
		}
	}

	FNomadMorphAppearance Roll(const TArray<FNomadGene>& Genes, const UNomadBipedLookup* Lookup, const UNomadGeneticsConfig* Config, FRandomStream& Stream)
	{
		FNomadMorphAppearance Result; // empty = Original
		const UNomadMorphLibrary* Library = Lookup ? Lookup->MorphLibrary.Get() : nullptr;
		if (!Library || Library->Palettes.IsEmpty())
		{
			return Result;
		}
		static const TMap<FName, float> NoWeights;
		const TMap<FName, float>& PaletteWeights = Config ? Config->MorphPaletteWeights : NoWeights;
		const TMap<FName, float>& MarkingWeights = Config ? Config->MorphMarkingWeights : NoWeights;

		// Palette. Options = every palette; Original (None) joins only when the pool is set and gives it a chance.
		TArray<FName> PaletteOptions;
		for (const FNomadMorphPalette& Palette : Library->Palettes)
		{
			PaletteOptions.AddUnique(Palette.Id);
		}
		if (!PaletteWeights.IsEmpty())
		{
			PaletteOptions.AddUnique(NAME_None);
		}
		Result.PaletteId = PickId(PaletteWeights, PaletteOptions, Stream, NAME_None);
		if (Result.PaletteId.IsNone())
		{
			return Result;
		}

		// Marking. Only markings every VISIBLE part supports (otherwise the whole nomad would fall back to Plain anyway).
		TArray<FNomadBipedChoice> Choices;
		TArray<FString> Missing;
		NomadBiped::Resolve(Genes, Lookup, Choices, Missing);
		TArray<FName> Eligible = { NAME_None }; // None = Plain
		for (const FNomadMorphMarking& Marking : Library->Markings)
		{
			if (!Marking.Mask || Marking.AtlasId != Library->AtlasId || Marking.Id == Library->PlainMarkingId)
			{
				continue;
			}
			const bool bSupported = !Choices.ContainsByPredicate([Library, &Marking](const FNomadBipedChoice& Choice)
			{
				if (!Choice.Mesh)
				{
					return false; // hidden part (e.g. no tail)
				}
				const FNomadMorphMeshProfile* Profile = Library->FindProfile(Choice.Part, Choice.TraitId);
				return !Profile || !Profile->SupportedMarkings.Contains(Marking.Id);
			});
			if (bSupported)
			{
				Eligible.AddUnique(Marking.Id);
			}
		}
		Result.MarkingId = PickId(MarkingWeights, Eligible, Stream, NAME_None);
		return Result;
	}
}
