#pragma once

#include <cstdint>

namespace server {
namespace zone {
namespace objects {
namespace creature {
class CreatureObject;
}
}
}
}

namespace PersonalJediTrials {

// Packet-only posture projection for a legitimately defeated Ascension
// Reflection. The server-side CreatureObject remains DEAD.
uint8_t combatPresentationPosture(
		server::zone::objects::creature::CreatureObject* creature) noexcept;

} // namespace PersonalJediTrials
