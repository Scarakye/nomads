#pragma once

#include "NativeGameplayTags.h"
#include "Resources/NomadsResource.h"
#include "Status/NomadsStatusTypes.h"

/**
 * Knowledge tags: one per thing a nomad can learn about. Format: Knowledge.<Category>.<Name>.
 * Designers can add more under Knowledge.* in Project Settings > Gameplay Tags without code
 * (any tag under "Knowledge" works with UNomadKnowledgeComponent::AddExperienceTime).
 */
namespace NomadsKnowledgeTags
{
	// Gathering: one per resource type (ENomadsResourceType).
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gather_Plants);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gather_Wood);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gather_Water);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gather_Rock);

	// Points of interest (work sites). Simplest option: one shared tag, not one per cylinder (see Notes/nomad-knowledge.md).
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Poi_WorkSite);

	// Status effects (match the names in Notes/nomad-status.md).
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Tired);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Hungry);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Thirsty);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Cold);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Hot);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Wet);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Poisoned);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Burned);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Status_Insane);

	/** The gathering knowledge tag for a resource type. */
	NOMADS_V1_API FGameplayTag ForResourceType(ENomadsResourceType Type);

	/** The knowledge tag for a status effect (Tired is not an effect: use Status_Tired directly). */
	NOMADS_V1_API FGameplayTag ForStatusEffect(ENomadsStatusEffect Effect);
}
