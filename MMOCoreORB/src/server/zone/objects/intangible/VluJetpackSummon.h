#ifndef VLU_JETPACK_SUMMON_H
#define VLU_JETPACK_SUMMON_H

#include <cstdint>

// Exact existing identities: apply the stock hover/auto-mount path on every
// summon, including already-saved control devices. No data migration or stats.
namespace VluJetpackSummon {
constexpr std::uint32_t STOCK = 0x32f87a54u;
constexpr std::uint32_t HK47 = 0x3a19a20du;

inline bool autoMount(std::uint32_t serverTemplateCRC) {
    return serverTemplateCRC == STOCK || serverTemplateCRC == HK47;
}
}

#endif
