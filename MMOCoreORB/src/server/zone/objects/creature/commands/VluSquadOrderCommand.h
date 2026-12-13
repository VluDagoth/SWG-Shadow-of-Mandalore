#ifndef VLUSQUADORDERCOMMAND_H_
#define VLUSQUADORDERCOMMAND_H_

#include "SquadLeaderCommand.h"
#include "VluSquadOrderEffects.h"

// Requires the paired command/skill/client catalogue in the same release.
class VluSquadOrderCommand : public SquadLeaderCommand {
	String order;
public:
	VluSquadOrderCommand(const String& name, ZoneProcessServer* server)
		: SquadLeaderCommand(name, server), order(name.toLowerCase()) {}

	int doQueueCommand(CreatureObject* player, const uint64& target, const UnicodeString& arguments) const override {
		if (player == nullptr || !player->isPlayerCreature())
			return GENERALERROR;
		const bool focus = order == "focusfire";
		const bool hold = order == "holdposition";
		const bool escape = order == "breakcontact";
		const bool resupply = order == "emergencyresupply";
		if (!focus && !hold && !escape && !resupply)
			return GENERALERROR;
		const String required = focus ? "outdoors_squadleader_offense_04"
			: hold ? "outdoors_squadleader_defense_04"
			: escape ? "outdoors_squadleader_movement_04" : "outdoors_squadleader_support_04";
		if (!player->hasSkill(required))
			return GENERALERROR;
		if (player->isDead() || player->isIncapacitated() || player->isRidingMount())
			return INVALIDSTATE;
		if (!checkStateMask(player) || !checkInvalidLocomotions(player))
			return INVALIDSTATE;
		ManagedReference<GroupObject*> group = player->getGroup();
		if (!checkGroupLeader(player, group) || player->getZone() == nullptr)
			return GENERALERROR;
		if (!player->checkCooldownRecovery(order)) {
			player->sendSystemMessage("That squad order is still recharging.");
			return GENERALERROR;
		}
		if (focus) {
			ManagedReference<SceneObject*> object = server->getZoneServer()->getObject(target);
			if (object == nullptr || !object->isCreatureObject())
				return INVALIDTARGET;
			CreatureObject* enemy = cast<CreatureObject*>(object.get());
			Locker targetLock(enemy, player);
			if (enemy->isDead() || enemy->isIncapacitated()
				|| enemy->getZone() != player->getZone()
				|| enemy->getParentID() != player->getParentID()
				|| !player->isInRange(enemy, 64) || !enemy->isAttackableBy(player))
				return INVALIDTARGET;
		}
		const int cooldown = (escape || resupply) ? 90000 : 60000;
		bool hasRecipient = false;
		for (int i = 0; i < group->getGroupSize(); ++i) {
			ManagedReference<CreatureObject*> member = group->getGroupMember(i);
			if (member == nullptr || !member->isPlayerCreature())
				continue;
			Locker memberLock(member, player);
			if (member->getGroup() == group && isValidGroupAbilityTarget(player, member, false)
				&& member->checkCooldownRecovery("vlu_received_" + order)
				&& (!resupply || member->getHAM(CreatureAttribute::ACTION) < member->getMaxHAM(CreatureAttribute::ACTION)
					|| member->getHAM(CreatureAttribute::MIND) < member->getMaxHAM(CreatureAttribute::MIND))) {
				hasRecipient = true;
				break;
			}
		}
		if (!hasRecipient) {
			player->sendSystemMessage("No nearby squadmate can benefit from that order yet.");
			return GENERALERROR;
		}
		if (resupply) {
			if (player->getActiveSession(SessionFacadeType::TRADE) != nullptr)
				return GENERALERROR;
			ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");
			if (inventory == nullptr)
				return GENERALERROR;
			ManagedReference<TangibleObject*> supplies;
			for (int i = 0; i < inventory->getContainerObjectsSize(); ++i) {
				ManagedReference<SceneObject*> item = inventory->getContainerObject(i);
				if (item != nullptr && item->isTangibleObject()
					&& item->getServerObjectCRC() == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_supplies.iff")) {
					auto candidate = cast<TangibleObject*>(item.get());
					if (candidate->getUseCount() > 0) { supplies = candidate; break; }
				}
			}
			if (supplies == nullptr) {
				player->sendSystemMessage("Emergency Resupply requires a Squad Supply Pack in your main inventory.");
				return GENERALERROR;
			}
			Locker suppliesLock(supplies, player);
			if (supplies->getParentID() != inventory->getObjectID() || supplies->getUseCount() <= 0)
				return GENERALERROR;
			supplies->decreaseUseCount(1);
		} else if (!inflictHAM(player, 0, 100, 100))
			return GENERALERROR;
		// Reserve before recipient locks. Each recipient also has a cooldown,
		// so rotating leaders cannot repeatedly cleanse the same player.
		player->updateCooldownTimer(order, cooldown);
		for (int i = 0; i < group->getGroupSize(); ++i) {
			ManagedReference<CreatureObject*> member = group->getGroupMember(i);
			if (member == nullptr || !member->isPlayerCreature())
				continue;
			Locker memberLock(member, player);
			if (member->getGroup() != group || !isValidGroupAbilityTarget(player, member, false)
				|| !member->checkCooldownRecovery("vlu_received_" + order))
				continue;
			member->updateCooldownTimer("vlu_received_" + order, cooldown);
			if (resupply) {
				member->healDamage(player, CreatureAttribute::ACTION, 1000);
				member->healDamage(player, CreatureAttribute::MIND, 1000);
				member->sendSystemMessage("Emergency Resupply: up to 1000 Action and 1000 Mind restored.");
			} else if (escape) {
				VluSquadOrderEffects::breakContact(member.get());
				member->sendSystemMessage("Break Contact: immobilized and frozen states cleared. Other harmful effects remain.");
			} else {
				const uint32 crc = focus ? STRING_HASHCODE("vluFocusFire") : STRING_HASHCODE("vluHoldPosition");
				ManagedReference<Buff*> buff = new VluSquadOrderBuff(member, crc, focus ? 20 : 30,
					group->getObjectID(), target, player->getParentID(), player->getZone()->getZoneName(),
					player->getWorldPositionX(), player->getWorldPositionY());
				Locker buffLock(buff);
				member->addBuff(buff);
				member->sendSystemMessage(focus ? "Focus Fire: +25 accuracy against the designated target for 20 seconds."
					: "Hold This Position: +25 defense within 12 metres of this position for 30 seconds.");
			}
			checkForTef(player, member);
		}
		return SUCCESS;
	}
};

#endif
