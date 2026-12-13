#include "gtest/gtest.h"
#include "engine/engine.h"
#include "server/zone/objects/draftschematic/VluSquadCraftingPolicy.h"
#include "server/zone/objects/player/VluSquadBaseLease.h"
#include <set>
#include <string>
#include "conf/ConfigManager.h"
#include "templates/manager/TemplateManager.h"
#include "templates/intangible/DraftSchematicObjectTemplate.h"
#include <cstdlib>
#include "server/zone/objects/player/VluSquadBaseSite.h"
#include "server/zone/objects/player/VluSquadBaseSupport.h"
#include <limits>
#include "server/zone/objects/installation/components/VluSquadSentry.h"
#include "templates/installation/SharedInstallationObjectTemplate.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "server/zone/objects/player/LuaPlayerObject.h"

TEST(VluSquadCraftingPolicy, RegisteredLuaSupportMethodsRejectDetachedPlayers) {
	Lua lua; lua.init(); Luna<LuaPlayerObject>::Register(lua.getLuaState());
	Reference<PlayerObject*> ghost = new PlayerObject();
	Reference<TangibleObject*> module = new TangibleObject();
	lua_pushlightuserdata(lua.getLuaState(), ghost.get()); lua_setglobal(lua.getLuaState(), "ghost");
	lua_pushlightuserdata(lua.getLuaState(), module.get()); lua_setglobal(lua.getLuaState(), "module");
	EXPECT_TRUE(lua.runString("local p=LuaPlayerObject(ghost); assert(not p:canPlaceVluSquadBase()); "
		"assert(not p:useVluSquadBaseSupport(module,'medical')); assert(not p:useVluSquadBaseSupport(module,'repair')); "
		"assert(not p:useVluSquadBaseSupport(module,'recon')); assert(not p:useVluSquadBaseSupport(module,'uplink')); "
		"assert(not p:useVluSquadBaseSupport(nil,'medical')); assert(not p:useVluSquadBaseSupport(module,{}))"));
}

TEST(VluSquadCraftingPolicy, SentryAmmunitionIsBoundedAndExpires) {
	EXPECT_FALSE(VluSquadSentry::spendShot(nullptr));
	EXPECT_EQ(uint64(30), VluSquadSentry::shotBudget("1", "200", "30", 100));
	EXPECT_EQ(uint64(1), VluSquadSentry::shotBudget("1", "200", "1", 199));
	EXPECT_EQ(uint64(0), VluSquadSentry::shotBudget("1", "200", "1", 200));
	EXPECT_EQ(uint64(0), VluSquadSentry::shotBudget("0", "200", "30", 100));
	for (const char* count : {"", "0", "31", "030", "-1", "1.5", "9999999999999999"})
		EXPECT_EQ(uint64(0), VluSquadSentry::shotBudget("1", "200", count, 100));
	for (const char* expires : {"", "0", "0200", "-1", "1.5", "9999999999999999"})
		EXPECT_EQ(uint64(0), VluSquadSentry::shotBudget("1", expires, "30", 100));
}

TEST(VluSquadCraftingPolicy, FullFootprintAndSupportInputsFailClosed) {
	EXPECT_TRUE(VluSquadBaseSite::overlaps(120, 0, 100));
	EXPECT_FALSE(VluSquadBaseSite::overlaps(120.1f, 0, 100));
	EXPECT_TRUE(VluSquadBaseSite::overlaps(std::numeric_limits<float>::quiet_NaN(), 0, 1));
	EXPECT_EQ(uint64(0), VluSquadBaseSupport::decimal("0123"));
	EXPECT_EQ(uint64(0), VluSquadBaseSupport::decimal("-1"));
	EXPECT_EQ(uint64(123456), VluSquadBaseSupport::decimal("123456"));
	for (const char* kind : {"medical", "resupply", "repair", "recon", "uplink"}) {
		EXPECT_TRUE(VluSquadBaseSupport::kindAllowed(kind));
		EXPECT_FALSE(VluSquadBaseSupport::apply(nullptr, nullptr, kind));
	}
	EXPECT_FALSE(VluSquadBaseSupport::kindAllowed("admin"));
}

