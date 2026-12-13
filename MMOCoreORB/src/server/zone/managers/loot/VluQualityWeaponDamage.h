#ifndef VLUQUALITYWEAPONDAMAGE_H_
#define VLUQUALITYWEAPONDAMAGE_H_

#include <cmath>
#include <limits>
#include <cstring>

namespace VluQualityWeaponDamage {
enum class Quality { Ordinary, Exceptional, Legendary };
inline float multiplier(Quality quality) {
    return quality == Quality::Legendary ? 10.f : quality == Quality::Exceptional ? 5.f : 1.f;
}
inline Quality provenance(const char* stamp) {
    if (stamp != nullptr && std::strcmp(stamp, "10") == 0) return Quality::Legendary;
    if (stamp != nullptr && std::strcmp(stamp, "5") == 0) return Quality::Exceptional;
    return Quality::Ordinary;
}
// Provenance is written only at loot generation from the actual rarity roll.
// Pure effective-value scaling never rewrites stored/crafted damage or names.
inline bool scale(float& minimum, float& maximum, Quality quality) {
    const float factor = multiplier(quality);
    if (factor == 1.f || !std::isfinite(minimum) || !std::isfinite(maximum) ||
        minimum < 0 || maximum < minimum || maximum > std::numeric_limits<float>::max() / factor)
        return false;
    minimum *= factor;
    maximum *= factor;
    return true;
}
inline float effective(float damage, const char* stamp) {
    float maximum = damage;
    scale(damage, maximum, provenance(stamp));
    return damage;
}
}
#endif
