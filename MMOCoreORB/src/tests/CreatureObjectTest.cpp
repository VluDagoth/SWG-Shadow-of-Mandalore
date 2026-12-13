#include "gtest/gtest.h"
#include <cstring>
#include <memory>
#include <new>
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "conf/ConfigManager.h"
#include "server/zone/objects/tangible/terminal/characterbuilder/CharacterBuilderTerminal.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/variables/Ability.h"
#include <vector>

namespace {
// Retain these unmanaged objects until the isolated test process exits. Ghost
// destruction otherwise schedules unrelated asynchronous database-store work.
class BuilderAccessCreatureImplementation : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
	}
};
class BuilderAccessCreature : public CreatureObject {
public:
	explicit BuilderAccessCreature(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new BuilderAccessCreatureImplementation();
		_setImplementation(implementation);
		implementation->attach(this, ghost);
	}
};
struct BuilderAccessFixture {
	Reference<PlayerObject*> ghost = new PlayerObject();
	Reference<CreatureObject*> player = new BuilderAccessCreature(ghost);
	Reference<CharacterBuilderTerminal*> terminal = new CharacterBuilderTerminal();
};
BuilderAccessFixture* builderAccessFixture() {
	static auto* retained = new std::vector<BuilderAccessFixture*>();
	auto* fixture = new BuilderAccessFixture();
	retained->push_back(fixture);
	return fixture;
}
}

TEST(VluCharacterBuilderAccessTest, UnprovisionedTerminalAndNullPlayersFailClosed) {
	auto* fixture = builderAccessFixture();
	EXPECT_FALSE(fixture->terminal->isPrivateStaffSpawn());
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(fixture->player, 20));
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(nullptr, 20));
	fixture->terminal->sendInitialChoices(nullptr);
}

TEST(VluCharacterBuilderAccessTest, PrivateTerminalStillRejectsOrdinaryPlayers) {
	auto* fixture = builderAccessFixture();
	fixture->terminal->authorizePrivateStaffSpawn();
	EXPECT_TRUE(fixture->terminal->isPrivateStaffSpawn());
	EXPECT_FALSE(fixture->ghost->isPrivileged());
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(fixture->player, 20));
	fixture->terminal->sendInitialChoices(fixture->player);
}

TEST(VluCharacterBuilderAccessTest, StaffLevelAloneIsNotAuthorization) {
	auto* fixture = builderAccessFixture();
	fixture->terminal->authorizePrivateStaffSpawn();
	fixture->ghost->setAdminLevel(15);
	EXPECT_FALSE(fixture->ghost->isPrivileged());
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(fixture->player, 20));
}

TEST(VluCharacterBuilderAccessTest, AdminAbilityRequiresStaffLevelAndPrivateTerminal) {
	auto* fixture = builderAccessFixture();
	auto* admin = new Ability("admin");
	fixture->ghost->addAbility(admin, false);
	fixture->ghost->setAdminLevel(6);
	EXPECT_FALSE(fixture->ghost->isPrivileged());
	fixture->terminal->authorizePrivateStaffSpawn();
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(fixture->player, 20));
	fixture->ghost->setAdminLevel(7);
	EXPECT_TRUE(fixture->ghost->isPrivileged());
	// Wrong radial remains rejected even for authorized staff.
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(fixture->player, 19));
	fixture->ghost->removeAbility(admin, false);
	EXPECT_EQ(1, fixture->terminal->handleObjectMenuSelect(fixture->player, 20));
}

namespace {
// Seed reused storage before construction: zero-filled allocator pages hid this
// bug. Inspect object representations so the failing test does not itself read
// an indeterminate float value.
class FormationInitializationProbe : public AiAgentImplementation {
public:
	static void* operator new(std::size_t size) {
		void* storage = ::operator new(size);
		std::memset(storage, 0x5a, size);
		return storage;
	}
	static void operator delete(void* storage) { ::operator delete(storage); }
	uint32 offsetXBits() const {
		uint32 bits;
		std::memcpy(&bits, &formationOffsetX, sizeof(bits));
		return bits;
	}
	uint32 offsetYBits() const {
		uint32 bits;
		std::memcpy(&bits, &formationOffsetY, sizeof(bits));
		return bits;
	}
};
}

TEST(AiAgentFormationTest, ReusedStorageStartsWithZeroFormationOffsets) {
	ConfigManager::instance()->loadConfigData();
	std::unique_ptr<FormationInitializationProbe> agent(new FormationInitializationProbe);
	EXPECT_EQ(0u, agent->offsetXBits());
	EXPECT_EQ(0u, agent->offsetYBits());
}

