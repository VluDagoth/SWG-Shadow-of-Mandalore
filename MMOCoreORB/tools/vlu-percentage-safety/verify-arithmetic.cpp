#include "server/zone/objects/creature/VluPercentageSafety.h"
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdint>
#include <iostream>

int main() {
	for (int percent = 0; percent <= 10000; ++percent) {
		const float remaining = VluPercentageSafety::remainingFraction(percent);
		assert(remaining >= 0.f && remaining <= 1.f);
		if (percent <= 100)
			assert(remaining == 1.f - percent / 100.f);
		else
			assert(remaining == 0.f);
		// Same unsigned conversion as the production Choke consumer.
		for (uint32_t strength : {200u, 2000u, 50000u, 1000000u}) {
			uint32_t damage = strength;
			damage *= remaining;
			assert(damage <= strength);
		}
		// Legacy wound/cure costs intentionally use an integer factor.
		if (percent <= 100)
			assert(int(remaining) == (100 - percent) / 100);
		for (int medicalSkill : {0, 25, 100, 200, 1000}) {
			int delay = std::lround(20.f - medicalSkill / 5.f);
			delay = std::lround(delay * remaining);
			if (delay < 4) delay = 4;
			if (percent >= 100) assert(delay == 4);
		}
	}
	assert(VluPercentageSafety::remainingFraction(INT_MAX) == 0.f);
	assert(VluPercentageSafety::remainingFraction(-25) == 1.25f);
	std::cout << "PASS: production reduction helper; 0..10000%, INT_MAX, negative penalty, unsigned damage, legacy costs, recovery floors\n";
}
