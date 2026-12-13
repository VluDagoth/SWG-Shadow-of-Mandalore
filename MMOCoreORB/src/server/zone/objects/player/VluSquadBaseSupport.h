#ifndef VLUSQUADBASESUPPORT_H_
#define VLUSQUADBASESUPPORT_H_

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/scene/SceneObjectType.h"

namespace VluSquadBaseSupport {
inline uint64 decimal(const String& text) {
	if (text.isEmpty() || text.length() > 16 || text.charAt(0) == '0') return 0;
	uint64 value = 0;
	for (int i = 0; i < text.length(); ++i) {
		char c = text.charAt(i);
		if (c < '0' || c > '9') return 0;
		value = value * 10 + uint64(c - '0');
	}
	return value <= 9007199254740991ULL ? value : 0;
}
inline bool kindAllowed(const String& kind) {
	return kind == "medical" || kind == "resupply" || kind == "repair" || kind == "recon" || kind == "uplink";
}
// Called only after the serialized world controller reserves finite supplies.
// Independently revalidate player/module/core state before applying any effect.
inline bool apply(CreatureObject* player, TangibleObject* module, const String& kind) {
	if (!kindAllowed(kind) || player == nullptr || module == nullptr || !player->isPlayerCreature()) return false;
	Locker playerLocker(player);
	auto ghost = player->getPlayerObject();
	auto zone = player->getZone();
	if (ghost == nullptr || !ghost->isOnline() || zone == nullptr || module->getZone() != zone ||
		player->isDead() || player->isIncapacitated() || player->isInCombat() || player->isRidingMount() ||
		player->getParentID() != 0 || !player->isInRange(module, 6) || module->isBroken() ||
		player->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
		player->getActiveSession(SessionFacadeType::CRAFTING) != nullptr ||
		!player->checkCooldownRecovery("vluSquadBaseSupport")) return false;
	if (module->getServerObjectCRC() != ("object/tangible/furniture/all/vlu_squad_module_" + kind + ".iff").hashCode() ||
		module->getLuaStringData("vlu_squad_active") != "1" ||
		decimal(module->getLuaStringData("vlu_squad_expires")) <= System::getTime()) return false;
	auto core = zone->getZoneServer()->getObject(decimal(module->getLuaStringData("vlu_squad_core")));
	if (core == nullptr || !core->isTangibleObject() || core->getZone() != zone ||
		core->getServerObjectCRC() != STRING_HASHCODE("object/tangible/furniture/all/vlu_squad_base_core.iff") ||
		core->asTangibleObject()->isBroken() || core->asTangibleObject()->getLuaStringData("vlu_squad_base") != module->getLuaStringData("vlu_squad_base")) return false;
	if (module->getFaction() != 0) {
		if (player->getFactionStatus() != FactionStatus::OVERT || player->getFaction() != module->getFaction()) return false;
	} else {
		if (player->getFactionStatus() == FactionStatus::OVERT) return false;
		const uint64 ownerID = decimal(module->getLuaStringData("vlu_squad_owner"));
		if (ownerID != player->getObjectID()) {
			auto owner = zone->getZoneServer()->getObject(ownerID);
			if (owner == nullptr || !owner->isPlayerCreature() || !player->isGrouped() ||
				player->getGroupID() != owner->asCreatureObject()->getGroupID()) return false;
		}
	}
	bool changed = false;
	if (kind == "medical" || kind == "resupply") {
		for (int pool : {0, 3, 6}) {
			if ((kind == "medical") != (pool == 0)) continue;
			if (player->getHAM(pool) < player->getMaxHAM(pool) - player->getWounds(pool)) {
				changed = player->healDamage(player, pool, 3000, true, true) > 0 || changed;
			}
		}
	} else if (kind == "repair") {
		auto weapon = player->getWeapon();
		if (weapon == nullptr || weapon->isBroken() || weapon->getConditionDamage() <= 0 ||
			weapon->getParentRecursively(SceneObjectType::PLAYERCREATURE).get() != player) return false;
		Locker weaponLocker(weapon, player);
		weapon->setConditionDamage(Math::max(0, weapon->getConditionDamage() - 1000), true);
		changed = true;
	} else if (kind == "uplink") {
		const uint32 crc = STRING_HASHCODE("vluSquadUplink");
		if (player->hasBuff(crc)) return false;
		ManagedReference<Buff*> buff = new Buff(player, crc, 60, BuffType::SKILL);
		buff->setSkillModifier("attack_accuracy", 10);
		buff->setSkillModifier("private_group_melee_defense", 10);
		buff->setSkillModifier("private_group_ranged_defense", 10);
		player->addBuff(buff); changed = true;
	} else if (kind == "recon") {
		SortedVector<ManagedReference<QuadTreeEntry*> > objects;
		zone->getInRangeObjects(player->getPositionX(), player->getPositionY(), 128, &objects, true, false);
		int hostiles = 0;
		for (int i = 0; i < objects.size() && i < 2048; ++i) {
			auto object = cast<SceneObject*>(objects.get(i).get());
			if (object == nullptr || !object->isCreatureObject() || object == player) continue;
			auto target = object->asCreatureObject();
			if (!target->isInvisible() && !target->isDead() && !target->isIncapacitated() &&
				target->getParentID() == 0 && target->isAttackableBy(player) &&
				CollisionManager::checkLineOfSight(player, target)) ++hostiles;
		}
		player->sendSystemMessage("Recon report: " + String::valueOf(hostiles) + " hostile contacts with line of sight within 128 metres. Invisible contacts are not counted.");
		changed = true;
	}
	if (changed) player->updateCooldownTimer("vluSquadBaseSupport", 60000);
	return changed;
}
}
#endif
