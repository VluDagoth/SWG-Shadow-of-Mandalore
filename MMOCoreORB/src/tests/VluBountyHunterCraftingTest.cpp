#include "gtest/gtest.h"
#include "engine/engine.h"
#include "templates/intangible/DraftSchematicObjectTemplate.h"
#include <cstdlib>

TEST(VluBountyHunterCrafting, NativeLoaderReceivesEveryRecipeAndToolTab) {
	const char* root = std::getenv("VLU_TEST_CONTENT");
	ASSERT_NE(nullptr, root);
	Lua lua;
	lua.init();
	lua.setGlobalString("contentRoot", String(root));
	ASSERT_TRUE(lua.runFile("bh_recipe_fixture.lua"));
	const char* parts[] = {"helmet", "chest_plate", "leggings", "boots", "gloves",
		"bicep_l", "bicep_r", "bracer_l", "bracer_r", "belt"};
	for (const char* part : parts) {
		SCOPED_TRACE(part);
		LuaObject row = lua.getGlobalObject(String("bh_") + part);
		ASSERT_TRUE(row.isValidTable());
		DraftSchematicObjectTemplate parsed;
		parsed.readObject(&row);
		EXPECT_EQ(2, parsed.getCraftingToolTab());
		EXPECT_GT(parsed.getComplexity(), 0);
		EXPECT_GT(parsed.getSize(), 0);
		EXPECT_EQ(String("armor_assembly"), parsed.getAssemblySkill());
		EXPECT_EQ(String("crafting_clothing_armor"), parsed.getXpType());
		EXPECT_GT(parsed.getXp(), 0);
		EXPECT_EQ(9, parsed.getDraftSlots()->size());
		EXPECT_EQ((String("object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_") + part + ".iff").hashCode(), parsed.getTanoCRC());
		row.pop();
	}
}
