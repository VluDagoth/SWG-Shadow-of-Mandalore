#ifndef VLUSQUADCOMBATCOMMAND_H_
#define VLUSQUADCOMBATCOMMAND_H_

#include "CombatQueueCommand.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"

namespace VluSquadCombat {
inline String skill(const String& name) {
	if (name == "squadsuppressivefire") return "outdoors_squadleader_offense_02";
	if (name == "squadbreachshot") return "outdoors_squadleader_offense_04";
	if (name == "squadlaststand") return "outdoors_squadleader_master";
	return "";
}
inline int cooldown(const String& name) {
	if (name == "squadsuppressivefire") return 12000;
	if (name == "squadbreachshot") return 20000;
	if (name == "squadlaststand") return 90000;
	return 0;
}
}

// Player-only personal combat tools. Attacks keep the normal weapon, LOS,
// target legality, combat cost, state resistance and PvP admission paths.
class VluSquadCombatCommand : public CombatQueueCommand {
	String ability;
public:
	VluSquadCombatCommand(const String& name, ZoneProcessServer* server)
		: CombatQueueCommand(name, server), ability(name.toLowerCase()) {}

	int doQueueCommand(CreatureObject* player, const uint64& target, const UnicodeString& arguments) const override {
		const String required = VluSquadCombat::skill(ability);
		if (player == nullptr || !player->isPlayerCreature() || required.isEmpty() || !player->hasSkill(required))
			return GENERALERROR;
		if (player->isDead() || player->isIncapacitated() || player->isRidingMount() ||
			!checkStateMask(player) || !checkInvalidLocomotions(player)) return INVALIDSTATE;
		auto ghost = player->getPlayerObject();
		if (ghost == nullptr || !ghost->isOnline() || ghost->isAFK() || player->getZone() == nullptr)
			return GENERALERROR;
		if (!player->checkCooldownRecovery(ability)) {
			player->sendSystemMessage("That Squad Leader combat ability is still recharging.");
			return GENERALERROR;
		}
		if (ability != "squadlaststand") {
			const int result = doCombatAction(player, target, arguments);
			if (result == SUCCESS) player->updateCooldownTimer(ability, VluSquadCombat::cooldown(ability));
			return result;
		}
		const uint32 crc = STRING_HASHCODE("vluSquadLastStand");
		if (player->hasBuff(crc) || player->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
			player->getActiveSession(SessionFacadeType::CRAFTING) != nullptr) return GENERALERROR;
		if (player->getHAM(CreatureAttribute::ACTION) <= 150 || player->getHAM(CreatureAttribute::MIND) <= 150)
			return INSUFFICIENTHAM;
		ManagedReference<Buff*> stance = new Buff(player, crc, 20, BuffType::SKILL);
		stance->setSkillModifier("melee_defense", 50);
		stance->setSkillModifier("ranged_defense", 50);
		stance->setSkillModifier("knockdown_defense", 50);
		stance->setSkillModifier("stun_defense", 50);
		player->updateCooldownTimer(ability, VluSquadCombat::cooldown(ability));
		player->inflictDamage(player, CreatureAttribute::ACTION, 150, true);
		player->inflictDamage(player, CreatureAttribute::MIND, 150, true);
		player->addBuff(stance);
		player->sendSystemMessage("Last Stand: +50 melee, ranged, knockdown and stun defense for 20 seconds.");
		return SUCCESS;
	}
};
#endif
