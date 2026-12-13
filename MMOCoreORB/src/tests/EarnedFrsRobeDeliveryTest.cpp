#include "gtest/gtest.h"

#include <cstdlib>
#include <iostream>
#include <vector>

#include "conf/ConfigManager.h"
#include "engine/db/ObjectDatabase.h"
#include "engine/db/ObjectDatabaseManager.h"
#include "engine/orb/DistributedObjectBroker.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/object/VluAdventureJournal.h"
#include "server/zone/managers/mission/VluBountyPayment.h"
#include "server/zone/managers/mission/VluBountyCustody.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/LuaAiAgent.h"
#include "server/zone/managers/mission/MissionManager.h"
#include "server/zone/objects/mission/BountyMissionObjective.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/PlayerBounty.h"
#include <map>
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/credits/CreditObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/LuaPlayerObject.h"
#include "server/zone/managers/director/DirectorManager.h"
#include "server/zone/objects/tangible/wearables/RobeObject.h"
#include "server/zone/objects/scene/variables/ContainerPermissions.h"
#include "server/zone/objects/scene/SceneObjectType.h"
#include "templates/manager/DataArchiveStore.h"
#include "templates/manager/TemplateManager.h"
#include "templates/manager/TemplateCRCMap.h"
#include "templates/SharedTangibleObjectTemplate.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "templates/tangible/StimPackTemplate.h"
#include "server/zone/objects/guild/GuildObject.h"
#include "server/zone/objects/creature/VluGcwCampaignPolicy.h"

using namespace engine::db;
using namespace server::zone::managers::object;

namespace {

// Exercise the production Luna colon-call ABI, not a Lua mock or direct
// ObjectManager call. Each invocation owns its isolated Lua state.
bool gcwLua(PlayerObject* ghost, SceneObject* target, const String& source) {
	lua_State* state = luaL_newstate();
	if (state == nullptr) return false;
	luaL_openlibs(state);
	Luna<server::zone::objects::player::LuaPlayerObject>::Register(state);
	lua_pushcfunction(state, DirectorManager::readVluCampaignJournal); lua_setglobal(state, "readVluCampaignJournal");
	lua_pushcfunction(state, DirectorManager::commitVluCampaignJournal); lua_setglobal(state, "commitVluCampaignJournal");
	lua_pushcfunction(state, VluAdventureJournal::read); lua_setglobal(state, "readVluAdventureWorld");
	lua_pushcfunction(state, VluAdventureJournal::commit); lua_setglobal(state, "commitVluAdventureWorld");
	lua_pushcfunction(state, VluAdventureJournal::readUnderworld); lua_setglobal(state, "readVluUnderworldWorld");
	lua_pushcfunction(state, VluAdventureJournal::commitUnderworld); lua_setglobal(state, "commitVluUnderworldWorld");
	lua_pushcfunction(state, VluAdventureJournal::paySmugglerInspection); lua_setglobal(state, "payVluSmugglerInspection");
	lua_pushcfunction(state, VluAdventureJournal::guild); lua_setglobal(state, "readVluAdventureGuild");
	if (ghost != nullptr) lua_pushlightuserdata(state, ghost->getParentRecursively(SceneObjectType::PLAYERCREATURE).get());
	else lua_pushnil(state);
	lua_setglobal(state, "actor");
	lua_pushlightuserdata(state, ghost); lua_setglobal(state, "ghost");
	lua_pushlightuserdata(state, target); lua_setglobal(state, "target");
	const int result = luaL_dostring(state, source.toCharArray());
	if (result != 0) std::cerr << lua_tostring(state, -1) << std::endl;
	lua_close(state);
	return result == 0;
}

template <typename Tag, typename Tag::type member>
struct PrivateMemberAccess {
	friend typename Tag::type privateMember(Tag) { return member; }
};

struct BrokerNamingDirectoryMember {
	using type = NamingDirectoryService* DistributedObjectBroker::*;
	friend type privateMember(BrokerNamingDirectoryMember);
};

template struct PrivateMemberAccess<BrokerNamingDirectoryMember,
		&DistributedObjectBroker::namingDirectoryService>;

struct GcwTemplateManagerMember {
	using type = TemplateManager* ObjectManager::*;
	friend type privateMember(GcwTemplateManagerMember);
};
template struct PrivateMemberAccess<GcwTemplateManagerMember, &ObjectManager::templateManager>;

class DeliveryObjectManager : public ObjectManager {
public:
	DeliveryObjectManager() : ObjectManager(true) {}
	void setSaverActive(bool value) { objectUpdateInProgress = value; }
};

class DeliveryGhostImplementation : public PlayerObjectImplementation {
public:
	bool failSerialization = false;
	DeliveryGhostImplementation() :
			PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void setTestOnline() { onlineStatus = ONLINE; }
    void setTestOffline() { onlineStatus = OFFLINE; }
	void writeObject(ObjectOutputStream* stream) override {
		if (failSerialization) throw Exception("Vlu test-only adventure serialization failure");
		PlayerObjectImplementation::writeObject(stream);
	}
};

class DeliveryGhost : public PlayerObject {
private:
	DeliveryGhostImplementation* testImplementation = nullptr;
public:
	void setOfflineForTest() { testImplementation->setTestOffline(); }
	void setSerializationFailure(bool value) {
		testImplementation->failSerialization = value;
	}
	DeliveryGhost(bool online = false) : PlayerObject(DummyConstructorParameter::instance()) {
		auto implementation = new DeliveryGhostImplementation();
		testImplementation = implementation;
		_setImplementation(implementation);
		implementation->attach(this);
		if (online) implementation->setTestOnline();
	}
};

class DeliveryPlayerImplementation : public CreatureObjectImplementation {
public:
	DeliveryPlayerImplementation() :
			CreatureObjectImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub, PlayerObject* ghost,
			SceneObject* inventory) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		if (inventory != nullptr) slottedObjects.put("inventory", inventory);
		gameObjectType = SceneObjectType::PLAYERCREATURE;
	}
	void bindCredits(server::zone::objects::creature::credits::CreditObject* value) { creditObject = value; }
    void bindDatapad(SceneObject* value) { slottedObjects.put("datapad",value); }
    void setTestPosture(int value) { posture=value; }
	bool isPlayerCreature() override { return true; }
};

class DeliveryPlayer : public CreatureObject {
public:
    void bindDatapad(SceneObject* value) { static_cast<DeliveryPlayerImplementation*>(_getImplementation())->bindDatapad(value); }
    void setTestPosture(int value) { static_cast<DeliveryPlayerImplementation*>(_getImplementation())->setTestPosture(value); }
    void bindCredits(server::zone::objects::creature::credits::CreditObject* value) {
        static_cast<DeliveryPlayerImplementation*>(_getImplementation())->bindCredits(value);
    }
	DeliveryPlayer(PlayerObject* ghost, SceneObject* inventory) :
			CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new DeliveryPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this, ghost, inventory);
	}
};

uint64 envID(const char* name) {
	const char* value = std::getenv(name);
	if (value == nullptr)
		return 0;
	char* end = nullptr;
	const unsigned long long parsed = std::strtoull(value, &end, 10);
	return end != value && *end == '\0' ? static_cast<uint64>(parsed) : 0;
}

bool queueEmpty(ObjectDatabaseManager* manager) {
	auto transaction = manager == nullptr ? nullptr : manager->getCurrentTransaction();
	return transaction != nullptr && transaction->getCurrentSize() == 0 &&
			transaction->getUpdateVector()->size() == 0;
}

bool commitObjects(ObjectDatabaseManager* manager, ObjectDatabase* table,
		const std::vector<ManagedObject*>& objects) {
	auto transaction = manager->startTransaction();
	if (transaction == nullptr)
		return false;
	for (ManagedObject* object : objects) {
		ObjectOutputStream data(4096, 4096);
		object->writeObject(&data);
		if (table->tryPutData(object->_getObjectID(), &data, transaction) != 0) {
			transaction->abort();
			return false;
		}
	}
	return manager->commitTransaction(transaction) == 0;
}

struct DeliveryFixture {
	Reference<ZoneServer*> zoneServer;
	Reference<ZoneProcessServer*> processServer;
	DeliveryObjectManager* objectManager = nullptr;
	ObjectDatabaseManager* databaseManager = nullptr;
	ObjectDatabase* sceneTable = nullptr;
	bool initialized = false;

	DeliveryFixture() {
		ConfigManager::instance()->loadConfigData();
		DataArchiveStore::instance()->loadTres(ConfigManager::instance()->getTrePath(),
				ConfigManager::instance()->getTreFiles());
		Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
		zoneServer = new ZoneServer(ConfigManager::instance());
		processServer = new ZoneProcessServer(zoneServer);
		auto broker = DistributedObjectBroker::instance();
		broker->*privateMember(BrokerNamingDirectoryMember{}) =
				new NamingDirectoryService();
		objectManager = new DeliveryObjectManager();
		objectManager->setZoneProcessor(processServer);
		broker->setCustomObjectManager(objectManager);
		databaseManager = ObjectDatabaseManager::instance();
		const uint16 sceneTableID = databaseManager->getDatabaseID("sceneobjects");
		sceneTable = dynamic_cast<ObjectDatabase*>(
				databaseManager->getDatabase(sceneTableID));
		initialized = TemplateManager::instance()->loadedTemplatesCount > 0 &&
				databaseManager != nullptr && sceneTableID != 0 && sceneTable != nullptr &&
				sceneTable->isObjectDatabase() && queueEmpty(databaseManager);
	}
};

DeliveryFixture& fixture() {
	static auto value = new DeliveryFixture();
	return *value;
}

std::vector<EarnedFrsState::RobeEntitlement> readEntitlements(PlayerObject* ghost) {
	std::vector<EarnedFrsState::RobeEntitlement> values;
	const String encoded = ghost->getScreenPlayData(
			EarnedFrsState::dataNamespace(), EarnedFrsState::robeEntitlementsKey());
	EXPECT_TRUE(EarnedFrsState::decodeRobeEntitlements(encoded.toCharArray(), values));
	return values;
}

bool readRecord(ObjectDatabase* table, uint64 objectID, ObjectInputStream& stream) {
	stream.clear();
	return table != nullptr && table->getData(objectID, &stream) == 0;
}

