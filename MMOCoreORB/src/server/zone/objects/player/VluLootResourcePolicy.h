#pragma once
#include <array>
#include <string>

namespace VluLootResourcePolicy {
constexpr int units = 1000;
inline bool accepts(const std::string& path) {
    return path == "object/tangible/item/loot_crates/base_crate_01.iff";
}
inline const std::array<const char*, 12>& types() {
    static const std::array<const char*, 12> value = {{
        "iron_smelted", "gas_inert_mixed", "steel_smelted", "aluminum_smelted",
        "copper_smelted", "ore_carbonate_low_grade", "gemstone_mixed_low_quality",
        "chemical_compound", "water_solution", "processed_wood",
        "synthesized_hides", "ground_bones"
    }};
    return value;
}
}
