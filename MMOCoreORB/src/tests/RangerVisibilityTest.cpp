#include "gtest/gtest.h"
#include "server/zone/objects/creature/buffs/RangerVisibility.h"

namespace {
class VisibilityBuffList : public BuffList {
public:
	void insert(Buff* buff) { buffList.put(buff->getBuffCRC(), buff); }
};
class VisibilityPlayerImpl : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	bool isPlayerCreature() override { return true; }
	void replaceBuffs(Buff* buff) {
		VisibilityBuffList replacement;
		if (buff != nullptr) replacement.insert(buff);
		creatureBuffs = replacement;
	}
};
class VisibilityPlayer : public CreatureObject {
public:
	VisibilityPlayer() : CreatureObject(DummyConstructorParameter::instance()) {
		auto impl = new VisibilityPlayerImpl();
		_setImplementation(impl);
		impl->attach(this);
	}
	void replaceBuffs(Buff* buff) {
		static_cast<VisibilityPlayerImpl*>(_getImplementation())->replaceBuffs(buff);
	}
};
}

TEST(RangerVisibility, OnlyExactRangerBuffHidesPlayer) {
	Reference<VisibilityPlayer*> player = new VisibilityPlayer();
	Reference<CreatureObject*> viewer = new CreatureObject();
	EXPECT_FALSE(RangerVisibility::concealed(nullptr));
	EXPECT_FALSE(RangerVisibility::hiddenFrom(player, viewer));
	Reference<Buff*> scent = new Buff(player, STRING_HASHCODE("skill_buff_mask_scent_self"), 60, BuffType::SKILL);
	player->replaceBuffs(scent);
	EXPECT_FALSE(RangerVisibility::hiddenFrom(player, viewer));
	Reference<Buff*> conceal = new Buff(player, STRING_HASHCODE("skill_buff_mask_scent"), 60, BuffType::SKILL);
	player->replaceBuffs(conceal);
	EXPECT_TRUE(RangerVisibility::hiddenFrom(player, viewer));
	EXPECT_FALSE(RangerVisibility::hiddenFrom(player, player));
	EXPECT_FALSE(player->isInvisible());
	player->replaceBuffs(nullptr);
	EXPECT_FALSE(RangerVisibility::hiddenFrom(player, viewer));
}

TEST(RangerVisibility, EquipmentIsHiddenFromOthersButNotOwner) {
	Reference<VisibilityPlayer*> player = new VisibilityPlayer();
	Reference<CreatureObject*> viewer = new CreatureObject();
	Reference<SceneObject*> pack = new SceneObject();
	Reference<SceneObject*> item = new SceneObject();
	pack->setParent(player, false);
	item->setParent(pack, false);
	Reference<Buff*> conceal = new Buff(player, STRING_HASHCODE("skill_buff_mask_scent"), 60, BuffType::SKILL);
	player->replaceBuffs(conceal);
	EXPECT_TRUE(RangerVisibility::hiddenFrom(item, viewer));
	EXPECT_FALSE(RangerVisibility::hiddenFrom(item, player));
	player->replaceBuffs(nullptr);
	EXPECT_FALSE(RangerVisibility::hiddenFrom(item, viewer));
	item->setParent(nullptr, false);
	pack->setParent(nullptr, false);
}

TEST(RangerVisibility, RefreshWithoutZoneAndAdminStateAreSafe) {
	RangerVisibility::refresh(nullptr);
	Reference<VisibilityPlayer*> player = new VisibilityPlayer();
	player->setInvisible(true);
	RangerVisibility::refresh(player);
	EXPECT_TRUE(player->isInvisible());
	EXPECT_FALSE(RangerVisibility::concealed(player));
}
