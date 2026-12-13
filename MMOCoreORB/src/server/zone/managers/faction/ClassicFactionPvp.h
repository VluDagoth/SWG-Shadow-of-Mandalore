#pragma once

#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/faction/VluStronghold.h"
#include "server/zone/managers/faction/FactionManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/player/PlayerObject.h"

namespace ClassicFactionPvp {
inline bool privateInteraction(CreatureObject* helper, CreatureObject* ally) {
	return CombatManager::instance()->areInDuel(helper, ally) ||
			VluStronghold::interaction(ally, helper, true) != VluStronghold::Access::PASS;
}

inline bool exposedAlly(CreatureObject* ally) {
	auto ghost = ally->getPlayerObject();
	return ghost && (ally->isImperial() || ally->isRebel()) &&
			(ally->getFactionStatus() == FactionStatus::OVERT || !ghost->getLastGcwPvpCombatActionTimestamp().isPast());
}

enum class AidType { Standard, PerformanceBuff };

inline bool canSupportExposedAlly(CreatureObject* helper, CreatureObject* ally, AidType type) {
	if (type == AidType::PerformanceBuff && helper->getFaction() == 0 && helper->isPlayerCreature() &&
			ally->getFactionStatus() == FactionStatus::OVERT)
		return true;
	return helper->getFaction() == ally->getFaction() && helper->getFactionStatus() != FactionStatus::ONLEAVE;
}

inline bool allowsAid(CreatureObject* helper, CreatureObject* ally, AidType type = AidType::Standard) {
	return helper == ally || !helper->isPlayerCreature() || !exposedAlly(ally) || canSupportExposedAlly(helper, ally, type);
}

inline bool exposesHelper(CreatureObject* helper, CreatureObject* ally, AidType type = AidType::Standard) {
	return helper != ally && canSupportExposedAlly(helper, ally, type) && exposedAlly(ally);
}

inline void apply(CreatureObject* helper, CreatureObject* ally, AidType type = AidType::Standard) {
	if (exposesHelper(helper, ally, type) && !privateInteraction(helper, ally)) {
		auto ghost = helper->getPlayerObject();
		if (ghost)
			ghost->updateLastGcwPvpCombatActionTimestamp();
	}
}

inline String defenseKey(CreatureObject* groupMember) {
	return "factionGroupDefense:" + String::valueOf(groupMember->getGroupID()) + ":" +
			String::valueOf(groupMember->getFaction());
}

inline void recordFirstStrike(CreatureObject* attacker, CreatureObject* defender) {
	if (defender && attacker->isPlayerCreature() && defender->isPlayerCreature() && defender->getGroupID() &&
			attacker->getFactionStatus() == FactionStatus::OVERT && defender->getFactionStatus() == FactionStatus::OVERT &&
			((attacker->isImperial() && defender->isRebel()) || (attacker->isRebel() && defender->isImperial())) &&
			!defender->hasDefender(attacker) && !CombatManager::instance()->areInDuel(attacker, defender) &&
			VluStronghold::interaction(defender, attacker) == VluStronghold::Access::PASS)
		attacker->updateCooldownTimer(defenseKey(defender), FactionManager::TEFTIMER);
}

inline bool canDefendGroup(CreatureObject* member, CreatureObject* aggressor) {
	return member->getFactionStatus() == FactionStatus::COVERT && member->getGroupID() &&
			aggressor->getFactionStatus() == FactionStatus::OVERT &&
			((member->isRebel() && aggressor->isImperial()) || (member->isImperial() && aggressor->isRebel())) &&
			!aggressor->checkCooldownRecovery(defenseKey(member));
}

inline bool factionTefAllowsAttack(CreatureObject* target, CreatureObject* attacker) {
	if (!attacker->getFaction() || attacker->getFaction() == target->getFaction() ||
			target->getPlayerObject()->getLastGcwPvpCombatActionTimestamp().isPast())
		return false;
	return attacker->getFactionStatus() == FactionStatus::OVERT ||
			(target->getFactionStatus() == FactionStatus::OVERT &&
			!attacker->getPlayerObject()->getLastGcwPvpCombatActionTimestamp().isPast());
}
}
