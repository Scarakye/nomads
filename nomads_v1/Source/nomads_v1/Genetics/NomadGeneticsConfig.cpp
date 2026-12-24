#include "NomadGeneticsConfig.h"

UNomadGeneticsConfig::UNomadGeneticsConfig()
{
	// Not for the class default object: that one must stay empty so saved assets only store their own edits.
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		PopulateDummyData();
	}
}

const FNomadTraitDef* UNomadGeneticsConfig::FindTrait(FName Id) const
{
	return Traits.FindByPredicate([Id](const FNomadTraitDef& Trait) { return Trait.Id == Id; });
}

const FNomadBodyPartRules* UNomadGeneticsConfig::FindRules(ENomadBodyPart Part) const
{
	return BodyParts.FindByPredicate([Part](const FNomadBodyPartRules& Rules) { return Rules.BodyPart == Part; });
}

FText UNomadGeneticsConfig::GetTraitDisplayName(FName Id) const
{
	const FNomadTraitDef* Trait = FindTrait(Id);
	return (Trait && !Trait->DisplayName.IsEmpty()) ? Trait->DisplayName : FText::FromName(Id);
}

float UNomadGeneticsConfig::GetExtraChancePercent(const FNomadBodyPartRules& Rules, int32 ExtraSlot)
{
	const FNomadExtraChanceTier* Best = nullptr;
	for (const FNomadExtraChanceTier& Tier : Rules.ExtraChanceTiers)
	{
		if (Tier.FromExtraSlot <= ExtraSlot && (!Best || Tier.FromExtraSlot > Best->FromExtraSlot))
		{
			Best = &Tier;
		}
	}
	return Best ? Best->ChancePercent : 0.0f;
}

TArray<FName> UNomadGeneticsConfig::GetTraitIdOptions() const
{
	TArray<FName> Options;
	for (const FNomadTraitDef& Trait : Traits)
	{
		Options.Add(Trait.Id);
	}
	return Options;
}

void UNomadGeneticsConfig::PopulateProofData()
{
	Traits.Reset();
	BodyParts.Reset();

	for (const TCHAR* Animal : { TEXT("Cat"), TEXT("Dog"), TEXT("Rabbit") })
	{
		FNomadTraitDef Def;
		Def.Id = FName(Animal);
		Def.DisplayName = FText::FromString(Animal);
		Def.Kind = ENomadTraitKind::Exclusive;
		Traits.Add(Def);
	}

	// Seven parts, one guaranteed (default) slot each, equal weights, no extra slots. Left and right are separate parts, so they roll independently.
	for (const ENomadBodyPart Part : { ENomadBodyPart::Head, ENomadBodyPart::Torso, ENomadBodyPart::LeftArm, ENomadBodyPart::RightArm,
		ENomadBodyPart::LeftLeg, ENomadBodyPart::RightLeg, ENomadBodyPart::Tail })
	{
		FNomadBodyPartRules Rules;
		Rules.BodyPart = Part;
		Rules.SlotCount = 1;
		Rules.DefaultSlots = 1;
		for (const FNomadTraitDef& Trait : Traits)
		{
			FNomadTraitPoolEntry Entry;
			Entry.TraitId = Trait.Id;
			Entry.Weight = 1.0f;
			Rules.Pool.Add(Entry);
		}
		BodyParts.Add(Rules);
	}

	// Add Fan after building the animal pools so a wing can never replace a base part.
	FNomadTraitDef& Fan = Traits.AddDefaulted_GetRef();
	Fan.Id = TEXT("Fan");
	Fan.DisplayName = FText::FromName(Fan.Id);
	Fan.Kind = ENomadTraitKind::Exclusive;
	FNomadBodyPartRules& Wings = BodyParts.AddDefaulted_GetRef();
	Wings.BodyPart = ENomadBodyPart::Wings;
	Wings.SlotCount = 1;
	Wings.DefaultSlots = 0;
	Wings.ExtraChanceTiers.AddDefaulted_GetRef().ChancePercent = 20.0f;
	Wings.Pool.AddDefaulted_GetRef().TraitId = Fan.Id;
}

