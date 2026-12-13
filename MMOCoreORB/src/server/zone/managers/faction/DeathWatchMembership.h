#pragma once

#include <cstdint>

namespace server { namespace zone { namespace objects {
namespace creature { class CreatureObject; }
namespace scene { class SceneObject; }
}}}

namespace DeathWatchMembership {
using server::zone::objects::creature::CreatureObject;
using server::zone::objects::scene::SceneObject;

bool isMember(CreatureObject* creature);
bool isNpc(CreatureObject* creature);
// Historical namespace retained for compatibility. Alliance/display/refresh
// cover both independent factions; isMember/isNpc/bunker gates remain DW-only.
bool canReadInsignia(CreatureObject* target, CreatureObject* viewer);
bool overtRivals(CreatureObject* first, CreatureObject* second);
bool areAllies(CreatureObject* first, CreatureObject* second);
bool hasBunkerAccess(SceneObject* cell, CreatureObject* player);
std::uint32_t emblemFaction(CreatureObject* npc, CreatureObject* viewer);
void refresh(CreatureObject* player);
std::uint8_t sharedPlayerMemberships(CreatureObject* target, CreatureObject* viewer);
void sendPlayerDisplay(CreatureObject* target, CreatureObject* viewer);
void refreshPlayerDisplays(CreatureObject* viewer);

inline bool isBunkerGate(std::uint64_t id) {
	switch (id) {
	case 5996316: case 5996326: case 5996338: case 5996352:
	case 5996374: case 5996370: case 5996368:
		return true;
	default:
		return false;
	}
}
}
