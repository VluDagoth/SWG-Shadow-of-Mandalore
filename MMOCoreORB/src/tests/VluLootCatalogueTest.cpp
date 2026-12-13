#include "gtest/gtest.h"
#include "conf/ConfigManager.h"
#include "templates/LootItemTemplate.h"
#include "templates/intangible/DraftSchematicObjectTemplate.h"
#include "templates/manager/TemplateManager.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"
#include <cmath>
#include <limits>
#include <cstdlib>
#include <fstream>
#include "engine/db/DatabaseManager.h"
#include "engine/db/ObjectDatabase.h"
#include "engine/db/ObjectDatabaseManager.h"
#include "server/zone/objects/player/VluLootVoucherPolicy.h"
#include "server/zone/objects/player/FactionPointBalance.h"
#include "server/zone/objects/player/VluLootCratePolicy.h"
#include "server/zone/objects/player/VluLootResourcePolicy.h"
#include <set>
#include "templates/building/SharedBuildingObjectTemplate.h"
#include "templates/tangible/StructureDeedTemplate.h"
#include "templates/tangible/LootSchematicTemplate.h"
#include "templates/appearance/PortalLayout.h"
#include "templates/appearance/FloorMesh.h"
#include "server/zone/managers/loot/VluLootCrystalPolicy.h"
#include "templates/tangible/VehicleDeedTemplate.h"
#include "templates/creature/VehicleObjectTemplate.h"
#include "server/zone/objects/tangible/component/Component.h"
#include "server/zone/managers/crafting/schematicmap/VluLootRecipePolicy.h"

TEST(VluLootRecipePolicy, RefreshOnlyExactOwnedClientNamespace) {
    EXPECT_TRUE(VluLootRecipePolicy::ownsClient("object/draft_schematic/vlu_loot/shared_recipe_0123456789abcdef.iff"));
    for (const char* path : {"", "object/draft_schematic/vlu_loot/shared_recipe_0123456789abcdef.iff.bak",
            "object/draft_schematic/vlu_loot/shared_recipe_0123456789abcdeg.iff",
            "object/draft_schematic/vlu_loot/shared_recipe_0123456789abcde.iff",
            "object/draft_schematic/vlu_loot/shared_recipe_0123456789abcde/.iff",
            "object/draft_schematic/vehicle/shared_landspeeder_av21.iff"}) {
        EXPECT_FALSE(VluLootRecipePolicy::ownsClient(path));
    }
}

TEST(VluLootCrystalPolicy, ExactNamedGradesOnly) {
    for (int level : {-1, 0, 39, 140, 219, 220, 300, 329, 330, 350, 600}) {
        const int premium = VluLootCrystalPolicy::levelFor("krayt_dragon_pearl_premium", level);
        EXPECT_GE(premium, 220);
        EXPECT_LT(premium, 330);
        const int flawless = VluLootCrystalPolicy::levelFor("krayt_dragon_pearl_flawless", level);
        EXPECT_GE(flawless, 330);
        EXPECT_GE(flawless, level);
        EXPECT_EQ(level, VluLootCrystalPolicy::levelFor("krayt_dragon_pearl", level));
        EXPECT_EQ(level, VluLootCrystalPolicy::levelFor("mythosaur_pearl", level));
        EXPECT_EQ(level, VluLootCrystalPolicy::levelFor("force_crystal", level));
        EXPECT_EQ(level, VluLootCrystalPolicy::levelFor("meatlump_crystal", level));
        EXPECT_EQ(level, VluLootCrystalPolicy::levelFor("krayt_dragon_pearl_flawless_extra", level));
    }
}

TEST(VluLootCratePolicy, NestedRewardsRemainUnopenedSingleUseItems) {
    for (const char* path : {"object/tangible/item/loot_crates/base_crate.iff",
            "object/tangible/item/loot_crates/base_crate_01.iff",
            "object/tangible/item/loot_crates/base_crate_02.iff",
            "object/tangible/item/loot_crates/base_crate_03.iff",
            "object/tangible/item/rare_loot_chest_1.iff",
            "object/tangible/item/rare_loot_chest_2.iff",
            "object/tangible/item/rare_loot_chest_3.iff",
            "object/tangible/loot/lewt_chests/lewt_chest_common.iff",
            "object/tangible/loot/lewt_chests/lewt_chest_rare.iff",
            "object/tangible/loot/lewt_chests/lewt_chest_event.iff"}) {
        EXPECT_TRUE(VluLootCratePolicy::safeRewardUseCount(path, 1));
        for (int count : {-1, 0, 2, 100})
            EXPECT_FALSE(VluLootCratePolicy::safeRewardUseCount(path, count));
    }
    EXPECT_TRUE(VluLootCratePolicy::safeRewardUseCount("object/tangible/loot/vlu_artifact_1.iff", 0));
}

