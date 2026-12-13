#ifndef VLUSQUADORDEREFFECTS_H_
#define VLUSQUADORDEREFFECTS_H_

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/buffs/VluSquadOrderBuff.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/Zone.h"
#include "templates/params/creature/CreatureState.h"

namespace VluSquadOrderEffects {
inline bool currentGroup(CreatureObject* player, VluSquadOrderBuff* buff) {
	if (player == nullptr || buff == nullptr || !player->isPlayerCreature())
		return false;
	ManagedReference<GroupObject*> group = player->getGroup();
	return group != nullptr && group->getObjectID() == buff->getOrderGroup();
}

inline int focusBonus(CreatureObject* player, CreatureObject* target) {
	if (player == nullptr || target == nullptr || !player->isPlayerCreature())
		return 0;
	ManagedReference<Buff*> buff = player->getBuff(STRING_HASHCODE("vluFocusFire"));
	auto order = dynamic_cast<VluSquadOrderBuff*>(buff.get());
	return currentGroup(player, order) && target->getObjectID() == order->getOrderTarget() ? 25 : 0;
}

inline int positionBonus(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() || player->getZone() == nullptr)
		return 0;
	ManagedReference<Buff*> buff = player->getBuff(STRING_HASHCODE("vluHoldPosition"));
	auto order = dynamic_cast<VluSquadOrderBuff*>(buff.get());
	if (!currentGroup(player, order)
		|| player->getParentID() != order->getOrderCell()
		|| player->getZone()->getZoneName() != order->getOrderPlanet())
		return 0;
	const float x = order->getAnchorX();
	const float y = order->getAnchorY();
	const float dx = player->getWorldPositionX() - x;
	const float dy = player->getWorldPositionY() - y;
	return dx * dx + dy * dy <= 144.0f ? 25 : 0;
}

inline int formationBonus(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature()) return 0;
	ManagedReference<Buff*> buff = player->getBuff(STRING_HASHCODE("vluFormUp"));
	auto order = dynamic_cast<VluSquadOrderBuff*>(buff.get());
	return currentGroup(player, order) ? 25 : 0;
}

inline int defensiveBonus(CreatureObject* player) {
	// Tactical formations do not stack with each other.
	return Math::max(positionBonus(player), formationBonus(player));
}

inline int retreatAccuracyPenalty(CreatureObject* player) {
	return player != nullptr && player->isPlayerCreature() && player->hasBuff(STRING_HASHCODE("retreat")) ? 25 : 0;
}

template <typename Creature>
void breakContact(Creature* player) {
	// Movement-state relief only: no DOT purge, resurrection or knockdown cure.
	for (uint64 state : {CreatureState::IMMOBILIZED, CreatureState::FROZEN}) {
		if (player->hasState(state)) {
			player->removeBuff(Long::hashCode(state));
			player->clearState(state);
		}
	}
}
}

#endif
