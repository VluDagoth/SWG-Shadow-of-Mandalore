#ifndef VLU_WALKER_CANNON_COMMAND_H
#define VLU_WALKER_CANNON_COMMAND_H

#include "CombatQueueCommand.h"
#include "server/zone/objects/creature/VehicleObject.h"
#include "server/zone/objects/creature/VluWalkerPolicy.h"
#include "server/zone/objects/creature/VluWalkerCannonAccess.h"
#include "server/zone/objects/creature/VluGcwUpgradePolicy.h"
#include "server/zone/objects/creature/VluEntityBalancePolicy.h"
#include "server/zone/objects/creature/VluRecruiterUpgradePolicy.h"

class VluWalkerCannonCommand : public CombatQueueCommand {
protected:
	// Isolated command tests supply an in-memory weapon, not a fake combat path.
	virtual ManagedReference<WeaponObject*> createCannon() const {
		return server->getZoneServer()->createObject(
			STRING_HASHCODE("object/weapon/ranged/vehicle/vehicle_atst_ranged.iff"), 0).castTo<WeaponObject*>();
	}
public:
	static int cooldown(CreatureObject* vehicle) {
		return vehicle == nullptr ? 3000 : VluRecruiterUpgradePolicy::cannonCycle(VluGcwUpgradePolicy::cannonCooldown(
			VluGcwUpgradePolicy::tier(vehicle->getLuaStringData("vlu_gcw_upgrade_walker_cooling").toCharArray())),
			vehicle->getLuaStringData("vlu_recruiter_walker_mode").toCharArray());
	}
	VluWalkerCannonCommand(const String& name, ZoneProcessServer* server) : CombatQueueCommand(name, server) {
		addToQueue = true;
		defaultTime = 3.f;
		range = VluWalkerPolicy::CANNON_RANGE;
		healthCostMultiplier = actionCostMultiplier = mindCostMultiplier = 0;
		poolsToDamage = CombatManager::HEALTH;
		combatSpam = "attack";
		// Rendering is deliberately handled by the walker branch in the combat
		// broadcaster, not a humanoid rifle animation on an unknown rider skeleton.
		animation = "fire_rifle_single_medium";
		stateMask = CreatureState::FEIGNDEATH | CreatureState::FROZEN |
			CreatureState::SWIMMING | CreatureState::CRAFTING;
	}

	int doQueueCommand(CreatureObject* player, const uint64& target, const UnicodeString& arguments) const override {
		if (player == nullptr || !player->isPlayerCreature() || player->getPlayerObject() == nullptr ||
			!player->getPlayerObject()->isOnline() || player->getPlayerObject()->isAFK() ||
			player->getPlayerObject()->isLoading() || player->isDead() || player->isIncapacitated() ||
			player->isKnockedDown() || !checkStateMask(player) ||
			!player->isRidingMount() || player->getWeapon() == nullptr)
			return INVALIDSTATE;

		auto vehicle = player->getParent().get().castTo<VehicleObject*>();
		if (vehicle == nullptr || !vehicle->isVehicleObject()) return INVALIDTARGET;
		// Toolbar/slash shots need no hidden vehicle ID. Keep the old menu's ID
		// as an optional stale-menu guard, never as authority to choose a hull.
		if (!arguments.isEmpty() && arguments.toString() != String::valueOf(vehicle->getObjectID()))
			return INVALIDTARGET;
		{
			VluWalkerCannonAccess::HullLock hullLock(vehicle);
			if (!hullLock.locked()) return GENERALERROR;
			if (!VluWalkerCannonAccess::eligible(player, vehicle)) return INVALIDTARGET;
			if (!player->checkCooldownRecovery("vlu_walker_cannon") ||
				!vehicle->checkCooldownRecovery("vlu_walker_cannon")) return GENERALERROR;
		}

		const uint64 targetID = target != 0 ? target : player->getTargetID();
		if (targetID == 0) {
			player->sendSystemMessage("Select a target for the laser cannon.");
			return INVALIDTARGET;
		}
		auto defender = server->getZoneServer()->getObject(targetID).castTo<TangibleObject*>();
		if (defender == nullptr || defender == player || defender == vehicle) return INVALIDTARGET;
		{
			// Carry only the pilot into normal target cross-locking, never hull.
			Locker targetLocker(defender, player);
			auto livingTarget = defender->asCreatureObject();
			if (defender->getZone() != player->getZone() ||
				(livingTarget != nullptr && (livingTarget->isDead() || livingTarget->isIncapacitated())) ||
				!defender->isAttackableBy(player) || !player->isInRange(defender, range) ||
				!CollisionManager::checkLineOfSight(player, defender)) return INVALIDTARGET;
		}

		// Private, nonpersistent per-shot weapon: never equip it, change the
		// player's inventory, or modify the NPC AT-ST's shared weapon template.
		auto cannon = createCannon();
		if (cannon == nullptr) return GENERALERROR;
		{
			Locker cannonLocker(cannon);
			cannon->setMinDamage(VluEntityBalancePolicy::increased(VluWalkerPolicy::CANNON_MIN_DAMAGE));
			cannon->setMaxDamage(VluEntityBalancePolicy::increased(VluWalkerPolicy::CANNON_MAX_DAMAGE));
			cannon->setMaxRange(range);
			cannon->setAttackSpeed(cooldown(vehicle) / 1000.f);
		}

		// Reserve before entering combat observers to prevent reentrant firing.
		// Both pilot and hull cooldowns prevent switching walkers to bypass it.
		{
			VluWalkerCannonAccess::HullLock hullLock(vehicle);
			if (!hullLock.locked()) return GENERALERROR;
			if (!VluWalkerCannonAccess::eligible(player, vehicle)) return INVALIDTARGET;
			if (!player->checkCooldownRecovery("vlu_walker_cannon") ||
				!vehicle->checkCooldownRecovery("vlu_walker_cannon")) {
				player->sendSystemMessage("The laser cannon is recharging.");
				return GENERALERROR;
			}
			player->updateCooldownTimer("vlu_walker_cannon", cooldown(vehicle));
			vehicle->updateCooldownTimer("vlu_walker_cannon", cooldown(vehicle));
		}
		// Combat may cross-lock defenders and run observers. Only pilot is held.
		return doCombatAction(player, targetID, "", cannon);
	}

	float getCommandDuration(CreatureObject* player, const UnicodeString&) const override {
		if (player == nullptr || !player->isRidingMount()) return 3.f;
		auto hull = player->getParent().get().castTo<VehicleObject*>();
		return cooldown(hull) / 1000.f;
	}
	float getCommandDurationForTarget(CreatureObject* player, SceneObject*, const UnicodeString& args) const override {
		return getCommandDuration(player, args);
	}
};
#endif
