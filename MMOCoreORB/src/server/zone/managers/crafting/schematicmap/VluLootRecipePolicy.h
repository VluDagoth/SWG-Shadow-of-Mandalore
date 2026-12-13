#pragma once
#include <string>

namespace VluLootRecipePolicy {
// Only this release's private recipe-ID namespace may refresh a persisted CRC.
// Ordinary profession drafts and other custom schematic migrations are untouched.
inline bool ownsClient(const std::string& path) {
    const std::string prefix = "object/draft_schematic/vlu_loot/shared_recipe_";
    if (path.size() != prefix.size() + 16 + 4 || path.compare(0, prefix.size(), prefix) != 0 ||
            path.compare(path.size() - 4, 4, ".iff") != 0)
        return false;
    for (size_t i = prefix.size(); i < prefix.size() + 16; ++i) {
        const char c = path[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    }
    return true;
}
}
