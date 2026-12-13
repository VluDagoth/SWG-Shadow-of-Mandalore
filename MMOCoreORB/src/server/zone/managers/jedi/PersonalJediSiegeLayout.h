#pragma once

#include <algorithm>
#include "PersonalJediTrialPlacement.h"

namespace PersonalJediSiegeLayout {
using PersonalJediTrialPlacement::Point;
constexpr float PI2 = PersonalJediTrialPlacement::PI2;
constexpr float EXTENT = 64.f;
constexpr unsigned RETRIES = 3;
constexpr uint64_t RETRY_MS = 1000;
constexpr uint64_t WARNING_MS = 5000;
// The three open lanes bisect the three walls. A conservative ten-metre
// footprint encloses each sixteen-metre wall, including its ends.
struct Wall { Point center; float heading; };
constexpr Wall WALLS[] = {
	{{-18.f, 0.f}, PI2 / 4.f},
	{{9.f, 15.588457f}, -PI2 / 12.f},
	{{9.f, -15.588457f}, PI2 / 12.f}
};

inline Point friendly(unsigned index) {
	const float angle = PI2 * (index < 3 ? index : index - 3) / (index < 3 ? 3.f : 6.f);
	const float radius = index < 3 ? 8.f : 5.f;
	return {std::cos(angle) * radius, std::sin(angle) * radius};
}

inline bool clearOfWalls(Point point, float clearance) {
	for (const auto& wall : WALLS) {
		const float dx = point.x - wall.center.x, dy = point.y - wall.center.y;
		if (dx * dx + dy * dy < (10.f + clearance) * (10.f + clearance)) return false;
	}
	return true;
}

// All candidates stay in the reserved footprint, outside the base. Validate
// whole groups and their routes before exposing any actor. No permission bypass.
template <typename Permitted>
bool chooseWave(unsigned count, float requestedRadius, float clearance,
		Permitted permitted, std::vector<Point>& result) {
	result.clear();
	if (count == 0 || count > 6 || !std::isfinite(requestedRadius) ||
			requestedRadius <= 0 || !std::isfinite(clearance) || clearance < 2.f) return false;
	for (float extra : {0.f, 4.f, 8.f, 12.f}) {
	 for (float turn : {0.f, PI2 / 60.f, -PI2 / 60.f}) {
		std::vector<Point> candidate;
		for (unsigned index = 0; index < count; ++index) {
			const float angle = PI2 * (index % 3) / 3.f + turn;
			const float radius = std::max(32.f, requestedRadius) + extra + 8.f * (index / 3);
			if (radius + clearance > EXTENT) break;
			const Point point{std::cos(angle) * radius, std::sin(angle) * radius};
			bool clear = true;
			// Sample the approach down to the objective ring, not just spawn origins.
			const unsigned steps = static_cast<unsigned>(std::ceil((radius - 8.f) / 2.f));
			for (unsigned step = 0; step <= steps; ++step) {
				const float r = 8.f + (radius - 8.f) * step / steps;
				const Point approach{std::cos(angle) * r, std::sin(angle) * r};
				if (!clearOfWalls(approach, clearance) || !permitted(approach, clearance)) {
					clear = false;
					break;
				}
			}
			if (!clear) break;
			candidate.push_back(point);
		}
		if (candidate.size() == count) { result.swap(candidate); return true; }
	 }
	}
	return false;
}
} // namespace PersonalJediSiegeLayout
