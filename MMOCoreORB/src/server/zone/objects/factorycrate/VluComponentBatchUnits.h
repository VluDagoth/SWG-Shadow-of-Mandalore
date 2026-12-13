#ifndef VLU_COMPONENT_BATCH_UNITS_H_
#define VLU_COMPONENT_BATCH_UNITS_H_
#include <cstdint>

// Counts batches only for Component prototypes; medicine counts are charges.
namespace VluComponentBatchUnits {
struct State { uint32_t items; uint32_t remainder; };

inline uint64_t available(uint32_t items, uint32_t perItem, uint32_t remainder) {
    if (!items || !perItem || remainder >= perItem) return 0;
    return uint64_t(items - 1) * perItem + (remainder ? remainder : perItem);
}
inline uint32_t firstItem(uint32_t items, uint32_t perItem, uint32_t remainder) {
    return available(items, perItem, remainder) ? (remainder ? remainder : perItem) : 0;
}
inline bool consume(uint32_t items, uint32_t perItem, uint32_t remainder,
                    uint64_t units, State& result) {
    const uint64_t count = available(items, perItem, remainder);
    if (!units || units > count) return false;
    const uint64_t left = count - units;
    result.items = uint32_t(left / perItem + (left % perItem != 0));
    result.remainder = uint32_t(left % perItem);
    return true;
}
}
#endif
