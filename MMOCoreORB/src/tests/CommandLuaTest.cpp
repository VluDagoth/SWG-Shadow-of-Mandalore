/*
 * CommandLuaTest.cpp
 *
 *  Created on: 20/10/2013
 *      Author: victor
 */

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "templates/manager/DataArchiveStore.h"
#include "server/zone/managers/objectcontroller/command/CommandConfigManager.h"
#include "server/zone/managers/objectcontroller/command/CommandList.h"
#include "conf/ConfigManager.h"
#include "server/zone/objects/creature/commands/CombatQueueCommand.h"
#include "server/zone/objects/tangible/weapon/VluAnnihilatorPolicy.h"
#include "VluItemUseRepairTest.h"

class CommandLuaTest : public ::testing::Test {
public:
	Vector<uint32> animList;
	Logger logger;
	CommandConfigManager* man;
	CommandList* list;

	CommandLuaTest() : logger("CommandLuaTest") {
		// Perform creation setup here.
		ConfigManager::instance()->loadConfigData();
		DataArchiveStore::instance()->loadTres(ConfigManager::instance()->getTrePath(), ConfigManager::instance()->getTreFiles());
		man = new CommandConfigManager(nullptr);
		list = new CommandList();
	}

	~CommandLuaTest() {
		delete man;
		delete list;
	}

	void SetUp() {
		// Perform setup of common constructs here.
	}

	void TearDown() {
		// Perform clean up of common constructs here.
	}

	void loadAnimList();
};

TEST_F(CommandLuaTest, LoadCommandLuas) {
	man->registerSpecialCommands(list);
	man->loadSlashCommandsFile();

	ASSERT_EQ(CommandConfigManager::ERROR_CODE, 0);
}

TEST(VluLaserEraserWeaponCompatibilityTest, AcceptsEveryStandardRangedCommandFamily) {
	const uint32 laserEraserType = SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON;
	const String laserEraserTemplate = "object/weapon/ranged/heavy/vlu_laser_eraser.iff";

	EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::PISTOLWEAPON, laserEraserType, true, laserEraserTemplate));
	EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::CARBINEWEAPON, laserEraserType, true, laserEraserTemplate));
	EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::RIFLEWEAPON, laserEraserType, true, laserEraserTemplate));
	EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::PISTOLWEAPON |
			SharedWeaponObjectTemplate::CARBINEWEAPON |
			SharedWeaponObjectTemplate::RIFLEWEAPON,
		laserEraserType, true, laserEraserTemplate));
}

TEST(VluAnnihilatorPolicyTest, HeavyApIsExactAndIdempotent) {
	const std::string path = "object/weapon/ranged/heavy/vlu_laser_eraser.iff";
	EXPECT_EQ(3, SharedWeaponObjectTemplate::HEAVY);
	for (int old = 0; old <= 3; ++old)
		EXPECT_EQ(3, VluAnnihilatorPolicy::armorPiercing(path, old));
	EXPECT_EQ(2, VluAnnihilatorPolicy::armorPiercing("object/weapon/ranged/rifle/rifle_flame_thrower.iff", 2));
	EXPECT_EQ(1, VluAnnihilatorPolicy::armorPiercing(path + ".other", 1));
}

TEST(VluAnnihilatorPolicyTest, RenamesOnlyLegacyDefaults) {
	const std::string path = "object/weapon/ranged/heavy/vlu_laser_eraser.iff";
	EXPECT_EQ("The Annihilator", VluAnnihilatorPolicy::displayName(path, "Vlu's Laser Eraser"));
	EXPECT_EQ("The Annihilator (System Generated)", VluAnnihilatorPolicy::displayName(path, "Vlu's Laser Eraser (System Generated)"));
	for (const std::string name : {"", "The Annihilator", "My custom minigun", "Vlu's Laser Eraser - custom"})
		EXPECT_EQ(name, VluAnnihilatorPolicy::displayName(path, name));
	EXPECT_EQ("Vlu's Laser Eraser", VluAnnihilatorPolicy::displayName("unrelated", "Vlu's Laser Eraser"));
}

