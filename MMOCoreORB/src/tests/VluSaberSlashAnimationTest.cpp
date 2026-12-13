#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/commands/SaberSlash1Command.h"
#include "server/zone/objects/creature/commands/SaberSlash2Command.h"

namespace {
class SlashTemplate : public SharedWeaponObjectTemplate {
public:
	SlashTemplate(const char* path, const char* base, uint32 type) {
		setFullTemplateString(path);
		if (base != nullptr)
			loadedDerivedFiles.add(String(base));
		weaponType = type;
	}
};
class SlashWeaponImpl : public WeaponObjectImplementation {
public:
	void attach(DistributedObjectStub* stub, const char* path, const char* base, uint32 type) {
		_setStub(stub);
		serverObjectCRC = String(path).hashCode();
		weaponTemplate = new SlashTemplate(path, base, type);
		templateObject = weaponTemplate;
		minDamage = 123;
		maxDamage = 456;
		useCount = 17;
	}
	bool unchanged() { return minDamage == 123 && maxDamage == 456 && useCount == 17; }
};
class SlashWeapon : public WeaponObject {
public:
	SlashWeaponImpl* impl;
	SlashWeapon(const char* path, const char* base, uint32 type)
		: WeaponObject(DummyConstructorParameter::instance()) {
		impl = new SlashWeaponImpl();
		_setImplementation(impl);
		impl->attach(this, path, base, type);
	}
};
class SlashActorImpl : public CreatureObjectImplementation {
	bool player;
public:
	int postureCommits = 0;
	void attach(DistributedObjectStub* stub, bool isPlayer, WeaponObject* equipped) {
		_setStub(stub);
		player = isPlayer;
		weapon = equipped;
	}
	bool isPlayerCreature() override { return player; }
	void updatePostures(bool immediate) override { ++postureCommits; }
};
class SlashActor : public CreatureObject {
public:
	SlashActorImpl* impl;
	SlashActor(bool player, WeaponObject* weapon = nullptr)
		: CreatureObject(DummyConstructorParameter::instance()) {
		impl = new SlashActorImpl();
		_setImplementation(impl);
		impl->attach(this, player, weapon);
	}
};
class EmptyAnimationCommand : public CombatQueueCommand {
public:
	EmptyAnimationCommand() : CombatQueueCommand("vluMissingAnimationTest", nullptr) {}
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override { return GENERALERROR; }
	String getAnimation(TangibleObject*, TangibleObject*, WeaponObject*, uint8, int) const override { return ""; }
};
const char* lance = "object/weapon/melee/polearm/lance_lightsaber_01.iff";
const char* lanceBase = "object/weapon/melee/polearm/base/shared_lance_lightsaber_base.iff";
}

TEST(VluSaberSlashAnimation, ExactCrashWeaponWorksInBothCommandsWithoutReclassifyingIt) {
	Reference<SlashWeapon*> weapon = new SlashWeapon(lance, lanceBase, SharedWeaponObjectTemplate::POLEARMJEDIWEAPON);
	Reference<SlashActor*> player = new SlashActor(true, weapon);
	SaberSlash1Command first("saberslash1", nullptr);
	SaberSlash2Command second("saberslash2", nullptr);
	EXPECT_FALSE(weapon->isJediPolearmWeapon()); // Reproduce the saved crash ancestry.
	EXPECT_FALSE(weapon->isJediWeapon());
	for (int repeat = 0; repeat < 10; ++repeat) {
		EXPECT_EQ(String("knockdown_polearm_1"), first.getAnimation(player, nullptr, weapon, 0, 100));
		EXPECT_EQ(String("knockdown_polearm_1"), second.getAnimation(player, nullptr, weapon, 0, 100));
		EXPECT_TRUE(weapon->impl->unchanged());
	}
	EXPECT_FALSE(weapon->isJediWeapon());
}

TEST(VluSaberSlashAnimation, AllCraftedStylesKeepPlayerAndNpcAnimations) {
	const char* bases[] = {
		"object/weapon/melee/sword/base/shared_crafted_lightsaber_base.iff",
		"object/weapon/melee/2h_sword/base/shared_crafted_lightsaber_base.iff",
		"object/weapon/melee/polearm/base/shared_crafted_lance_lightsaber_base.iff"
	};
	const char* animations[] = {"knockdown_1hmelee_1", "knockdown_2hmelee_1", "knockdown_polearm_1"};
	const uint32 types[] = {0x2000, 0x4000, 0x8000};
	SaberSlash1Command first("saberslash1", nullptr);
	SaberSlash2Command second("saberslash2", nullptr);
	for (int i = 0; i < 3; ++i) {
		Reference<SlashWeapon*> weapon = new SlashWeapon("object/weapon/vlu_test_crafted.iff", bases[i], types[i]);
		for (bool isPlayer : {false, true}) {
			Reference<SlashActor*> actor = new SlashActor(isPlayer, weapon);
			EXPECT_EQ(String(animations[i]), first.getAnimation(actor, nullptr, weapon, 0, 100));
			EXPECT_EQ(String(animations[i]), second.getAnimation(actor, nullptr, weapon, 0, 100));
			EXPECT_TRUE(weapon->impl->unchanged());
		}
	}
}

