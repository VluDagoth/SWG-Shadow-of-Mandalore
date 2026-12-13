#include "gtest/gtest.h"
#include "server/zone/objects/intangible/PetCallFactionPolicy.h"

using PetCallFactionPolicy::requiresDeclaration;

TEST(PetCallFaction, NpcAllegiancesDoNotRequirePlayerDeclaration) {
	for (const char* faction : {"death_watch", "black_sun"}) {
		const uint32 crc = String(faction).hashCode();
		EXPECT_TRUE(PetCallFactionPolicy::isNpcAllegiance(crc));
		for (bool factionPet : {false, true}) {
			EXPECT_FALSE(requiresDeclaration(crc, faction, factionPet));
			EXPECT_FALSE(requiresDeclaration(crc, "", factionPet));
		}
	}
}

TEST(PetCallFaction, ExistingCompanionsRemainCallableAfterOwnerFactionWasCopied) {
	for (const char* source : {"death_watch", "black_sun"}) {
		for (uint32 copied : {uint32(0), String("imperial").hashCode(), String("rebel").hashCode()})
			EXPECT_FALSE(requiresDeclaration(copied, source, false));
	}
}

TEST(PetCallFaction, RecruiterPetsKeepImperialAndRebelRestrictions) {
	for (const char* faction : {"imperial", "rebel"}) {
		const uint32 crc = String(faction).hashCode();
		EXPECT_FALSE(PetCallFactionPolicy::isNpcAllegiance(crc));
		for (const char* source : {"", "imperial", "rebel", "death_watch", "black_sun"})
			EXPECT_TRUE(requiresDeclaration(crc, source, true));
	}
}

TEST(PetCallFaction, UnrelatedCompanionsAndUnknownTemplatesKeepPriorPolicy) {
	for (const char* faction : {"imperial", "rebel", "hutt", "nightsister"}) {
		const uint32 crc = String(faction).hashCode();
		EXPECT_TRUE(requiresDeclaration(crc, "", false));
		EXPECT_TRUE(requiresDeclaration(crc, "hutt", false));
		EXPECT_TRUE(requiresDeclaration(crc, "nightsister", false));
	}
}

TEST(PetCallFaction, NeutralPetsRemainCallable) {
	for (bool factionPet : {false, true})
		for (const char* source : {"", "imperial", "rebel", "death_watch", "black_sun"})
			EXPECT_FALSE(requiresDeclaration(0, source, factionPet));
}