TEST(VluLaserEraserWeaponCompatibilityTest, IsExactAndPlayerOnly) {
	const uint32 laserEraserType = SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON;
	const String laserEraserTemplate = "object/weapon/ranged/heavy/vlu_laser_eraser.iff";
	const String stockHeavyTemplate = "object/weapon/ranged/rifle/rifle_flame_thrower.iff";

	EXPECT_FALSE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::RIFLEWEAPON, laserEraserType, true, stockHeavyTemplate));
	EXPECT_FALSE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::RIFLEWEAPON, laserEraserType, false, laserEraserTemplate));
	EXPECT_FALSE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::ONEHANDMELEEWEAPON, laserEraserType, true, laserEraserTemplate));
	EXPECT_FALSE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::JEDIWEAPON, laserEraserType, true, laserEraserTemplate));
	EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON, laserEraserType, true, laserEraserTemplate));
	EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(
		SharedWeaponObjectTemplate::PISTOLWEAPON,
		SharedWeaponObjectTemplate::RIFLEWEAPON, true, stockHeavyTemplate));
}

// This ensures that nobody inserts an invalid animation name, or uses an invalid generation type
TEST_F(CommandLuaTest, CheckAnimationCRCS) {
	loadAnimList();

	HashTableIterator<uint32, Reference<QueueCommand*> > iter = list->iterator();

	while (iter.hasNext()) {
		Reference<QueueCommand*> command = iter.getNextValue();

		if (command->isCombatCommand()) {
			CombatQueueCommand* combatCommand = command.castTo<CombatQueueCommand*>();
			uint8 animType = combatCommand->getAnimType();
			String commandName = combatCommand->getQueueCommandName();

			if (animType == CombatQueueCommand::GENERATE_NONE) {
				String anim = combatCommand->getAnimationString();
				if(!anim.isEmpty()) {
					ASSERT_TRUE(animList.contains(anim.hashCode()));
				}
			} else if (animType == CombatQueueCommand::GENERATE_RANGED) {
				String anim = combatCommand->generateAnimation(CombatManager::HIT_HEAD, 50, 25);
				ASSERT_TRUE(anim.endsWith("_light_face"));
				ASSERT_TRUE(animList.contains(anim.hashCode()));

				anim = combatCommand->generateAnimation(CombatManager::HIT_HEAD, 50, 200);
				ASSERT_TRUE(anim.endsWith("_medium_face"));
				ASSERT_TRUE(animList.contains(anim.hashCode()));

				anim = combatCommand->generateAnimation(CombatManager::HIT_BODY, 50, 25);
				ASSERT_TRUE(anim.endsWith("_light"));
				ASSERT_FALSE(anim.contains("_face"));
				ASSERT_TRUE(animList.contains(anim.hashCode()));

				anim = combatCommand->generateAnimation(CombatManager::HIT_BODY, 50, 200);
				ASSERT_TRUE(anim.endsWith("_medium"));
				ASSERT_FALSE(anim.contains("_face"));
				ASSERT_TRUE(animList.contains(anim.hashCode()));
			} else if (animType == CombatQueueCommand::GENERATE_INTENSITY) {
				String anim = combatCommand->generateAnimation(CombatManager::HIT_BODY, 50, 25);
				ASSERT_TRUE(anim.endsWith("_light"));
				ASSERT_FALSE(anim.contains("_face"));
				ASSERT_TRUE(animList.contains(anim.hashCode()));

				anim = combatCommand->generateAnimation(CombatManager::HIT_BODY, 50, 200);
				ASSERT_TRUE(anim.endsWith("_medium"));
				ASSERT_FALSE(anim.contains("_face"));
				ASSERT_TRUE(animList.contains(anim.hashCode()));
			}
		}
	}
}

void CommandLuaTest::loadAnimList() {

	IffStream *stream = DataArchiveStore::instance()->openIffFile("combat/combat_manager.iff");

	ASSERT_TRUE(stream != nullptr);

	stream->openForm('CBTM');
	stream->openForm('0002');
	Chunk *form = nullptr;
	try {
		while((form = stream->openForm('ENTR'))) {
			String str;
			form->getChunk(0)->readString(str);
			animList.add(str.hashCode());
			stream->closeForm('ENTR');
		}
	} catch (...) {
		// end of list throws exception
	}

	stream->closeForm('0002');
	stream->closeForm('CBTM');
	delete stream;
}
