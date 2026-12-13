// Reuse the in-memory faction and object lookup fixture from KnightPvpPolicyTest.
#include "server/zone/objects/building/LuaBuildingObject.h"
#include "server/zone/objects/building/components/DestructibleBuildingDataComponent.h"
#include "server/zone/objects/installation/components/MinefieldDataComponent.h"

TEST(VluFieldStores, FreightAndMineDonationThroughBuildingBinding) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST")) GTEST_SKIP() << "requires isolated fixture";
	auto& world = policyWorld();
	auto player = makePolicyPlayer(false, 0x762001, true);
	auto impl = static_cast<PolicyPlayerImplementation*>(player->_getImplementation());
	impl->bindCreditsForStores();
	configureVluTestFaction(player, Factions::FACTIONREBEL, FactionStatus::OVERT);
	Reference<BuildingObject*> hq = new BuildingObject();
	hq->_setObjectID(0x762002);
	deployPolicyObject(hq, "stores");
	hq->setZoneProcessServer(world.processServer);
	hq->setFaction(Factions::FACTIONREBEL);
	auto defenses = new DestructibleBuildingDataComponent();
	*hq->getDataObjectComponent() = defenses;
	defenses->setParent(hq);
	auto item = [&](uint64 id, SceneObject* parent) {
		Reference<TangibleObject*> result = new TangibleObject();
		result->_setObjectID(id);
		deployPolicyObject(result, "cargo");
		result->loadTemplateData(new SharedTangibleObjectTemplate());
		result->setContainerComponent("ContainerComponent");
		result->setContainmentType(-1);
		result->setParent(parent, false);
		return result;
	};
	auto cell = item(0x762003, hq);
	player->setParent(cell, false);
	auto crate = item(0x762004, cell);
	crate->setServerObjectCRC(STRING_HASHCODE("object/tangible/camp/vlu_headquarters_munitions.iff"));
	hq->addChildObject(crate);
	hq->setZone(world.zone);
	auto inventory = item(0x762005, player);
	player->getSlottedObjects()->put("inventory", inventory.get());
	auto pack = item(0x762006, inventory);
	inventory->getContainerObjects()->put(pack->getObjectID(), pack.get());
	pack->setServerObjectCRC(STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_supplies.iff"));
	pack->setUseCount(2, false);
	auto ghost = player->getPlayerObject();
	auto state = luaL_newstate();
	LuaBuildingObject bound(state);
	lua_pushlightuserdata(state, hq.get());
	bound._setObject(state);
	const auto use = [&](const char* command) {
		lua_settop(state, 0);
		lua_pushlightuserdata(state, player.get());
		lua_pushlightuserdata(state, crate.get());
		lua_pushstring(state, command);
		bound.useHeadquartersStores(state);
	};
	auto destination = String::valueOf(hq->getObjectID());
	hq->setSurplusMaintenance(37);
	hq->setZone(nullptr);
	hq->setFaction(Factions::FACTIONIMPERIAL);
	hq->setZone(world.zone);
	use("contract");
	EXPECT_TRUE(ghost->getScreenPlayData("FieldFreight","destination").isEmpty());
	hq->setZone(nullptr);
	hq->setFaction(Factions::FACTIONREBEL);
	hq->setZone(world.zone);
	use("contract");
	ASSERT_EQ(destination, ghost->getScreenPlayData("FieldFreight","destination"));
	use("deliver");
	EXPECT_EQ(37, hq->getSurplusMaintenance());
	EXPECT_EQ(2, pack->getUseCount());
	pack->setLuaStringData("freightSeal", destination + ":" + String::valueOf(player->getObjectID()));
	use("deliver");
	EXPECT_EQ(2, pack->getUseCount()); // A seal from a previous contract is insufficient.
	ghost->setScreenPlayData("FieldFreight", "sealedPack", String::valueOf(pack->getObjectID()));
	use("deliver"); use("deliver");
	EXPECT_EQ(62, hq->getSurplusMaintenance());
	EXPECT_EQ(500, player->getBankCredits());
	EXPECT_EQ(1, pack->getUseCount());
	EXPECT_TRUE(ghost->getScreenPlayData("FieldFreight","destination").isEmpty());

	auto mine = item(0x762007, inventory);
	mine->setGameObjectType(SceneObjectType::MINE);
	inventory->getContainerObjects()->put(mine->getObjectID(), mine.get());
	use("mine");
	EXPECT_EQ(inventory->getObjectID(),mine->getParentID());
	auto field = makePolicyDefense(0x762008, hq->getObjectID(), new MinefieldDataComponent());
	field->setContainerComponent("MinefieldContainerComponent");
	field->setContainerVolumeLimit(0);
	field->setFaction(Factions::FACTIONREBEL);
	defenses->addMinefield(0, field->getObjectID());
	use("mine");
	EXPECT_EQ(inventory->getObjectID(), mine->getParentID());
	field->setContainerVolumeLimit(20);
	use("mine");
	EXPECT_EQ(field->getObjectID(),mine->getParentID());
	EXPECT_EQ(1, field->getContainerObjectsSize());
	use("mine");
	EXPECT_EQ(1, field->getContainerObjectsSize());
	lua_close(state);
}
