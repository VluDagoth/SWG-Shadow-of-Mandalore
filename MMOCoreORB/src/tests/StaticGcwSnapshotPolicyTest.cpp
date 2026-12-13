#include "gtest/gtest.h"
#include "server/zone/managers/planet/StaticGcwSnapshotPolicy.h"

namespace {
const char* policeStation = "object/building/military/military_base_police_station_imperial_style_01.iff";
}

TEST(StaticGcwSnapshotPolicyTest, ExactOriginalRoriRootUsesStaticBaseTemplate) {
	EXPECT_STREQ("object/building/general/vlu_rori_imperial_encampment.iff",
		VluStaticGcwSnapshot::replacement("rori", 2935404, 0, policeStation));
}

TEST(StaticGcwSnapshotPolicyTest, OtherLandmarksCellsAndTemplatesAreUntouched) {
	EXPECT_EQ(nullptr, VluStaticGcwSnapshot::replacement("naboo", 2935404, 0, policeStation));
	EXPECT_EQ(nullptr, VluStaticGcwSnapshot::replacement("rori", 2935405, 0, policeStation));
	EXPECT_EQ(nullptr, VluStaticGcwSnapshot::replacement("rori", 2935404, 1, policeStation));
	EXPECT_EQ(nullptr, VluStaticGcwSnapshot::replacement("rori", 2935404, 0, "object/cell/cell.iff"));
	EXPECT_EQ(nullptr, VluStaticGcwSnapshot::replacement(nullptr, 2935404, 0, policeStation));
	EXPECT_EQ(nullptr, VluStaticGcwSnapshot::replacement("rori", 2935404, 0, nullptr));
}

TEST(StaticGcwSnapshotPolicyTest, SavedOriginalBuildingIsUpgradedButConvertedStateIsNotReset) {
	EXPECT_TRUE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 0, policeStation, true, 0, policeStation));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 0, policeStation, true, 0,
		"object/building/general/vlu_rori_imperial_encampment.iff"));
}

TEST(StaticGcwSnapshotPolicyTest, SavedObjectIdentityAndParentMustMatch) {
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("naboo", 2935404, 0, policeStation, true, 0, policeStation));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935405, 0, policeStation, true, 0, policeStation));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 1, policeStation, true, 0, policeStation));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 0, policeStation, false, 0, policeStation));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 0, policeStation, true, 1, policeStation));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 0, policeStation, true, 0, "object/cell/cell.iff"));
	EXPECT_FALSE(VluStaticGcwSnapshot::shouldUpgradeRestored("rori", 2935404, 0, policeStation, true, 0, nullptr));
}
