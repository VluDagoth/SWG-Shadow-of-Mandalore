#pragma once
#include "VluCombatTracePolicy.h"
namespace server { namespace zone {
class ZoneProcessServer;
namespace objects { namespace creature {
class CreatureObject;
namespace commands { class QueueCommand; }
}}
}}

namespace VluCombatTrace {
enum class Event {
    Received, Spam, Unknown, Immediate, QueueFull, Queued, Execute,
    BladeRule, Ability, CommandGroup, Admin, Result,
    Target, NoWeapon, WeaponType, Dead, Afk, Kneeling, Prone, Range,
    TooClose, LineOfSight, CellPermission, BuildingPermission, CombatResult
};
// No command arguments or names accepted by this interface. Observation only.
void record(server::zone::objects::creature::CreatureObject* actor,
            const server::zone::objects::creature::commands::QueueCommand* command, Event event,
            std::uint32_t crc, std::uint32_t counter, std::uint64_t target,
            int detail = 0, float value = 0) noexcept;
void received(server::zone::objects::creature::CreatureObject* actor,
              server::zone::ZoneProcessServer* server,
              std::uint32_t crc, std::uint32_t counter, std::uint64_t target,
              bool spam) noexcept;
int outcome(server::zone::objects::creature::CreatureObject* actor,
            const server::zone::objects::creature::commands::QueueCommand* command, Event event,
            std::uint64_t target, int original) noexcept;
}