TEST(VluLootCatalogue, NativeHouseRecipeAndOriginalPortal) {
    ConfigManager::instance()->loadConfigData();
    auto manager = TemplateManager::instance();
    manager->loadLuaTemplates();
    auto building = dynamic_cast<SharedBuildingObjectTemplate*>(manager->getTemplate(
        String("object/building/player/atat_house.iff").hashCode()));
    ASSERT_NE(nullptr, building);
    EXPECT_EQ(String("AT-AT House"), building->getCustomName());
    ASSERT_NE(nullptr, building->getStructureFootprint());
    EXPECT_EQ(2, building->getLotSize());
    EXPECT_EQ(10, building->getBaseMaintenanceRate());
    EXPECT_TRUE(building->isAllowedZone("tatooine"));
    EXPECT_FALSE(building->isAllowedZone("hoth"));
    EXPECT_FALSE(building->isAllowedZone("mandalore"));
    ASSERT_EQ(1, building->getChildObjectsSize());
    EXPECT_EQ(2, building->getChildObject(0)->getCellId());
    auto portal = building->getPortalLayout();
    ASSERT_NE(nullptr, portal);
    ASSERT_GT(portal->getFloorMeshNumber(), 2);
    EXPECT_NE(nullptr, portal->getFloorMesh(2));
    auto deed = dynamic_cast<StructureDeedTemplate*>(manager->getTemplate(
        String("object/tangible/deed/player_house_deed/atat_house_deed.iff").hashCode()));
    ASSERT_NE(nullptr, deed);
    EXPECT_EQ(String("AT-AT House Deed"), deed->getCustomName());
    EXPECT_EQ(String("object/building/player/atat_house.iff"), deed->getGeneratedObjectTemplate());
    EXPECT_EQ(String("PlaceStructureComponent"), deed->getStructurePlacementComponent());
    auto draft = dynamic_cast<DraftSchematicObjectTemplate*>(manager->getTemplate(
        String("object/draft_schematic/structure/atat_house_schem.iff").hashCode()));
    ASSERT_NE(nullptr, draft);
    EXPECT_EQ(String("object/tangible/deed/player_house_deed/atat_house_deed.iff").hashCode(), draft->getTanoCRC());
    EXPECT_GT(draft->getDraftSlots()->size(), 0);
    auto schematic = dynamic_cast<LootSchematicTemplate*>(manager->getTemplate(
        String("object/tangible/loot/loot_schematic/atat_house_loot_schem.iff").hashCode()));
    ASSERT_NE(nullptr, schematic);
    EXPECT_EQ(String("AT-AT House Schematic"), schematic->getCustomName());
    EXPECT_EQ(String("object/draft_schematic/structure/atat_house_schem.iff"), schematic->getTargetDraftSchematic());
    EXPECT_EQ(String("crafting_architect_master"), schematic->getRequiredSkill());
    EXPECT_EQ(1, schematic->getTargetUseCount());
}

TEST(VluLootCatalogue, NativeRecoveredHouseChainsAndFootprints) {
    ConfigManager::instance()->loadConfigData();
    auto manager = TemplateManager::instance();
    manager->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("house_test_rows.lua"));
    auto rows = lua.getGlobalObject("houseTestRows");
    ASSERT_TRUE(rows.isValidTable());
    ASSERT_GT(rows.getTableSize(), 0);
    ASSERT_LE(rows.getTableSize(), 32);
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String path = row.getStringField("building");
        SCOPED_TRACE(path.toCharArray());
        auto building = dynamic_cast<SharedBuildingObjectTemplate*>(manager->getTemplate(path.hashCode()));
        ASSERT_NE(nullptr, building);
        ASSERT_NE(nullptr, building->getStructureFootprint());
        EXPECT_EQ(row.getIntField("lots"), building->getLotSize());
        EXPECT_EQ(row.getIntField("maintenance"), building->getBaseMaintenanceRate());
        String allowedZone = row.getStringField("allowedZone");
        if (allowedZone.isEmpty()) allowedZone = "tatooine";
        EXPECT_TRUE(building->isAllowedZone(allowedZone));
        EXPECT_FALSE(building->isAllowedZone("hoth"));
        EXPECT_FALSE(building->isAllowedZone("mandalore"));
        auto portal = building->getPortalLayout();
        ASSERT_NE(nullptr, portal);
        int terminals = 0;
        for (int j = 0; j < building->getChildObjectsSize(); ++j) {
            auto child = building->getChildObject(j);
            if (child->getCellId() <= 0) continue;
            ++terminals;
            ASSERT_GT(portal->getFloorMeshNumber(), child->getCellId());
            EXPECT_NE(nullptr, portal->getFloorMesh(child->getCellId()));
            if (row.getBooleanField("validateTerminalFloor")) {
                auto floor = portal->getFloorMesh(child->getCellId());
                ASSERT_NE(nullptr, floor);
                const auto& position = child->getPosition();
                // Mesh coordinates are X/up/depth; game positions are X/depth/up.
                Ray ray(Vector3(position.getX(), position.getZ() + 5, position.getY()), Vector3(0, -1, 0));
                bool supported = false;
                for (int k = 0; k < floor->getTriangleCount(); ++k) {
                    float distance = 0;
                    if (floor->getTriangle(k)->intersects(ray, 10, distance) && std::abs(distance - 5) < 2)
                        supported = true;
                }
                EXPECT_TRUE(supported) << "Structure terminal must lie over its declared interior floor";
            }
        }
        EXPECT_GT(terminals, 0);
        const String deedPath = row.getStringField("deed");
        auto deed = dynamic_cast<StructureDeedTemplate*>(manager->getTemplate(deedPath.hashCode()));
        ASSERT_NE(nullptr, deed);
        EXPECT_EQ(path, deed->getGeneratedObjectTemplate());
        EXPECT_EQ(String("PlaceStructureComponent"), deed->getStructurePlacementComponent());
        const String draftPath = row.getStringField("draft");
        auto draft = dynamic_cast<DraftSchematicObjectTemplate*>(manager->getTemplate(draftPath.hashCode()));
        ASSERT_NE(nullptr, draft);
        EXPECT_EQ(deedPath.hashCode(), draft->getTanoCRC());
        EXPECT_GT(draft->getDraftSlots()->size(), 0);
        auto schematic = dynamic_cast<LootSchematicTemplate*>(manager->getTemplate(row.getStringField("schematic").hashCode()));
        ASSERT_NE(nullptr, schematic);
        EXPECT_EQ(draftPath, schematic->getTargetDraftSchematic());
        EXPECT_EQ(String("crafting_architect_master"), schematic->getRequiredSkill());
        EXPECT_EQ(1, schematic->getTargetUseCount());
        row.pop();
    }
    rows.pop();
}