void UNomadGeneticsConfig::PopulateDummyData()
{
	Traits.Reset();
	BodyParts.Reset();

	auto AddTrait = [this](const TCHAR* Id, ENomadTraitKind Kind)
	{
		FNomadTraitDef Def;
		Def.Id = FName(Id);
		Def.DisplayName = FText::FromString(Id);
		Def.Kind = Kind;
		Traits.Add(Def);
	};

	// Exclusive: one per body part. Named after animals.
	for (const TCHAR* Animal : { TEXT("Cat"), TEXT("Dog"), TEXT("Reptile"), TEXT("Bird"), TEXT("Bear"), TEXT("Fox"), TEXT("Rat"), TEXT("Bat"), TEXT("Insect") })
	{
		AddTrait(Animal, ENomadTraitKind::Exclusive);
	}
	// Additive: any number on one body part.
	for (const TCHAR* Extra : { TEXT("Spiky"), TEXT("Furry"), TEXT("Scaly"), TEXT("Feathered"), TEXT("Sharp Claws"), TEXT("Thick Hide"),
		TEXT("Night Vision"), TEXT("Keen Smell"), TEXT("Webbed"), TEXT("Tentacle"), TEXT("Extra Joint"), TEXT("Glowing") })
	{
		AddTrait(Extra, ENomadTraitKind::Additive);
	}

	auto Pool = [](std::initializer_list<const TCHAR*> Ids)
	{
		TArray<FNomadTraitPoolEntry> Result;
		for (const TCHAR* Id : Ids)
		{
			FNomadTraitPoolEntry Entry;
			Entry.TraitId = FName(Id);
			Result.Add(Entry);
		}
		return Result;
	};

	auto AddPart = [this, &Pool](ENomadBodyPart Part, int32 Slots, int32 Default,
		std::initializer_list<FNomadExtraChanceTier> Tiers, std::initializer_list<const TCHAR*> PoolIds)
	{
		FNomadBodyPartRules Rules;
		Rules.BodyPart = Part;
		Rules.SlotCount = Slots;
		Rules.DefaultSlots = Default;
		Rules.ExtraChanceTiers = TArray<FNomadExtraChanceTier>(Tiers);
		Rules.Pool = Pool(PoolIds);
		BodyParts.Add(Rules);
	};
	auto Tier = [](int32 From, float Percent)
	{
		FNomadExtraChanceTier T;
		T.FromExtraSlot = From;
		T.ChancePercent = Percent;
		return T;
	};

	AddPart(ENomadBodyPart::Head, 3, 1, { Tier(0, 70.0f), Tier(1, 35.0f) },
		{ TEXT("Cat"), TEXT("Dog"), TEXT("Reptile"), TEXT("Bird"), TEXT("Bear"), TEXT("Spiky"), TEXT("Furry"), TEXT("Scaly"), TEXT("Feathered"), TEXT("Night Vision"), TEXT("Keen Smell") });
	for (const ENomadBodyPart Arm : { ENomadBodyPart::LeftArm, ENomadBodyPart::RightArm })
	{
		AddPart(Arm, 2, 1, { Tier(0, 50.0f) },
			{ TEXT("Cat"), TEXT("Dog"), TEXT("Reptile"), TEXT("Bear"), TEXT("Rat"), TEXT("Spiky"), TEXT("Furry"), TEXT("Scaly"), TEXT("Sharp Claws"), TEXT("Thick Hide") });
	}
	for (const ENomadBodyPart Leg : { ENomadBodyPart::LeftLeg, ENomadBodyPart::RightLeg })
	{
		AddPart(Leg, 2, 1, { Tier(0, 50.0f) },
			{ TEXT("Cat"), TEXT("Dog"), TEXT("Reptile"), TEXT("Bird"), TEXT("Fox"), TEXT("Furry"), TEXT("Scaly"), TEXT("Sharp Claws"), TEXT("Webbed"), TEXT("Extra Joint") });
	}
	AddPart(ENomadBodyPart::Tail, 1, 0, { Tier(0, 50.0f) },
		{ TEXT("Cat"), TEXT("Dog"), TEXT("Reptile"), TEXT("Fox"), TEXT("Rat"), TEXT("Spiky"), TEXT("Furry"), TEXT("Glowing") });
	AddPart(ENomadBodyPart::Wings, 1, 0, { Tier(0, 20.0f) },
		{ TEXT("Bat"), TEXT("Bird"), TEXT("Insect"), TEXT("Feathered"), TEXT("Glowing") });
	AddPart(ENomadBodyPart::Passives, 3, 0, { Tier(0, 60.0f), Tier(1, 30.0f), Tier(2, 15.0f) },
		{ TEXT("Night Vision"), TEXT("Keen Smell"), TEXT("Thick Hide"), TEXT("Glowing"), TEXT("Furry"), TEXT("Scaly") });
	AddPart(ENomadBodyPart::ExtraLimbs, 4, 0, { Tier(0, 25.0f), Tier(2, 10.0f) },
		{ TEXT("Tentacle"), TEXT("Spiky"), TEXT("Insect"), TEXT("Extra Joint"), TEXT("Webbed"), TEXT("Sharp Claws") });
}
