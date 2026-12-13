#ifndef VLU_GCW_UPGRADE_POLICY_H
#define VLU_GCW_UPGRADE_POLICY_H
#include <algorithm>
#include <cmath>
#include <string>

namespace VluGcwUpgradePolicy {
constexpr int MAX_TIER = 3;
inline int tier(const std::string& value) {
    if (value.empty()) return 0;
    if (value == "1") return 1;
    if (value == "2") return 2;
    if (value == "3") return 3;
    return -1; // A damaged marker never resets the upgrade allowance.
}
inline double weaponDamage(double current, int previousTier) {
    if (!std::isfinite(current) || current < 0 || previousTier < 0 || previousTier >= MAX_TIER)
        return -1;
    // Incremental ratio yields 110/120/130%, not repeated compounding.
    return current * (1.0 + .10 * (previousTier + 1)) / (1.0 + .10 * previousTier);
}
inline int walkerMaximum(int level) {
    return level >= 0 && level <= MAX_TIER ? 1000000 + level * 250000 : 1000000;
}
inline int cannonCooldown(int level) {
    return level >= 0 && level <= MAX_TIER ? 3000 - level * 300 : 3000;
}
inline double armorResistance(double current) {
    if (!std::isfinite(current) || current < 0 || current > 100) return -1;
    return current >= 90 ? current : std::min(90.0, current + 2.0);
}
}
#endif