TEST(VluLootCatalogue, NativeRecoveredApparelSlotsAndLabels) {
    ConfigManager::instance()->loadConfigData();
    auto manager = TemplateManager::instance();
    manager->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("apparel_test_rows.lua"));
    auto rows = lua.getGlobalObject("apparelTestRows");
    ASSERT_TRUE(rows.isValidTable());
    ASSERT_GT(rows.getTableSize(), 0);
    ASSERT_LE(rows.getTableSize(), 128);
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String id = row.getStringField("id");
        const String path = row.getStringField("template");
        const String label = row.getStringField("label");
        SCOPED_TRACE(id.toCharArray());
        auto data = manager->getTemplate(row.getStringField("template").hashCode());
        ASSERT_NE(nullptr, data);
        ASSERT_NE(nullptr, dynamic_cast<SharedTangibleObjectTemplate*>(data));
        EXPECT_EQ(row.getStringField("label"), data->getCustomName());
        EXPECT_GT(data->getArrangementDescriptors().size(), 0);
        const int type = data->getGameObjectType();
        if (row.getBooleanField("container")) {
            EXPECT_EQ(static_cast<int>(SceneObjectType::WEARABLECONTAINER), type);
            EXPECT_EQ(500, data->getContainerVolumeLimit());
        } else {
            EXPECT_TRUE(type == SceneObjectType::JACKET || type == SceneObjectType::DRESS ||
                        type == SceneObjectType::BODYSUIT || type == SceneObjectType::EYEWEAR);
        }
        auto fields = row.getObjectField("loot");
        const int stackTop = lua_gettop(fields.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&fields);
        lua_settop(fields.getLuaState(), stackTop);
        EXPECT_EQ(label, loot.getCustomObjectName());
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        fields.pop();
        row.pop();
    }
    rows.pop();
}

TEST(VluLootCatalogue, NativeRecoveredVehicleChains) {
    ConfigManager::instance()->loadConfigData();
    auto manager = TemplateManager::instance();
    manager->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("vehicle_test_rows.lua"));
    auto rows = lua.getGlobalObject("vehicleTestRows");
    ASSERT_TRUE(rows.isValidTable());
    ASSERT_GT(rows.getTableSize(), 0);
    ASSERT_LE(rows.getTableSize(), 32);
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String id = row.getStringField("id");
        const String label = row.getStringField("label");
        SCOPED_TRACE(id.toCharArray());
        const String path = row.getStringField("template");
        auto deed = dynamic_cast<VehicleDeedTemplate*>(manager->getTemplate(path.hashCode()));
        ASSERT_NE(nullptr, deed);
        EXPECT_EQ(row.getStringField("label"), deed->getCustomName());
        EXPECT_EQ(row.getStringField("vehicle"), deed->getGeneratedObjectTemplate());
        EXPECT_EQ(row.getStringField("control"), deed->getControlDeviceObjectTemplate());
        auto control = manager->getTemplate(deed->getControlDeviceObjectTemplate().hashCode());
        ASSERT_NE(nullptr, control);
        EXPECT_EQ(static_cast<int>(SceneObjectType::VEHICLECONTROLDEVICE), control->getGameObjectType());
        auto vehicle = dynamic_cast<VehicleObjectTemplate*>(manager->getTemplate(deed->getGeneratedObjectTemplate().hashCode()));
        ASSERT_NE(nullptr, vehicle);
        EXPECT_TRUE(vehicle->isVehicleObjectTemplate());
        EXPECT_TRUE(vehicle->getGameObjectType() == SceneObjectType::VEHICLE || vehicle->getGameObjectType() == SceneObjectType::HOVERVEHICLE);
        EXPECT_EQ(row.getIntField("decayRate"), vehicle->getDecayRate());
        EXPECT_EQ(row.getIntField("decayCycle"), vehicle->getDecayCycle());
        auto fields = row.getObjectField("loot");
        const int stackTop = lua_gettop(fields.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&fields);
        lua_settop(fields.getLuaState(), stackTop);
        EXPECT_EQ(label, loot.getCustomObjectName());
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        fields.pop();
        row.pop();
    }
    rows.pop();
}

TEST(VluLootResourcePolicy, ExactTemplateAndTwelveBoundedStacks) {
    EXPECT_TRUE(VluLootResourcePolicy::accepts("object/tangible/item/loot_crates/base_crate_01.iff"));
    EXPECT_FALSE(VluLootResourcePolicy::accepts("object/tangible/item/loot_crates/shared_base_crate_01.iff"));
    EXPECT_FALSE(VluLootResourcePolicy::accepts("object/tangible/item/loot_crates/base_crate_01.iff.extra"));
    EXPECT_FALSE(VluLootResourcePolicy::accepts("iron_smelted"));
    EXPECT_EQ(1000, VluLootResourcePolicy::units);
    const auto& types = VluLootResourcePolicy::types();
    EXPECT_EQ(12U, types.size());
    std::set<std::string> unique(types.begin(), types.end());
    EXPECT_EQ(types.size(), unique.size());
    EXPECT_EQ(1U, unique.count("gas_inert_mixed"));
    EXPECT_EQ(1U, unique.count("ground_bones"));
}

TEST(VluLootCratePolicy, ExactPlansAndBoundedRewardCounts) {
    const std::vector<std::pair<std::string, size_t>> cases = {
        {"object/tangible/item/rare_loot_chest_1.iff",5},
        {"object/tangible/item/rare_loot_chest_2.iff",6},
        {"object/tangible/item/rare_loot_chest_3.iff",10},
        {"object/tangible/loot/lewt_chests/lewt_chest_common.iff",5},
        {"object/tangible/loot/lewt_chests/lewt_chest_rare.iff",5},
        {"object/tangible/loot/lewt_chests/lewt_chest_event.iff",9},
        {"object/tangible/item/loot_crates/base_crate.iff",1},
        {"object/tangible/item/loot_crates/base_crate_02.iff",13},
        {"object/tangible/item/loot_crates/base_crate_03.iff",4},
    };
    for (const auto& value : cases) {
        const auto plan = VluLootCratePolicy::rewards(value.first);
        EXPECT_EQ(value.second, plan.size());
        EXPECT_LE(plan.size(), VluLootCratePolicy::maximumRewards);
        for (const auto& reward : plan) {
            EXPECT_NE('\0', reward.group[0]);
            EXPECT_GE(reward.level,250); EXPECT_LE(reward.level,550);
        }
        EXPECT_TRUE(VluLootCratePolicy::rewards(value.first + ".extra").empty());
    }
    EXPECT_TRUE(VluLootCratePolicy::rewards("").empty());
    EXPECT_TRUE(VluLootCratePolicy::rewards("rarelootsystem").empty());
    const auto rare = VluLootCratePolicy::rewards(cases[0].first);
    EXPECT_STREQ("armor_attachments", rare[3].group);
    EXPECT_STREQ("clothing_attachments", rare[4].group);
    const auto world = VluLootCratePolicy::rewards("object/tangible/item/loot_crates/base_crate_02.iff");
    ASSERT_EQ(13U, world.size());
    EXPECT_STREQ("clothing_attachments", world[6].group);
    for (const auto& reward : world) EXPECT_EQ(300, reward.level);
}

