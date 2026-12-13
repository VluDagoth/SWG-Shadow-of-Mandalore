#pragma once
#include <cstdint>

namespace VluCombatTrace {
constexpr std::uint64_t CharacterID = 281475025126620ULL;
constexpr bool isTarget(std::uint64_t id, bool player) { return player && id == CharacterID; }

// Caller serializes access. No game state, I/O, strings or wall-clock dependence.
class Budget {
    std::uint64_t deadline = 0, last = 0, bucket = 0;
    unsigned total = 0, inBucket = 0;
public:
    bool exhausted() const { return total >= 200; }
    bool claim(std::uint64_t wall, std::uint64_t monotonicMs, std::uint64_t expires) {
        if (exhausted() || expires <= wall || expires - wall > 3600 || monotonicMs < last)
            return false;
        if (total && monotonicMs >= deadline) return false;
        const auto currentBucket = monotonicMs / 1000;
        if (total && currentBucket == bucket && inBucket >= 10) return false;
        if (!total) deadline = monotonicMs + (expires - wall) * 1000;
        if (!total || currentBucket != bucket) { bucket = currentBucket; inBucket = 0; }
        last = monotonicMs;
        ++inBucket;
        ++total;
        return true;
    }
};
}
