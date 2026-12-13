#ifndef VLUCARBINEERCOMMAND_H_
#define VLUCARBINEERCOMMAND_H_

#include "CombatQueueCommand.h"
#include "server/zone/objects/player/PlayerObject.h"

class VluCarbineerCommand : public CombatQueueCommand {
public:
    VluCarbineerCommand(const String& name, ZoneProcessServer* server) : CombatQueueCommand(name, server) {}

    int doQueueCommand(CreatureObject* player, const uint64& target, const UnicodeString& args) const override {
        const auto crc = getNameCRC();
        const bool running = crc == STRING_HASHCODE("carbinerunningburst");
        const bool escape = crc == STRING_HASHCODE("carbinebreakcontact");
        const String skill = running ? "combat_carbine_novice" : escape ? "combat_carbine_speed_03" : "combat_carbine_support_03";
        if (!player || !player->isPlayerCreature() || !player->hasSkill(skill))
            return GENERALERROR;
        auto ghost = player->getPlayerObject();
        if (!ghost || !ghost->isOnline() || !checkStateMask(player) || !checkInvalidLocomotions(player) ||
            player->isDead() || player->isIncapacitated() || player->isRidingMount())
            return INVALIDSTATE;
        if (!player->checkCooldownRecovery(getQueueCommandName())) {
            player->sendSystemMessage("That carbine ability is recharging.");
            return GENERALERROR;
        }
        if (escape && (player->isSnared() || player->isImmobilized() || player->isFrozen() || !player->isStanding())) {
            player->sendSystemMessage("You need freedom of movement to break contact.");
            return INVALIDSTATE;
        }
        int result = doCombatAction(player, target, args);
        if (result == SUCCESS)
            player->updateCooldownTimer(getQueueCommandName(), running ? 3000 : escape ? 20000 : 14000);
        return result;
    }
};
#endif
