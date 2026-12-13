#include "gtest/gtest.h"
#include "server/login/account/ClientVersionPolicy.h"

namespace {
using namespace ClientVersionPolicy;

TEST(ClientVersionPolicyTest, MigrationAllowsBothReleaseIdentifiers) {
	EXPECT_TRUE(accepts(migration, "20050408-18:00"));
	EXPECT_TRUE(accepts(migration, "SOM-X64-000001"));
}

TEST(ClientVersionPolicyTest, MigrationRejectsOtherIdentifiers) {
	for (const char* value : {"", "SOM-X64-000000", "SOM-X64-000001 ", "som-x64-000001",
			"20050408-18:01", "SOM-X64-000001+20050408-18:00", "*", "unknown"})
		EXPECT_FALSE(accepts(migration, value)) << value;
}

TEST(ClientVersionPolicyTest, MandatoryAndRollbackRemainExclusive) {
	EXPECT_TRUE(accepts(x64, x64));
	EXPECT_FALSE(accepts(x64, legacy));
	EXPECT_FALSE(accepts(x64, ""));
	EXPECT_TRUE(accepts(legacy, legacy));
	EXPECT_FALSE(accepts(legacy, x64));
	EXPECT_FALSE(accepts(legacy, ""));
}

TEST(ClientVersionPolicyTest, UnrelatedConfigurationsRetainTheirBehavior) {
	EXPECT_TRUE(accepts("custom", "custom"));
	EXPECT_FALSE(accepts("custom", x64));
	EXPECT_FALSE(accepts("custom", legacy));
	EXPECT_TRUE(accepts("", "custom"));
}
}