TEST(VluSaberSlashAnimation, NonCraftedSwordNeedsMatchingAncestryAndTypeAndPlayer) {
	Reference<SlashWeapon*> weapon = new SlashWeapon("object/weapon/melee/sword/sword_lightsaber_vader.iff",
		"object/weapon/melee/sword/base/shared_lightsaber_base.iff", SharedWeaponObjectTemplate::ONEHANDJEDIWEAPON);
	EXPECT_EQ(String("knockdown_1hmelee_1"), VluSaberSlashAnimation::resolve(true, weapon));
	EXPECT_TRUE(VluSaberSlashAnimation::resolve(false, weapon).isEmpty());
	EXPECT_FALSE(weapon->isJediWeapon());
}

TEST(VluSaberSlashAnimation, WrongTypesNullAndLookalikesAreRejected) {
	for (uint32 type : {0u, 0x80u, 0x2000u, 0x4000u, 0xE000u, 0xFFFFFFFFu}) {
		Reference<SlashWeapon*> weapon = new SlashWeapon(lance, lanceBase, type);
		EXPECT_TRUE(VluSaberSlashAnimation::resolve(true, weapon).isEmpty());
	}
	Reference<SlashWeapon*> nameOnly = new SlashWeapon(lance, nullptr, 0x8000);
	Reference<WeaponObject*> noTemplate = new WeaponObject();
	EXPECT_TRUE(VluSaberSlashAnimation::resolve(true, nameOnly).isEmpty());
	EXPECT_TRUE(VluSaberSlashAnimation::resolve(true, noTemplate).isEmpty());
	EXPECT_TRUE(VluSaberSlashAnimation::resolve(true, nullptr).isEmpty());
}

TEST(VluSaberSlashAnimation, QueueAndNativeAdmissionRejectBeforeCombatSideEffects) {
	Reference<SlashWeapon*> weapon = new SlashWeapon(lance, lanceBase, 0x80);
	Reference<SlashActor*> player = new SlashActor(true, weapon);
	Reference<SlashActor*> defender = new SlashActor(false);
	SaberSlash1Command first("saberslash1", nullptr);
	SaberSlash2Command second("saberslash2", nullptr);
	const uint64 beforeState = player->getStateBitmask();
	for (CombatQueueCommand* command : {static_cast<CombatQueueCommand*>(&first), static_cast<CombatQueueCommand*>(&second)}) {
		EXPECT_EQ(int(QueueCommand::INVALIDWEAPON), command->doQueueCommand(player, 0, ""));
		CreatureAttackData data("", command, 0);
		EXPECT_EQ(-3, CombatManager::instance()->doCombatAction(player, weapon, defender, data));
		EXPECT_EQ(-3, CombatManager::instance()->doCombatAction(player, nullptr, defender, data));
		EXPECT_EQ(beforeState, player->getStateBitmask());
		EXPECT_TRUE(weapon->impl->unchanged());
		EXPECT_EQ(0, defender->impl->postureCommits);
	}
}

TEST(VluSaberSlashAnimation, UnsupportedNpcDoesNotGainAnAttack) {
	Reference<SlashWeapon*> weapon = new SlashWeapon(lance, lanceBase, 0x8000);
	Reference<SlashActor*> npc = new SlashActor(false, weapon);
	Reference<SlashActor*> defender = new SlashActor(true);
	SaberSlash2Command command("saberslash2", nullptr);
	EXPECT_TRUE(command.getAnimation(npc, defender, weapon, 0, 100).isEmpty());
	EXPECT_EQ(int(QueueCommand::INVALIDWEAPON), command.doQueueCommand(npc, 0, ""));
	CreatureAttackData data("", &command, 0);
	EXPECT_EQ(-3, CombatManager::instance()->doCombatAction(npc, weapon, defender, data));
}

TEST(VluSaberSlashAnimation, MissingAnimationIsNonfatalAndCommitsDefenderPosture) {
	Reference<SlashActor*> attacker = new SlashActor(true);
	Reference<SlashActor*> defender = new SlashActor(false);
	EmptyAnimationCommand command;
	CreatureAttackData data("", &command, 0);
	CombatManager::instance()->broadcastCombatAction(attacker, defender, nullptr, data, 100, 1, 0);
	EXPECT_EQ(1, defender->impl->postureCommits);
	EXPECT_EQ(0, attacker->impl->postureCommits);
}

TEST(VluSaberSlashAnimation, AdmissionGuardIsLimitedToTheTwoSlashCommands) {
	EXPECT_TRUE(VluSaberSlashAnimation::isCommand(STRING_HASHCODE("saberslash1")));
	EXPECT_TRUE(VluSaberSlashAnimation::isCommand(STRING_HASHCODE("saberslash2")));
	EXPECT_FALSE(VluSaberSlashAnimation::isCommand(STRING_HASHCODE("defaultattack")));
	EXPECT_FALSE(VluSaberSlashAnimation::isCommand(STRING_HASHCODE("saberhit")));
}