template <typename Reader>
bool readNamedField(ObjectInputStream& stream, uint32 expectedName, Reader reader) {
	stream.reset();
	const uint16 fieldCount = stream.readShort();
	bool found = false;
	for (int index = 0; index < fieldCount; ++index) {
		const uint32 name = stream.readInt();
		const uint32 size = stream.readInt();
		const int start = stream.getOffset();
		if (name == expectedName) {
			if (found || !reader(stream) || stream.getOffset() > start + size)
				return false;
			found = true;
		}
		stream.setOffset(start + size);
	}
	return found;
}

void initializePlayerState(CreatureObject* player, PlayerObject* ghost,
		SceneObject* inventory, uint64 rewardNonce) {
	ghost->initializeContainerObjectsMap();
	ghost->setPersistent(1);
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "snapshot",
			"2;C;1;0;0;L;1;0;0;E;0;0");
	EarnedFrsState::RobeEntitlement entitlement;
	entitlement.rewardRank = 0;
	entitlement.playerID = player->getObjectID();
	entitlement.rewardNonce = rewardNonce;
	entitlement.council = 1;
	entitlement.objectTemplate = EarnedFrsState::canonicalRobeTemplate(1, 0);
	std::string encoded;
	ASSERT_TRUE(EarnedFrsState::encodeRobeEntitlements({entitlement}, encoded));
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(),
			EarnedFrsState::robeEntitlementsKey(), encoded.c_str());
	inventory->getContainerPermissionsForUpdate()->setOwner(player->getObjectID());
	inventory->setParent(player);
	inventory->setContainmentType(4);
}

} // namespace

// Real ObjectManager/serialization/Berkeley transaction with two minimal
// in-memory templates. No client archives, game scripts or Live data needed.
namespace {
class GcwDeliveryObjectManager : public ObjectManager {
public:
	GcwDeliveryObjectManager() : ObjectManager(false) {
		this->*privateMember(GcwTemplateManagerMember{}) = TemplateManager::instance();
	}
	void setSaverActive(bool value) { objectUpdateInProgress = value; }
};
class GcwDeliveryTemplate : public SharedWeaponObjectTemplate {
public:
	GcwDeliveryTemplate(const String& path, bool inventory, bool weapon = false) {
		setFullTemplateString(path);
		setGameObjectType(inventory ? SceneObjectType::CONTAINER : (weapon ? SceneObjectType::RIFLE : SceneObjectType::GENERICITEM));
		setContainerType(inventory ? 2 : 0);
		setContainerVolumeLimit(inventory ? 80 : 0);
		containerComponent = "ContainerComponent";
		zoneComponent = "ZoneComponent";
		objectMenuComponent = "TangibleObjectMenuComponent";
	}
};
class GcwMedicalDeliveryTemplate : public StimPackTemplate {
public:
	GcwMedicalDeliveryTemplate(const String& path) {
		setFullTemplateString(path);
		setGameObjectType(SceneObjectType::STIMPACK);
		setContainerType(0);
		setContainerVolumeLimit(0);
		useCount = 50;
		containerComponent = "ContainerComponent";
		zoneComponent = "ZoneComponent";
		objectMenuComponent = "TangibleObjectMenuComponent";
	}
};
}

