#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

namespace PersonalJediTrialPlacement {
struct Point { float x; float y; };
constexpr float PI2 = 6.283185307179586f;

inline Point siteOffset(uint64_t generation, unsigned index, float radius) {
	const float angle = PI2 * ((index + (generation % 16) * 7) % 16) / 16.f;
	return {std::cos(angle) * radius, std::sin(angle) * radius};
}

// Validate the WHOLE bounded wave before exposing any member. Try alternate
// orientations, never bypass a rejected terrain/region/collision check.
template <typename Permitted>
bool chooseWave(unsigned count, float radius, float extent, Permitted permitted,
		std::vector<Point>& result) {
	result.clear();
	if (count == 0 || count > 64 || !std::isfinite(radius) || radius <= 0 ||
			!std::isfinite(extent) || radius + 2.f > extent) return false;
	std::vector<Point> candidate;
	candidate.reserve(count);
	for (unsigned rotation = 0; rotation < 8; ++rotation) {
		candidate.clear();
		for (unsigned index = 0; index < count; ++index) {
			const float angle = PI2 * (index + rotation / 8.f) / count;
			Point point{std::cos(angle) * radius, std::sin(angle) * radius};
			if (!permitted(point)) break;
			candidate.push_back(point);
		}
		if (candidate.size() == count) {
			result.swap(candidate);
			return true;
		}
	}
	return false;
}
} // namespace PersonalJediTrialPlacement