TEST(VluSquadCraftingPolicy, SiteRejectsNullAndUntrainedCreatures) {
	EXPECT_FALSE(VluSquadBaseSite::valid(nullptr));
	Reference<CreatureObject*> npc = new CreatureObject();
	EXPECT_FALSE(VluSquadBaseSite::valid(npc));
}

TEST(VluSquadRecipeGraph, FiveRealDraftsHaveDistinctClientsAndValidProducts) {
	const char* enabled = std::getenv("VLU_SQUAD_RECIPE_FIXTURE");
	ASSERT_NE(nullptr, enabled);
	ASSERT_STREQ("1", enabled);
	ConfigManager::instance()->loadConfigData();
	TemplateManager::instance()->loadLuaTemplates();
	ASSERT_EQ(TemplateManager::NO_ERROR, TemplateManager::ERROR_CODE);
	std::set<uint32> clients;
	const char* ids[] = {"rally", "field", "fortified", "command", "supplies"};
	const int complexities[] = {10,12,14,15,5};
	const int quantities[][3] = {{300,150,100},{600,300,200},{1200,600,400},{2000,1000,750},{100,100,100}};
	for (int i = 0; i < 5; ++i) {
		const String id(ids[i]);
		SCOPED_TRACE(ids[i]);
		const String path = "object/draft_schematic/scout/vlu_squad_" + id + ".iff";
		auto recipe = dynamic_cast<DraftSchematicObjectTemplate*>(TemplateManager::instance()->getTemplate(path.hashCode()));
		ASSERT_NE(nullptr, recipe);
		const String client = "object/draft_schematic/scout/shared_vlu_squad_" + id + ".iff";
		EXPECT_EQ(client, recipe->getClientTemplateFileName());
		EXPECT_TRUE(clients.insert(client.hashCode()).second);
		EXPECT_EQ(complexities[i], recipe->getComplexity());
		EXPECT_EQ(524288, recipe->getCraftingToolTab());
		EXPECT_EQ(0, recipe->getFactoryCrateSize());
		const String product = "object/tangible/loot/misc/vlu_squad_" + (i==4 ? id : "base_" + id) + ".iff";
		EXPECT_EQ(product.hashCode(), recipe->getTanoCRC());
		ASSERT_NE(nullptr, TemplateManager::instance()->getTemplate(recipe->getTanoCRC()));
		ASSERT_EQ(3, recipe->getDraftSlots()->size());
		for (int j = 0; j < 3; ++j) EXPECT_EQ(quantities[i][j], recipe->getDraftSlots()->get(j)->getQuantity());
	}
	for (const char* kind : {"medical", "resupply", "repair", "recon", "uplink"}) {
		auto module = dynamic_cast<SharedTangibleObjectTemplate*>(TemplateManager::instance()->getTemplate(
			(String("object/tangible/furniture/all/vlu_squad_module_") + kind + ".iff").hashCode()));
		ASSERT_NE(nullptr, module);
		EXPECT_EQ(20000, module->getMaxCondition());
		EXPECT_EQ(String("VluSquadBaseServiceMenu"), module->getObjectMenuComponent());
	}
	auto sentry = dynamic_cast<SharedInstallationObjectTemplate*>(TemplateManager::instance()->getTemplate(
		STRING_HASHCODE("object/installation/turret/vlu_squad_sentry.iff")));
	ASSERT_NE(nullptr, sentry);
	EXPECT_EQ(50000, sentry->getMaxCondition());
	EXPECT_EQ(3u, sentry->getArmorRating());
	for (float resist : {sentry->getKinetic(), sentry->getEnergy(), sentry->getElectricity(), sentry->getStun(),
		sentry->getBlast(), sentry->getHeat(), sentry->getCold(), sentry->getAcid(), sentry->getLightSaber()}) EXPECT_FLOAT_EQ(75, resist);
	auto weapon = dynamic_cast<SharedWeaponObjectTemplate*>(TemplateManager::instance()->getTemplate(sentry->getWeapon().hashCode()));
	ASSERT_NE(nullptr, weapon);
	EXPECT_EQ(750, weapon->getMinDamage()); EXPECT_EQ(1200, weapon->getMaxDamage());
	EXPECT_EQ(100, weapon->getMaxRange()); EXPECT_FLOAT_EQ(3, weapon->getAttackSpeed());
	for (const char* path : {"object/tangible/camp/vlu_squad_shelter.iff", "object/tangible/container/drum/vlu_squad_barricade.iff"}) {
		auto definition = TemplateManager::instance()->getTemplate(String(path).hashCode());
		ASSERT_NE(nullptr, definition);
		EXPECT_EQ(String("VluSquadBaseInertMenu"), definition->getObjectMenuComponent());
	}
}