TEST(VluFactionPointBalance, ExistingRecordsAndExactRollback) {
    Reference<PlayerObject*> ghost = new PlayerObject();
    ghost->initializeContainerObjectsMap();
    auto points = ghost->getFactionStandingList();
    points->setImperialPoints(16777217);
    FactionPointBalance::add(ghost, "imperial", 1);
    EXPECT_EQ(String("16777218"), FactionPointBalance::text(ghost, "imperial"));
    points->put("black_sun", -4999.75f);
    FactionPointBalance::add(ghost, "black_sun", -1);
    EXPECT_EQ(String("-5000"), FactionPointBalance::text(ghost, "black_sun"));
    ASSERT_TRUE(FactionPointBalance::setWhole(ghost, "imperial", "10000000000000000000000000000000000000001"));
    auto previous = FactionPointBalance::snapshot(ghost, "imperial");
    ObjectOutputStream before, after;
    ghost->writeObject(&before);
    FactionPointBalance::add(ghost, "imperial", -20000);
    EXPECT_EQ(String("9999999999999999999999999999999999980001"), FactionPointBalance::text(ghost, "imperial"));
    FactionPointBalance::restore(ghost, "imperial", previous);
    ghost->writeObject(&after);
    ASSERT_EQ(before.size(), after.size());
    EXPECT_EQ(0, memcmp(before.getBuffer(), after.getBuffer(), before.size()));
    EXPECT_FALSE(FactionPointBalance::setWhole(ghost, "imperial", "12x3"));
    ASSERT_TRUE(FactionPointBalance::setWhole(ghost, "imperial", "-9000"));
    EXPECT_EQ(String("-5000"), FactionPointBalance::text(ghost, "imperial"));
    EXPECT_TRUE(ghost->getScreenPlayData("VluFactionStanding", "imperial").isEmpty());
}

TEST(VluLootVoucherPolicy, ExactServerTemplateAllowlist) {
    EXPECT_STREQ("imperial", VluLootVoucherPolicy::faction("object/tangible/collection/reward/col_imperial_gcw_reward.iff"));
    EXPECT_STREQ("rebel", VluLootVoucherPolicy::faction("object/tangible/collection/reward/col_rebel_gcw_reward.iff"));
    EXPECT_EQ(nullptr, VluLootVoucherPolicy::faction("object/tangible/collection/reward/shared_col_imperial_gcw_reward.iff"));
    EXPECT_EQ(nullptr, VluLootVoucherPolicy::faction("object/tangible/collection/reward/col_imperial_gcw_reward.iff.extra"));
    EXPECT_EQ(nullptr, VluLootVoucherPolicy::faction("imperial"));
    EXPECT_EQ(nullptr, VluLootVoucherPolicy::faction(""));
}

TEST(VluLootVoucherPolicy, FullAwardAndSpentState) {
    EXPECT_TRUE(VluLootVoucherPolicy::canRedeem(1));
    EXPECT_FALSE(VluLootVoucherPolicy::canRedeem(0));
    EXPECT_FALSE(VluLootVoucherPolicy::canRedeem(2));
}

namespace {
constexpr uint16 voucherTableID = 0x4c56;
constexpr uint64 voucherBalanceID = (uint64(voucherTableID) << 48) | 1;
constexpr uint64 voucherSpentID = (uint64(voucherTableID) << 48) | 2;
bool isolatedVoucherDatabaseEnabled() {
    const char* enabled = std::getenv("VLU_LOOT_DB_FIXTURE");
    if (enabled == nullptr || std::string(enabled) != "1") return false;
    std::ifstream marker("vlu_loot_isolated_fixture.marker");
    std::string value; std::getline(marker, value);
    return value == "Vlu private loot persistence fixture; not a game database";
}
int readVoucherRecord(engine::db::ObjectDatabase* table, uint64 id) {
    ObjectInputStream data;
    if (table->getData(id, &data) != 0 || data.size() != 4) return -1;
    return data.readInt();
}
}

// These exercise the actual DB transaction primitive in a private fixture,
// including process-reload persistence. They do not create a player/world.
TEST(VluLootVoucherPersistence, WriteAbortAndCommit) {
    if (!isolatedVoucherDatabaseEnabled()) GTEST_SKIP();
    auto manager = engine::db::ObjectDatabaseManager::instance();
    engine::db::DatabaseManager::CONVERT_DATABASES = false;
    manager->loadDatabases(false);
    auto table = manager->loadObjectDatabase("vlu_loot_vouchers", true, voucherTableID, false);
    ASSERT_NE(nullptr, table);
    manager->commitLocalTransaction();
    ObjectOutputStream oldBalance, oldUses, newBalance, newUses;
    oldBalance.writeInt(100000); oldUses.writeInt(1);
    newBalance.writeInt(101000); newUses.writeInt(0);
    auto baseline = manager->startTransaction();
    ASSERT_NE(nullptr, baseline);
    ASSERT_EQ(0, table->tryPutData(voucherBalanceID, &oldBalance, baseline));
    ASSERT_EQ(0, table->tryPutData(voucherSpentID, &oldUses, baseline));
    ASSERT_EQ(0, manager->commitTransaction(baseline));
    auto aborted = manager->startTransaction();
    ASSERT_EQ(0, table->tryPutData(voucherBalanceID, &newBalance, aborted));
    ASSERT_EQ(0, aborted->abort());
    EXPECT_EQ(100000, readVoucherRecord(table, voucherBalanceID));
    EXPECT_EQ(1, readVoucherRecord(table, voucherSpentID));
    auto completed = manager->startTransaction();
    ASSERT_EQ(0, table->tryPutData(voucherBalanceID, &newBalance, completed));
    ASSERT_EQ(0, table->tryPutData(voucherSpentID, &newUses, completed));
    ASSERT_EQ(0, manager->commitTransaction(completed));
    EXPECT_EQ(101000, readVoucherRecord(table, voucherBalanceID));
    EXPECT_EQ(0, readVoucherRecord(table, voucherSpentID));
    EXPECT_FALSE(VluLootVoucherPolicy::canRedeem(readVoucherRecord(table,voucherSpentID)));
}

