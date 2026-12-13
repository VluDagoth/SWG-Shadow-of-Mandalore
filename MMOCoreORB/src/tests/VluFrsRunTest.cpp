#include "gtest/gtest.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/skill/SkillManager.h"
#include <vector>

namespace {
class FrsRunSkill : public Skill {
public:
	FrsRunSkill(const String& name, bool hasCommand) {
		skillName = name;
		if (hasCommand) commands.add("forceRun3");
	}
};
class FrsRunPlayerImpl : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost, const String& name, bool hasCommand) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		skillList.add(new FrsRunSkill(name, hasCommand), nullptr);
	}
	bool isPlayerCreature() override { return true; }
};
class FrsRunPlayer : public CreatureObject {
public:
	FrsRunPlayer(PlayerObject* ghost, const String& name, bool hasCommand) : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new FrsRunPlayerImpl();
		_setImplementation(implementation);
		implementation->attach(this, ghost, name, hasCommand);
	}
};
void registerAbility() {
	Lua lua; lua.init();
	ASSERT_TRUE(lua.runString(R"(
		frsRunRegistry = {
			skillName='vlu_frs_run_test_registry', parentName='', graphType=0,
			godOnly=0, title=0, profession=0, hidden=0, searchable=0,
			moneyRequired=0, pointsRequired=0, skillsRequiredCount=0,
			skillsRequired={}, preclusionSkills={}, xpType='', xpCost=0, xpCap=0,
			missionsRequired={}, apprenticeshipsRequired=0, statsRequired={},
			speciesRequired={}, jediStateRequired=0, skillAbility={},
			commands={'forceRun3','forceRun2'}, skillModifiers={},
			schematicsGranted={}, schematicsRevoked={}
		}
	)"));
	auto definition = lua.getGlobalObject("frsRunRegistry");
	SkillManager::instance()->loadSkill(&definition);
	definition.pop();
}
struct Fixture {
	PlayerObject* ghost = new PlayerObject();
	CreatureObject* player;
	Fixture(const String& name, bool hasCommand = true):player(new FrsRunPlayer(ghost, name, hasCommand)) {
		static auto* kept = new std::vector<Reference<SceneObject*>>();
		kept->push_back(ghost); kept->push_back(player);
	}
};
}

TEST(VluFrsRun, BothCouncilsReceiveNewCommandWithoutLosingExistingAbilities) {
	registerAbility();
	for (const char* name : {"force_rank_light_rank_08", "force_rank_dark_rank_08"}) {
		Fixture f(name);
		SkillManager::instance()->addAbility(f.ghost, "forceRun2", false);
		EXPECT_FALSE(f.ghost->hasAbility("forceRun3"));
		for (int login = 0; login < 3; ++login) {
			SkillManager::instance()->grantFrsRankEightForceRun(f.player);
			EXPECT_TRUE(f.ghost->hasAbility("forceRun3"));
			EXPECT_TRUE(f.ghost->hasAbility("forceRun2"));
		}
	}
}

TEST(VluFrsRun, LowerRanksAndMissingCandidateSkillDataDoNotReceiveGrant) {
	registerAbility();
	for (const char* name : {"force_rank_light_rank_07", "force_rank_dark_rank_07", "combat_bountyhunter_master"}) {
		Fixture f(name);
		SkillManager::instance()->grantFrsRankEightForceRun(f.player);
		EXPECT_FALSE(f.ghost->hasAbility("forceRun3"));
	}
	Fixture stale("force_rank_light_rank_08", false);
	SkillManager::instance()->grantFrsRankEightForceRun(stale.player);
	EXPECT_FALSE(stale.ghost->hasAbility("forceRun3"));
	SkillManager::instance()->grantFrsRankEightForceRun(nullptr);
}

TEST(VluFrsRun, ExistingGrantFromAnotherLegitimateSourceIsNotRemoved) {
	registerAbility();
	Fixture f("force_discipline_enhancements_master");
	SkillManager::instance()->addAbility(f.ghost, "forceRun3", false);
	SkillManager::instance()->grantFrsRankEightForceRun(f.player);
	EXPECT_TRUE(f.ghost->hasAbility("forceRun3"));
}
