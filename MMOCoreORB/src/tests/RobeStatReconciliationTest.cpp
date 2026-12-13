#include "gtest/gtest.h"

#include "conf/ConfigManager.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/wearables/RobeObject.h"
#include "templates/SharedTangibleObjectTemplate.h"
#include "templates/manager/TemplateManager.h"

namespace {
struct RetiredRobeCase {
	const char* path;
	int forcePowerMax;
	int forcePowerRegen;
	const char* certification;
};

constexpr RetiredRobeCase RETIRED_ROBES[] = {
	{"object/tangible/wearables/robe/robe_jedi_light_s01.iff", 400, 18, "jedi_light_side_master_master"},
	{"object/tangible/wearables/robe/robe_jedi_light_s02.iff", 240, 10, "force_rank_light_rank_01"},
	{"object/tangible/wearables/robe/robe_jedi_light_s03.iff", 280, 12, "force_rank_light_rank_05"},
	{"object/tangible/wearables/robe/robe_jedi_light_s04.iff", 320, 14, "force_rank_light_rank_08"},
	{"object/tangible/wearables/robe/robe_jedi_light_s05.iff", 360, 16, "force_rank_light_rank_10"},
	{"object/tangible/wearables/robe/robe_jedi_dark_s01.iff", 410, 19, "jedi_dark_side_master_master"},
	{"object/tangible/wearables/robe/robe_jedi_dark_s02.iff", 250, 11, "force_rank_dark_rank_01"},
	{"object/tangible/wearables/robe/robe_jedi_dark_s03.iff", 290, 13, "force_rank_dark_rank_05"},
	{"object/tangible/wearables/robe/robe_jedi_dark_s04.iff", 330, 15, "force_rank_dark_rank_08"},
	{"object/tangible/wearables/robe/robe_jedi_dark_s05.iff", 370, 17, "force_rank_dark_rank_10"},
};

class SyntheticTangibleTemplate : public SharedTangibleObjectTemplate {
public:
	void putSkillMod(const String& name, int value) {
		skillMods.put(name, value);
	}
};

class TestRobeImplementation : public RobeObjectImplementation {
public:
	using RobeObjectImplementation::readObjectMember;

	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void bind(SharedObjectTemplate* objectTemplateData) {
		templateObject = objectTemplateData;
	}
	void putWearableMod(const String& name, int value) {
		wearableSkillMods.put(name, value);
	}
	int rawWearableMod(const String& name) const {
		return wearableSkillMods.get(name);
	}
	bool hasRawWearableMod(const String& name) const {
		return wearableSkillMods.contains(name);
	}
	void seedSockets(int maximum, int used, int nonSocketMods) {
		socketCount = maximum;
		socketsGenerated = true;
		objectCreatedPreUsedSocketCountFix = false;
		usedSocketCount = used;
		modsNotInSockets = nonSocketMods;
	}
	void seedLegacySockets(int maximum, int nonSocketMods) {
		socketCount = maximum;
		socketsGenerated = true;
		objectCreatedPreUsedSocketCountFix = true;
		usedSocketCount = 0;
		modsNotInSockets = nonSocketMods;
	}
	int rawNonSocketMods() const { return modsNotInSockets; }
};

class TestRobe : public RobeObject {
public:
	TestRobeImplementation* implementation;

	TestRobe() : RobeObject(DummyConstructorParameter::instance()) {
		implementation = new TestRobeImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class TestTangibleImplementation : public TangibleObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void bind(SharedObjectTemplate* objectTemplateData) {
		templateObject = objectTemplateData;
	}
};

class TestTangible : public TangibleObject {
public:
	TestTangibleImplementation* implementation;

