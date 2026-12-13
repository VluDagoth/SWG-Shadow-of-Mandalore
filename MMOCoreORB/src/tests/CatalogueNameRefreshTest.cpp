#include "gtest/gtest.h"
#include "server/zone/objects/scene/variables/CatalogueNameRefresh.h"

TEST(CatalogueNameRefresh, RepairsOnlyOptedInTable) {
	StringId stored("craft_item_ingredients_n", "missing_label");
	StringId current("vlu_catalogue_names", "item_12345678");
	EXPECT_TRUE(refreshVluCatalogueName(stored, current));
	EXPECT_TRUE(stored == current);
	EXPECT_FALSE(refreshVluCatalogueName(stored, current));
}

TEST(CatalogueNameRefresh, PreservesUnrelatedAndEmptyLabels) {
	StringId stored("item_n", "old_label");
	const StringId before(stored);
	EXPECT_FALSE(refreshVluCatalogueName(stored, StringId("item_n", "new_label")));
	EXPECT_FALSE(refreshVluCatalogueName(stored, StringId("vlu_catalogue_names", "")));
	EXPECT_FALSE(refreshVluCatalogueName(stored, StringId()));
	EXPECT_TRUE(stored == before);
}

TEST(CatalogueNameRefresh, RepairsEmptyStoredReference) {
	StringId stored;
	StringId current("vlu_catalogue_names", "item_00000001");
	EXPECT_TRUE(refreshVluCatalogueName(stored, current));
	EXPECT_TRUE(stored == current);
}

TEST(CatalogueNameRefresh, RepairsOrphanQualityLabelsOnce) {
	StringId current("vlu_catalogue_names", "chair");
	for (const char* label : {" (Exceptional)", "(Exceptional)", " (Legendary)", "(Legendary)"}) {
		UnicodeString custom(label);
		EXPECT_TRUE(repairVluCatalogueQualityName(custom, current, UnicodeString("Restraining Chair")));
		EXPECT_TRUE(custom == UnicodeString(String("Restraining Chair ") + String(label).trim()));
		UnicodeString before(custom);
		EXPECT_FALSE(repairVluCatalogueQualityName(custom, current, UnicodeString("Restraining Chair")));
		EXPECT_TRUE(custom == before);
	}
}

TEST(CatalogueNameRefresh, PreservesActualNamesAndUnresolvedLabels) {
	StringId current("vlu_catalogue_names", "chair");
	for (const char* label : {"", "My Chair", "Chair (Legendary)", "(Legendary) Chair", " Legendary ", " (Exceptional) "}) {
		UnicodeString custom(label), before(custom);
		EXPECT_FALSE(repairVluCatalogueQualityName(custom, current, UnicodeString("Restraining Chair")));
		EXPECT_TRUE(custom == before);
	}
	UnicodeString orphan(" (Legendary)");
	EXPECT_FALSE(repairVluCatalogueQualityName(orphan, current, UnicodeString("")));
	EXPECT_FALSE(repairVluCatalogueQualityName(orphan, StringId("item_n", "chair"), UnicodeString("Chair")));
	EXPECT_FALSE(repairVluCatalogueQualityName(orphan, StringId("vlu_catalogue_names", ""), UnicodeString("Chair")));
	EXPECT_TRUE(orphan == UnicodeString(" (Legendary)"));
}