TEST(VluGcwInventoryPersistence, AtomicDeliveryAndReadback) {
	const bool upgrades = std::getenv("VLU_GCW_UPGRADE_TEST") != nullptr;
	const bool services = std::getenv("VLU_GCW_SERVICES_TEST") != nullptr;
	const String serviceKind = std::getenv("VLU_GCW_SERVICE_KIND") ? std::getenv("VLU_GCW_SERVICE_KIND") : "support_healing";
	ASSERT_TRUE(serviceKind == "support_healing" || serviceKind == "support_shield" ||
		serviceKind == "support_ammunition" || serviceKind == "reward_escape");
	const bool medical = std::getenv("VLU_GCW_MEDICAL_TEST") != nullptr;
	if (std::getenv("VLU_GCW_PURCHASE_SCRATCH") == nullptr)
		GTEST_SKIP() << "requires disposable isolated database runner";
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	ObjectDatabaseManager::CONVERT_DATABASES = false;
	auto manager = new GcwDeliveryObjectManager();
	ObjectManager::setSingletonInstance(manager);
	auto databases = ObjectDatabaseManager::instance();
	const uint16 tableID = databases->getDatabaseID("sceneobjects");
	auto table = dynamic_cast<ObjectDatabase*>(databases->getDatabase(tableID));
	ASSERT_NE(nullptr, table);
	const uint64 playerID = (uint64(tableID) << 48) | 0x110010;
	const uint64 ghostID = playerID + 1, inventoryID = playerID + 2;
	ObjectDatabase* guildTable = services ? databases->loadObjectDatabase("guilds", true) : nullptr;
	const uint64 guildID = services ? (uint64(databases->getDatabaseID("guilds")) << 48) | 0x110013 : 0;
	if (services) { ASSERT_NE(nullptr, guildTable); }
	if (String(std::getenv("VLU_GCW_PURCHASE_PHASE")) == "read") {
		ObjectInputStream ghostData, inventoryData, itemData;
		ASSERT_TRUE(readRecord(table, ghostID, ghostData));
		ASSERT_TRUE(readRecord(table, inventoryID, inventoryData));
		VectorMap<String, String> ledger;
		ASSERT_TRUE(readNamedField(ghostData, String("PlayerObject.screenPlayData").hashCode(),
				[&](ObjectInputStream& field) { return ledger.parseFromBinaryStream(&field); }));
		EXPECT_EQ(String(upgrades ? "upgrade3" : services ? "contributed" : "delivered"), ledger.get("VluGcwPurchase_ledger"));
		if (services) {
			const bool escape = serviceKind == "reward_escape";
			EXPECT_FALSE(ledger.get(escape ? "VluFactionEquipment_escapeReady" : "VluGcwSupport_nextDeploy").isEmpty());
			EXPECT_TRUE(ledger.get(escape ? "VluGcwSupport_nextDeploy" : "VluFactionEquipment_escapeReady").isEmpty());
			VluGcwCampaignPolicy::State state;
			ASSERT_TRUE(VluGcwCampaignPolicy::decode(ledger.get("VluGcwCampaign_imperial").toCharArray(), state));
			EXPECT_EQ(200, state.points); EXPECT_EQ(1u, state.victims.size());
			String campaignRecord;
			ASSERT_TRUE(manager->readVluCampaignJournal(0, campaignRecord)); EXPECT_EQ(String("world1"), campaignRecord);
			ASSERT_TRUE(manager->readVluCampaignJournal(501, campaignRecord)); EXPECT_EQ(String("receipt1"), campaignRecord);
			ObjectInputStream guildData;
			ASSERT_TRUE(readRecord(guildTable, guildID, guildData));
			int points = 0;
			ASSERT_TRUE(readNamedField(guildData, String("GuildObject.vluImperialProjectPoints").hashCode(),
				[&](ObjectInputStream& field) { points=field.readInt(); return true; }));
			EXPECT_EQ(10000, points);
		}
		VectorMap<uint64, uint64> contained;
		ASSERT_TRUE(readNamedField(inventoryData, String("SceneObject.containerObjects").hashCode(),
				[&](ObjectInputStream& field) { return contained.parseFromBinaryStream(&field); }));
		ASSERT_EQ(1, contained.size());
		const uint64 itemID = contained.get(0);
		ASSERT_TRUE(readRecord(table, itemID, itemData));
		uint64 parent = 0;
		ASSERT_TRUE(readNamedField(itemData, String("QuadTreeEntry.parent").hashCode(),
				[&](ObjectInputStream& field) { parent = field.readLong(); return true; }));
		EXPECT_EQ(inventoryID, parent);
		if (services) {
			VectorMap<String, String> data;
			ASSERT_TRUE(readNamedField(itemData, String("TangibleObject.luaStringData").hashCode(),
				[&](ObjectInputStream& field) { return data.parseFromBinaryStream(&field); }));
			EXPECT_EQ(String("1"), data.get("vlu_gcw_upgrade_" + serviceKind));
		}
		if (upgrades) {
			VectorMap<String, String> data;
			ASSERT_TRUE(readNamedField(itemData, String("TangibleObject.luaStringData").hashCode(),
				[&](ObjectInputStream& field) { return data.parseFromBinaryStream(&field); }));
			EXPECT_EQ(String("3"), data.get("vlu_gcw_upgrade_weapon_power"));
			float damage = 0;
			ASSERT_TRUE(readNamedField(itemData, String("WeaponObject.minDamage").hashCode(),
				[&](ObjectInputStream& field) { damage = field.readFloat(); return true; }));
			EXPECT_FLOAT_EQ(100.f, damage); // No baked-in slicing/wear/powerups.
		}
		return;
	}
	auto broker = DistributedObjectBroker::instance();
	broker->*privateMember(BrokerNamingDirectoryMember{}) = new NamingDirectoryService();
	broker->setCustomObjectManager(manager);
	auto zone = new ZoneServer(ConfigManager::instance());
	auto process = new ZoneProcessServer(zone);
	manager->setZoneProcessor(process);
	const String inventoryPath = "object/tangible/vlu_test_inventory.iff";
	const String itemPath = medical ? "object/tangible/medicine/vlu_gcw_stimpack.iff" : services ?
		(serviceKind == "reward_escape" ? String("object/tangible/loot/misc/vlu_black_sun_escape.iff") :
		String("object/tangible/loot/misc/vlu_gcw_") + serviceKind + ".iff") : String("object/tangible/vlu_test_reward.iff");
	TemplateManager::instance()->getTemplateCRCMap().put(inventoryPath.hashCode(),
			new GcwDeliveryTemplate(inventoryPath, true));
	TemplateManager::instance()->getTemplateCRCMap().put(itemPath.hashCode(),
			medical ? static_cast<SharedObjectTemplate*>(new GcwMedicalDeliveryTemplate(itemPath)) :
			static_cast<SharedObjectTemplate*>(new GcwDeliveryTemplate(itemPath, false, upgrades)));
	ManagedReference<SceneObject*> inventory = manager->createObject(
			inventoryPath.hashCode(), 1, "sceneobjects", inventoryID, true);
	ASSERT_NE(nullptr, inventory);
	Reference<PlayerObject*> ghost = new DeliveryGhost(true);
	ghost->_setObjectID(ghostID); ghost->initializeContainerObjectsMap(); ghost->setPersistent(1);
	Reference<CreatureObject*> player = new DeliveryPlayer(ghost, inventory);
	player->_setObjectID(playerID); player->initializeContainerObjectsMap(); player->setPersistent(1);
	ghost->setParent(player, false); inventory->setParent(player, false);
	inventory->getContainerPermissionsForUpdate()->setOwner(playerID);
	ghost->setScreenPlayData("VluGcwPurchase", "ledger", "paid");
	ASSERT_TRUE(commitObjects(databases, table, {ghost, inventory}));
	player->setFaction(STRING_HASHCODE("imperial"));
	ghost->getFactionStandingList()->setImperialPoints(20200);
	ghost->getFactionStandingList()->setRebelPoints(50000);
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"local p=LuaPlayerObject(ghost); "
		"assert(p:getVluRequisitionBalance('faction_points_imperial')==20200); "
		"assert(p:getVluRequisitionBalance('unknown')==nil); "
		"assert(not p:commitVluGcwPurchaseState('faction_points_rebel',50000,40000,'paid','wrong')); "
		"assert(not p:commitVluGcwPurchaseState('faction_points_imperial',20200,199,'paid','low')); "
		"assert(not p:commitVluGcwPurchaseState('faction_points_imperial',20200,20201,'paid','mint')); "
		"assert(p:commitVluGcwPurchaseState('faction_points_imperial',20200,200,'paid','standing_paid')); "
		"assert(p:getVluRequisitionBalance('faction_points_imperial')==200); "
		"assert(p:getVluRequisitionBalance('faction_points_rebel')==50000); "
		"assert(p:getVluRequisitionBalance('gcw_currency_imperial')==0); "
		"assert(not p:commitVluGcwPurchaseState('faction_points_imperial',20200,200,'paid','standing_paid')); "
		"assert(p:commitVluGcwPurchaseState('faction_points_imperial',200,200,'standing_paid','paid'))"));
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"local p=LuaPlayerObject(ghost); "
		"assert(not p:commitVluGcwPurchaseState('gcw_currency_imperial',0,0,'paid')); "
		"assert(not p:commitVluGcwPurchaseState('gcw_currency_imperial',0,0,'paid','quoted','extra')); "
		"assert(p:commitVluGcwPurchaseState('gcw_currency_imperial',0,0,'paid','quoted')); "
		"assert(not p:commitVluGcwPurchaseState('gcw_currency_imperial',0,0,'paid','quoted')); "
		"assert(p:commitVluGcwPurchaseState('gcw_currency_imperial',0,0,'quoted','paid'))"));
	manager->setSaverActive(true);
	EXPECT_EQ(0u, manager->deliverVluGcwPurchaseItem(player, itemPath, "paid", "delivered"));
	manager->setSaverActive(false);
	inventory->setContainerVolumeLimit(0);
	EXPECT_EQ(0u, manager->deliverVluGcwPurchaseItem(player, itemPath, "paid", "delivered"));
	EXPECT_EQ(String("paid"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	inventory->setContainerVolumeLimit(80);
	EXPECT_EQ(0u, manager->deliverVluGcwPurchaseItem(player, itemPath, "wrong-ledger", "delivered"));
	// Default fake player is ContainerType::NONE: force rejection AFTER item
	// allocation, exercising rollback/undeployment while preserving the receipt.
	EXPECT_EQ(0u, manager->deliverVluGcwPurchaseItem(player, itemPath, "paid", "delivered"));
	EXPECT_EQ(0, inventory->getContainerObjects()->size());
	EXPECT_EQ(String("paid"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	player->setContainerType(1); // Real player roots are slotted containers.
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		String("local p=LuaPlayerObject(ghost); assert(p:deliverVluGcwPurchaseItem('") + itemPath +
		"','paid','delivered')); assert(not p:deliverVluGcwPurchaseItem('" + itemPath + "','paid','delivered'))"));
	ASSERT_EQ(1, inventory->getContainerObjects()->size());
	const uint64 itemID = inventory->getContainerObject(0)->getObjectID();
	ASSERT_NE(0u, itemID);
	EXPECT_EQ(1, inventory->getContainerObjects()->size());
	EXPECT_TRUE(inventory->hasObjectInContainer(itemID));
	if (medical) {
		EXPECT_EQ(uint32(SceneObjectType::STIMPACK), inventory->getContainerObject(0)->getGameObjectType());
		EXPECT_EQ(50, inventory->getContainerObject(0)->asTangibleObject()->getUseCount());
	}
	EXPECT_EQ(String("delivered"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	EXPECT_EQ(0u, manager->deliverVluGcwPurchaseItem(player, itemPath, "paid", "delivered"));
	EXPECT_EQ(1, inventory->getContainerObjects()->size());
	EXPECT_TRUE(queueEmpty(databases));
	if (services) {
		player->setFaction(STRING_HASHCODE("imperial")); ghost->setAccountID(501);
		auto controller = inventory->getContainerObject(0)->asTangibleObject();
		controller->setMaxCondition(1000, false); controller->setConditionDamage(0, false);
		if (serviceKind == "reward_escape") {
			EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, controller, serviceKind, "delivered", "delivered"));
			ghost->setScreenPlayData("VluFactionMembership", "black_sun", "1");
		}
		ASSERT_TRUE(commitObjects(databases, table, {ghost, controller}));
		manager->setSaverActive(true);
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, controller, serviceKind, "delivered", "delivered"));
		manager->setSaverActive(false);
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, controller, "support_resupply", "delivered", "delivered"));
		ASSERT_TRUE(gcwLua(ghost, controller,
			"assert(LuaPlayerObject(ghost):applyVluGcwPurchaseUpgrade(target,'" + serviceKind + "','delivered','delivered'))"));
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, controller, serviceKind, "delivered", "delivered"));
		EXPECT_EQ(String("1"), controller->getLuaStringData("vlu_gcw_upgrade_" + serviceKind));
		EXPECT_FALSE(ghost->getScreenPlayData(serviceKind == "reward_escape" ? "VluFactionEquipment" : "VluGcwSupport",
			serviceKind == "reward_escape" ? "escapeReady" : "nextDeploy").isEmpty());
		ASSERT_TRUE(manager->recordVluGcwCampaignVictory(player, 501, "imperial"));
		EXPECT_TRUE(ghost->getScreenPlayData("VluGcwCampaign", "imperial").isEmpty());
		manager->setSaverActive(true);
		EXPECT_FALSE(manager->recordVluGcwCampaignVictory(player, 502, "imperial"));
		manager->setSaverActive(false);
		ASSERT_TRUE(manager->recordVluGcwCampaignVictory(player, 502, "imperial"));
		const String campaign=ghost->getScreenPlayData("VluGcwCampaign", "imperial");
		ASSERT_TRUE(manager->recordVluGcwCampaignVictory(player, 502, "imperial"));
		EXPECT_EQ(campaign, ghost->getScreenPlayData("VluGcwCampaign", "imperial"));
		Reference<GuildObject*> guild = new GuildObject();
		guild->_setObjectID(guildID); guild->initializeContainerObjectsMap(); guild->setPersistent(1);
		EXPECT_EQ(0, guild->getVluGcwProjectPoints(true)); EXPECT_EQ(0, guild->getVluGcwProjectPoints(false));
		guild->addMember(playerID); player->setGuildObject(guild);
		ASSERT_TRUE(commitObjects(databases, guildTable, {guild}));
		EXPECT_FALSE(manager->contributeVluGcwGuild(player, guildID+1, 10000, "delivered", "contributed", "gcw_currency_imperial"));
		EXPECT_FALSE(manager->contributeVluGcwGuild(player, guildID, 1, "delivered", "contributed", "gcw_currency_imperial"));
		EXPECT_FALSE(manager->contributeVluGcwGuild(player, guildID, 10000, "delivered", "contributed", "gcw_currency_rebel"));
		manager->setSaverActive(true);
		EXPECT_FALSE(manager->contributeVluGcwGuild(player, guildID, 10000, "delivered", "contributed", "gcw_currency_imperial"));
		manager->setSaverActive(false);
		ASSERT_TRUE(gcwLua(ghost, nullptr,
			String("assert(LuaPlayerObject(ghost):contributeVluGcwGuild('") + String::valueOf(guildID) +
			"',10000,'delivered','contributed','gcw_currency_imperial'))"));
		EXPECT_FALSE(manager->contributeVluGcwGuild(player, guildID, 10000, "delivered", "contributed", "gcw_currency_imperial"));
		EXPECT_EQ(10000, guild->getVluGcwProjectPoints(true)); EXPECT_EQ(0, guild->getVluGcwProjectPoints(false));
		ASSERT_TRUE(gcwLua(ghost, nullptr,
			"assert(readVluCampaignJournal(nil)=='','initial world read'); "
			"assert(not commitVluCampaignJournal(nil,'','forged',1,'world')); "
			"assert(commitVluCampaignJournal(nil,'','world1',0,'world'),'world checkpoint'); "
			"assert(not commitVluCampaignJournal(nil,'','world2',0,'world')); "
			"local old,id=readVluCampaignJournal(actor); assert(old=='' and id=='501','account read'); "
			"assert(not commitVluCampaignJournal(actor,'','receipt1',100,'rebel')); "
			"assert(not commitVluCampaignJournal(actor,'','receipt1',251,'imperial')); "
			"assert(commitVluCampaignJournal(actor,'','receipt1',100,'imperial'),'account checkpoint'); "
			"assert(not commitVluCampaignJournal(actor,'','receipt1',100,'imperial')); "
			"assert(readVluCampaignJournal(actor)=='receipt1')"));
		EXPECT_EQ(5000, ghost->getExperience("gcw_currency_imperial"));
		EXPECT_TRUE(queueEmpty(databases));
	}
	if (upgrades) {
		auto weapon = cast<WeaponObject*>(inventory->getContainerObject(0).get());
		ASSERT_NE(nullptr, weapon);
		weapon->setMinDamage(100); weapon->setMaxDamage(200);
		weapon->setMaxCondition(1000, false); weapon->setConditionDamage(0, false);
		ASSERT_TRUE(commitObjects(databases, table, {ghost, weapon}));
		manager->setSaverActive(true);
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, weapon, "weapon_power", "delivered", "upgrade1"));
		manager->setSaverActive(false);
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, weapon, "weapon_power", "stale", "upgrade1"));
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, weapon, "forged", "delivered", "upgrade1"));
		EXPECT_FLOAT_EQ(100, weapon->getMinDamage(false));
		String old = "delivered";
		for (int level = 1; level <= 3; ++level) {
			const String next = "upgrade" + String::valueOf(level);
			ASSERT_TRUE(gcwLua(ghost, weapon,
				String("assert(LuaPlayerObject(ghost):applyVluGcwPurchaseUpgrade(target,'weapon_power','") +
				old + "','" + next + "'))"));
			EXPECT_NEAR(100 * (1.f + .1f * level), weapon->getMinDamage(false), .001f);
			EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, weapon, "weapon_power", old, next));
			old = next;
		}
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player, weapon, "weapon_power", "upgrade3", "upgrade4"));
		ASSERT_TRUE(manager->applyVluGcwPurchaseUpgrade(player,weapon,"weapon_mode_breach","upgrade3","mode1"));
		EXPECT_EQ(String("breach"),weapon->getLuaStringData("vlu_recruiter_weapon_mode"));
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player,weapon,"weapon_mode_breach","mode1","mode2"));
		ASSERT_TRUE(manager->applyVluGcwPurchaseUpgrade(player,weapon,"weapon_mode_venom","mode1","mode2"));
		EXPECT_EQ(String("venom"),weapon->getLuaStringData("vlu_recruiter_weapon_mode"));
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player,weapon,"armor_mode_resolve","mode2","wrong"));
		EXPECT_FALSE(manager->applyVluGcwPurchaseUpgrade(player,weapon,"weapon_mode_venom","upgrade3","mode1"));
		ASSERT_TRUE(manager->commitVluGcwPurchaseState(player,"gcw_currency_imperial",0,0,"mode2","upgrade3"));
		EXPECT_EQ(String("upgrade3"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
		EXPECT_FLOAT_EQ(130, weapon->getMinDamage(false));
		EXPECT_TRUE(queueEmpty(databases));
	}
}

