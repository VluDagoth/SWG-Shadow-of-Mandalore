#include "gtest/gtest.h"

#include <cstring>

#include "conf/ConfigManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/scene/SceneObjectType.h"
#include "server/zone/objects/scene/variables/ContainerPermissions.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/objects/tangible/components/SaberInventoryContainerComponent.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/packets/scene/SceneObjectCreateMessage.h"
#include "templates/manager/TemplateManager.h"

namespace {
constexpr uint32 OLD_SERVER_CRC =
		STRING_HASHCODE("object/tangible/inventory/lightsaber_inventory_4.iff");
constexpr uint32 NEW_SERVER_CRC =
		STRING_HASHCODE("object/tangible/inventory/lightsaber_inventory_5.iff");
constexpr uint32 OLD_CLIENT_CRC = 0xD1DE183E;
constexpr uint32 NEW_CLIENT_CRC = 0x98D37FB3;

const char* const NORMAL_GEN5[] = {
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s1_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s2_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s3_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s4_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s5_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s6_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s7_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s8_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s9_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s10_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s11_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s12_gen5.iff",
	"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_s13_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s1_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s2_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s3_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s4_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s5_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s6_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s7_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s8_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s9_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s10_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s11_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s12_gen5.iff",
	"object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_s13_gen5.iff",
	"object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_gen5.iff",
	"object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_s1_gen5.iff",
	"object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_s2_gen5.iff",
};

class ChamberImplementation : public TangibleObjectImplementation {
public:
	using TangibleObjectImplementation::readObjectMember;
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};

class Chamber : public TangibleObject {
public:
	ChamberImplementation* implementation;
	Chamber() : TangibleObject(DummyConstructorParameter::instance()) {
		implementation = new ChamberImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class Gen5WeaponImplementation : public WeaponObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		weaponTemplate = new SharedWeaponObjectTemplate();
	}
};

class Gen5Weapon : public WeaponObject {
public:
	Gen5Weapon() : WeaponObject(DummyConstructorParameter::instance()) {
		auto implementation = new Gen5WeaponImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class CrystalImplementation : public LightsaberCrystalComponentImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};

class Crystal : public LightsaberCrystalComponent {
public:
	Crystal() : LightsaberCrystalComponent(DummyConstructorParameter::instance()) {
		auto implementation = new CrystalImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class CrystalOwnerImplementation : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	bool isPlayerCreature() override { return true; }
};

class CrystalOwner : public CreatureObject {
public:
	CrystalOwner() : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new CrystalOwnerImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

struct SaberPair {
	Reference<Gen5Weapon*> weapon;
	Reference<Chamber*> chamber;
};

class Gen5SaberChamberTest : public ::testing::Test {
protected:
	uint64 nextID = 9800000;

	void SetUp() override {
		ConfigManager::instance()->loadConfigData();
		if (TemplateManager::instance()->loadedTemplatesCount == 0)
			TemplateManager::instance()->loadLuaTemplates();
	}

	SaberPair pair(const char* parentTemplate = NORMAL_GEN5[0],
			uint32 chamberServerCRC = OLD_SERVER_CRC,
			uint32 chamberClientCRC = OLD_CLIENT_CRC, uint32 volume = 5,
			bool trackChild = true) {
		SaberPair result;
		result.weapon = new Gen5Weapon();
		result.weapon->_setObjectID(++nextID);
		result.weapon->initializeContainerObjectsMap();
		result.weapon->setServerObjectCRC(String(parentTemplate).hashCode());
		result.chamber = new Chamber();
		result.chamber->_setObjectID(++nextID);
		result.chamber->initializeContainerObjectsMap();
		result.chamber->setServerObjectCRC(chamberServerCRC);
		result.chamber->setClientObjectCRC(chamberClientCRC);
		result.chamber->setContainerType(2);
		result.chamber->setContainerVolumeLimit(volume);
		result.chamber->setGameObjectType(SceneObjectType::CONTAINER);
		result.chamber->setContainmentType(4);
		result.chamber->setParent(result.weapon, false);
		result.weapon->getSlottedObjects()->put("saber_inv", result.chamber.get());
		if (trackChild)
			result.weapon->addChildObject(result.chamber);
		return result;
	}

	bool reconcile(const SaberPair& value) {
		Locker locker(value.weapon);
		return value.weapon->reconcileExistingGen5SaberChamber();
	}