TEST(VluLootVoucherPersistence, ReloadRejectsReplay) {
    if (!isolatedVoucherDatabaseEnabled()) GTEST_SKIP();
    auto manager = engine::db::ObjectDatabaseManager::instance();
    engine::db::DatabaseManager::CONVERT_DATABASES = false;
    manager->loadDatabases(false);
    auto table = dynamic_cast<engine::db::ObjectDatabase*>(manager->getDatabase(voucherTableID));
    ASSERT_NE(nullptr, table);
    EXPECT_EQ(101000, readVoucherRecord(table,voucherBalanceID));
    EXPECT_EQ(0, readVoucherRecord(table,voucherSpentID));
    EXPECT_FALSE(VluLootVoucherPolicy::canRedeem(readVoucherRecord(table,voucherSpentID)));
}

// Synthetic records model twelve resource rows, twelve stacks, inventory and
// spent marker. This tests DB atomicity at every write boundary, not a live player.
TEST(VluLootMaterialPersistence, EveryWriteBoundaryAbortsWithoutPartialGrant) {
    if (!isolatedVoucherDatabaseEnabled()) GTEST_SKIP();
    constexpr uint16 tableID = 0x4c57;
    const uint64 firstID = (uint64(tableID) << 48) | 1;
    auto manager = engine::db::ObjectDatabaseManager::instance();
    engine::db::DatabaseManager::CONVERT_DATABASES = false;
    manager->loadDatabases(false);
    auto table = manager->loadObjectDatabase("vlu_loot_material_batch", true, tableID, false);
    ASSERT_NE(nullptr, table);
    manager->commitLocalTransaction();
    auto baseline = manager->startTransaction();
    ASSERT_NE(nullptr, baseline);
    for (int i = 0; i < 26; ++i) {
        ObjectOutputStream value; value.writeInt(i == 25 ? 1 : 0);
        ASSERT_EQ(0, table->tryPutData(firstID+i, &value, baseline));
    }
    ASSERT_EQ(0, manager->commitTransaction(baseline));
    for (int boundary = 0; boundary <= 26; ++boundary) {
        auto interrupted = manager->startTransaction();
        ASSERT_NE(nullptr, interrupted);
        for (int i = 0; i < boundary; ++i) {
            ObjectOutputStream value;
            value.writeInt(i < 12 ? 200 : i < 24 ? 1000 : i == 24 ? 12 : 0);
            ASSERT_EQ(0, table->tryPutData(firstID+i, &value, interrupted));
        }
        ASSERT_EQ(0, interrupted->abort());
        for (int i = 0; i < 26; ++i)
            EXPECT_EQ(i == 25 ? 1 : 0, readVoucherRecord(table, firstID+i));
    }
    auto completed = manager->startTransaction();
    ASSERT_NE(nullptr, completed);
    for (int i = 0; i < 26; ++i) {
        ObjectOutputStream value;
        value.writeInt(i < 12 ? 200 : i < 24 ? 1000 : i == 24 ? 12 : 0);
        ASSERT_EQ(0, table->tryPutData(firstID+i, &value, completed));
    }
    ASSERT_EQ(0, manager->commitTransaction(completed));
    for (int i = 0; i < 26; ++i)
        EXPECT_EQ(i < 12 ? 200 : i < 24 ? 1000 : i == 24 ? 12 : 0, readVoucherRecord(table, firstID+i));
}

TEST(VluLootMaterialPersistence, ReloadPreservesCompleteBatchAndSpentState) {
    if (!isolatedVoucherDatabaseEnabled()) GTEST_SKIP();
    constexpr uint16 tableID = 0x4c57;
    const uint64 firstID = (uint64(tableID) << 48) | 1;
    auto manager = engine::db::ObjectDatabaseManager::instance();
    engine::db::DatabaseManager::CONVERT_DATABASES = false;
    manager->loadDatabases(false);
    auto table = dynamic_cast<engine::db::ObjectDatabase*>(manager->getDatabase(tableID));
    ASSERT_NE(nullptr, table);
    for (int i = 0; i < 26; ++i)
        EXPECT_EQ(i < 12 ? 200 : i < 24 ? 1000 : i == 24 ? 12 : 0, readVoucherRecord(table, firstID+i));
}

TEST(VluLootCatalogue, NativeRecipeSlotsAndProducts) {
    Lua lua; lua.init();
    ASSERT_TRUE(lua.runFile("recipe_test_rows.lua"));
    auto rows = lua.getGlobalObject("recipeTestRows");
    ASSERT_EQ(11, rows.getTableSize());
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        SCOPED_TRACE(row.getStringField("template").toCharArray());
        auto fields = row.getObjectField("fields");
        DraftSchematicObjectTemplate parsed;
        parsed.readObject(&fields);
        EXPECT_EQ(fields.getIntField("craftingToolTab"), parsed.getCraftingToolTab());
        EXPECT_EQ(fields.getIntField("xp"), parsed.getXp());
        EXPECT_EQ(fields.getStringField("xpType"), parsed.getXpType());
        EXPECT_EQ(fields.getStringField("assemblySkill"), parsed.getAssemblySkill());
        EXPECT_EQ(fields.getStringField("targetTemplate").hashCode(), parsed.getTanoCRC());
        EXPECT_EQ(fields.getStringField("customObjectName"), parsed.getCustomObjectName());
        const int slots = parsed.getDraftSlots()->size();
        auto resources = fields.getObjectField("resourceTypes");
        ASSERT_EQ(slots, resources.getTableSize());
        for (int j = 0; j < slots; ++j)
            EXPECT_EQ(resources.getStringAt(j+1), parsed.getDraftSlots()->get(j)->getResourceType());
        resources.pop();
        auto quantities = fields.getObjectField("resourceQuantities");
        ASSERT_EQ(slots, quantities.getTableSize());
        for (int j = 0; j < slots; ++j)
            EXPECT_EQ(quantities.getIntAt(j+1), parsed.getDraftSlots()->get(j)->getQuantity());
        quantities.pop(); fields.pop(); row.pop();
    }
}

