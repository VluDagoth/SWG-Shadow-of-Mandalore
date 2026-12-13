#include "gtest/gtest.h"
#include "conf/ConfigManager.h"
#include "templates/manager/TemplateManager.h"
#include "templates/intangible/DraftSchematicObjectTemplate.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/objects/scene/variables/VluHolocronIdentity.h"
#include <set>

TEST(VluHolocronIdentity, ExactPairsAndIdempotence) {
    std::set<uint32> unique;
    for (const auto& row : VluHolocronIdentity::identities) {
        uint32 saved = String(row.legacy).hashCode();
        EXPECT_TRUE(VluHolocronIdentity::refresh(row.server, row.client, saved));
        EXPECT_EQ(String(row.client).hashCode(), saved);
        EXPECT_FALSE(VluHolocronIdentity::refresh(row.server, row.client, saved));
        unique.insert(saved);
    }
    EXPECT_EQ(3U, unique.size());
}

TEST(VluHolocronIdentity, RejectsUnrelatedMismatchedAndCustomAppearance) {
    for (const auto& row : VluHolocronIdentity::identities) {
        uint32 saved = String(row.legacy).hashCode();
        const auto before = saved;
        EXPECT_FALSE(VluHolocronIdentity::refresh("object/tangible/jedi/jedi_holocron_light.iff", row.client, saved));
        EXPECT_FALSE(VluHolocronIdentity::refresh(row.server, row.legacy, saved));
        EXPECT_FALSE(VluHolocronIdentity::refresh(String(row.server) + ".other", row.client, saved));
        EXPECT_EQ(before, saved);
        saved = 123456;
        EXPECT_FALSE(VluHolocronIdentity::refresh(row.server, row.client, saved));
        EXPECT_EQ(123456U, saved);
        for (const auto& other : VluHolocronIdentity::identities) {
            if (String(other.client) == row.client) continue;
            saved = before;
            EXPECT_FALSE(VluHolocronIdentity::refresh(row.server, other.client, saved));
            EXPECT_EQ(before, saved);
        }
    }
}

namespace {
class IsolatedHolocronProcessor : public ZoneProcessServer {
public:
    IsolatedHolocronProcessor() : ZoneProcessServer(DummyConstructorParameter::instance()) {}
};
class HolocronImpl : public TangibleObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
    int restoreFields(ObjectInputStream* input) {
        // Generated persistence tags are not the public String/asset CRC hash.
        const std::set<uint32> keys = {0x53bf8602, 0xb7865b88, 0xb3fd7d2a,
            0xe6b8cb07, 0x0a4a80d3, 0x9c2e3029};
        const auto count = input->readShort();
        int restored = 0;
        for (int i = 0; i < count; ++i) {
            const auto key = input->readInt();
            const auto size = input->readInt();
            const auto end = input->getOffset() + size;
            if (keys.count(key) && readObjectMember(input, key)) ++restored;
            input->setOffset(end);
        }
        return restored;
    }
};
class Holocron : public TangibleObject {
public:
    HolocronImpl* impl;
    Holocron() : TangibleObject(DummyConstructorParameter::instance()) {
        impl = new HolocronImpl(); _setImplementation(impl); impl->attach(this);
        initializeContainerObjectsMap();
    }
};
class VluHolocronNative : public ::testing::Test {
protected:
    void SetUp() override {
        ConfigManager::instance()->loadConfigData();
        if (TemplateManager::instance()->loadedTemplatesCount == 0)
            TemplateManager::instance()->loadLuaTemplates();
    }
};
}

TEST_F(VluHolocronNative, FreshItemsHaveDistinctClientIdentityAndOriginalServerIdentity) {
    for (const auto& row : VluHolocronIdentity::identities) {
        auto data = TemplateManager::instance()->getTemplate(String(row.server).hashCode());
        ASSERT_NE(nullptr, data);
        EXPECT_EQ(String(row.client), data->getClientTemplateFileName());
        Reference<Holocron*> item = new Holocron();
        item->setServerObjectCRC(String(row.server).hashCode());
        item->loadTemplateData(data);
        EXPECT_EQ(String(row.client).hashCode(), item->getClientObjectCRC());
        EXPECT_EQ(String(row.server).hashCode(), item->getServerObjectCRC());
        EXPECT_EQ(0, item->getUseCount());
        EXPECT_EQ(1000, item->getMaxCondition());
    }
}

