#include "gtest/gtest.h"
#include "server/zone/objects/creature/VluRecruiterSupport.h"
#include "server/zone/objects/tangible/component/VluRecruiterComponents.h"
#include "server/zone/objects/tangible/wearables/ArmorObject.h"
#include <vector>
namespace {
class RecruiterPlayerImpl : public CreatureObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) {_setStub(stub);}
    bool isPlayerCreature() override {return true;}
};
class RecruiterPlayer : public CreatureObject {
public:
    RecruiterPlayer():CreatureObject(DummyConstructorParameter::instance()) {
        auto impl=new RecruiterPlayerImpl();_setImplementation(impl);impl->attach(this);
    }
};
template<class T> T* retain(T* object) {
    static auto* objects=new std::vector<Reference<SceneObject*>>();objects->push_back(object);return object;
}
}
TEST(VluRecruiterRuntime, HirelingRolesRequireActualFactionOwnershipAndPetType) {
    auto owner=retain(new RecruiterPlayer());owner->_setObjectID(123);
    auto other=retain(new RecruiterPlayer());other->_setObjectID(456);
    auto pet=retain(new AiAgent());pet->_setObjectID(789);
    auto device=retain(new PetControlDevice());device->_setObjectID(890);
    owner->setFaction(STRING_HASHCODE("imperial"));pet->setFaction(STRING_HASHCODE("imperial"));
    device->setParent(owner,false);device->setPetType(PetManager::FACTIONPET);
    device->setControlledObject(pet);pet->setControlDevice(device);pet->setCreatureLink(owner,false);
    ASSERT_TRUE(VluRecruiterSupport::owned(pet,owner));
    EXPECT_FALSE(VluRecruiterSupport::owned(pet,other));
    pet->setLuaStringData("vlu_recruiter_hireling_mode","assault");
    EXPECT_FLOAT_EQ(1.2,VluRecruiterSupport::damage(pet));
    pet->setLuaStringData("vlu_recruiter_hireling_mode","medic");
    EXPECT_FLOAT_EQ(.8,VluRecruiterSupport::damage(pet));
    EXPECT_FALSE(VluRecruiterSupport::activate(pet,owner,245)); // No online ghost/zone.
    device->setPetType(PetManager::CREATUREPET);EXPECT_FLOAT_EQ(1,VluRecruiterSupport::damage(pet));
    device->setPetType(PetManager::FACTIONPET);owner->setFaction(STRING_HASHCODE("rebel"));
    EXPECT_FLOAT_EQ(1,VluRecruiterSupport::damage(pet));
    EXPECT_FLOAT_EQ(1,VluRecruiterSupport::damage(nullptr));
}
TEST(VluRecruiterRuntime, ComponentDeliveryWritesActualCraftingProperties) {
    auto component=retain(new Component());
    ASSERT_TRUE(VluRecruiterComponents::initialize(component,"object/tangible/component/weapon/vlu_field_vibro_motor.iff"));
    EXPECT_EQ(25,component->getUseCount());
    EXPECT_FLOAT_EQ(250,component->getAttributeValue("mindamage"));
    EXPECT_FLOAT_EQ(500,component->getAttributeValue("maxdamage"));
    EXPECT_FLOAT_EQ(-.3,component->getAttributeValue("attackspeed"));
    EXPECT_FLOAT_EQ(10,component->getAttributeValue("woundchance"));
    EXPECT_FALSE(VluRecruiterComponents::initialize(nullptr,"object/tangible/component/weapon/vlu_field_vibro_motor.iff"));
    component->setUseCount(3,false);
    ASSERT_TRUE(VluRecruiterComponents::initialize(component,"object/tangible/component/weapon/vibro_unit.iff"));
    EXPECT_EQ(3,component->getUseCount());
}
TEST(VluRecruiterRuntime, LightweightArmorPreservesRawAndNegativeEncumbrance) {
    auto armor=retain(new ArmorObject());
    armor->setHealthEncumbrance(100);armor->setActionEncumbrance(80);armor->setMindEncumbrance(-20);
    armor->setLuaStringData("vlu_recruiter_armor_mode","mobility");
    EXPECT_EQ(75,armor->getHealthEncumbrance());EXPECT_EQ(60,armor->getActionEncumbrance());
    EXPECT_EQ(-20,armor->getMindEncumbrance());
    armor->setLuaStringData("vlu_recruiter_armor_mode","protection");
    EXPECT_EQ(100,armor->getHealthEncumbrance());EXPECT_EQ(80,armor->getActionEncumbrance());
    auto npc=retain(new CreatureObject());armor->setParent(npc,false);
    armor->setLuaStringData("vlu_recruiter_armor_mode","mobility");
    EXPECT_EQ(100,armor->getHealthEncumbrance());
}