namespace {
class CatalogueWeaponImpl : public WeaponObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class CatalogueWeapon : public WeaponObject {
public:
    CatalogueWeapon() : WeaponObject(DummyConstructorParameter::instance()) {
        auto impl = new CatalogueWeaponImpl();
        _setImplementation(impl);
        impl->attach(this);
    }
};
class CatalogueDecorationImpl : public TangibleObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class CatalogueDecoration : public TangibleObject {
public:
    CatalogueDecoration() : TangibleObject(DummyConstructorParameter::instance()) {
        auto impl = new CatalogueDecorationImpl();
        _setImplementation(impl);
        impl->attach(this);
    }
};
class CatalogueComponentImpl : public ComponentImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class CatalogueComponent : public Component {
public:
    CatalogueComponent() : Component(DummyConstructorParameter::instance()) {
        auto impl = new CatalogueComponentImpl();
        _setImplementation(impl);
        impl->attach(this);
    }
};
}

static void validateNativeRewardGraph(const char* fixtureFile, int nodeCount, int rewardCount) {
    ConfigManager::instance()->loadConfigData();
    TemplateManager::instance()->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile(fixtureFile));
    auto nodes = lua.getGlobalObject("crateGraphNodes");
    ASSERT_EQ(nodeCount, nodes.getTableSize());
    std::set<std::string> seen;
    for (int i = 1; i <= nodes.getTableSize(); ++i) {
        auto row = nodes.getObjectAt(i);
        const String path = row.getStringField("template");
        SCOPED_TRACE(path.toCharArray());
        ASSERT_TRUE(seen.insert(path.toCharArray()).second);
        auto data = TemplateManager::instance()->getTemplate(path.hashCode());
        ASSERT_NE(nullptr, data);
        // Some existing draft/control definitions inherit this from their IFF.
        // Only compare an explicit server override; never invent a Lua value.
        if (row.getIntField("gameObjectType") != 0) {
            EXPECT_EQ(row.getIntField("gameObjectType"), data->getGameObjectType());
        }
        EXPECT_EQ(row.getStringField("client"), data->getClientTemplateFileName());
        // Validate links read by the native subtype, not merely the presence
        // of their targets in the Lua audit.
        if (auto schematic = dynamic_cast<LootSchematicTemplate*>(data)) {
            const auto& target = schematic->getTargetDraftSchematic();
            EXPECT_FALSE(target.isEmpty());
            EXPECT_NE(nullptr, TemplateManager::instance()->getTemplate(target.hashCode()));
        }
        if (auto draft = dynamic_cast<DraftSchematicObjectTemplate*>(data)) {
            EXPECT_EQ(static_cast<uint32>(SceneObjectType::DRAFTSCHEMATIC), data->getGameObjectType());
            EXPECT_NE(0U, draft->getTanoCRC());
            EXPECT_NE(nullptr, TemplateManager::instance()->getTemplate(draft->getTanoCRC()));
            EXPECT_GT(draft->getDraftSlots()->size(), 0);
        }
        if (auto deed = dynamic_cast<DeedTemplate*>(data)) {
            const auto& target = deed->getGeneratedObjectTemplate();
            EXPECT_FALSE(target.isEmpty());
            EXPECT_NE(nullptr, TemplateManager::instance()->getTemplate(target.hashCode()));
        }
        if (auto vehicle = dynamic_cast<VehicleDeedTemplate*>(data)) {
            const auto target = vehicle->getControlDeviceObjectTemplate();
            EXPECT_FALSE(target.isEmpty());
            EXPECT_NE(nullptr, TemplateManager::instance()->getTemplate(target.hashCode()));
        }
        auto edges = row.getObjectField("edges");
        for (int j = 1; j <= edges.getTableSize(); ++j) {
            const String target = edges.getStringAt(j);
            EXPECT_NE(nullptr, TemplateManager::instance()->getTemplate(target.hashCode())) << target.toCharArray();
        }
        edges.pop();
        row.pop();
    }
    nodes.pop();
    auto rewards = lua.getGlobalObject("crateGraphRewards");
    ASSERT_EQ(rewardCount, rewards.getTableSize());
    for (int i = 1; i <= rewards.getTableSize(); ++i) {
        auto row = rewards.getObjectAt(i);
        const String id = row.getStringField("id");
        const String path = row.getStringField("template");
        SCOPED_TRACE(id.toCharArray());
        ASSERT_EQ(1U, seen.count(path.toCharArray()));
        auto fields = row.getObjectField("loot");
        const int stackTop = lua_gettop(fields.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&fields);
        lua_settop(fields.getLuaState(), stackTop);
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        fields.pop();
        row.pop();
    }
    rewards.pop();
}

TEST(VluLootCatalogue, NativeSupplyRewardGraph) {
    validateNativeRewardGraph("crate_graph_test_rows.lua", 1709, 1585);
}

TEST(VluLootCatalogue, NativeRecoveredSchematicGraph) {
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("schematic_graph_test_rows.lua"));
    const int nodes = lua.getGlobalInt("schematicNodeCount");
    const int rewards = lua.getGlobalInt("schematicRewardCount");
    ASSERT_GT(nodes, 0);
    ASSERT_LE(nodes, 512);
    ASSERT_GT(rewards, 0);
    ASSERT_LE(rewards, 128);
    validateNativeRewardGraph("schematic_graph_test_rows.lua", nodes, rewards);
}

