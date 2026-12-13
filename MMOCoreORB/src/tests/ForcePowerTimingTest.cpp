#include "gtest/gtest.h"
#include <climits>
#include "server/zone/objects/creature/VluPercentageSafety.h"
#include "server/zone/objects/creature/damageovertime/DamageOverTime.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/objects/creature/commands/ForcePowersQueueCommand.h"

namespace {
class TimingCreatureImplementation : public CreatureObjectImplementation {
	bool player;
public:
	explicit TimingCreatureImplementation(bool isPlayer) : player(isPlayer) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	bool isPlayerCreature() override { return player; }
};

class TimingCreature : public CreatureObject {
public:
	explicit TimingCreature(bool player) : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new TimingCreatureImplementation(player);
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class TimingCommand : public ForcePowersQueueCommand {
public:
	explicit TimingCommand(float duration) : ForcePowersQueueCommand("forceTimingFixture", nullptr) {
		speed = duration;
	}
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override {
		return SUCCESS;
	}
};

class PercentageWeaponImplementation : public WeaponObjectImplementation {
public:
	void attach(DistributedObjectStub* stub, PowerupObject* pup) {
		_setStub(stub);
		powerupObject = pup;
	}
};
class PercentageWeapon : public WeaponObject {
public:
	explicit PercentageWeapon(PowerupObject* pup) : WeaponObject(DummyConstructorParameter::instance()) {
		auto implementation = new PercentageWeaponImplementation();
		_setImplementation(implementation);
		implementation->attach(this, pup);
	}
};
}

TEST(ForcePowerTimingTest, PlayerTargetsUseSameTimingAsPve) {
	Reference<TimingCreature*> player = new TimingCreature(true);
	Reference<TimingCreature*> opponent = new TimingCreature(true);
	Reference<TimingCreature*> npc = new TimingCreature(false);
	for (float speed : {0.1f, 1.f, 2.f, 3.f, 6.f}) {
		TimingCommand command(speed);
		float expected = Math::max(0.5f, speed * 0.5f);
		EXPECT_FLOAT_EQ(expected, command.getCommandDurationForTarget(player, opponent, ""));
		EXPECT_FLOAT_EQ(expected, command.getCommandDurationForTarget(player, npc, ""));
		EXPECT_FLOAT_EQ(expected, command.getCommandDurationForTarget(player, nullptr, ""));
		EXPECT_FLOAT_EQ(expected, command.getCommandDuration(player, ""));
	}
}

TEST(VluPercentageSafetyTest, ReductionSaturatesWithoutReversingOrCappingPenalties) {
	for (int percent : {0, 25, 45, 99, 100, 101, 115, 200, 1000, INT_MAX}) {
		const float fraction = VluPercentageSafety::remainingFraction(percent);
		EXPECT_GE(fraction, 0.f);
		EXPECT_LE(fraction, 1.f);
		if (percent < 100)
			EXPECT_FLOAT_EQ(1.f - percent / 100.f, fraction);
		else
			EXPECT_FLOAT_EQ(0.f, fraction);
		const uint32 damage = 2000 * fraction;
		EXPECT_LE(damage, 2000u);
	}
	EXPECT_FLOAT_EQ(1.25f, VluPercentageSafety::remainingFraction(-25));
}

TEST(VluPercentageSafetyTest, ExpiredOrOverReducedDotCannotWrapDuration) {
	for (float multiplier : {-1.f, 0.f, .5f}) {
		DamageOverTime dot;
		dot.setExpires(Time((uint32)0));
		dot.multiplyDuration(multiplier);
		Time now;
		EXPECT_LE(dot.getExpires().getMiliTime(), now.getMiliTime());
	}
}

TEST(VluPercentageSafetyTest, ActualPowerupCostsCannotBecomeNegative) {
	for (int percent : {0, 25, 99, 100, 101, 200, 1000}) {
		Reference<PowerupObject*> pup = new PowerupObject();
		for (const char* stat : {"healthAttackCost", "actionAttackCost", "mindAttackCost"})
			pup->addPowerupStat(stat, stat, stat, percent);
		Reference<WeaponObject*> weapon = new PercentageWeapon(pup);
		weapon->setHealthAttackCost(100);
		weapon->setActionAttackCost(100);
		weapon->setMindAttackCost(100);
		const int expected = Math::max(0.f, 100.f - 100.f * (percent / 100.f));
		EXPECT_EQ(expected, weapon->getHealthAttackCost(true));
		EXPECT_EQ(expected, weapon->getActionAttackCost(true));
		EXPECT_EQ(expected, weapon->getMindAttackCost(true));
		EXPECT_EQ(100, weapon->getHealthAttackCost(false));
	}
}

TEST(ForcePowerTimingTest, OverOneHundredHasteNeverCreatesNegativeCommandTime) {
	for (int haste : {100, 101, 115, 200, 1000}) {
		Reference<TimingCreature*> player = new TimingCreature(true);
		Reference<TimingCreature*> npc = new TimingCreature(false);
		player->addSkillMod(SkillModManager::BUFF, "combat_haste", haste, false);
		npc->addSkillMod(SkillModManager::BUFF, "combat_haste", haste, false);
		TimingCommand command(3.f);
		EXPECT_FLOAT_EQ(0.5f, command.getCommandDuration(player, ""));
		EXPECT_FLOAT_EQ(0.f, command.getCommandDuration(npc, ""));
		EXPECT_EQ(haste, player->getSkillMod("combat_haste"));
	}
}

TEST(ForcePowerTimingTest, HasteCannotCrossPlayerFloorAndNpcTimingIsUnchanged) {
	Reference<TimingCreature*> player = new TimingCreature(true);
	Reference<TimingCreature*> opponent = new TimingCreature(true);
	Reference<TimingCreature*> npc = new TimingCreature(false);
	player->addSkillMod(SkillModManager::BUFF, "combat_haste", 90, false);
	npc->addSkillMod(SkillModManager::BUFF, "combat_haste", 90, false);
	TimingCommand command(3.f);
	EXPECT_FLOAT_EQ(0.5f, command.getCommandDurationForTarget(player, opponent, ""));
	EXPECT_FLOAT_EQ(0.5f, command.getCommandDurationForTarget(player, npc, ""));
	EXPECT_NEAR(0.3f, command.getCommandDurationForTarget(npc, player, ""), 0.00001f);
	EXPECT_FLOAT_EQ(3.f, command.getCommandDurationForTarget(nullptr, player, ""));
}