TEST_F(VluHolocronNative, SavedItemFieldsRoundTripAndActualReloadHookPreservesState) {
    // Only a non-null local processor reference is needed by this reload path.
    // No broker directory, server implementation, listeners or world are started.
    Reference<ZoneProcessServer*> isolatedProcess =
        new IsolatedHolocronProcessor();
    for (const auto& row : VluHolocronIdentity::identities) {
        for (int quantity : {0, 1, 7}) {
            Reference<Holocron*> before = new Holocron();
            before->setServerObjectCRC(String(row.server).hashCode());
            before->setClientObjectCRC(String(row.legacy).hashCode());
            before->setCustomObjectName(UnicodeString("My Ancient Relic (Legendary)"), false);
            before->setUseCount(quantity, false);
            before->setMaxCondition(987, false);
            before->setConditionDamage(37, false);
            ObjectOutputStream out; before->writeObject(&out);
            ObjectInputStream input; out.copy(&input, 0); input.reset();
            Reference<Holocron*> after = new Holocron();
            ASSERT_EQ(6, after->impl->restoreFields(&input));
            EXPECT_EQ(String(row.legacy).hashCode(), after->getClientObjectCRC());
            after->setZoneProcessServer(isolatedProcess);
            after->initializeTransientMembers();
            EXPECT_EQ(String(row.client).hashCode(), after->getClientObjectCRC());
            EXPECT_EQ(String(row.server).hashCode(), after->getServerObjectCRC());
            EXPECT_EQ(quantity, after->getUseCount());
            EXPECT_EQ(987, after->getMaxCondition());
            EXPECT_EQ(37, after->getConditionDamage());
            EXPECT_EQ(String("My Ancient Relic (Legendary)"), after->getCustomObjectName().toString());
            after->initializeTransientMembers();
            EXPECT_EQ(String(row.client).hashCode(), after->getClientObjectCRC());
            EXPECT_EQ(quantity, after->getUseCount());
        }
    }
}

TEST_F(VluHolocronNative, FiveRecipesAcceptOnlyTheirCorrectAncientShape) {
    const char* recipes[] = {
        "object/draft_schematic/weapon/lightsaber/lightsaber_onehanded_gen5_exar_kun.iff",
        "object/draft_schematic/weapon/lightsaber/lightsaber_polearm_gen5_exar_kun.iff",
        "object/draft_schematic/clothing/clothing_armor_jedi_belt_01.iff",
        "object/draft_schematic/clothing/clothing_armor_jedi_belt_02.iff",
        "object/draft_schematic/clothing/clothing_armor_jedi_belt_03.iff"};
    for (const auto recipe : recipes) {
        auto data = dynamic_cast<DraftSchematicObjectTemplate*>(TemplateManager::instance()->getTemplate(String(recipe).hashCode()));
        ASSERT_NE(nullptr, data);
        int slots = 0;
        for (int i = 0; i < data->getDraftSlots()->size(); ++i) {
            const auto slot = data->getDraftSlots()->get(i);
            if (!slot->getResourceType().beginsWith("object/tangible/vlu_holocron/")) continue;
            ++slots;
            EXPECT_EQ(1U, slot->getQuantity());
            EXPECT_EQ(DraftSlot::IDENTICALSLOT, slot->getSlotType());
            int accepted = 0;
            for (const auto& row : VluHolocronIdentity::identities) {
                auto ingredient = TemplateManager::instance()->getTemplate(String(row.server).hashCode());
                ASSERT_NE(nullptr, ingredient);
                const bool match = ingredient->isDerivedFrom(slot->getResourceType());
                EXPECT_EQ(String(row.client) == slot->getResourceType(), match);
                if (match) ++accepted;
            }
            EXPECT_EQ(1, accepted);
            for (const char* ordinary : {"light", "dark"}) {
                auto path = String("object/tangible/jedi/jedi_holocron_") + ordinary + ".iff";
                auto ingredient = TemplateManager::instance()->getTemplate(path.hashCode());
                ASSERT_NE(nullptr, ingredient);
                EXPECT_FALSE(ingredient->isDerivedFrom(slot->getResourceType()));
            }
        }
        EXPECT_EQ(3, slots);
    }
}