TEST(VluLootCatalogue, NativeRecoveredIngredientComponents) {
    ConfigManager::instance()->loadConfigData();
    TemplateManager::instance()->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("schematic_graph_test_rows.lua"));
    auto rows = lua.getGlobalObject("crateGraphRewards");
    ASSERT_EQ(10, rows.getTableSize());
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String id = row.getStringField("id");
        const String path = row.getStringField("template");
        SCOPED_TRACE(id.toCharArray());
        auto data = dynamic_cast<SharedTangibleObjectTemplate*>(TemplateManager::instance()->getTemplate(path.hashCode()));
        ASSERT_NE(nullptr, data);
        EXPECT_EQ(static_cast<uint32>(SceneObjectType::COMPONENT), data->getGameObjectType() & 0xFFFF0000U);
        Reference<CatalogueComponent*> item = new CatalogueComponent();
        item->_setObjectID(9896000 + i);
        item->initializeContainerObjectsMap();
        item->setServerObjectCRC(path.hashCode());
        item->loadTemplateData(data);
        EXPECT_TRUE(item->isComponent());
        EXPECT_EQ(data->getClientTemplateFileName().hashCode(), item->getClientObjectCRC());
        EXPECT_FALSE(item->getCustomObjectName().toString().isEmpty());
        auto fields = row.getObjectField("loot");
        const int stackTop = lua_gettop(fields.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&fields);
        lua_settop(fields.getLuaState(), stackTop);
        CraftingValues values(loot.getValuesMapCopy());
        // Apply the same template-only property fallback as LootManager's
        // setInitialObjectStats, then deterministic midpoint generation.
        const auto props = data->getExperimentalSubGroupTitles();
        const auto mins = data->getExperimentalMin();
        const auto maxs = data->getExperimentalMax();
        const auto prec = data->getExperimentalPrecision();
        ASSERT_EQ(props->size(), mins->size());
        ASSERT_EQ(props->size(), maxs->size());
        ASSERT_EQ(props->size(), prec->size());
        for (int j = 0; j < props->size(); ++j) {
            const String property = props->get(j);
            if (!values.hasProperty(property)) {
                values.addExperimentalProperty(property, property, mins->get(j), maxs->get(j), prec->get(j), false, ValuesMap::LINEARCOMBINE);
            }
        }
        auto properties = fields.getObjectField("craftingValues");
        for (int j = 1; j <= properties.getTableSize(); ++j) {
            auto property = properties.getObjectAt(j);
            values.setCurrentValue(property.getStringAt(1), (property.getFloatAt(2) + property.getFloatAt(3)) / 2.f);
            property.pop();
        }
        properties.pop();
        for (int j = 0; j < props->size(); ++j) {
            if (props->get(j) != "null") {
                values.setCurrentValue(props->get(j), (mins->get(j) + maxs->get(j)) / 2.f);
            }
        }
        const float damage = values.hasProperty("mindamage") ? values.getCurrentValue("mindamage") : 0.f;
        item->updateCraftingValues(&values, true);
        if (id == "ancient_blackwing_pack") {
            EXPECT_FLOAT_EQ(damage * 5.f, item->getAttributeValue("mindamage"));
            EXPECT_GE(item->getUseCount(), 500U);
            EXPECT_LE(item->getUseCount(), 1000U);
        }
        for (int j = 0; j < item->getPropertyCount(); ++j) {
            EXPECT_TRUE(std::isfinite(item->getAttributeValue(item->getProperty(j))));
        }
        fields.pop();
        row.pop();
    }
    rows.pop();
}

TEST(VluLootCatalogue, NativeSupplyCrateTemplates) {
    ConfigManager::instance()->loadConfigData();
    TemplateManager::instance()->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("supply_crate_test_rows.lua"));
    auto rows = lua.getGlobalObject("supplyCrateTestRows");
    ASSERT_EQ(10, rows.getTableSize());
    std::set<std::string> seen;
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String path = row.getStringField("template");
        const String label = row.getStringField("label");
        const String id = row.getStringField("id");
        const String client = row.getStringField("client");
        ASSERT_TRUE(seen.insert(path.toCharArray()).second);
        ASSERT_TRUE(VluLootResourcePolicy::accepts(path.toCharArray()) ||
                    !VluLootCratePolicy::rewards(path.toCharArray()).empty());
        auto data = TemplateManager::instance()->getTemplate(path.hashCode());
        ASSERT_NE(nullptr, data);
        EXPECT_EQ(String("VluLootCrateMenu"), data->getObjectMenuComponent());
        EXPECT_EQ(8211, data->getGameObjectType());
        EXPECT_EQ(0, data->getContainerType());
        Reference<CatalogueDecoration*> item = new CatalogueDecoration();
        item->_setObjectID(9893000 + i);
        item->initializeContainerObjectsMap();
        item->setServerObjectCRC(path.hashCode());
        item->loadTemplateData(data);
        EXPECT_EQ(client.hashCode(), item->getClientObjectCRC());
        EXPECT_EQ(1U, item->getUseCount());
        EXPECT_EQ(label, item->getCustomObjectName().toString());
        EXPECT_TRUE(VluLootCratePolicy::safeRewardUseCount(path.toCharArray(), item->getUseCount()));
        auto lootData = row.getObjectField("loot");
        const int stackTop = lua_gettop(lootData.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&lootData);
        lua_settop(lootData.getLuaState(), stackTop);
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        EXPECT_EQ(label, loot.getCustomObjectName());
        item->setUseCount(0, false);
        EXPECT_FALSE(VluLootCratePolicy::safeRewardUseCount(path.toCharArray(), item->getUseCount()));
        lootData.pop();
        row.pop();
    }
    rows.pop();
}

TEST(VluLootCatalogue, NativeVoucherTemplates) {
    ConfigManager::instance()->loadConfigData();
    TemplateManager::instance()->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("voucher_test_rows.lua"));
    auto rows = lua.getGlobalObject("voucherTestRows");
    ASSERT_EQ(2, rows.getTableSize());
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String path = row.getStringField("template");
        const String label = row.getStringField("label");
        const String id = row.getStringField("id");
        auto data = TemplateManager::instance()->getTemplate(path.hashCode());
        ASSERT_NE(nullptr, data);
        ASSERT_NE(nullptr, VluLootVoucherPolicy::faction(path.toCharArray()));
        EXPECT_EQ(String("VluFactionVoucherMenu"), data->getObjectMenuComponent());
        EXPECT_EQ(8211, data->getGameObjectType());
        Reference<CatalogueDecoration*> item = new CatalogueDecoration();
        item->_setObjectID(9892000 + i);
        item->initializeContainerObjectsMap();
        item->setServerObjectCRC(path.hashCode());
        item->loadTemplateData(data);
        EXPECT_EQ(row.getStringField("client").hashCode(), item->getClientObjectCRC());
        EXPECT_EQ(1U, item->getUseCount());
        EXPECT_EQ(label, item->getCustomObjectName().toString());
        auto lootData = row.getObjectField("loot");
        const int stackTop = lua_gettop(lootData.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&lootData);
        lua_settop(lootData.getLuaState(), stackTop);
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        EXPECT_EQ(label, loot.getCustomObjectName());
        // Match LootManager::setCustomObjectName, not an unused template field.
        item->setCustomObjectName(UnicodeString(loot.getCustomObjectName()), false);
        EXPECT_EQ(label, item->getCustomObjectName().toString());
        item->setUseCount(0, false);
        EXPECT_FALSE(VluLootVoucherPolicy::canRedeem(item->getUseCount()));
        lootData.pop();
        row.pop();
    }
    rows.pop();
}

