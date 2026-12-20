#include "Knowledge/NomadsKnowledgeTags.h"

namespace NomadsKnowledgeTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gather_Plants, "Knowledge.Gather.Plants", "Experience gathering plants.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gather_Wood, "Knowledge.Gather.Wood", "Experience gathering wood.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gather_Water, "Knowledge.Gather.Water", "Experience gathering water.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Gather_Rock, "Knowledge.Gather.Rock", "Experience gathering rock.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Poi_WorkSite, "Knowledge.Poi.WorkSite", "Experience working at points of interest.");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Tired, "Knowledge.Status.Tired", "Experience of being tired.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Hungry, "Knowledge.Status.Hungry", "Experience of being hungry.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Thirsty, "Knowledge.Status.Thirsty", "Experience of being thirsty.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Cold, "Knowledge.Status.Cold", "Experience of being cold.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Hot, "Knowledge.Status.Hot", "Experience of being hot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Wet, "Knowledge.Status.Wet", "Experience of being wet.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Poisoned, "Knowledge.Status.Poisoned", "Experience of being poisoned.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Burned, "Knowledge.Status.Burned", "Experience of being burned.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Status_Insane, "Knowledge.Status.Insane", "Experience of being insane.");

	FGameplayTag ForResourceType(ENomadsResourceType Type)
	{
		switch (Type)
		{
		case ENomadsResourceType::Plants: return Gather_Plants;
		case ENomadsResourceType::Wood: return Gather_Wood;
		case ENomadsResourceType::Water: return Gather_Water;
		case ENomadsResourceType::Rock: return Gather_Rock;
		}
		return FGameplayTag();
	}

	FGameplayTag ForStatusEffect(ENomadsStatusEffect Effect)
	{
		switch (Effect)
		{
		case ENomadsStatusEffect::Hungry: return Status_Hungry;
		case ENomadsStatusEffect::Thirsty: return Status_Thirsty;
		case ENomadsStatusEffect::Cold: return Status_Cold;
		case ENomadsStatusEffect::Hot: return Status_Hot;
		case ENomadsStatusEffect::Wet: return Status_Wet;
		case ENomadsStatusEffect::Poisoned: return Status_Poisoned;
		case ENomadsStatusEffect::Burned: return Status_Burned;
		case ENomadsStatusEffect::Insane: return Status_Insane;
		}
		return FGameplayTag();
	}
}
