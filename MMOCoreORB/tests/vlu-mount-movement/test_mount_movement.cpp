#include "server/zone/objects/creature/VluMountMovement.h"
#include "server/zone/objects/creature/VluWalkerPolicy.h"
#include <cassert>
#include <limits>
#include <iostream>
std::uint32_t templateCrc(const char* path) {
    std::uint32_t value = 0xffffffffu;
    while (*path) {
        value ^= static_cast<unsigned char>(*path++) << 24;
        for (int bit = 0; bit < 8; ++bit)
            value = (value << 1) ^ ((value & 0x80000000u) ? 0x04c11db7u : 0u);
    }
    return value ^ 0xffffffffu;
}
int main() {
    using namespace VluMountMovement;
    assert(NORMAL_SPEED == 42.0f * 1.5f);
    assert(baseSpeed(0) == 63.0f);
    assert(baseSpeed(AV21) == 72.0f);
    assert(baseSpeed(SITH_SPEEDER) == 72.0f);
    assert(baseSpeed(JETPACK) == 72.0f);
    assert(baseSpeed(HK47_JETPACK) == 72.0f);
    assert(baseSpeed(JT12_JETPACK) == 72.0f);
    assert(isElite(AV21));
    assert(isElite(SITH_SPEEDER));
    assert(isElite(JETPACK));
    assert(isElite(HK47_JETPACK));
    assert(isElite(JT12_JETPACK));
    assert(!isElite(0));
    assert(templateCrc("object/mobile/vehicle/jetpack.iff") == JETPACK);
    for (const char* name : {"tcg_at_pt_walker", "walker_at_rt_camo", "walker_at_rt_reg",
            "walker_at_xt", "walker_at_xt_player", "vehicle_atpt", "vehicle_atrt",
            "vehicle_atxt", "walker_at_st", "hoth_at_st", "temp_walker1",
            "vehicle_atst", "vehicle_atat"}) {
        std::string path = std::string("object/mobile/vehicle/") + name + ".iff";
        assert(VluWalkerPolicy::isWalkerTemplate(path.c_str()));
        auto crc = templateCrc(path.c_str());
        assert(isWalker(crc));
        assert(!isElite(crc));
        assert(baseSpeed(crc) == 2.0f);
        assert(speed(crc, 1.0f) == 2.0f);
        assert(speed(crc, 3.0f) == 2.0f);
        assert(speed(crc, .5f) == 1.0f);
        assert(speed(crc, -1.0f) == 0.0f);
        assert(speed(crc, std::numeric_limits<float>::infinity()) == 0.0f);
        assert(speed(crc, std::numeric_limits<float>::quiet_NaN()) == 0.0f);
    }
    assert(!isWalker(templateCrc("object/mobile/atst.iff")));
    assert(!isWalker(templateCrc("object/mobile/vehicle/swoop.iff")));
    for (unsigned crc = 0; crc < 10000; ++crc) {
        assert(speed(crc, 1.0f) == 63.0f);
        assert(speed(crc, 1.5f) == 63.0f);
        assert(speed(crc, .5f) == 31.5f);
        assert(speed(crc, 0.0f) == 0.0f);
        assert(speed(crc, -1.0f) == 0.0f);
    }
    for (std::uint32_t crc : {AV21, SITH_SPEEDER, JETPACK, HK47_JETPACK, JT12_JETPACK}) {
        assert(speed(crc, 1.0f) == 72.0f);
        assert(speed(crc, 2.0f) == 72.0f);
        assert(speed(crc, .5f) == 36.0f);
    }
    assert(speed(0, std::numeric_limits<float>::infinity()) == 0.0f);
    assert(speed(0, std::numeric_limits<float>::quiet_NaN()) == 0.0f);
    std::cout << "PASS: 13 walkers at 2 m/s; 63 normal, 72 elite, slows, positive cap, invalid values\n";
}
