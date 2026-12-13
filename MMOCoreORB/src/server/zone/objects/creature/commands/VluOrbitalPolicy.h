#pragma once
#include <cmath>
#include <sstream>
#include <string>

namespace VluOrbitalPolicy {
constexpr float RANGE = 80.f;
constexpr float RADIUS = 25.f;
constexpr int RECHARGE = 300;
constexpr int WARNING_MS = 5000;
inline bool coordinates(const std::string& text, float& x, float& y) {
    if (text.size() > 128) return false;
    std::istringstream stream(text);
    float a, b; std::string extra;
    if (!(stream >> a >> b) || (stream >> extra) || !std::isfinite(a) || !std::isfinite(b)) return false;
    x = a; y = b; return true;
}
inline float falloff(float distance) {
    if (!std::isfinite(distance) || distance < 0 || distance > RADIUS) return 0;
    return 1.f - .75f * distance / RADIUS;
}
inline float damage(bool playerControlled, bool fire, bool maximum, float distance) {
    const float base = fire ? (playerControlled ? 500.f : 2500.f) :
        (playerControlled ? (maximum ? 15000.f : 10000.f) : (maximum ? 100000.f : 75000.f));
    return base * falloff(distance);
}
}
