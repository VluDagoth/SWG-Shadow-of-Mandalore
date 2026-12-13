#include "server/zone/objects/creature/VluGcwUpgradePolicy.h"
#include <cassert>
#include <limits>
#include <iostream>
int main() {
    using namespace VluGcwUpgradePolicy;
    assert(tier("") == 0 && tier("1") == 1 && tier("3") == 3);
    for (const char* bad : {"0", "4", "-1", "01", "1.0", "garbage"}) assert(tier(bad) == -1);
    double damage = 100;
    for (int i = 0; i < 3; ++i) {
        damage = weaponDamage(damage, i);
        assert(std::abs(damage - (110 + 10 * i)) < 0.00001);
    }
    assert(weaponDamage(damage, 3) == -1);
    assert(weaponDamage(std::numeric_limits<double>::infinity(), 0) == -1);
    assert(weaponDamage(-1, 0) == -1);
    assert(walkerMaximum(0) == 1000000 && walkerMaximum(3) == 1750000);
    assert(walkerMaximum(4) == 1000000);
    assert(cannonCooldown(0) == 3000 && cannonCooldown(3) == 2100);
    assert(cannonCooldown(-1) == 3000);
    assert(armorResistance(80) == 82 && armorResistance(89) == 90);
    assert(armorResistance(95) == 95 && armorResistance(101) == -1);
    std::cout << "PASS: bounded permanent upgrade policy; no runtime handler enabled\n";
}
