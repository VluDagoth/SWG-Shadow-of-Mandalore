#include "../../src/server/zone/objects/creature/VluWalkerPolicy.h"
#include <cassert>
#include <limits>
#include <string>

int main() {
	using namespace VluWalkerPolicy;
	const char* names[] = {"tcg_at_pt_walker", "walker_at_rt_camo", "walker_at_rt_reg",
		"walker_at_xt", "walker_at_xt_player", "vehicle_atpt", "vehicle_atrt", "vehicle_atxt",
		"walker_at_st", "hoth_at_st", "temp_walker1", "vehicle_atst", "vehicle_atat"};
	for (const char* name : names) {
		assert(isWalkerTemplate((std::string("object/mobile/vehicle/") + name + ".iff").c_str()));
		assert(!isWalkerTemplate((std::string("object/mobile/") + name + ".iff").c_str()));
	}
	assert(!isWalkerTemplate(nullptr));
	assert(!isWalkerTemplate("object/mobile/vehicle/speederbike.iff"));
	assert(!isWalkerTemplate("object/mobile/atst.iff"));
	assert(!isWalkerTemplate("object/building/player/atat_house.iff"));
	assert(migratedDamage(100000, 0) == 0);
	assert(migratedDamage(100000, 50000) == 500000);
	assert(migratedDamage(100000, 100000) == MAX_CONDITION);
	assert(migratedDamage(100000, 150000) == MAX_CONDITION);
	assert(migratedDamage(1000, -1) == 0);
	assert(migratedDamage(0, 0) == MAX_CONDITION);
	assert(migratedDamage(-1, 0) == MAX_CONDITION);
	assert(migratedDamage(1000, std::numeric_limits<double>::quiet_NaN()) == MAX_CONDITION);
	assert(migratedDamage(1000, std::numeric_limits<double>::infinity()) == MAX_CONDITION);
	for (int i = 0; i <= 100000; ++i) {
		int damage = migratedDamage(100000, i);
		assert(damage >= i * 10 && damage <= i * 10 + 1);
		assert(migratedDamage(MAX_CONDITION, damage) >= damage);
	}
	assert(CANNON_RANGE == 100 && CANNON_COOLDOWN_MS == 3000);
	assert(CANNON_MIN_DAMAGE == 25000 && CANNON_MAX_DAMAGE == 50000);
}
