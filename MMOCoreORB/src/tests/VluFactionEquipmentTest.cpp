#include "gtest/gtest.h"
#include "templates/tangible/PowerupTemplate.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"

namespace {
class EquipmentImpl : public PowerupObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class EquipmentPowerup : public PowerupObject {
public:
    EquipmentPowerup() : PowerupObject(DummyConstructorParameter::instance()) {
        auto impl = new EquipmentImpl();
        _setImplementation(impl); impl->attach(this);
        initializeContainerObjectsMap();
    }
};
}

TEST(VluFactionEquipment, PurchasedPowerupsHaveRealFixedStatsAndDoNotRefill) {
    for (const auto name : {"vlu_gcw_ammunition", "vlu_black_sun_ranged_mod", "vlu_black_sun_melee_mod"}) {
        SCOPED_TRACE(name);
        Reference<PowerupTemplate*> data = new PowerupTemplate();
        data->setFullTemplateString(String("object/tangible/powerup/weapon/") + name + ".iff");
        Reference<EquipmentPowerup*> item = new EquipmentPowerup();
        item->loadTemplateData(data);
        EXPECT_EQ(1000, item->getUses());
        const float expected = String(name) == "vlu_gcw_ammunition" ? .20f : .30f;
        EXPECT_FLOAT_EQ(expected, item->getPowerupStat("minDamage"));
        EXPECT_FLOAT_EQ(expected, item->getPowerupStat("maxDamage"));
        EXPECT_EQ(String(name) == "vlu_black_sun_melee_mod", item->isMelee());
        EXPECT_EQ(String(name) != "vlu_black_sun_melee_mod", item->isRanged());
        item->setUses(37);
        item->loadTemplateData(data);
        EXPECT_EQ(37, item->getUses());
        EXPECT_FLOAT_EQ(expected, item->getPowerupStat("maxDamage"));
    }
}

TEST(VluFactionEquipment, OrdinaryPowerupsAreNotGrantedPurchasedStats) {
    Reference<PowerupTemplate*> data = new PowerupTemplate();
    data->setFullTemplateString("object/tangible/powerup/weapon/ranged_power.iff");
    Reference<EquipmentPowerup*> item = new EquipmentPowerup();
    item->loadTemplateData(data);
    EXPECT_EQ(0, item->getUses());
    EXPECT_FLOAT_EQ(0.f, item->getPowerupStat("maxDamage"));
}