TEST(VluAdventureInventoryPersistence, AtomicDeliveryAndReadback) {
	if (std::getenv("VLU_GCW_PURCHASE_SCRATCH") == nullptr)
		GTEST_SKIP() << "requires disposable isolated database runner";
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	ObjectDatabaseManager::CONVERT_DATABASES = false;
	auto manager = new GcwDeliveryObjectManager();
	ObjectManager::setSingletonInstance(manager);
	auto databases = ObjectDatabaseManager::instance();
	const uint16 tableID = databases->getDatabaseID("sceneobjects");
	auto table = dynamic_cast<ObjectDatabase*>(databases->getDatabase(tableID));
	ASSERT_NE(nullptr, table);
	const uint64 playerID = (uint64(tableID) << 48) | 0x120010;
	const uint64 ghostID = playerID + 1, inventoryID = playerID + 2;
	if (String(std::getenv("VLU_GCW_PURCHASE_PHASE")) == "read") {
		ObjectInputStream ghostData, inventoryData, itemData;
		ASSERT_TRUE(readRecord(table, ghostID, ghostData));
		ASSERT_TRUE(readRecord(table, inventoryID, inventoryData));
		VectorMap<String, String> ledger;
		ASSERT_TRUE(readNamedField(ghostData, String("PlayerObject.screenPlayData").hashCode(),
			[&](ObjectInputStream& field) { return ledger.parseFromBinaryStream(&field); }));
		EXPECT_EQ(String("stronghold-awarded"), ledger.get("VluAdventure_ledger"));
		ASSERT_TRUE(gcwLua(nullptr, nullptr, "assert(readVluAdventureWorld()=='world-awarded'); assert(readVluUnderworldWorld()=='stronghold-awarded')"));
		EXPECT_EQ(String("unchanged"), ledger.get("VluGcwPurchase_ledger"));
		VectorMap<uint64, uint64> contained;
		ASSERT_TRUE(readNamedField(inventoryData, String("SceneObject.containerObjects").hashCode(),
			[&](ObjectInputStream& field) { return contained.parseFromBinaryStream(&field); }));
		ASSERT_EQ(1, contained.size());
		ASSERT_TRUE(readRecord(table, contained.get(0), itemData));
		uint64 parent = 0;
		ASSERT_TRUE(readNamedField(itemData, String("QuadTreeEntry.parent").hashCode(),
			[&](ObjectInputStream& field) { parent = field.readLong(); return true; }));
		EXPECT_EQ(inventoryID, parent);
		return;
	}
	auto broker = DistributedObjectBroker::instance();
	broker->*privateMember(BrokerNamingDirectoryMember{}) = new NamingDirectoryService();
	broker->setCustomObjectManager(manager);
	auto zone = new ZoneServer(ConfigManager::instance());
	manager->setZoneProcessor(new ZoneProcessServer(zone));
	const String inventoryPath = "object/tangible/vlu_test_inventory.iff";
	const String itemPath = "object/tangible/vlu_test_reward.iff";
	TemplateManager::instance()->getTemplateCRCMap().put(inventoryPath.hashCode(),
		new GcwDeliveryTemplate(inventoryPath, true));
	TemplateManager::instance()->getTemplateCRCMap().put(itemPath.hashCode(),
		new GcwDeliveryTemplate(itemPath, false));
	ManagedReference<SceneObject*> inventory = manager->createObject(inventoryPath.hashCode(), 1, "sceneobjects", inventoryID, true);
	ASSERT_NE(nullptr, inventory);
	Reference<PlayerObject*> ghost = new DeliveryGhost(true);
	ghost->_setObjectID(ghostID); ghost->initializeContainerObjectsMap(); ghost->setPersistent(1);
	Reference<CreatureObject*> player = new DeliveryPlayer(ghost, inventory);
	player->_setObjectID(playerID); player->initializeContainerObjectsMap(); player->setPersistent(1);
	ghost->setParent(player, false); inventory->setParent(player, false);
	inventory->getContainerPermissionsForUpdate()->setOwner(playerID);
	ghost->setScreenPlayData("VluGcwPurchase", "ledger", "unchanged");
	ASSERT_TRUE(commitObjects(databases, table, {ghost, inventory}));
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"local p=LuaPlayerObject(ghost); "
		"assert(not p:commitVluAdventureState('')); "
		"assert(not p:commitVluAdventureState('',{},'extra')); "
		"assert(not p:commitVluAdventureState('',string.rep('x',16385))); "
		"assert(not p:commitVluAdventureState('','a'..string.char(0)..'b')); "
		"assert(p:commitVluAdventureState('','paid')); "
		"assert(not p:commitVluAdventureState('','paid')); "
		"assert(not p:deliverVluAdventureItem('object/tangible/vlu_test_reward.iff','paid')); "
		"assert(not p:deliverVluAdventureItem({},'paid','delivered')); "
		"assert(not p:deliverVluAdventureItem('object/tangible/vlu_test_reward.iff','paid','delivered','extra'))"));
	manager->setSaverActive(true);
	EXPECT_FALSE(manager->commitVluAdventureState(player, "paid", "blocked"));
	EXPECT_EQ(0u, manager->deliverVluAdventureItem(player, itemPath, "paid", "delivered"));
	manager->setSaverActive(false);
	inventory->setContainerVolumeLimit(0);
	EXPECT_EQ(0u, manager->deliverVluAdventureItem(player, itemPath, "paid", "delivered"));
	inventory->setContainerVolumeLimit(80);
	EXPECT_EQ(0u, manager->deliverVluAdventureItem(player, itemPath, "wrong", "delivered"));
	EXPECT_EQ(0u, manager->deliverVluAdventureItem(player, itemPath, "unchanged", "delivered"));
	// Force a rejection after allocation and verify rollback retains the claim.
	EXPECT_EQ(0u, manager->deliverVluAdventureItem(player, itemPath, "paid", "delivered"));
	EXPECT_EQ(0, inventory->getContainerObjects()->size());
	EXPECT_EQ(String("paid"), ghost->getScreenPlayData("VluAdventure", "ledger"));
	player->setContainerType(1);
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"local p=LuaPlayerObject(ghost); "
		"assert(p:deliverVluAdventureItem('object/tangible/vlu_test_reward.iff','paid','delivered')); "
		"assert(not p:deliverVluAdventureItem('object/tangible/vlu_test_reward.iff','paid','delivered'))"));
	EXPECT_EQ(1, inventory->getContainerObjects()->size());
	EXPECT_EQ(String("unchanged"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	EXPECT_EQ(String("delivered"), ghost->getScreenPlayData("VluAdventure", "ledger"));
	EXPECT_TRUE(queueEmpty(databases));
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"assert(readVluAdventureWorld()==''); "
		"assert(readVluAdventureWorld('extra')==nil); "
		"assert(not commitVluAdventureWorld(nil,'','world-ready','','','extra')); "
		"assert(not commitVluAdventureWorld({},'','world-ready','','')); "
		"assert(not commitVluAdventureWorld(nil,{},'world-ready','','')); "
		"assert(not commitVluAdventureWorld(nil,'',string.rep('x',1048577),'','')); "
		"assert(not commitVluAdventureWorld(nil,'','w'..string.char(0),'','')); "
		"assert(not commitVluAdventureWorld(nil,'','world-ready','','forged')); "
		"assert(commitVluAdventureWorld(nil,'','world-ready','','')); "
		"assert(not commitVluAdventureWorld(nil,'','world-ready','','')); "
		"assert(not commitVluAdventureWorld(actor,'world-ready','wrong','stale','group-awarded')); "
		"assert(not commitVluAdventureWorld(actor,'stale','wrong','delivered','group-awarded')); "
		"assert(not commitVluAdventureWorld(actor,'world-ready','world-ready','delivered','group-awarded')); "
		"assert(not commitVluAdventureWorld(actor,'world-ready','wrong','delivered','delivered')); "
		"assert(readVluAdventureWorld()=='world-ready')"));
	manager->setSaverActive(true);
	EXPECT_TRUE(gcwLua(ghost, nullptr,
		"assert(not commitVluAdventureWorld(actor,'world-ready','wrong','delivered','group-awarded')); "
		"assert(not commitVluAdventureWorld(nil,'world-ready','wrong','',''))"));
	manager->setSaverActive(false);
	ghost->_setUpdated(true);
	static_cast<DeliveryGhost*>(ghost.get())->setSerializationFailure(true);
	EXPECT_TRUE(gcwLua(ghost, nullptr,
		"assert(not commitVluAdventureWorld(actor,'world-ready','wrong','delivered','group-awarded')); "
		"assert(readVluAdventureWorld()=='world-ready')"));
	EXPECT_EQ(String("delivered"), ghost->getScreenPlayData("VluAdventure", "ledger"));
	EXPECT_TRUE(ghost->_isUpdated());
	static_cast<DeliveryGhost*>(ghost.get())->setSerializationFailure(false);
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"assert(commitVluAdventureWorld(actor,'world-ready','world-awarded','delivered','group-awarded')); "
		"assert(not commitVluAdventureWorld(actor,'world-ready','world-awarded','delivered','group-awarded')); "
		"assert(readVluAdventureWorld()=='world-awarded')"));
	EXPECT_EQ(String("group-awarded"), ghost->getScreenPlayData("VluAdventure", "ledger"));
	EXPECT_EQ(String("unchanged"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	EXPECT_FALSE(ghost->_isUpdated());
	EXPECT_TRUE(queueEmpty(databases));
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"assert(readVluUnderworldWorld()==''); "
		"assert(readVluUnderworldWorld('extra')==nil); "
		"assert(not commitVluUnderworldWorld(nil,'','bad','','','extra')); "
		"assert(not commitVluUnderworldWorld(nil,'','bad'..string.char(0),'','')); "
		"assert(commitVluUnderworldWorld(nil,'','stronghold-ready','','')); "
		"assert(readVluAdventureWorld()=='world-awarded'); "
		"assert(not commitVluUnderworldWorld(actor,'stale','wrong','group-awarded','stronghold-awarded')); "
		"assert(not commitVluUnderworldWorld(actor,'stronghold-ready','wrong','stale','stronghold-awarded'))"));
	manager->setSaverActive(true);
	EXPECT_TRUE(gcwLua(ghost,nullptr,
		"assert(not commitVluUnderworldWorld(actor,'stronghold-ready','wrong','group-awarded','stronghold-awarded'))"));
	manager->setSaverActive(false);
	static_cast<DeliveryGhost*>(ghost.get())->setSerializationFailure(true);
	EXPECT_TRUE(gcwLua(ghost,nullptr,
		"assert(not commitVluUnderworldWorld(actor,'stronghold-ready','wrong','group-awarded','stronghold-awarded')); "
		"assert(readVluUnderworldWorld()=='stronghold-ready'); assert(readVluAdventureWorld()=='world-awarded')"));
	EXPECT_EQ(String("group-awarded"),ghost->getScreenPlayData("VluAdventure","ledger"));
	static_cast<DeliveryGhost*>(ghost.get())->setSerializationFailure(false);
	ASSERT_TRUE(gcwLua(ghost,nullptr,
		"assert(commitVluUnderworldWorld(actor,'stronghold-ready','stronghold-awarded','group-awarded','stronghold-awarded')); "
		"assert(not commitVluUnderworldWorld(actor,'stronghold-ready','stronghold-awarded','group-awarded','stronghold-awarded')); "
		"assert(readVluUnderworldWorld()=='stronghold-awarded'); assert(readVluAdventureWorld()=='world-awarded')"));
	EXPECT_EQ(String("stronghold-awarded"),ghost->getScreenPlayData("VluAdventure","ledger"));
	EXPECT_EQ(String("unchanged"),ghost->getScreenPlayData("VluGcwPurchase","ledger"));
	EXPECT_TRUE(queueEmpty(databases));
	ASSERT_TRUE(gcwLua(ghost, nullptr,
		"assert(readVluAdventureGuild()==nil); assert(readVluAdventureGuild({})==nil); "
		"assert(readVluAdventureGuild(actor,'extra')==nil); assert(readVluAdventureGuild(actor)==nil)"));
	Reference<GuildObject*> guild = new GuildObject();
	guild->_setObjectID(98765); guild->initializeContainerObjectsMap();
	player->setGuildObject(guild);
	ASSERT_TRUE(gcwLua(ghost, nullptr,"assert(readVluAdventureGuild(actor)==nil)"));
	guild->addMember(playerID);
	ASSERT_TRUE(gcwLua(ghost, nullptr,"assert(readVluAdventureGuild(actor)=='98765')"));
	player->setGuildObject(nullptr);
}

