#include "server/zone/util/PlayerNumberDisplay.h"
#include <cassert>
#include <cstdint>
#include <limits>
#include <algorithm>

int main() {
	using PlayerNumberDisplay::integer;
	assert(integer(0) == "0");
	assert(integer(999) == "999");
	assert(integer(1000) == "1,000");
	assert(integer(10000000) == "10,000,000");
	assert(integer(-1000) == "-1,000");
	assert(integer(std::numeric_limits<int32_t>::min()) == "-2,147,483,648");
	assert(integer(std::numeric_limits<int64_t>::min()) == "-9,223,372,036,854,775,808");
	assert(integer(std::numeric_limits<uint64_t>::max()) == "18,446,744,073,709,551,615");
	for (int value = -100000; value <= 100000; ++value) {
		auto display = integer(value);
		assert(display.front() != ',' && display.back() != ',');
		display.erase(std::remove(display.begin(), display.end(), ','), display.end());
		assert(display == std::to_string(value));
	}
}