	Reference<Crystal*> crystal(int color, SceneObject* parent, uint64 ownerID) {
		Reference<Crystal*> result = new Crystal();
		result->_setObjectID(++nextID);
		result->setGameObjectType(SceneObjectType::LIGHTSABERCRYSTAL);
		result->setMaxCondition(1000, false);
		result->setConditionDamage(0, false);
		result->setColor(color);
		result->setOwnerID(ownerID);
		result->setParent(parent, false);
		return result;
	}
};
}

TEST_F(Gen5SaberChamberTest, ExactThirtyOneNormalTemplatesMigrateSameChild) {
	static_assert(sizeof(NORMAL_GEN5) / sizeof(NORMAL_GEN5[0]) == 31,
			"normal Gen5 allowlist must stay exact");
	for (const char* parentTemplate : NORMAL_GEN5) {
		auto value = pair(parentTemplate);
		const uint64 chamberID = value.chamber->getObjectID();
		ASSERT_TRUE(reconcile(value)) << parentTemplate;
		EXPECT_EQ(chamberID, value.chamber->getObjectID()) << parentTemplate;
		EXPECT_EQ(OLD_SERVER_CRC, value.chamber->getServerObjectCRC()) << parentTemplate;
		EXPECT_EQ(NEW_CLIENT_CRC, value.chamber->getClientObjectCRC()) << parentTemplate;
		EXPECT_EQ(7u, value.chamber->getContainerVolumeLimit()) << parentTemplate;
		EXPECT_EQ(value.chamber.get(), value.weapon->getSlottedObject("saber_inv")) << parentTemplate;
	}
}

TEST_F(Gen5SaberChamberTest, ClientExposureHookDefaultsDisabled) {
	EXPECT_FALSE(ConfigManager::instance()->getBool(
			"Core3.Tweaks.Gen5SaberChamberMigration", false));
}

TEST_F(Gen5SaberChamberTest, DirectProvisionedZeroVectorChamberMigratesWithoutRewritingLinksOrPermissions) {
	auto value = pair(NORMAL_GEN5[0], OLD_SERVER_CRC, OLD_CLIENT_CRC, 5, false);
	ContainerPermissions* permissions = value.chamber->getContainerPermissionsForUpdate();
	permissions->setOwner(77112233);
	permissions->setInheritPermissionsFromParent(false);
	permissions->setAllowPermission("owner", ContainerPermissions::OPEN);
	value.chamber->setDisposalLocked(true);
	const uint64 objectID = value.chamber->getObjectID();
	const uint32 ownerPermissions = permissions->getFullPermissions("owner");

	ASSERT_TRUE(reconcile(value));
	EXPECT_EQ(objectID, value.chamber->getObjectID());
	EXPECT_EQ(OLD_SERVER_CRC, value.chamber->getServerObjectCRC());
	EXPECT_EQ(0, value.weapon->getChildObjects()->size());
	EXPECT_EQ(value.weapon.get(), value.chamber->getParent().get());
	EXPECT_EQ(4u, value.chamber->getContainmentType());
	EXPECT_EQ(77112233u, permissions->getOwnerID());
	EXPECT_FALSE(permissions->hasInheritPermissionsFromParent());
	EXPECT_EQ(ownerPermissions, permissions->getFullPermissions("owner"));
	EXPECT_TRUE(value.chamber->isDisposalLocked());
}

TEST_F(Gen5SaberChamberTest, RepeatAndNewChildPairsAreIdempotent) {
	auto migrated = pair();
	ASSERT_TRUE(reconcile(migrated));
	ASSERT_TRUE(reconcile(migrated));
	EXPECT_EQ(OLD_SERVER_CRC, migrated.chamber->getServerObjectCRC());
	EXPECT_EQ(NEW_CLIENT_CRC, migrated.chamber->getClientObjectCRC());
	EXPECT_EQ(7u, migrated.chamber->getContainerVolumeLimit());

	auto newlyCreated = pair(NORMAL_GEN5[1], NEW_SERVER_CRC, NEW_CLIENT_CRC, 7);
	ASSERT_TRUE(reconcile(newlyCreated));
	EXPECT_EQ(NEW_SERVER_CRC, newlyCreated.chamber->getServerObjectCRC());
	EXPECT_EQ(NEW_CLIENT_CRC, newlyCreated.chamber->getClientObjectCRC());
	EXPECT_EQ(7u, newlyCreated.chamber->getContainerVolumeLimit());
}

TEST_F(Gen5SaberChamberTest, PopulatedOldChamberPreservesCrystalsAndWeaponStatsAcrossRepeat) {
	auto value = pair();
	value.weapon->setMaxCondition(1000, false);
	value.weapon->setConditionDamage(0, false);
	value.weapon->setMinDamage(3200);
	value.weapon->setMaxDamage(5000);
	value.weapon->setForceCost(37.5f);
	Reference<CrystalOwner*> owner = new CrystalOwner();
	owner->_setObjectID(++nextID);
	owner->setGameObjectType(SceneObjectType::PLAYERCREATURE);

	Vector<Reference<Crystal*>> installed;
	for (int i = 0; i < 5; ++i) {
		auto item = crystal(i == 0 ? 6 : 31, value.chamber, owner->getObjectID());
		item->setQuality(2 + i);
		item->setForceCost(0.5f + i);
		value.chamber->getContainerObjects()->put(item->getObjectID(), item.get());
		installed.add(item);
	}

	ASSERT_TRUE(reconcile(value));
	ASSERT_TRUE(reconcile(value));
	ASSERT_EQ(5, value.chamber->getContainerObjectsSize());
	for (int i = 0; i < installed.size(); ++i) {
		auto current = value.chamber->getContainerObject(i).castTo<Crystal*>();
		ASSERT_NE(nullptr, current);
		EXPECT_EQ(installed.get(i)->getObjectID(), current->getObjectID());
		EXPECT_EQ(value.chamber.get(), current->getParent().get());
		EXPECT_EQ(owner->getObjectID(), current->getOwnerID());
		EXPECT_EQ(i == 0 ? 6 : 31, current->getColor());
		EXPECT_EQ(2 + i, current->getQuality());
		EXPECT_FLOAT_EQ(0.5f + i, current->getForceCost());
	}
	EXPECT_FLOAT_EQ(3200, value.weapon->getMinDamage());
	EXPECT_FLOAT_EQ(5000, value.weapon->getMaxDamage());
	EXPECT_FLOAT_EQ(37.5f, value.weapon->getForceCost());
}

TEST_F(Gen5SaberChamberTest, Gen4ExarKunAndJinzuRemainUnchanged) {
	const char* const excluded[] = {
		"object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_gen4.iff",
		"object/weapon/melee/sword/crafted_saber/sword_lightsaber_onehanded_gen5_exar_kun.iff",
		"object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_gen5_exar_kun.iff",
		"object/weapon/melee/sword/crafted_saber/sword_lightsaber_onehanded_gen5_jinzu.iff",
	};
	for (const char* parentTemplate : excluded) {
		auto value = pair(parentTemplate);
		EXPECT_FALSE(reconcile(value)) << parentTemplate;
		EXPECT_EQ(OLD_CLIENT_CRC, value.chamber->getClientObjectCRC()) << parentTemplate;
		EXPECT_EQ(5u, value.chamber->getContainerVolumeLimit()) << parentTemplate;
	}
}

TEST_F(Gen5SaberChamberTest, MalformedTopologyOverridesAndNonCrystalContentsAreRejected) {
	auto hybrid = pair(NORMAL_GEN5[0], OLD_SERVER_CRC, OLD_CLIENT_CRC, 7);
	EXPECT_FALSE(reconcile(hybrid));
	EXPECT_EQ(OLD_CLIENT_CRC, hybrid.chamber->getClientObjectCRC());

	auto wrongContainment = pair();
	wrongContainment.chamber->setContainmentType(0);
	EXPECT_FALSE(reconcile(wrongContainment));

	auto wrongVector = pair(NORMAL_GEN5[0], OLD_SERVER_CRC, OLD_CLIENT_CRC, 5, false);
	Reference<Chamber*> unrelated = new Chamber();
	unrelated->_setObjectID(++nextID);
	wrongVector.weapon->addChildObject(unrelated);
	EXPECT_FALSE(reconcile(wrongVector));

	auto extraVector = pair();
	Reference<Chamber*> extra = new Chamber();
	extra->_setObjectID(++nextID);
	extraVector.weapon->addChildObject(extra);
	EXPECT_FALSE(reconcile(extraVector));

	auto nonCrystal = pair();
	Reference<Chamber*> item = new Chamber();
	item->_setObjectID(++nextID);
	nonCrystal.chamber->getContainerObjects()->put(item->getObjectID(), item.get());
	EXPECT_FALSE(reconcile(nonCrystal));
	EXPECT_EQ(OLD_CLIENT_CRC, nonCrystal.chamber->getClientObjectCRC());

	auto wrongCrystalParent = pair();
	auto mappedCrystal = crystal(31, wrongCrystalParent.weapon, 12345);
	wrongCrystalParent.chamber->getContainerObjects()->put(
			mappedCrystal->getObjectID(), mappedCrystal.get());
	EXPECT_FALSE(reconcile(wrongCrystalParent));
	EXPECT_EQ(OLD_CLIENT_CRC, wrongCrystalParent.chamber->getClientObjectCRC());
}

TEST_F(Gen5SaberChamberTest, PersistedClientCrcAndVolumeRoundTripThroughGeneratedFields) {
	auto source = pair(NORMAL_GEN5[0], OLD_SERVER_CRC, NEW_CLIENT_CRC, 7).chamber;
	Reference<Chamber*> loaded = new Chamber();
	loaded->_setObjectID(++nextID);
	loaded->initializeContainerObjectsMap();

	ObjectOutputStream output(500);
	static_cast<ManagedObject*>(source.get())->writeObject(&output);
	output.reset();
	ObjectInputStream input;
	output.copy(&input, 0);
	input.reset();
	bool foundCRC = false;
	bool foundVolume = false;
	uint16 fields = input.readShort();
	for (int i = 0; i < fields; ++i) {
		uint32 name = input.readInt();
		uint32 size = input.readInt();
		int start = input.getOffset();
		if (name == String("SceneObject.clientObjectCRC").hashCode()) {
			ASSERT_TRUE(loaded->implementation->readObjectMember(&input, name));
			foundCRC = true;
		} else if (name == String("SceneObject.containerVolumeLimit").hashCode()) {
			ASSERT_TRUE(loaded->implementation->readObjectMember(&input, name));
			foundVolume = true;
		}
		input.setOffset(start + size);
	}
	ASSERT_TRUE(foundCRC);
	ASSERT_TRUE(foundVolume);
	EXPECT_EQ(NEW_CLIENT_CRC, loaded->getClientObjectCRC());
	EXPECT_EQ(7u, loaded->getContainerVolumeLimit());
}

TEST_F(Gen5SaberChamberTest, RealCreatePacketUsesPersistedInventoryFiveClientCrc) {
	auto value = pair();
	ASSERT_TRUE(reconcile(value));
	SceneObjectCreateMessage message(value.chamber);
	uint16 transportOpcode = 0;
	uint16 transportSequence = 0;
	uint16 payloadCount = 0;
	uint32 messageOpcode = 0;
	uint64 objectID = 0;
	uint32 packetCRC = 0;
	// BaseMessage contributes its four-byte transport header before the
	// SceneObjectCreateMessage payload; the object CRC is payload offset 42.
	ASSERT_EQ(51, message.size());
	std::memcpy(&transportOpcode, message.getBuffer(), sizeof(transportOpcode));
	std::memcpy(&transportSequence, message.getBuffer() + 2, sizeof(transportSequence));
	std::memcpy(&payloadCount, message.getBuffer() + 4, sizeof(payloadCount));
	std::memcpy(&messageOpcode, message.getBuffer() + 6, sizeof(messageOpcode));
	std::memcpy(&objectID, message.getBuffer() + 10, sizeof(objectID));
	std::memcpy(&packetCRC, message.getBuffer() + 46, sizeof(packetCRC));
	EXPECT_EQ(0x0900, transportOpcode);
	EXPECT_EQ(0, transportSequence);
	EXPECT_EQ(5, payloadCount);
	EXPECT_EQ(0xFE89DDEAu, messageOpcode);
	EXPECT_EQ(value.chamber->getObjectID(), objectID);
	EXPECT_EQ(NEW_CLIENT_CRC, packetCRC);
}

TEST_F(Gen5SaberChamberTest, SevenCapacityAllowsOneColorAndSixTuningOnly) {
	auto value = pair(NORMAL_GEN5[0], NEW_SERVER_CRC, NEW_CLIENT_CRC, 7);
	Reference<CrystalOwner*> owner = new CrystalOwner();
	owner->_setObjectID(++nextID);
	owner->setGameObjectType(SceneObjectType::PLAYERCREATURE);
	owner->initializeContainerObjectsMap();
	const uint64 ownerID = owner->getObjectID();

	auto color = crystal(4, value.chamber, ownerID);
	value.chamber->getContainerObjects()->put(color->getObjectID(), color.get());
	for (int i = 0; i < 5; ++i) {
		auto tuning = crystal(31, value.chamber, ownerID);
		value.chamber->getContainerObjects()->put(tuning->getObjectID(), tuning.get());
	}

	SaberInventoryContainerComponent component;
	String error;
	auto sixthTuning = crystal(31, owner, ownerID);
	EXPECT_EQ(0, component.canAddObject(value.chamber, sixthTuning, -1, error));
	auto secondColor = crystal(7, owner, ownerID);
	EXPECT_EQ(static_cast<int>(TransferErrorCode::INVALIDTYPE),
			component.canAddObject(value.chamber, secondColor, -1, error));

	sixthTuning->setParent(value.chamber, false);
	value.chamber->getContainerObjects()->put(sixthTuning->getObjectID(), sixthTuning.get());
	auto eighthItem = crystal(31, owner, ownerID);
	EXPECT_EQ(static_cast<int>(TransferErrorCode::CONTAINERFULL),
			component.canAddObject(value.chamber, eighthItem, -1, error));
}