TEST(EarnedFrsRobeDeliveryTest, WriteProductionTransaction) {
	const char* phaseValue = std::getenv("BOSSMAN_ROBE_DELIVERY_PHASE");
	const String phase = phaseValue == nullptr ? String() : String(phaseValue);
	if (phase != "write" && phase != "queue_guard")
		GTEST_SKIP() << "requires isolated write phase";
	const bool queueGuardPhase = phase == "queue_guard";
	DeliveryFixture& world = fixture();
	ASSERT_TRUE(world.initialized);
	ConfigManager::instance()->setString(EarnedFrsState::configKey(), "EARNED_RANKS");

	const uint64 playerID = world.objectManager->getNextObjectID("sceneobjects");
	const uint64 ghostID = world.objectManager->getNextObjectID("sceneobjects");
	const uint64 inventoryID = world.objectManager->getNextObjectID("sceneobjects");
	ManagedReference<SceneObject*> inventory = world.objectManager->createObject(
			STRING_HASHCODE("object/tangible/inventory/character_inventory.iff"),
			1, "sceneobjects", inventoryID, true);
	ASSERT_NE(nullptr, inventory);
	Reference<PlayerObject*> ghost = new DeliveryGhost();
	ghost->_setObjectID(ghostID);
	Reference<CreatureObject*> player = new DeliveryPlayer(ghost, inventory);
	player->_setObjectID(playerID);
	const uint64 rewardNonce = 0x524f424500000001ULL;
	initializePlayerState(player, ghost, inventory, rewardNonce);
	const uint64 foreignRobeID = world.objectManager->getNextObjectID("sceneobjects");
	ManagedReference<SceneObject*> foreignSceneRobe = world.objectManager->createObject(
			STRING_HASHCODE("object/tangible/wearables/robe/robe_jedi_light_s01.iff"),
			1, "sceneobjects", foreignRobeID, true);
	ASSERT_NE(nullptr, foreignSceneRobe);
	ASSERT_TRUE(foreignSceneRobe->isRobeObject());
	RobeObject* foreignRobe = cast<RobeObject*>(foreignSceneRobe.get());
	foreignRobe->setFrsDeliveryPlayerID(playerID + 1000);
	foreignRobe->setFrsDeliveryNonce(rewardNonce);
	String foreignError;
	ASSERT_EQ(0, inventory->canAddObject(foreignRobe, -1, foreignError));
	ASSERT_TRUE(inventory->transferObject(foreignRobe, -1, false, false, false));

	const uint64 baselineHighWater = foreignRobeID & 0x0000FFFFFFFFFFFFULL;
	world.databaseManager->updateLastUsedObjectID(baselineHighWater);
	ASSERT_TRUE(queueEmpty(world.databaseManager) == false);
	world.databaseManager->commitLocalTransaction();
	ASSERT_TRUE(queueEmpty(world.databaseManager));
	ASSERT_GE(world.databaseManager->getLastUsedObjectID(), baselineHighWater);
	ASSERT_TRUE(commitObjects(world.databaseManager, world.sceneTable,
			{foreignRobe, inventory, ghost}));

	const uint64 beforeGuard = world.databaseManager->getLastUsedObjectID();
	world.objectManager->setSaverActive(true);
	EXPECT_EQ(EarnedFrsRobeDeliveryCode::BUSY,
			world.objectManager->deliverPendingEarnedFrsRobe(player).code);
	world.objectManager->setSaverActive(false);
	EXPECT_EQ(beforeGuard, world.databaseManager->getLastUsedObjectID());

	if (queueGuardPhase) {
		const uint64 unrelatedQueuedID = inventoryID + 1000;
		auto unrelatedQueuedData = new ObjectOutputStream(8, 8);
		unrelatedQueuedData->writeLong(0x554e52454c415445ULL);
		ASSERT_EQ(0, world.sceneTable->putData(
				unrelatedQueuedID, unrelatedQueuedData, nullptr));
		CurrentTransaction* queuedTransaction =
				world.databaseManager->getCurrentTransaction();
		ASSERT_NE(nullptr, queuedTransaction);
		const uint64 queuedBytes = queuedTransaction->getCurrentSize();
		const int queuedUpdates = queuedTransaction->getUpdateVector()->size();
		ASSERT_GT(queuedBytes, 0u);
		ASSERT_EQ(1, queuedUpdates);
		const String beforeQueuedJournal = ghost->getScreenPlayData(
				EarnedFrsState::dataNamespace(), EarnedFrsState::robeEntitlementsKey());
		EXPECT_EQ(EarnedFrsRobeDeliveryCode::BUSY,
				world.objectManager->deliverPendingEarnedFrsRobe(player).code);
		EXPECT_EQ(queuedBytes, queuedTransaction->getCurrentSize());
		EXPECT_EQ(queuedUpdates, queuedTransaction->getUpdateVector()->size());
		EXPECT_EQ(beforeGuard, world.databaseManager->getLastUsedObjectID());
		EXPECT_EQ(beforeQueuedJournal, ghost->getScreenPlayData(
				EarnedFrsState::dataNamespace(), EarnedFrsState::robeEntitlementsKey()));
		ObjectInputStream uncommittedData;
		EXPECT_EQ(DB_NOTFOUND,
				world.sceneTable->getData(unrelatedQueuedID, &uncommittedData));
		world.databaseManager->abortLocalTransaction();
		return;
	}

	inventory->setContainerVolumeLimit(1);
	const uint64 beforeFullHighWater = world.databaseManager->getLastUsedObjectID();
	const int beforeFullObjects =
			world.objectManager->getLocalObjectDirectory()->getSize();
	EXPECT_EQ(EarnedFrsRobeDeliveryCode::INVENTORY_FULL,
			world.objectManager->deliverPendingEarnedFrsRobe(player).code);
	EXPECT_EQ(beforeFullHighWater, world.databaseManager->getLastUsedObjectID());
	EXPECT_EQ(beforeFullObjects,
			world.objectManager->getLocalObjectDirectory()->getSize());
	const auto stillPending = readEntitlements(ghost);
	ASSERT_EQ(1u, stillPending.size());
	EXPECT_EQ(EarnedFrsState::RobeEntitlementState::ENTITLED,
			stillPending[0].state);
	EXPECT_EQ(0u, stillPending[0].itemID);
	EXPECT_EQ(0u, stillPending[0].parentID);
	inventory->setContainerVolumeLimit(2);

	const auto delivered = world.objectManager->deliverPendingEarnedFrsRobe(player);
	ASSERT_EQ(EarnedFrsRobeDeliveryCode::DELIVERED, delivered.code);
	ASSERT_NE(0u, delivered.itemID);
	EXPECT_EQ(rewardNonce, delivered.rewardNonce);
	EXPECT_EQ(0, delivered.rewardRank);
	ASSERT_TRUE(inventory->hasObjectInContainer(delivered.itemID));
	ManagedReference<RobeObject*> robe = inventory->getContainerObject(
			delivered.itemID).castTo<RobeObject*>();
	ASSERT_NE(nullptr, robe);
	EXPECT_EQ(playerID, robe->getFrsDeliveryPlayerID());
	EXPECT_EQ(rewardNonce, robe->getFrsDeliveryNonce());
	EXPECT_EQ(playerID + 1000, foreignRobe->getFrsDeliveryPlayerID());
	EXPECT_EQ(rewardNonce, foreignRobe->getFrsDeliveryNonce());
	EXPECT_EQ(inventoryID, robe->getParent().get()->getObjectID());
	const auto journal = readEntitlements(ghost);
	ASSERT_EQ(1u, journal.size());
	EXPECT_EQ(EarnedFrsState::RobeEntitlementState::DELIVERED, journal[0].state);
	EXPECT_EQ(delivered.itemID, journal[0].itemID);
	EXPECT_EQ(inventoryID, journal[0].parentID);
	EXPECT_GE(world.databaseManager->getLastUsedObjectID(),
			delivered.itemID & 0x0000FFFFFFFFFFFFULL);
	EXPECT_TRUE(queueEmpty(world.databaseManager));

	std::cout << "BOSSMAN_ROBE_DELIVERY_IDS=" << playerID << "," << ghostID
			<< "," << inventoryID << "," << delivered.itemID << std::endl;
}

