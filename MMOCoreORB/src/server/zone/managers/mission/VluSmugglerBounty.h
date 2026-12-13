#pragma once
#include <ctime>
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/mission/MissionObject.h"

// Dedicated, deposit-funded exposure. It never consumes player-funded revenge
// bounties or Jedi visibility, and an expired mission never grants attack rights.
namespace VluSmugglerBounty {
constexpr int deposit = 250000;
constexpr int duration = 1800;
inline bool activeAt(uint64 credits, uint64 until, uint64 now) {
    return credits == deposit && until > now && until - now <= duration;
}
inline bool active(CreatureObject* actor) {
    if (actor == nullptr || !actor->isPlayerCreature()) return false;
    const uint64 now = std::time(nullptr);
    const uint64 until = actor->getScreenPlayState("vluSmugglerBountyUntil");
    return activeAt(actor->getScreenPlayState("vluSmugglerBountyCredits"), until, now);
}
inline bool special(MissionObject* mission) {
    return mission != nullptr && mission->getSmugglerBountyExpiry() != 0;
}
inline bool valid(MissionObject* mission, CreatureObject* target) {
    return !special(mission) || (active(target) &&
        mission->getSmugglerBountyExpiry() == target->getScreenPlayState("vluSmugglerBountyUntil"));
}
}
