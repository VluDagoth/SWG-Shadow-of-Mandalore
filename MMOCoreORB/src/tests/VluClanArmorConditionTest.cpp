#include "gtest/gtest.h"
#include "server/zone/objects/tangible/wearables/ArmorObject.h"
#include "server/zone/objects/tangible/wearables/VluClanArmorCondition.h"
#include "templates/tangible/ArmorObjectTemplate.h"
#include <cstdlib>
#include <limits>

namespace {
class ClanArmorImpl : public ArmorObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	bool marked() const { return vluClanConditionNormalized; }
	float rawDamage() const { return conditionDamage; }
	int restoreConditionFields(ObjectInputStream* stream, bool includeMarker = true) {
		// Use actual generated field decoders, but do not restore unrelated world
		// references: this isolated fixture deliberately has no ZoneServer.
		const uint16 count = stream->readShort();
		int restored = 0;
		for (int i = 0; i < count; ++i) {
			const uint32 key = stream->readInt();
			const uint32 size = stream->readInt();
			const int end = stream->getOffset() + size;
			if (key == 0x53bf8602 || key == 0x9c2e3029 || key == 0xa4a80d3 ||
					(includeMarker && key == 0x1cfbc37e)) {
				if (readObjectMember(stream, key)) ++restored;
			}
			stream->setOffset(end);
		}
		return restored;
	}
};
class ClanArmor : public ArmorObject {
public:
	ClanArmorImpl* impl;
	ClanArmor() : ArmorObject(DummyConstructorParameter::instance()) {
		impl = new ClanArmorImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap();
	}
};
const char* target = "object/tangible/wearables/armor/mandalorian/vlu_death_watch_helmet.iff";
}

TEST(VluClanArmorCondition, AllAndOnlyTwentyOneRewardIdentities) {
	int count = 1;
	EXPECT_TRUE(VluClanArmorCondition::matches(String("object/tangible/wearables/armor/composite/vlu_black_sun_chestplate.iff").hashCode()));
	for (const char* family : {"bounty_hunter/vlu_black_sun_", "mandalorian/vlu_death_watch_"}) {
		for (const char* part : {"helmet", "chest_plate", "leggings", "gloves", "belt", "bicep_l", "bicep_r", "bracer_l", "bracer_r"}) {
			EXPECT_TRUE(VluClanArmorCondition::matches((String("object/tangible/wearables/armor/") + family + part + ".iff").hashCode())); ++count;
		}
	}
	EXPECT_TRUE(VluClanArmorCondition::matches(String("object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_boots.iff").hashCode()));
	EXPECT_TRUE(VluClanArmorCondition::matches(String("object/tangible/wearables/armor/mandalorian/vlu_death_watch_shoes.iff").hashCode()));
	EXPECT_EQ(21, count + 2);
	for (const char* path : {"object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_boots.iff",
		"object/tangible/wearables/armor/mandalorian/armor_mandalorian_helmet.iff",
		"object/tangible/wearables/armor/mandalorian/vlu_death_watch_boots.iff",
		"object/tangible/wearables/armor/composite/vlu_gcw_campaign_marshal.iff", "", "vlu_black_sun_helmet.iff"})
		EXPECT_FALSE(VluClanArmorCondition::matches(String(path).hashCode()));
}

TEST(VluClanArmorCondition, ActualArmorMigrationPreservesWearAndStatsOnlyOnce) {
	for (int maximum : {1000, 30000, 40000, 50000, 100000}) {
		for (float fraction : {0.f, .125f, .5f, .999f, 1.f}) {
			Reference<ClanArmor*> armor = new ClanArmor();
			armor->setServerObjectCRC(String(target).hashCode());
			armor->setMaxCondition(maximum, false); armor->setConditionDamage(maximum * fraction, false);
			armor->setRating(3); armor->setKinetic(75.f); armor->setLightSaber(75.f);
			armor->normalizeVluClanCondition();
			EXPECT_EQ(50000, armor->getMaxCondition());
			EXPECT_NEAR(50000.f * fraction, armor->impl->rawDamage(), .01f);
			EXPECT_EQ(3, armor->getRating()); EXPECT_TRUE(armor->impl->marked());
			armor->setMaxCondition(42000, false); armor->setConditionDamage(100, false);
			armor->normalizeVluClanCondition();
			EXPECT_EQ(42000, armor->getMaxCondition()); EXPECT_EQ(100, armor->getConditionDamage());
		}
	}
}