TEST(EarnedFrsRobeDeliveryTest, ReopenGeneratedRecordsAndReplayIsNoOp) {
	if (std::getenv("BOSSMAN_ROBE_DELIVERY_PHASE") == nullptr ||
			String(std::getenv("BOSSMAN_ROBE_DELIVERY_PHASE")) != "reopen")
		GTEST_SKIP() << "requires isolated reopen phase";
	DeliveryFixture& world = fixture();
	ASSERT_TRUE(world.initialized);
	ConfigManager::instance()->setString(EarnedFrsState::configKey(), "EARNED_RANKS");
	const uint64 playerID = envID("BOSSMAN_ROBE_PLAYER_ID");
	const uint64 ghostID = envID("BOSSMAN_ROBE_GHOST_ID");
	const uint64 inventoryID = envID("BOSSMAN_ROBE_INVENTORY_ID");
	const uint64 robeID = envID("BOSSMAN_ROBE_ITEM_ID");
	ASSERT_NE(0u, playerID);
	ASSERT_NE(0u, ghostID);
	ASSERT_NE(0u, inventoryID);
	ASSERT_NE(0u, robeID);

	const uint16 sceneTableID = world.databaseManager->getDatabaseID("sceneobjects");
	ASSERT_NE(0, sceneTableID);
	EXPECT_EQ(sceneTableID, static_cast<uint16>(ghostID >> 48));
	EXPECT_EQ(sceneTableID, static_cast<uint16>(inventoryID >> 48));
	EXPECT_EQ(sceneTableID, static_cast<uint16>(robeID >> 48));

	ObjectInputStream ghostRecord;
	ObjectInputStream inventoryRecord;
	ObjectInputStream robeRecord;
	ASSERT_TRUE(readRecord(world.sceneTable, ghostID, ghostRecord));
	ASSERT_TRUE(readRecord(world.sceneTable, inventoryID, inventoryRecord));

	VectorMap<String, String> screenPlayData;
	ASSERT_TRUE(readNamedField(ghostRecord,
			String("PlayerObject.screenPlayData").hashCode(),
			[&](ObjectInputStream& field) {
				return screenPlayData.parseFromBinaryStream(&field);
			}));
	const String journalStorageKey = String(EarnedFrsState::dataNamespace()) + "_" +
			EarnedFrsState::robeEntitlementsKey();
	ASSERT_TRUE(screenPlayData.contains(journalStorageKey));
	std::vector<EarnedFrsState::RobeEntitlement> journal;
	ASSERT_TRUE(EarnedFrsState::decodeRobeEntitlements(
			screenPlayData.get(journalStorageKey).toCharArray(), journal));
	ASSERT_EQ(1u, journal.size());
	ASSERT_EQ(EarnedFrsState::RobeEntitlementState::DELIVERED, journal[0].state);
	EXPECT_EQ(robeID, journal[0].itemID);
	EXPECT_EQ(inventoryID, journal[0].parentID);

	VectorMap<uint64, uint64> containedObjectIDs;
	ASSERT_TRUE(readNamedField(inventoryRecord,
			String("SceneObject.containerObjects").hashCode(),
			[&](ObjectInputStream& field) {
				return containedObjectIDs.parseFromBinaryStream(&field);
			}));
	ASSERT_TRUE(containedObjectIDs.contains(robeID));
	EXPECT_EQ(robeID, containedObjectIDs.get(robeID));
	ASSERT_TRUE(readRecord(world.sceneTable, robeID, robeRecord));

	uint64 persistedPlayerID = 0;
	uint64 persistedNonce = 0;
	uint64 persistedParentID = 0;
	uint32 persistedTemplateCRC = 0;
	ASSERT_TRUE(readNamedField(robeRecord,
			String("QuadTreeEntry.parent").hashCode(),
			[&](ObjectInputStream& field) {
				persistedParentID = field.readLong();
				return true;
			}));
	ASSERT_TRUE(readNamedField(robeRecord,
			String("RobeObject.frsDeliveryPlayerID").hashCode(),
			[&](ObjectInputStream& field) {
				persistedPlayerID = field.readLong();
				return true;
			}));
	ASSERT_TRUE(readNamedField(robeRecord,
			String("RobeObject.frsDeliveryNonce").hashCode(),
			[&](ObjectInputStream& field) {
				persistedNonce = field.readLong();
				return true;
			}));
	ASSERT_TRUE(readNamedField(robeRecord,
			String("SceneObject.serverObjectCRC").hashCode(),
			[&](ObjectInputStream& field) {
				persistedTemplateCRC = field.readInt();
				return true;
			}));
	EXPECT_EQ(journal[0].playerID, persistedPlayerID);
	EXPECT_EQ(journal[0].rewardNonce, persistedNonce);
	EXPECT_EQ(inventoryID, persistedParentID);
	EXPECT_EQ(String(journal[0].objectTemplate.c_str()).hashCode(),
			persistedTemplateCRC);

	Reference<PlayerObject*> ghost = new DeliveryGhost();
	ghost->_setObjectID(ghostID);
	ghost->initializeContainerObjectsMap();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "snapshot",
			screenPlayData.get(String(EarnedFrsState::dataNamespace()) + "_snapshot"));
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(),
			EarnedFrsState::robeEntitlementsKey(), screenPlayData.get(journalStorageKey));
	Reference<CreatureObject*> player = new DeliveryPlayer(ghost, nullptr);
	player->_setObjectID(playerID);
	const uint64 beforeReplay = world.databaseManager->getLastUsedObjectID();
	const auto replay = world.objectManager->deliverPendingEarnedFrsRobe(player);
	EXPECT_EQ(EarnedFrsRobeDeliveryCode::NO_PENDING_ENTITLEMENT, replay.code);
	EXPECT_EQ(beforeReplay, world.databaseManager->getLastUsedObjectID());
	EXPECT_TRUE(queueEmpty(world.databaseManager));
}