TEST(VluLootCatalogue, NativeDecorationTemplatesAndLootBindings) {
    ConfigManager::instance()->loadConfigData();
    TemplateManager::instance()->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("decoration_test_rows.lua"));
    auto rows = lua.getGlobalObject("decorationTestRows");
    ASSERT_TRUE(rows.isValidTable());
    ASSERT_GT(rows.getTableSize(), 0);
    ASSERT_LE(rows.getTableSize(), 256);
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        auto row = rows.getObjectAt(i);
        const String id = row.getStringField("id");
        const String path = row.getStringField("template");
        const String label = row.getStringField("label");
        SCOPED_TRACE(id.toCharArray());
        auto data = TemplateManager::instance()->getTemplate(path.hashCode());
        ASSERT_NE(nullptr, data);
        ASSERT_NE(nullptr, dynamic_cast<SharedTangibleObjectTemplate*>(data));
        EXPECT_EQ(8211, data->getGameObjectType());
        Reference<CatalogueDecoration*> item = new CatalogueDecoration();
        item->_setObjectID(9891000 + i);
        item->initializeContainerObjectsMap();
        item->setServerObjectCRC(path.hashCode());
        item->loadTemplateData(data);
        EXPECT_EQ(row.getStringField("client").hashCode(), item->getClientObjectCRC());
        EXPECT_TRUE(item->isTangibleObject());
        EXPECT_FALSE(item->isWeaponObject());
        auto lootData = row.getObjectField("loot");
        const int stackTop = lua_gettop(lootData.getLuaState());
        LootItemTemplate loot(id);
        loot.readObject(&lootData);
        lua_settop(lootData.getLuaState(), stackTop);
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        EXPECT_EQ(label, loot.getCustomObjectName());
        item->setCustomObjectName(UnicodeString(loot.getCustomObjectName()), false);
        EXPECT_FALSE(item->getCustomObjectName().isEmpty());
        lootData.pop();
        row.pop();
    }
    rows.pop();
}

// The runner provides a fresh scratch directory, exact exported Lua values and
// real shared IFF/DERV resources. No world, player or database is initialized.
// This tests native construction/property application, NOT a random loot roll.
TEST(VluLootCatalogue, NativeWeaponTemplatesAndLootProperties) {
    ConfigManager::instance()->loadConfigData();
    TemplateManager::instance()->loadLuaTemplates();
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runFile("catalogue_test_rows.lua"));
    auto rows = lua.getGlobalObject("catalogueTestRows");
    ASSERT_TRUE(rows.isValidTable());
    ASSERT_GT(rows.getTableSize(), 0);
    for (int i = 1; i <= rows.getTableSize(); ++i) {
        try {
        auto row = rows.getObjectAt(i);
        const String id = row.getStringField("id");
        const String path = row.getStringField("template");
        const int expectedArmorPiercing = row.getIntField("armorPiercing");
        SCOPED_TRACE(id.toCharArray());
        auto data = TemplateManager::instance()->getTemplate(path.hashCode());
        ASSERT_NE(nullptr, data);
        auto weaponTemplate = dynamic_cast<SharedWeaponObjectTemplate*>(data);
        ASSERT_NE(nullptr, weaponTemplate);
        Reference<CatalogueWeapon*> weapon = new CatalogueWeapon();
        weapon->_setObjectID(9890000 + i);
        weapon->initializeContainerObjectsMap();
        weapon->setServerObjectCRC(path.hashCode());
        weapon->loadTemplateData(data);
        weapon->setCustomObjectName(UnicodeString("Catalogue test"), false);
        ASSERT_TRUE(weapon->isWeaponObject());
        ASSERT_EQ(row.getStringField("client").hashCode(), weapon->getClientObjectCRC());
        EXPECT_EQ(row.getIntField("armorPiercing"), weapon->getArmorPiercing());
        EXPECT_GT(weapon->getMaxDamage(false), 0);

        auto lootData = row.getObjectField("loot");
        LootItemTemplate loot(id);
        const int lootStackTop = lua_gettop(lootData.getLuaState());
        loot.readObject(&lootData);
        // The production callback discards its Lua stack after readObject.
        // Empty staticDotValues currently leaves one value on that stack.
        lua_settop(lootData.getLuaState(), lootStackTop);
        EXPECT_EQ(path, loot.getDirectObjectTemplate());
        EXPECT_FALSE(loot.getCustomObjectName().isEmpty());
        CraftingValues values(loot.getValuesMapCopy());
        auto properties = lootData.getObjectField("craftingValues");
        for (int j = 1; j <= properties.getTableSize(); ++j) {
            auto property = properties.getObjectAt(j);
            const String name = property.getStringAt(1);
            const float midpoint = (property.getFloatAt(2) + property.getFloatAt(3)) / 2.f;
            values.setCurrentValue(name, midpoint);
            property.pop();
        }
        properties.pop();
        const float oldMin = values.getCurrentValue("mindamage");
        const float oldMax = values.getCurrentValue("maxdamage");
        if (oldMin > oldMax) {
            values.setCurrentValue("mindamage", oldMax);
            values.setCurrentValue("maxdamage", oldMin);
        }
        weapon->updateCraftingValues(&values, true);
        EXPECT_TRUE(std::isfinite(weapon->getMaxDamage(false)));
        EXPECT_GT(weapon->getMinDamage(false), 0);
        EXPECT_GE(weapon->getMaxDamage(false), weapon->getMinDamage(false));
        EXPECT_GT(weapon->getAttackSpeed(false), 0);
        EXPECT_EQ(expectedArmorPiercing, weapon->getArmorPiercing());
        lootData.pop();
        row.pop();
        } catch (Exception& e) {
            FAIL() << "Native row " << i << ": " << e.getMessage().toCharArray();
        }
    }
    rows.pop();
}