	TestTangible() : TangibleObject(DummyConstructorParameter::instance()) {
		implementation = new TestTangibleImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class TestPlayerImplementation : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	bool isPlayerCreature() override { return true; }
};

class TestPlayer : public CreatureObject {
public:
	TestPlayer() : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new TestPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class RobeStatReconciliationTest : public ::testing::Test {
protected:
	uint64 nextID = 9910000;

	static void SetUpTestSuite() {
		ConfigManager::instance()->loadConfigData();
		if (TemplateManager::instance()->loadedTemplatesCount == 0)
			TemplateManager::instance()->loadLuaTemplates();
	}

	Reference<SyntheticTangibleTemplate*> syntheticTemplate(
			const String& path) {
		Reference<SyntheticTangibleTemplate*> result =
				new SyntheticTangibleTemplate();
		result->setFullTemplateString(path);
		return result;
	}

	Reference<TestRobe*> robe(const String& path) {
		auto templateData = syntheticTemplate(path);
		Reference<TestRobe*> result = new TestRobe();
		result->_setObjectID(++nextID);
		result->implementation->bind(templateData);
		result->initializeContainerObjectsMap();
		return result;
	}

	Reference<TestTangible*> tangible(SharedObjectTemplate* templateData) {
		Reference<TestTangible*> result = new TestTangible();
		result->_setObjectID(++nextID);
		result->implementation->bind(templateData);
		return result;
	}

	Reference<TestPlayer*> player() {
		Reference<TestPlayer*> result = new TestPlayer();
		result->_setObjectID(++nextID);
		result->initializeContainerObjectsMap();
		return result;
	}

	void slot(SceneObject* owner, const String& name, SceneObject* object) {
		owner->getSlottedObjects()->put(name, object);
		object->setParent(owner, false);
	}
};
}

TEST_F(RobeStatReconciliationTest, ActualTenTemplatesRetireOnlyForcePowerAndKeepEightSocketsAndCertification) {
	static_assert(sizeof(RETIRED_ROBES) / sizeof(RETIRED_ROBES[0]) == 10,
			"the retired FRS robe set must remain exact");

	for (const auto& expected : RETIRED_ROBES) {
		auto objectTemplate = TemplateManager::instance()->getTemplate(
				String(expected.path).hashCode());
		auto tangibleTemplate = dynamic_cast<SharedTangibleObjectTemplate*>(
				objectTemplate);
		ASSERT_NE(nullptr, tangibleTemplate) << expected.path;
		EXPECT_EQ(expected.path, tangibleTemplate->getFullTemplateString()) << expected.path;
		EXPECT_FALSE(tangibleTemplate->getSkillMods()->contains(
				"jedi_force_power_max")) << expected.path;
		EXPECT_FALSE(tangibleTemplate->getSkillMods()->contains(
				"jedi_force_power_regen")) << expected.path;
		EXPECT_EQ(8, tangibleTemplate->getDefaultSockets()) << expected.path;
		ASSERT_EQ(1, tangibleTemplate->getCertificationsRequired().size()) << expected.path;
		EXPECT_EQ(String(expected.certification),
				tangibleTemplate->getCertificationsRequired().get(0)) << expected.path;
	}
}

TEST_F(RobeStatReconciliationTest, EveryExistingRobeSubtractsKnownBaseOnceAndPreservesAttachmentsAndSockets) {
	for (const auto& retired : RETIRED_ROBES) {
		auto object = robe(retired.path);
		object->implementation->putWearableMod(
				"jedi_force_power_max", retired.forcePowerMax + 23);
		object->implementation->putWearableMod(
				"jedi_force_power_regen", retired.forcePowerRegen + 2);
		object->implementation->putWearableMod("dodge", 17);
		object->implementation->seedSockets(8, 2, 1);

		Locker locker(object);
		ASSERT_TRUE(object->migrateRetiredFrsPowerMods()) << retired.path;
		EXPECT_TRUE(object->hasMigratedRetiredFrsPowerMods()) << retired.path;
		EXPECT_EQ(23, object->implementation->rawWearableMod(
				"jedi_force_power_max")) << retired.path;
		EXPECT_EQ(2, object->implementation->rawWearableMod(
				"jedi_force_power_regen")) << retired.path;
		EXPECT_EQ(17, object->implementation->rawWearableMod("dodge")) << retired.path;
		EXPECT_EQ(8, object->getMaxSockets()) << retired.path;
		EXPECT_EQ(2, object->socketsUsed()) << retired.path;
		EXPECT_EQ(1, object->implementation->rawNonSocketMods()) << retired.path;

		EXPECT_FALSE(object->migrateRetiredFrsPowerMods()) << retired.path;
		EXPECT_EQ(23, object->implementation->rawWearableMod(
				"jedi_force_power_max")) << retired.path;
		EXPECT_EQ(2, object->implementation->rawWearableMod(
				"jedi_force_power_regen")) << retired.path;
	}
}

TEST_F(RobeStatReconciliationTest, CreationLifecycleMarksNewRobesBeforeAttachments) {
	for (const auto& retired : RETIRED_ROBES) {
		auto templateData = syntheticTemplate(retired.path);
		Reference<TestRobe*> object = new TestRobe();
		object->_setObjectID(++nextID);
		object->implementation->bind(templateData);

		// Exercise the robe-specific steps in ObjectManager's creation order:
		// template data is loaded, then transient initialization invokes this
		// migration before the object can be published or attached. The stripped
		// TestCore fixture cannot call the ORB-bound SceneObject base initializer.
		object->loadTemplateData(templateData);
		ASSERT_TRUE(object->migrateRetiredFrsPowerMods()) << retired.path;
		ASSERT_TRUE(object->hasMigratedRetiredFrsPowerMods()) << retired.path;
		EXPECT_FALSE(object->implementation->hasRawWearableMod(
				"jedi_force_power_max")) << retired.path;
		EXPECT_FALSE(object->implementation->hasRawWearableMod(
				"jedi_force_power_regen")) << retired.path;
		object->implementation->putWearableMod(
				"jedi_force_power_max", retired.forcePowerMax + 21);
		object->implementation->putWearableMod(
				"jedi_force_power_regen", retired.forcePowerRegen + 3);
		EXPECT_FALSE(object->migrateRetiredFrsPowerMods()) << retired.path;
		EXPECT_EQ(retired.forcePowerMax + 21,
				object->implementation->rawWearableMod(
				"jedi_force_power_max")) << retired.path;
		EXPECT_EQ(retired.forcePowerRegen + 3,
				object->implementation->rawWearableMod(
				"jedi_force_power_regen")) << retired.path;
		EXPECT_EQ(8, object->getMaxSockets()) << retired.path;
	}
}

TEST_F(RobeStatReconciliationTest, BaseOnlyMigrationRetainsLegacySocketAccountingEntriesAtZero) {
	auto object = robe(RETIRED_ROBES[0].path);
	object->implementation->putWearableMod("jedi_force_power_max", 400);
	object->implementation->putWearableMod("jedi_force_power_regen", 18);
	object->implementation->putWearableMod("dodge", 12);
	object->implementation->seedLegacySockets(8, 2);
	ASSERT_EQ(1, object->socketsUsed());

	Locker locker(object);
	ASSERT_TRUE(object->migrateRetiredFrsPowerMods());
	EXPECT_TRUE(object->implementation->hasRawWearableMod(
			"jedi_force_power_max"));
	EXPECT_TRUE(object->implementation->hasRawWearableMod(
			"jedi_force_power_regen"));
	EXPECT_EQ(0, object->implementation->rawWearableMod("jedi_force_power_max"));
	EXPECT_EQ(0, object->implementation->rawWearableMod("jedi_force_power_regen"));
	EXPECT_EQ(1, object->socketsUsed());
	EXPECT_EQ(8, object->getMaxSockets());
}

TEST_F(RobeStatReconciliationTest, AmbiguousValuesFailClosedWithoutPartialMutationOrMarker) {
	auto object = robe(RETIRED_ROBES[0].path);
	object->implementation->putWearableMod("jedi_force_power_max", 400);

	Locker locker(object);
	EXPECT_FALSE(object->migrateRetiredFrsPowerMods());
	EXPECT_FALSE(object->hasMigratedRetiredFrsPowerMods());
	EXPECT_EQ(400, object->implementation->rawWearableMod("jedi_force_power_max"));
	EXPECT_FALSE(object->implementation->hasRawWearableMod(
			"jedi_force_power_regen"));

	object->implementation->putWearableMod("jedi_force_power_regen", 17);
	EXPECT_FALSE(object->migrateRetiredFrsPowerMods());
	EXPECT_FALSE(object->hasMigratedRetiredFrsPowerMods());
	EXPECT_EQ(400, object->implementation->rawWearableMod("jedi_force_power_max"));
	EXPECT_EQ(17, object->implementation->rawWearableMod("jedi_force_power_regen"));
}

TEST_F(RobeStatReconciliationTest, AlreadyEquippedOldRobeReconcilesOnlyTwoWearableKeys) {
	auto owner = player();
	auto target = robe(RETIRED_ROBES[0].path);
	target->implementation->putWearableMod("jedi_force_power_max", 423);
	target->implementation->putWearableMod("jedi_force_power_regen", 20);
	target->implementation->putWearableMod("dodge", 17);
	target->implementation->seedSockets(8, 2, 1);
	auto other = robe("object/tangible/wearables/robe/robe_jedi_padawan.iff");
	other->implementation->putWearableMod("jedi_force_power_max", 5);
	other->implementation->putWearableMod("dodge", 4);
	slot(owner, "cloak", target);
	slot(owner, "hat", other);

	owner->addSkillMod(SkillModManager::WEARABLE,
			"jedi_force_power_max", 428, false);
	owner->addSkillMod(SkillModManager::WEARABLE,
			"jedi_force_power_regen", 20, false);
	owner->addSkillMod(SkillModManager::WEARABLE, "dodge", 21, false);
	owner->addSkillMod(SkillModManager::STRUCTURE,
			"jedi_force_power_max", 71, false);
	owner->addSkillMod(SkillModManager::BUFF,
			"jedi_force_power_regen", 9, false);

	SkillModManager::instance()->reconcileRetiredFrsRobeSkillMods(owner);

	EXPECT_TRUE(target->hasMigratedRetiredFrsPowerMods());
	EXPECT_EQ(23, target->implementation->rawWearableMod("jedi_force_power_max"));
	EXPECT_EQ(2, target->implementation->rawWearableMod("jedi_force_power_regen"));
	// The two keys remain globally disabled as wearable effects. Their
	// attachment remainders persist on the robe but must not become a grant.
	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_max", SkillModManager::WEARABLE));
	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_regen", SkillModManager::WEARABLE));
	EXPECT_EQ(21, owner->getSkillModList()->getSkillModOfType(
			"dodge", SkillModManager::WEARABLE));
	EXPECT_EQ(71, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_max", SkillModManager::STRUCTURE));
	EXPECT_EQ(9, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_regen", SkillModManager::BUFF));

	SkillModManager::instance()->reconcileRetiredFrsRobeSkillMods(owner);
	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_max", SkillModManager::WEARABLE));
}

TEST_F(RobeStatReconciliationTest, UnequippedMigratedRobeAppliesOnlyAttachmentRemainderWhenLaterWorn) {
	auto owner = player();
	auto target = robe(RETIRED_ROBES[5].path);
	target->implementation->putWearableMod("jedi_force_power_max", 429);
	target->implementation->putWearableMod("jedi_force_power_regen", 23);
	{
		Locker locker(target);
		ASSERT_TRUE(target->migrateRetiredFrsPowerMods());
	}

	SkillModManager::instance()->reconcileRetiredFrsRobeSkillMods(owner);
	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_max", SkillModManager::WEARABLE));
	slot(owner, "cloak", target);
	SkillModManager::instance()->reconcileRetiredFrsRobeSkillMods(owner);
	EXPECT_EQ(19, target->implementation->rawWearableMod(
			"jedi_force_power_max"));
	EXPECT_EQ(4, target->implementation->rawWearableMod(
			"jedi_force_power_regen"));
	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_max", SkillModManager::WEARABLE));
	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_regen", SkillModManager::WEARABLE));
}

TEST_F(RobeStatReconciliationTest, TemplateRebuildUsesUniqueDirectObjectIdsAndPreservesOtherGroups) {
	auto owner = player();
	auto emptyRobe = robe(RETIRED_ROBES[0].path);
	auto providerTemplate = syntheticTemplate(
			"object/tangible/test/template_provider.iff");
	providerTemplate->putSkillMod("provider_mod", 4);
	auto firstProvider = tangible(providerTemplate);
	auto secondProvider = tangible(providerTemplate);
	auto inventory = tangible(syntheticTemplate(
			"object/tangible/inventory/character_inventory.iff"));
	auto nestedProvider = tangible(providerTemplate);

	slot(owner, "cloak", emptyRobe);
	slot(owner, "slot_a", firstProvider);
	slot(owner, "slot_b_same_object", firstProvider);
	slot(owner, "slot_c", secondProvider);
	slot(owner, "inventory", inventory);
	nestedProvider->setParent(inventory, false);

	owner->addSkillMod(SkillModManager::TEMPLATE,
			"jedi_force_power_max", 400, false);
	owner->addSkillMod(SkillModManager::TEMPLATE, "provider_mod", 1, false);
	owner->addSkillMod(SkillModManager::WEARABLE, "wearable_only", 31, false);
	owner->addSkillMod(SkillModManager::STRUCTURE, "structure_only", 32, false);
	owner->addSkillMod(SkillModManager::BUFF, "buff_only", 33, false);

	SkillModManager::instance()->reconcileTemplateSkillMods(owner);

	EXPECT_EQ(0, owner->getSkillModList()->getSkillModOfType(
			"jedi_force_power_max", SkillModManager::TEMPLATE));
	EXPECT_EQ(8, owner->getSkillModList()->getSkillModOfType(
			"provider_mod", SkillModManager::TEMPLATE));
	EXPECT_EQ(31, owner->getSkillModList()->getSkillModOfType(
			"wearable_only", SkillModManager::WEARABLE));
	EXPECT_EQ(32, owner->getSkillModList()->getSkillModOfType(
			"structure_only", SkillModManager::STRUCTURE));
	EXPECT_EQ(33, owner->getSkillModList()->getSkillModOfType(
			"buff_only", SkillModManager::BUFF));
}

TEST_F(RobeStatReconciliationTest, MarkerAndAttachmentRemainderRoundTripThroughGeneratedFields) {
	auto source = robe(RETIRED_ROBES[0].path);
	source->implementation->putWearableMod("jedi_force_power_max", 425);
	source->implementation->putWearableMod("jedi_force_power_regen", 20);
	source->implementation->putWearableMod("dodge", 12);
	{
		Locker locker(source);
		ASSERT_TRUE(source->migrateRetiredFrsPowerMods());
	}

	ObjectOutputStream output(1000);
	static_cast<ManagedObject*>(source.get())->writeObject(&output);
	output.reset();
	ObjectInputStream input;
	output.copy(&input, 0);
	input.reset();

	auto loaded = robe(RETIRED_ROBES[0].path);
	bool foundMarker = false;
	bool foundWearableMods = false;
	const uint16 fields = input.readShort();
	for (int i = 0; i < fields; ++i) {
		const uint32 name = input.readInt();
		const uint32 size = input.readInt();
		const int start = input.getOffset();
		if (name == String("RobeObject.frsPowerModsMigrated").hashCode()) {
			ASSERT_TRUE(loaded->implementation->readObjectMember(&input, name));
			foundMarker = true;
		} else if (name == String("WearableObject.wearableSkillMods").hashCode()) {
			ASSERT_TRUE(loaded->implementation->readObjectMember(&input, name));
			foundWearableMods = true;
		}
		input.setOffset(start + size);
	}

	ASSERT_TRUE(foundMarker);
	ASSERT_TRUE(foundWearableMods);
	EXPECT_TRUE(loaded->hasMigratedRetiredFrsPowerMods());
	EXPECT_EQ(25, loaded->implementation->rawWearableMod("jedi_force_power_max"));
	EXPECT_EQ(2, loaded->implementation->rawWearableMod("jedi_force_power_regen"));
	EXPECT_EQ(12, loaded->implementation->rawWearableMod("dodge"));
	{
		Locker locker(loaded);
		EXPECT_FALSE(loaded->migrateRetiredFrsPowerMods());
	}
	EXPECT_EQ(25, loaded->implementation->rawWearableMod("jedi_force_power_max"));
}