TEST(VluClanArmorCondition, MarkerSurvivesNativeSerializationAndRepairs) {
	Reference<ClanArmor*> source = new ClanArmor();
	source->setServerObjectCRC(String(target).hashCode());
	source->setMaxCondition(40000, false); source->setConditionDamage(10000, false);
	source->normalizeVluClanCondition();
	source->setMaxCondition(42000, false); source->setConditionDamage(123, false);
	ObjectOutputStream output;
	source->writeObject(&output);
	ObjectInputStream input;
	output.copy(&input, 0);
	input.reset();
	Reference<ClanArmor*> restored = new ClanArmor();
	EXPECT_EQ(4, restored->impl->restoreConditionFields(&input));
	EXPECT_TRUE(restored->impl->marked());
	restored->normalizeVluClanCondition();
	EXPECT_EQ(42000, restored->getMaxCondition()); EXPECT_EQ(123, restored->getConditionDamage());
	// Legacy records have no marker; the constructor default must remain false.
	input.reset();
	Reference<ClanArmor*> legacy = new ClanArmor();
	EXPECT_EQ(3, legacy->impl->restoreConditionFields(&input, false));
	EXPECT_FALSE(legacy->impl->marked());
	legacy->normalizeVluClanCondition();
	EXPECT_TRUE(legacy->impl->marked()); EXPECT_EQ(50000, legacy->getMaxCondition());
}

TEST(VluClanArmorCondition, UnrelatedAndDestroyedItemsAreNotRepaired) {
	Reference<ClanArmor*> armor = new ClanArmor();
	armor->setServerObjectCRC(String("object/tangible/wearables/armor/mandalorian/armor_mandalorian_helmet.iff").hashCode());
	armor->setMaxCondition(40000, false); armor->setConditionDamage(999, false);
	armor->normalizeVluClanCondition();
	EXPECT_EQ(40000, armor->getMaxCondition()); EXPECT_EQ(999, armor->getConditionDamage());
	EXPECT_FALSE(armor->impl->marked());
	EXPECT_EQ(50000, VluClanArmorCondition::rescaleDamage(0, 0));
	EXPECT_EQ(50000, VluClanArmorCondition::rescaleDamage(1, 0));
	EXPECT_EQ(50000, VluClanArmorCondition::rescaleDamage(1000, 1001));
	EXPECT_EQ(50000, VluClanArmorCondition::rescaleDamage(1000, std::numeric_limits<float>::quiet_NaN()));
}

TEST(VluClanArmorCondition, FractionalWearIsNotTruncated) {
	Reference<ClanArmor*> armor = new ClanArmor();
	armor->setServerObjectCRC(String(target).hashCode());
	armor->setMaxCondition(1000, false); armor->setConditionDamage(.125f, false);
	armor->normalizeVluClanCondition();
	EXPECT_FLOAT_EQ(6.25f, armor->impl->rawDamage());
}

TEST(VluClanArmorCondition, ActualLuaTemplatesExposeFiftyThousandToNativeLoader) {
	const char* root = std::getenv("VLU_TEST_CONTENT"); ASSERT_NE(nullptr, root);
	Lua lua; lua.init(); lua.setGlobalString("contentRoot", String(root));
	ASSERT_TRUE(lua.runFile("clan_armor_fixture.lua"));
	for (int i = 1; i <= 21; ++i) {
		LuaObject row = lua.getGlobalObject(String("clan_armor_") + String::valueOf(i));
		ASSERT_TRUE(row.isValidTable());
		ArmorObjectTemplate parsed; parsed.readObject(&row);
		EXPECT_EQ(50000, parsed.getMaxCondition()); row.pop();
	}
}
