#pragma once
#include <cmath>
#include <string>

namespace VluLootVoucherPolicy {
constexpr int award = 1000;
inline const char* faction(const std::string& path) {
    if (path == "object/tangible/collection/reward/col_imperial_gcw_reward.iff") return "imperial";
    if (path == "object/tangible/collection/reward/col_rebel_gcw_reward.iff") return "rebel";
    return nullptr;
}
inline bool canRedeem(unsigned int uses) {
    return uses == 1;
}
}
