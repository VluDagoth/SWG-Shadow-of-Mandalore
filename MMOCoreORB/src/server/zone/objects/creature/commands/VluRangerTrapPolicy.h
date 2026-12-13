#pragma once
#include <algorithm>
#include <limits>

namespace VluRangerTrapPolicy {
inline int damage(int base, bool player) {
    if (base <= 0) return 0;
    return player ? std::min(base, std::numeric_limits<int>::max() / 3) * 3 : base;
}
inline bool hit(int roll, float ordinaryChance, bool master) {
    const float chance = master ? 80.0f : std::max(0.0f, std::min(100.0f, ordinaryChance));
    return roll >= 0 && roll < 100 && roll < chance;
}
inline int duration(int seconds, bool pvp) {
    return pvp ? std::min(std::max(seconds, 0), 8) : seconds;
}
}