TEST(AiAgentFormationTest, FreshChaseTracksTargetWithoutChangingHeight) {
	std::unique_ptr<FormationInitializationProbe> agent(new FormationInitializationProbe);
	// Guard before consuming the offsets as floats on the unfixed baseline.
	ASSERT_EQ(0u, agent->offsetXBits());
	ASSERT_EQ(0u, agent->offsetYBits());
	Reference<SceneObject*> target = new SceneObject();
	Reference<CellObject*> firstCell = new CellObject();
	Reference<CellObject*> secondCell = new CellObject();
	agent->setTargetObject(target);
	agent->setFollowState(AiAgent::FOLLOWING);
	for (int step = 0; step < 12; ++step) {
		// Follow the target across exterior, one room and an adjoining room.
		CellObject* cell = step < 4 ? nullptr : (step < 8 ? firstCell.get() : secondCell.get());
		target->setParent(cell, false);
		target->setPosition(-6.f + step, -8.5f, 13.f - step);
		target->setDirection(step * 0.5f);
		ASSERT_EQ(1, agent->setDestination());
		auto next = agent->getNextPosition();
		EXPECT_FLOAT_EQ(target->getPositionX(), next.getPositionX());
		EXPECT_FLOAT_EQ(target->getPositionY(), next.getPositionY());
		EXPECT_FLOAT_EQ(target->getPositionZ(), next.getPositionZ());
		EXPECT_EQ(cell, next.getCell());
	}
	agent->setTargetObject(nullptr);
	target->setParent(nullptr, false);
}

TEST(AiAgentFormationTest, ExplicitPetFormationAndClearRemainSupported) {
	std::unique_ptr<FormationInitializationProbe> agent(new FormationInitializationProbe);
	agent->setFormationOffset(3.f, -6.f);
	float x = 3.f, y = -6.f;
	uint32 xBits, yBits;
	std::memcpy(&xBits, &x, sizeof(xBits));
	std::memcpy(&yBits, &y, sizeof(yBits));
	EXPECT_EQ(xBits, agent->offsetXBits());
	EXPECT_EQ(yBits, agent->offsetYBits());
	agent->clearFormationOffset();
	EXPECT_EQ(0u, agent->offsetXBits());
	EXPECT_EQ(0u, agent->offsetYBits());
}

#include "server/db/MySqlDatabase.h"
#include "server/db/ServerDatabase.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/objects/creature/CreatureObject.h"

namespace server {
namespace zone {
namespace objects {
namespace creature {
namespace test {

class CreatureObjectTest : public ::testing::Test {
protected:
	const String skillWithSneakAbility = "combat_rifleman_speed_03";
	ServerDatabase* database = nullptr;
	Reference<ZoneServer*> zoneServer;
	Reference<Zone*> zone;
	Reference<ZoneProcessServer*> processServer;
	AtomicLong nextObjectId;
public:

	CreatureObjectTest() {
		// Perform creation setup here.
		nextObjectId = 1;
		ConfigManager::instance()->loadConfigData();
		ConfigManager::instance()->setProgressMonitors(false);
		auto configManager = ConfigManager::instance();

		database = new ServerDatabase(configManager);
		zoneServer = new ZoneServer(configManager);
		processServer = new ZoneProcessServer(zoneServer);
		zone = new Zone(processServer, "test_zone");
		zone->createContainerComponent();
		zone->_setObjectID(1);

		CreaturePosture::instance()->loadMovementData();
	}

	~CreatureObjectTest() {
		// Clean up.
		if (database != nullptr) {
			delete database;
			database = nullptr;
		}

		zone = nullptr;
		processServer = nullptr;
		zoneServer = nullptr;
	}

	void SetUp() {
		// Perform setup of common constructs here.
	}

	void TearDown() {
		// Perform clean up of common constructs here.
	}

	Reference<CreatureObject*> createCreatureObject() {
		Reference<CreatureObject*> creature = new CreatureObject();

		creature->setContainerComponent("ContainerComponent");
		creature->setZoneComponent("ZoneComponent");
		creature->_setObjectID(nextObjectId.increment());
		creature->initializeContainerObjectsMap();

		return creature;
	}

