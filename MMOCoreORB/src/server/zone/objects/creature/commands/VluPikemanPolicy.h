#pragma once
#include <algorithm>
#include <cmath>

namespace VluPikemanPolicy {
enum Stance { NONE=0, PHALANX=1, REAVER=2, PURSUER=3 };
inline bool validStance(int value) { return value >= PHALANX && value <= PURSUER; }
inline int momentum(int previous, bool counter) {
    return std::min(5, std::max(0, std::min(5, previous)) + (counter ? 2 : 1));
}
inline float outgoing(int stance, int stacks, bool finisher, bool counterReady) {
    float factor = stance == REAVER ? 1.15f : stance == PURSUER ? .90f : 1.f;
    if (finisher) factor *= 1.f + .10f * std::max(0, std::min(5, stacks));
    if (counterReady && finisher) factor *= 1.25f;
    return factor;
}
inline float incoming(int stance, bool braced) {
    return braced ? .75f : stance == PHALANX ? .85f : stance == REAVER ? 1.10f : 1.f;
}
inline int controlSeconds(bool playerControlled, int previousApplications, bool immuneBoss) {
    if (immuneBoss) return 0;
    if (!playerControlled) return 6;
    return previousApplications == 0 ? 4 : previousApplications == 1 ? 2 : 0;
}
inline bool validMove(float distance, float heightDelta, bool outdoors, bool mobile,
                      bool collisionFree, bool sameZone) {
    return std::isfinite(distance) && std::isfinite(heightDelta) && distance > 0 &&
        distance <= 6.f && std::abs(heightDelta) <= 1.5f &&
        outdoors && mobile && collisionFree && sameZone;
}
}