TEST(VluSmugglerPaymentPersistence, InspectionAtomicReadback) {
    if (std::getenv("VLU_GCW_PURCHASE_SCRATCH") == nullptr)
        GTEST_SKIP() << "requires isolated disposable database runner";
    Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
    ObjectDatabaseManager::CONVERT_DATABASES = false;
    auto manager = new GcwDeliveryObjectManager();
    ObjectManager::setSingletonInstance(manager);
    auto databases = ObjectDatabaseManager::instance();
    auto sceneID = databases->getDatabaseID("sceneobjects");
    auto creditDB = databases->loadObjectDatabase("credits", true);
    ASSERT_NE(nullptr, creditDB);
    auto scene = dynamic_cast<ObjectDatabase*>(databases->getDatabase(sceneID));
    const uint64 playerID = (uint64(sceneID) << 48) | 0x130010;
    const uint64 ghostID = playerID + 1;
    const uint64 creditID = (uint64(databases->getDatabaseID("credits")) << 48) | 0x130010;
    if (String(std::getenv("VLU_GCW_PURCHASE_PHASE")) == "read") {
        ObjectInputStream ghostData, creditData;
        ASSERT_TRUE(readRecord(scene, ghostID, ghostData));
        ASSERT_TRUE(readRecord(creditDB, creditID, creditData));
        VectorMap<String,String> ledger;
        ASSERT_TRUE(readNamedField(ghostData,String("PlayerObject.screenPlayData").hashCode(),
            [&](ObjectInputStream& field) { return ledger.parseFromBinaryStream(&field); }));
        EXPECT_EQ(String("after"),ledger.get("VluSmuggler_ledger"));
        int bank=-1,cash=-1;
        ASSERT_TRUE(readNamedField(creditData,String("CreditObject.bankCredits").hashCode(),
            [&](ObjectInputStream& field) { TypeInfo<int>::parseFromBinaryStream(&bank,&field); return true; }));
        ASSERT_TRUE(readNamedField(creditData,String("CreditObject.cashCredits").hashCode(),
            [&](ObjectInputStream& field) { TypeInfo<int>::parseFromBinaryStream(&cash,&field); return true; }));
        EXPECT_EQ(0,bank); EXPECT_EQ(50000,cash);
        return;
    }
    Reference<DeliveryGhost*> ghost = new DeliveryGhost(true);
    ghost->_setObjectID(ghostID); ghost->initializeContainerObjectsMap(); ghost->setPersistent(1);
    Reference<DeliveryPlayer*> player = new DeliveryPlayer(ghost,nullptr);
    player->_setObjectID(playerID); player->initializeContainerObjectsMap(); player->setPersistent(1);
    ghost->setParent(player,false);
    Reference<server::zone::objects::creature::credits::CreditObject*> credits = new server::zone::objects::creature::credits::CreditObject();
    credits->_setObjectID(creditID); credits->setPersistent(1); credits->setOwner(player);
    credits->setBankCredits(150000,false); credits->setCashCredits(100000,false);
    player->bindCredits(credits);
    ghost->setScreenPlayData("VluSmuggler","ledger","before");
    ASSERT_TRUE(commitObjects(databases,scene,{ghost}));
    ASSERT_TRUE(commitObjects(databases,creditDB,{credits}));
    ASSERT_TRUE(gcwLua(ghost,nullptr,
        "assert(not payVluSmugglerInspection({},'before','after')); "
        "assert(not payVluSmugglerInspection(actor,'stale','after')); "
        "assert(not payVluSmugglerInspection(actor,'before','before')); "
        "assert(not payVluSmugglerInspection(actor,'before','after','extra'))"));
    manager->setSaverActive(true);
    ASSERT_TRUE(gcwLua(ghost,nullptr,"assert(not payVluSmugglerInspection(actor,'before','after'))"));
    manager->setSaverActive(false);
    ghost->setSerializationFailure(true);
    ASSERT_TRUE(gcwLua(ghost,nullptr,"assert(not payVluSmugglerInspection(actor,'before','after'))"));
    ghost->setSerializationFailure(false);
    EXPECT_EQ(150000,credits->getBankCredits()); EXPECT_EQ(100000,credits->getCashCredits());
    EXPECT_EQ(String("before"),ghost->getScreenPlayData("VluSmuggler","ledger"));
    ASSERT_TRUE(gcwLua(ghost,nullptr,
        "assert(payVluSmugglerInspection(actor,'before','after')); "
        "assert(not payVluSmugglerInspection(actor,'before','after'))"));
    EXPECT_EQ(0,credits->getBankCredits()); EXPECT_EQ(50000,credits->getCashCredits());
    EXPECT_EQ(String("after"),ghost->getScreenPlayData("VluSmuggler","ledger"));
    EXPECT_TRUE(queueEmpty(databases));
}