namespace {
struct Crafter {
	bool player = true;
	std::set<std::string> skills;
	bool isPlayerCreature() { return player; }
	bool hasSkill(const char* skill) { return skills.count(skill) != 0; }
};
}

TEST(VluSquadCraftingPolicy, DeploymentLeaseIsCanonicalAndExpiresAtBoundary) {
	EXPECT_TRUE(VluSquadBaseLease::available("", 100));
	EXPECT_FALSE(VluSquadBaseLease::available("101", 100));
	EXPECT_TRUE(VluSquadBaseLease::available("100", 100));
	for (const char* value : {"0", "00", "0100", "-1", "+1", " 1", "1 ", "1x", "1.0", "1000000000000"})
		EXPECT_FALSE(VluSquadBaseLease::available(value, 9999999999999ULL));
	EXPECT_EQ(1800, VluSquadBaseLease::duration(STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_rally.iff")));
	EXPECT_EQ(2400, VluSquadBaseLease::duration(STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_field.iff")));
	EXPECT_EQ(3000, VluSquadBaseLease::duration(STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_fortified.iff")));
	EXPECT_EQ(3600, VluSquadBaseLease::duration(STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_command.iff")));
	EXPECT_EQ(0, VluSquadBaseLease::duration(STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_supplies.iff")));
}

TEST(VluSquadCraftingPolicy, EachProductRequiresItsActualProfessionBox) {
	const std::pair<const char*, const char*> products[] = {
		{"vlu_squad_base_rally", "outdoors_squadleader_novice"},
		{"vlu_squad_base_field", "outdoors_squadleader_support_02"},
		{"vlu_squad_base_fortified", "outdoors_squadleader_defense_04"},
		{"vlu_squad_base_command", "outdoors_squadleader_master"},
		{"vlu_squad_supplies", "outdoors_squadleader_novice"}
	};
	for (const auto& entry : products) {
		const char* path = entry.first;
		const uint32 product = String("object/tangible/loot/misc/" + String(path) + ".iff").hashCode();
		const char* skill = VluSquadCraftingPolicy::requiredSkill(product);
		ASSERT_NE(nullptr, skill);
		EXPECT_STREQ(entry.second, skill);
		EXPECT_FALSE(VluSquadCraftingPolicy::mayCraft<Crafter>(nullptr, product));
		Crafter crafter;
		EXPECT_FALSE(VluSquadCraftingPolicy::mayCraft(&crafter, product));
		crafter.skills.insert("crafting_architect_master");
		EXPECT_FALSE(VluSquadCraftingPolicy::mayCraft(&crafter, product));
		crafter.skills.insert(skill);
		EXPECT_TRUE(VluSquadCraftingPolicy::mayCraft(&crafter, product));
		crafter.skills.erase(skill);
		EXPECT_FALSE(VluSquadCraftingPolicy::mayCraft(&crafter, product));
		crafter.skills.insert(skill); crafter.player = false;
		EXPECT_FALSE(VluSquadCraftingPolicy::mayCraft(&crafter, product));
		EXPECT_FALSE(VluSquadCraftingPolicy::mayManufacture(product));
	}
}

TEST(VluSquadCraftingPolicy, UnrelatedRecipesAndFactoryRunsAreUnchanged) {
	Crafter crafter;
	for (const char* path : {"object/tangible/scout/camp/camp_basic.iff",
		"object/weapon/ranged/carbine/carbine_e11.iff", "object/tangible/loot/misc/vlu_squad_base_rally_extra.iff"}) {
		const uint32 product = String(path).hashCode();
		EXPECT_EQ(nullptr, VluSquadCraftingPolicy::requiredSkill(product));
		EXPECT_TRUE(VluSquadCraftingPolicy::mayCraft(&crafter, product));
		EXPECT_TRUE(VluSquadCraftingPolicy::mayManufacture(product));
		EXPECT_TRUE(VluSquadCraftingPolicy::mayCraft<Crafter>(nullptr, product));
	}
}