	Reference<SkillManager*> getSkillManager() {
		Reference<SkillManager*> skillManager = new SkillManager();
		skillManager->loadLuaConfig();
		skillManager->loadClientData();
		return skillManager;
	}
};

TEST_F(CreatureObjectTest, CreatureObjectDoesNotHaveCoverStateAfterCreation) {
	Reference<CreatureObject*> creature = createCreatureObject();

	EXPECT_EQ(creature->hasState(CreatureState::COVER), false);
}

TEST_F(CreatureObjectTest, CreatureObjectIsImmovableWhenTakingCoverWithoutSneak) {
	Reference<CreatureObject*> creature = createCreatureObject();

	Locker locker(creature);
	creature->setPosture(CreaturePosture::UPRIGHT);
	EXPECT_GT(creature->getSpeedMultiplierMod(), 0.f);

	creature->setCoverState();

	EXPECT_EQ(creature->hasState(CreatureState::COVER), true);
	EXPECT_EQ(creature->getSpeedMultiplierMod(), 0.f);
}

TEST_F(CreatureObjectTest, CreatureObjectCanMoveWhenTakingCoverWithSneak) {
	Reference<CreatureObject*> creature = createCreatureObject();
	Reference<SkillManager*> skillManager = getSkillManager();

	Locker locker(creature);
	creature->setPosture(CreaturePosture::UPRIGHT);

	creature->addSkill(skillManager->getSkill(skillWithSneakAbility));
	EXPECT_GT(creature->getSpeedMultiplierMod(), 0.f);

	creature->setCoverState();

	EXPECT_EQ(creature->hasState(CreatureState::COVER), true);
	EXPECT_GT(creature->getSpeedMultiplierMod(), 0.f);
}

TEST_F(CreatureObjectTest, CreatureObjectTakingCoverBeforeLearningSneakAbility) {
	Reference<CreatureObject*> creature = createCreatureObject();
	Reference<SkillManager*> skillManager = getSkillManager();

	Locker locker(creature);
	creature->setPosture(CreaturePosture::UPRIGHT);

	creature->setCoverState();

	EXPECT_EQ(creature->hasState(CreatureState::COVER), true);
	EXPECT_EQ(creature->getSpeedMultiplierMod(), 0.f);

	creature->addSkill(skillManager->getSkill(skillWithSneakAbility));
	EXPECT_EQ(creature->hasState(CreatureState::COVER), true);
	EXPECT_GT(creature->getSpeedMultiplierMod(), 0.f);
}

TEST_F(CreatureObjectTest, CreatureObjectTakingCoverAfterLoosingSneakAbility) {
	Reference<CreatureObject*> creature = createCreatureObject();
	Reference<SkillManager*> skillManager = getSkillManager();

	Locker locker(creature);
	creature->setPosture(CreaturePosture::UPRIGHT);

	creature->addSkill(skillManager->getSkill(skillWithSneakAbility));
	EXPECT_GT(creature->getSpeedMultiplierMod(), 0.f);

	creature->setCoverState();

	EXPECT_EQ(creature->hasState(CreatureState::COVER), true);
	EXPECT_GT(creature->getSpeedMultiplierMod(), 0.f);

	creature->removeSkill(skillManager->getSkill(skillWithSneakAbility));

	EXPECT_EQ(creature->hasState(CreatureState::COVER), true);
	EXPECT_EQ(creature->getSpeedMultiplierMod(), 0.f);
}

TEST_F(CreatureObjectTest, VerifyCreatureObjectSpeedModifiersForDifferentPostures) {
	Reference<CreatureObject*> creature = createCreatureObject();
	Reference<SkillManager*> skillManager = getSkillManager();

	Locker locker(creature);
	creature->setPosture(CreaturePosture::UPRIGHT);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 1.f);
	creature->setPosture(CreaturePosture::CROUCHED);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.5f);
	creature->setPosture(CreaturePosture::PRONE);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.25f);
	creature->setPosture(CreaturePosture::SNEAKING);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.5f);
	creature->setPosture(CreaturePosture::BLOCKING);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::CLIMBING);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.25f);
	creature->setPosture(CreaturePosture::FLYING);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::LYINGDOWN);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.15f);
	creature->setPosture(CreaturePosture::SITTING);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::SKILLANIMATING);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 1.f);
	creature->setPosture(CreaturePosture::DRIVINGVEHICLE);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::RIDINGCREATURE);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::KNOCKEDDOWN);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::INCAPACITATED);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->setPosture(CreaturePosture::DEAD);
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);

	creature->setPosture(CreaturePosture::UPRIGHT);
	creature->setCoverState();
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.f);
	creature->addSkill(skillManager->getSkill(skillWithSneakAbility));
	EXPECT_FLOAT_EQ(creature->getSpeedMultiplierMod(), 0.125f);
}

}
}
}
}
}
