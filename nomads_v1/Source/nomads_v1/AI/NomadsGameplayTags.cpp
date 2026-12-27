#include "NomadsGameplayTags.h"

namespace NomadsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Move, "Unit.Order.Move", "Player ordered the unit to move (StateTree event).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Gather, "Unit.Order.Gather", "Player ordered the unit to gather a resource (StateTree event).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Consume, "Unit.Order.Consume", "Player ordered the unit to eat or drink at a stockpile (StateTree event).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Meet, "Unit.Order.Meet", "Player ordered the unit to go to another nomad and trade what either needs (StateTree event).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Deliver, "Unit.Order.Deliver", "Player ordered the unit to carry its hauling bag to a stockpile (StateTree event).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Rescue, "Unit.Order.Rescue", "Player ordered the unit to help a collapsed nomad (StateTree event).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Leave, "Unit.Order.Leave", "The tribe is moving to another map (StateTree event).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_Order_Build, "Unit.Order.Build", "Player added the unit to a designated site (StateTree event).");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Idle, "Unit.State.Idle", "Standing around, waiting.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Moving, "Unit.State.Moving", "Walking to a player order.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Wandering, "Unit.State.Wandering", "Strolling around on its own.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Resting, "Unit.State.Resting", "Recovering stamina.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Gathering, "Unit.State.Gathering", "Walking to or gathering a resource.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Delivering, "Unit.State.Delivering", "Carrying a full load to a resource patch.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Consuming, "Unit.State.Consuming", "Eating or drinking (own supply, stockpile or a gift).");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Meeting, "Unit.State.Meeting", "Walking to another nomad (player order) to trade water / plants.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Watching, "Unit.State.Watching", "Standing near a gathering nomad, watching (and learning) how it works.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Collapsed, "Unit.State.Collapsed", "Helpless: Thirsty or Hungry at 100 %.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Dead, "Unit.State.Dead", "Died while collapsed; the body stays.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Rescuing, "Unit.State.Rescuing", "Bringing water / plants to a collapsed nomad.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Leaving, "Unit.State.Leaving", "Packing and walking to the map edge.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Building, "Unit.State.Building", "Bringing material to a designated site or working on it.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Searching, "Unit.State.Searching", "Exploring unseen ground for something it knows no source of.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_AtFire, "Unit.State.AtFire", "Walking to its place at the campfire, or sitting there.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Unit_State_Sleeping, "Unit.State.Sleeping", "Asleep at the campfire.");
}
