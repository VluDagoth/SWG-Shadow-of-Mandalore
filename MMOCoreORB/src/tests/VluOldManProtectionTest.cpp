#include "gtest/gtest.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/managers/creature/PetManager.h"
#include "server/zone/objects/intangible/PetControlDevice.h"
#include "templates/params/creature/CreaturePosture.h"
#include <vector>

namespace {
class OldManProbeImpl : public AiAgentImplementation {
public:
    OldManProbeImpl() : AiAgentImplementation() {}
    void attach(DistributedObjectStub* stub, const String& name, uint32 mask) {
        _setStub(stub);
        npcTemplate = new CreatureTemplate();
        npcTemplate->setTemplateName(name);
        pvpStatusBitmask = mask;
        posture = CreaturePosture::UPRIGHT;
        setFollowState(AiAgent::OBLIVIOUS);
        petDeed = nullptr;
        faction = 0;
        creatureBitmask = 0;
    }
};
class OldManProbe : public AiAgent {
public:
    OldManProbe(const String& name, uint32 mask) : AiAgent(DummyConstructorParameter::instance()) {
        auto impl = new OldManProbeImpl();
        _setImplementation(impl);
        impl->attach(this, name, mask);
    }
};
AiAgent* actor(const char* name, uint32 mask) {
    // Isolated fixtures intentionally retained through exit: no DB teardown.
    static auto* actors = new std::vector<Reference<AiAgent*>>();
    Reference<AiAgent*> value = new OldManProbe(name, mask);
    actors->push_back(value);
    return value;
}
}

TEST(VluOldManProtection, BothNativeEntryPointsDenyEvenStaleAttackableMask) {
    auto* attacker = actor("test_attacker", 1);
    for (uint32 mask : {0u, 1u, 0xffffffffu}) {
        auto* oldMan = actor("custom_jedi_old_man", mask);
        EXPECT_FALSE(oldMan->isAttackableBy(static_cast<CreatureObject*>(attacker)));
        EXPECT_FALSE(oldMan->isAttackableBy(static_cast<TangibleObject*>(attacker)));
        EXPECT_FALSE(oldMan->isAttackableBy(static_cast<CreatureObject*>(nullptr)));
        EXPECT_FALSE(oldMan->isAttackableBy(static_cast<TangibleObject*>(nullptr)));
    }
}

TEST(VluOldManProtection, NonOldManTargetsKeepNormalAttackability) {
    auto* attacker = actor("test_attacker", 1);
    for (const char* name : {"custom_jedi_jarek_voss", "custom_jedi_personal_mellichae",
                            "custom_jedi_old_man_extra", "ordinary_creature"}) {
        auto* hostile = actor(name, 1);
        auto* friendly = actor(name, 0);
        EXPECT_TRUE(hostile->isAttackableBy(static_cast<CreatureObject*>(attacker))) << name;
        EXPECT_TRUE(hostile->isAttackableBy(static_cast<TangibleObject*>(attacker))) << name;
        EXPECT_FALSE(friendly->isAttackableBy(static_cast<CreatureObject*>(attacker))) << name;
        EXPECT_FALSE(friendly->isAttackableBy(static_cast<TangibleObject*>(attacker))) << name;
    }
}

TEST(VluOldManProtection, FactionPetShortcutCannotOverrideOldManProtection) {
    auto* owner = actor("test_owner", 1);
    auto* pet = actor("test_pet", 1);
    static auto* controls = new std::vector<Reference<PetControlDevice*>>();
    Reference<PetControlDevice*> control = new PetControlDevice();
    controls->push_back(control);
    pet->initializeContainerObjectsMap();
    control->initializeContainerObjectsMap();
    control->setPetType(PetManager::FACTIONPET);
    pet->setControlDevice(control);
    pet->setCreatureLink(owner, false);
    ASSERT_TRUE(pet->isPet());
    auto* oldMan = actor("custom_jedi_old_man", 1);
    EXPECT_FALSE(oldMan->isAttackableBy(static_cast<CreatureObject*>(pet)));
    EXPECT_FALSE(oldMan->isAttackableBy(static_cast<TangibleObject*>(pet)));
    // Positive control proves the existing pet shortcut is exercised, not a
    // false result caused by an invalid fixture. Other NPC policy is untouched.
    auto* other = actor("ordinary_creature", 0);
    EXPECT_TRUE(other->isAttackableBy(static_cast<CreatureObject*>(pet)));
}