namespace {
struct BountyServerMissionMember {
    using type=ManagedReference<server::zone::managers::mission::MissionManager*> ZoneServerImplementation::*;
    friend type privateMember(BountyServerMissionMember);
};
template struct PrivateMemberAccess<BountyServerMissionMember,&ZoneServerImplementation::missionManager>;
struct BountyServerObjectMember {
    using type=Reference<ObjectManager*> ZoneServerImplementation::*;
    friend type privateMember(BountyServerObjectMember);
};
template struct PrivateMemberAccess<BountyServerObjectMember,&ZoneServerImplementation::objectManager>;
class BountyTestManagerImplementation : public server::zone::managers::mission::MissionManagerImplementation {
public:
    BountyTestManagerImplementation() : MissionManagerImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* stub,ZoneServer* zone,ZoneProcessServer* process,uint64 target,uint64 hunter) {
        _setStub(stub);server=zone;
        Reference<server::zone::objects::mission::PlayerBounty*> bounty=new server::zone::objects::mission::PlayerBounty(target,100000);
        bounty->addBountyHunter(hunter);playerBountyList.put(target,bounty);
    }
};
class BountyTestManager : public server::zone::managers::mission::MissionManager {
public:
    BountyTestManager(ZoneServer* zone,ZoneProcessServer* process,uint64 target,uint64 hunter) : MissionManager(DummyConstructorParameter::instance()) {
        auto impl=new BountyTestManagerImplementation();_setImplementation(impl);impl->attach(this,zone,process,target,hunter);
    }
};
class BountyTestObjects : public GcwDeliveryObjectManager {
public:
    std::map<uint64,Reference<DistributedObject*>> actors;
    Reference<DistributedObject*> getObject(uint64 id) override {
        auto i=actors.find(id);return i==actors.end() ? GcwDeliveryObjectManager::getObject(id) : i->second;
    }
};
}
TEST(VluBountyPaymentPersistence, SharedCaptureDeathReadback) {
    if (!std::getenv("VLU_GCW_PURCHASE_SCRATCH")) GTEST_SKIP()<<"requires disposable database runner";
    const bool capture=std::getenv("VLU_BOUNTY_CAPTURE")!=nullptr;
    Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads","0");ObjectDatabaseManager::CONVERT_DATABASES=false;
    auto manager=new BountyTestObjects();ObjectManager::setSingletonInstance(manager);
    auto db=ObjectDatabaseManager::instance();const auto sceneID=db->getDatabaseID("sceneobjects");
    auto scene=dynamic_cast<ObjectDatabase*>(db->getDatabase(sceneID));
    auto creditDB=db->loadObjectDatabase("credits",true);ASSERT_NE(nullptr,creditDB);
    const uint64 base=(uint64(sceneID)<<48)|0x140010;
    const uint64 hunterID=base,targetID=base+1,ghostID=base+2,targetGhostID=base+3,missionID=base+4,objectiveID=base+5;
    const uint64 creditID=(uint64(db->getDatabaseID("credits"))<<48)|0x140010;
    if (String(std::getenv("VLU_GCW_PURCHASE_PHASE"))=="read") {
        ObjectInputStream objectiveData,creditData,targetData,ghostData;
        ASSERT_TRUE(readRecord(scene,objectiveID,objectiveData));ASSERT_TRUE(readRecord(creditDB,creditID,creditData));
        ASSERT_TRUE(readRecord(scene,targetID,targetData));ASSERT_TRUE(readRecord(scene,targetGhostID,ghostData));
        bool settled=false;int bank=0;float visibility=-1;
        ASSERT_TRUE(readNamedField(objectiveData,String("BountyMissionObjective.completedMission").hashCode(),
            [&](ObjectInputStream& field){TypeInfo<bool>::parseFromBinaryStream(&settled,&field);return true;}));
        ASSERT_TRUE(readNamedField(creditData,String("CreditObject.bankCredits").hashCode(),
            [&](ObjectInputStream& field){TypeInfo<int>::parseFromBinaryStream(&bank,&field);return true;}));
        ASSERT_TRUE(readNamedField(ghostData,String("PlayerObject.visibility").hashCode(),
            [&](ObjectInputStream& field){TypeInfo<float>::parseFromBinaryStream(&visibility,&field);return true;}));
        VectorMap<String,uint64> states;
        ASSERT_TRUE(readNamedField(targetData,String("CreatureObject.screenPlayStates").hashCode(),
            [&](ObjectInputStream& field){return states.parseFromBinaryStream(&field);}));
        EXPECT_TRUE(settled);EXPECT_EQ(150000,bank);EXPECT_EQ(0,visibility);EXPECT_EQ(0u,states.get("deathBounty"));
        return;
    }
    // Block deferred cleanup during durable readback. The isolated runner uses
    // _Exit; these worker locks intentionally live until process termination.
    auto* workerLocks = Core::getTaskManager()->blockTaskManager();
    ASSERT_NE(nullptr, workerLocks);
    Reference<ZoneServer*> server=new ZoneServer(ConfigManager::instance());
    Reference<ZoneProcessServer*> process=new ZoneProcessServer(server);
    static_cast<ZoneServerImplementation*>(server->_getImplementation())->*privateMember(BountyServerObjectMember{})=manager;
    auto broker=DistributedObjectBroker::instance();broker->setCustomObjectManager(manager);
    broker->*privateMember(BrokerNamingDirectoryMember{})=new NamingDirectoryService();
    Reference<DeliveryGhost*> ghost=new DeliveryGhost(true),targetGhost=new DeliveryGhost(true);
    ghost->_setObjectID(ghostID);targetGhost->_setObjectID(targetGhostID);ghost->setAccountID(101);targetGhost->setAccountID(102);
    ghost->initializeContainerObjectsMap();targetGhost->initializeContainerObjectsMap();ghost->setPersistent(1);targetGhost->setPersistent(1);
    Reference<DeliveryPlayer*> hunter=new DeliveryPlayer(ghost,nullptr),target=new DeliveryPlayer(targetGhost,nullptr);
    hunter->_setObjectID(hunterID);target->_setObjectID(targetID);hunter->setPersistent(1);target->setPersistent(1);
    hunter->initializeContainerObjectsMap();target->initializeContainerObjectsMap();hunter->setZoneProcessServer(process);target->setZoneProcessServer(process);
    ghost->setParent(hunter,false);targetGhost->setParent(target,false);
    target->setTestPosture(capture ? CreaturePosture::INCAPACITATED : CreaturePosture::DEAD);
    target->setScreenPlayState("deathBounty",1);targetGhost->setVisibility(100);
    Reference<server::zone::objects::creature::credits::CreditObject*> credits=new server::zone::objects::creature::credits::CreditObject();
    credits->_setObjectID(creditID);credits->setPersistent(1);credits->setOwner(hunter);credits->setBankCredits(50000,false);hunter->bindCredits(credits);
    Reference<SceneObject*> datapad=new SceneObject();datapad->_setObjectID(base+6);datapad->initializeContainerObjectsMap();
    datapad->loadTemplateData(new GcwDeliveryTemplate("object/intangible/datapad/vlu_fixture.iff",true));
    datapad->createComponents();datapad->setParent(hunter,false);hunter->bindDatapad(datapad);
    Reference<server::zone::objects::mission::MissionObject*> mission=new server::zone::objects::mission::MissionObject();
    mission->initializeContainerObjectsMap();
    mission->loadTemplateData(new GcwDeliveryTemplate("object/intangible/mission/vlu_fixture.iff",false));
    mission->setZoneProcessServer(process);
    mission->_setObjectID(missionID);mission->setGameObjectType(SceneObjectType::MISSIONOBJECT);mission->setPersistent(1);
    mission->setTypeCRC(MissionTypes::BOUNTY,false);mission->setTargetObjectId(targetID);mission->setRewardCredits(100000);
    mission->setParent(datapad,false);datapad->getContainerObjects()->put(missionID,ManagedReference<SceneObject*>(mission.get()));
    Reference<server::zone::objects::mission::BountyMissionObjective*> objective=new server::zone::objects::mission::BountyMissionObjective(mission);
    objective->_setObjectID(objectiveID);objective->setPersistent(1);mission->setMissionObjective(objective);
    Reference<BountyTestManager*> missions=new BountyTestManager(server,process,targetID,hunterID);
    static_cast<ZoneServerImplementation*>(server->_getImplementation())->*privateMember(BountyServerMissionMember{})=missions;
    manager->actors.emplace(hunterID,hunter);manager->actors.emplace(targetID,target);
    manager->actors.emplace(missionID,mission);manager->actors.emplace(objectiveID,objective);
    ASSERT_TRUE(commitObjects(db,scene,{target,targetGhost,mission,objective}));ASSERT_TRUE(commitObjects(db,creditDB,{credits}));
    // Retain every synthetic object through isolated-process exit; cleanup tests
    // exercise production removal explicitly rather than fixture destructors.
    static auto* graph=new std::vector<Reference<ManagedObject*>>();
    for (ManagedObject* object : std::vector<ManagedObject*>{server,process,hunter,target,ghost,targetGhost,datapad,mission,objective,missions,credits}) graph->push_back(object);
    if (std::getenv("VLU_NAVIGATION") || std::getenv("VLU_BOUNTY_CUSTODY")) {
        Reference<Zone*> zone=new Zone(process,"vlu_living_galaxy_fixture");
        zone->createContainerComponent();zone->_setObjectID(base+50);graph->push_back(zone.get());
        if (std::getenv("VLU_NAVIGATION")) {
            Reference<server::zone::objects::creature::ai::AiAgent*> npc=new server::zone::objects::creature::ai::AiAgent();
            npc->_setObjectID(base+51);npc->initializeContainerObjectsMap();npc->setZoneProcessServer(process);npc->setZone(zone);
            npc->initializePosition(0,10,0);graph->push_back(npc.get());
            auto state=luaL_newstate();luaL_openlibs(state);
            Luna<server::zone::objects::creature::ai::LuaAiAgent>::Register(state);
            lua_pushlightuserdata(state,npc.get());lua_setglobal(state,"npc");
            auto call=[&](const char* code){int rc=luaL_dostring(state,code);if(rc)std::cerr<<lua_tostring(state,-1)<<std::endl;return rc==0;};
            ASSERT_TRUE(call("assert(LuaAiAgent(npc):setManualDestination(65,10,0,0))"));
            EXPECT_EQ(1,npc->getPatrolPointSize());EXPECT_EQ(65,npc->getNextPosition().getPositionX());
            ASSERT_TRUE(call("assert(LuaAiAgent(npc):setManualDestination(-65,10,0,0))"));
            EXPECT_EQ(1,npc->getPatrolPointSize());EXPECT_EQ(-65,npc->getNextPosition().getPositionX());
            ASSERT_TRUE(call("assert(LuaAiAgent(npc):setManualDestination(0,10,0,0))"));
            EXPECT_EQ(1,npc->getPatrolPointSize());EXPECT_EQ(0,npc->getNextPosition().getPositionX());
            EXPECT_EQ(0,npc->getWorldPositionX());EXPECT_EQ(0,npc->getCurrentSpeed());
            ASSERT_TRUE(call("assert(not LuaAiAgent(npc):setManualDestination(9000,10,0,0)); assert(not LuaAiAgent(npc):setManualDestination(0/0,10,0,0)); assert(not LuaAiAgent(npc):setManualDestination(600,10,0,0)); assert(not LuaAiAgent(npc):setManualDestination(1,10,0,1))"));
            EXPECT_EQ(1,npc->getPatrolPointSize());lua_close(state);return;
        }
        hunter->setZone(zone);target->setZone(zone);hunter->initializePosition(0,10,0);target->initializePosition(2,10,0);
        ghost->setOnLoadScreen(false);targetGhost->setOnLoadScreen(false);target->setTestPosture(CreaturePosture::INCAPACITATED);
        ghost->addToDuelList(target);targetGhost->addToDuelList(hunter);
        hunter->setPvpStatusBitmask(CreatureFlag::PLAYER);target->setPvpStatusBitmask(CreatureFlag::PLAYER);hunter->setTargetID(targetID,false);
        Reference<TangibleObject*> pickup=new TangibleObject();pickup->_setObjectID(base+52);pickup->initializeContainerObjectsMap();
        pickup->loadTemplateData(new GcwDeliveryTemplate("object/tangible/vlu_pickup_fixture.iff",false));
        pickup->createComponents();pickup->setZoneProcessServer(process);pickup->setZone(zone);pickup->initializePosition(80,10,0);
        pickup->setServerObjectCRC(STRING_HASHCODE("object/tangible/furniture/all/vlu_adventure_interior_console.iff"));
        pickup->setLuaStringData("vlu_custody_pickup",String::valueOf(hunterID));graph->push_back(pickup.get());
        auto action=[&](const char* command,CreatureObject* actor,TangibleObject* place=nullptr) {
            auto state=luaL_newstate();lua_pushstring(state,command);lua_pushlightuserdata(state,actor);
            if(place)lua_pushlightuserdata(state,place);else lua_pushnil(state);
            VluBountyCustody::action(state);String result(lua_tostring(state,-1));lua_close(state);return result;
        };
        EXPECT_EQ(String("ineligible"),([&]{targetGhost->setAccountID(101);return action("capture",hunter,pickup);})());targetGhost->setAccountID(102);
        Core::getTaskManager()->unblockTaskManager(workerLocks);
        ASSERT_EQ(String("captured"),action("capture",hunter,pickup));
        EXPECT_TRUE(VluBountyCustody::restrained(targetID));EXPECT_TRUE(VluBountyCustody::travelLocked(hunterID));
        EXPECT_EQ(String("too_soon"),action("escape",target));
        EXPECT_EQ(String("unavailable"),action("capture",hunter,pickup));
        Thread::sleep(15500);
        ASSERT_TRUE(VluBountyCustody::restrained(targetID));
        EXPECT_EQ(String("escaping"),action("escape",target));
        EXPECT_EQ(String("escaping"),action("escape",target));
        Thread::sleep(9000);
        EXPECT_FALSE(VluBountyCustody::restrained(targetID));EXPECT_FALSE(VluBountyCustody::travelLocked(hunterID));
        EXPECT_EQ(nullptr,pickup->getZoneUnsafe());EXPECT_GT(target->getScreenPlayState("vluCaptureProtectedUntil"),uint64(std::time(nullptr)));
        EXPECT_FALSE(objective->isBountySettled());EXPECT_EQ(50000,credits->getBankCredits());
        // A second, independent capture exercises the actual asynchronous
        // disconnect-release path; clear only this fixture's protection.
        target->setScreenPlayState("vluCaptureProtectedUntil",0);pickup->setZone(zone);
        ASSERT_EQ(String("captured"),action("capture",hunter,pickup));
        { Locker targetLock(target);targetGhost->setOfflineForTest(); }Thread::sleep(1500);
        EXPECT_FALSE(VluBountyCustody::restrained(targetID));EXPECT_FALSE(VluBountyCustody::travelLocked(hunterID));
        EXPECT_EQ(nullptr,pickup->getZoneUnsafe());EXPECT_EQ(50000,credits->getBankCredits());return;
    }

    EXPECT_FALSE(VluBountyPayment::settle(objective,!capture));
    targetGhost->setAccountID(101);EXPECT_FALSE(VluBountyPayment::settle(objective,capture));targetGhost->setAccountID(102);
    manager->setSaverActive(true);EXPECT_FALSE(VluBountyPayment::settle(objective,capture));manager->setSaverActive(false);
    targetGhost->setSerializationFailure(true);EXPECT_FALSE(VluBountyPayment::settle(objective,capture));targetGhost->setSerializationFailure(false);
    EXPECT_FALSE(objective->isBountySettled());EXPECT_EQ(50000,credits->getBankCredits());EXPECT_EQ(100,targetGhost->getVisibility());
    ASSERT_TRUE(VluBountyPayment::settle(objective,capture));
    EXPECT_FALSE(VluBountyPayment::settle(objective,capture));EXPECT_TRUE(objective->isBountySettled());
    EXPECT_EQ(150000,credits->getBankCredits());EXPECT_EQ(0,targetGhost->getVisibility());EXPECT_EQ(0u,target->getScreenPlayState("deathBounty"));
    EXPECT_TRUE(queueEmpty(db));
    if (std::getenv("VLU_BOUNTY_CLEANUP")) {
        mission->createComponents();datapad->setContainerComponent("ContainerComponent");
        EXPECT_TRUE(VluBountyPayment::cleanup(objective));
        EXPECT_NE(datapad.get(),mission->getParent().get());
        EXPECT_FALSE(missions->hasBountyHunterInPlayerBounty(targetID,hunterID));
        EXPECT_TRUE(VluBountyPayment::cleanup(objective));
        EXPECT_EQ(150000,credits->getBankCredits());EXPECT_TRUE(objective->isBountySettled());
    }
    // Worker locks defer post-commit cleanup until this isolated process exits.
    // Retain the graph until _Exit, avoiding unrelated destructor persistence.
    static auto* keep=new std::vector<Reference<ManagedObject*>>();
    for (ManagedObject* object : std::vector<ManagedObject*>{server,process,hunter,target,ghost,targetGhost,datapad,mission,objective,missions,credits}) keep->push_back(object);
}
