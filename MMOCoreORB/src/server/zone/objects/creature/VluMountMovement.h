#ifndef VLU_MOUNT_MOVEMENT_H
#define VLU_MOUNT_MOVEMENT_H
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "VluRecruiterUpgradePolicy.h"
// Final metres/second shared by mount/login/buffs and movement validation.
namespace VluMountMovement {
constexpr std::uint32_t JETPACK = 0x32F87A54u;
constexpr std::uint32_t AV21 = 0xA819F8D9u;
constexpr std::uint32_t SITH_SPEEDER = 0x443F2987u;
constexpr std::uint32_t HK47_JETPACK = 0x3A19A20Du;
constexpr std::uint32_t JT12_JETPACK = 0x5C3FA920u;
constexpr float NORMAL_SPEED = 63.0f;
constexpr float ELITE_SPEED = 72.0f;
// Deliberate walking pace, not a slower animation over speeder movement.
// The stock AT-ST template documents a 2 m/s walk (6 m/s run).
constexpr float WALKER_SPEED = 2.0f;
inline bool isWalker(std::uint32_t crc) {
    // Exact rideable identities from VluWalkerPolicy, never NPC atst.iff.
    switch (crc) {
    case 0xa4d080afu: // tcg_at_pt_walker
    case 0x56216f8du: // walker_at_rt_camo
    case 0x0bd3d3f1u: // walker_at_rt_reg
    case 0xf5c8a835u: // walker_at_xt
    case 0xf647bbb8u: // walker_at_xt_player
    case 0xdf9e5c2fu: // vehicle_atpt
    case 0xe9ce46dfu: // vehicle_atrt
    case 0x06de37efu: // vehicle_atxt
    case 0x01f0d47du: // walker_at_st
    case 0x6d101582u: // hoth_at_st
    case 0xa51a3221u: // temp_walker1
    case 0xf2e64ba7u: // vehicle_atst
    case 0x72f79b60u: // vehicle_atat
        return true;
    default: return false;
    }
}
inline bool isElite(std::uint32_t crc) {
    return crc == AV21 || crc == SITH_SPEEDER || crc == JETPACK ||
        crc == HK47_JETPACK || crc == JT12_JETPACK;
}
inline float baseSpeed(std::uint32_t crc) {
    return isWalker(crc) ? WALKER_SPEED : (isElite(crc) ? ELITE_SPEED : NORMAL_SPEED);
}
inline float speed(std::uint32_t crc, float multiplier, const std::string& specialization="") {
    // Preserve slows, but positive buffs cannot exceed the vehicle's tier cap.
    if (!std::isfinite(multiplier)) return 0.0f;
    return baseSpeed(crc) * std::max(0.0f, std::min(1.0f, multiplier)) *
        (isWalker(crc) ? VluRecruiterUpgradePolicy::walkerSpeed(specialization) : 1.f);
}
}
#endif
