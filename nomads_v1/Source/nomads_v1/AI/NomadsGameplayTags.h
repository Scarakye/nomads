#pragma once

#include "NativeGameplayTags.h"

/**
 * Gameplay tags the C++ code relies on. They appear in the Editor's tag pickers automatically.
 * Designers can add more tags (e.g. new Unit.State.* values) in Project Settings > Gameplay Tags without code.
 */
namespace NomadsTags
{
	/** StateTree event sent when the player orders a unit to move. The tree's root reacts to it. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Move);

	/** StateTree event sent when the player orders a nomad to gather a resource. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Gather);

	/** StateTree event sent when the player orders a nomad to eat / drink at a resource patch (stockpile). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Consume);

	/** StateTree event sent when the player orders a nomad to go to another nomad and trade what either needs. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Meet);
	/** Player ordered the unit to carry its bag to a stockpile (batch 3). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Deliver);
	/** Player ordered the unit to help a collapsed nomad (MS1 T4). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Rescue);
	/** The tribe is moving to another map (MS3 T22). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Leave);
	/** The player added the nomad to a site (MS4 T12). */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_Order_Build);

	/** Unit states shown on the unit (label, Blueprint hook). Set by the "Unit: Set State" task. */
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Idle);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Moving);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Wandering);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Resting);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Gathering);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Delivering);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Consuming);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Meeting);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Watching);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Collapsed);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Dead);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Rescuing);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Leaving);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Building);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Searching);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_AtFire);
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(Unit_State_Sleeping);
}
