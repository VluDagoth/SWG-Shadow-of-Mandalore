#pragma once
#include <algorithm>
#include <string>

namespace VluLootCrystalPolicy {
// The native crystal generator derives grade from item level, not the unused
// quality crafting field. These two explicit reward identities promise a grade.
inline int levelFor(const std::string& identity, int level) {
    if (identity == "krayt_dragon_pearl_premium")
        return std::max(220, std::min(329, level));
    if (identity == "krayt_dragon_pearl_flawless")
        return std::max(330, level);
    return level;
}
}
