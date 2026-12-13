#include "server/zone/objects/creature/commands/JediDiscipline.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/objects/tangible/component/lightsaber/JediCrystal.h"
#include "server/zone/objects/creature/commands/CombatQueueCommand.h"
// Native isolated interaction tests. Requires the candidate content's scripts
// in the scratch working directory; no live database or server is used.
#include "server/zone/objects/creature/commands/ApplyPowerupCommand.h"
#include "server/zone/objects/tangible/components/WeaponObjectMenuComponent.h"
#include "server/zone/objects/tangible/components/generic/LootSchematicMenuComponent.h"
#include "server/zone/objects/player/sui/callbacks/HeavyWeaponPowerupSuiCallback.h"
#include "server/zone/managers/crafting/schematicmap/SchematicMap.h"
#include "templates/tangible/LootSchematicTemplate.h"
#include "templates/manager/TemplateManager.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include "server/zone/packets/ui/SuiEventNotificationCallback.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/combat/CreatureAttackData.h"

namespace VluItemUseTests {
class TestSkill : public Skill {
public:
	TestSkill(const String& name = "crafting_weaponsmith_master") { skillName = name; }
};
class PlayerImpl : public CreatureObjectImplementation {
public:
	Reference<Skill*> ownedSkill;
	bool playerStatus = true;
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	bool isPlayerCreature() override { return playerStatus; }
	void addArmor(int slot, ArmorObject* armor) { wearablesVector.addArmor(slot, armor); }
	void master() { ownedSkill = new TestSkill(); skillList.add(ownedSkill, nullptr); }
	void skill(const String& name) { Reference<Skill*> value = new TestSkill(name); skillList.add(value, nullptr); }
	void fixtureFaction(uint32 value) { faction = value; } // No world/active-area notifications in isolated fixtures.
};
class Player : public CreatureObject {
public:
	PlayerImpl* impl;
	Player() : CreatureObject(DummyConstructorParameter::instance()) {
		impl = new PlayerImpl(); _setImplementation(impl); impl->attach(this);
	}
};
class GhostImpl : public PlayerObjectImplementation {
public:
	GhostImpl() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class Ghost : public PlayerObject {
public:
	Ghost() : PlayerObject(DummyConstructorParameter::instance()) {
		auto impl = new GhostImpl(); _setImplementation(impl); impl->attach(this);
	}
};
#define VLU_TEST_OBJECT(Name, Base) \
class Name##Impl : public Base##Implementation { \
public: void attach(DistributedObjectStub* stub) { _setStub(stub); } \
}; \
class Name : public Base { \
public: Name() : Base(DummyConstructorParameter::instance()) { \
auto impl = new Name##Impl(); _setImplementation(impl); impl->attach(this); } \
};
VLU_TEST_OBJECT(Item, TangibleObject)
VLU_TEST_OBJECT(Powerup, PowerupObject)
VLU_TEST_OBJECT(Draft, DraftSchematic)
VLU_TEST_OBJECT(SaberCrystal, LightsaberCrystalComponent)
VLU_TEST_OBJECT(Armor, ArmorObject)
#undef VLU_TEST_OBJECT
class WeaponImpl : public WeaponObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void kinetic() { damageType = SharedWeaponObjectTemplate::KINETIC; armorPiercing = 1; }
	void energy() { damageType = SharedWeaponObjectTemplate::ENERGY; armorPiercing = 1; }
	void lightPiercing() { armorPiercing = SharedWeaponObjectTemplate::LIGHT; }
};
class Weapon : public WeaponObject {
public:
	WeaponImpl* impl;
	Weapon() : WeaponObject(DummyConstructorParameter::instance()) {
		impl = new WeaponImpl(); _setImplementation(impl); impl->attach(this);
	}
};
class ConditionCommand : public CombatQueueCommand {
public:
	ConditionCommand(const String& name, ZoneProcessServer* server) : CombatQueueCommand(name, server) {}
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override { return SUCCESS; }
};
class ConditionCombat : public CombatManager {
public:
	using CombatManager::getArmorReduction;
};
static ConditionCombat& conditionCombat() { static ConditionCombat value; return value; }

// Install the actual loaded recipe into the normal lookup without initializing
// the production database. The learning/menu code itself is not substituted.
template<class Tag, typename Tag::type member> struct Access {
	friend typename Tag::type getMember(Tag) { return member; }
};
struct RecipeMap {
	using type = VectorMap<uint32, Reference<DraftSchematic*>> SchematicMap::*;
	friend type getMember(RecipeMap);
};
template struct Access<RecipeMap, &SchematicMap::schematicCrcMap>;
struct PacketArguments {
	using type = Vector<UnicodeString> SuiEventNotificationCallback::*;
	friend type getMember(PacketArguments);
};
template struct Access<PacketArguments, &SuiEventNotificationCallback::arguments>;

class Interaction : public ::testing::Test {
protected:
	uint64 nextID = 9880000;
	Reference<Player*> player;
	Reference<Ghost*> ghost;
	Reference<Item*> inventory;
	static void SetUpTestSuite() {
		ConfigManager::instance()->loadConfigData();
		if (TemplateManager::instance()->loadedTemplatesCount == 0)
			TemplateManager::instance()->loadLuaTemplates();
	}
	template<class T> Reference<T*> object(const char* path) {
		Reference<T*> result = new T();
		result->_setObjectID(++nextID);
		result->initializeContainerObjectsMap();
		auto data = TemplateManager::instance()->getTemplate(String(path).hashCode());
		EXPECT_NE(nullptr, data) << path;
		if (data != nullptr) {
			result->setServerObjectCRC(String(path).hashCode());
			result->loadTemplateData(data);
			// Avoid the localized-name database in this DB-free fixture.
			// Buildings update their sign through StringIdManager; leave their
			// template name alone in this database-free interaction fixture.
			if (!result->isBuildingObject())
				result->setCustomObjectName(UnicodeString("Vlu test item"), false);
			result->createComponents();
			// Object category and menu come from the real Lua + extracted client
			// IFF/DERV chain. Never override them: that hid the Annihilator bug.
		}
		return result;
	}
	void put(SceneObject* item) {
		item->setParent(inventory, false);
		item->setContainmentType(-1);
		inventory->getContainerObjects()->put(item->getObjectID(), item);
	}
	void SetUp() override {
		player = new Player(); player->_setObjectID(++nextID);
		player->setContainerComponent("PlayerContainerComponent");
		ghost = new Ghost(); ghost->_setObjectID(++nextID);
		ghost->getPermissionGroups()->put("player");
		ghost->setParent(player, false);
		player->getSlottedObjects()->put("ghost", ghost.get());
		inventory = object<Item>("object/tangible/inventory/character_inventory.iff");
		inventory->setParent(player, false);
		inventory->getContainerPermissionsForUpdate()->setOwner(player->getObjectID());
		player->getSlottedObjects()->put("inventory", inventory.get());
	}
};

TEST_F(Interaction, JediAttunedAndSyntheticCrystalsRetainDistinctContributions) {
	const char* variants[]={"attuned_crystal","attuned_twin_crystal","synthetic_red","synthetic_superior",
		"synthetic_twin","synthetic_ultimate","synthetic_superior_twin"};
	int previous=0;
	for(int i=0;i<7;++i) {
		String path=String(JediCrystal::directory)+variants[i]+".iff";
		auto crystal=object<SaberCrystal>(path.toCharArray());
		ASSERT_EQ(i+1,JediCrystal::kind(crystal->getServerObjectCRC()));
		crystal->setColor(i<2 ? 4 : 0);
		crystal->generateCrystalStats();
		EXPECT_TRUE(JediCrystal::hasStats(crystal.get()));
		EXPECT_TRUE(crystal->isNoTrade());
		EXPECT_GT(crystal->getDamage(),previous);
		EXPECT_LT(crystal->getAttackSpeed(),0.f);
		EXPECT_FLOAT_EQ(i==0 ? -25.f : i==1 ? -30.f : -8.f,crystal->getForceCost());
		previous=crystal->getDamage();
		crystal->validateCrystalStats();
		EXPECT_EQ(previous,crystal->getDamage());
	}
}

TEST_F(Interaction, JediMindTrickProtectsOnlyItsCasterAndUsesTrainedAlignment) {
	auto other=new Player();
	Reference<Player*> victim=other;
	other->_setObjectID(++nextID);
	EXPECT_EQ(JediDiscipline::Side::Uncommitted,JediDiscipline::alignment(player));
	player->impl->skill("jedi_light_side_journeyman_novice");
	EXPECT_EQ(1,JediDiscipline::tier(player,JediDiscipline::Side::Light));
	player->impl->skill("jedi_light_side_journeyman_master");
	EXPECT_EQ(2,JediDiscipline::tier(player,JediDiscipline::Side::Light));
	player->impl->skill("jedi_light_side_master_master");
	EXPECT_EQ(3,JediDiscipline::tier(player,JediDiscipline::Side::Light));
	EXPECT_EQ(0,JediDiscipline::tier(player,JediDiscipline::Side::Dark));
	String key="jediMindTrick:" + String::valueOf(player->getObjectID());
	other->updateCooldownTimer(key,30000);
	EXPECT_TRUE(JediDiscipline::mindTricked(other,player));
	EXPECT_FALSE(JediDiscipline::mindTricked(player,other));
	EXPECT_FALSE(CombatManager::instance()->startCombat(other,player,false,false));
	other->updateCooldownTimer(key,0);
	EXPECT_FALSE(JediDiscipline::mindTricked(other,player));
}

TEST_F(Interaction, BunkerCannonsCarryDistinctDualEffectsAndKeepAnnihilatorHandling) {
	for (const bool ash : {true, false}) {
		const char* path = ash ? "object/weapon/ranged/heavy/ash_battery_rotary_cannon.iff"
			: "object/weapon/ranged/heavy/garrison_zero_repeater.iff";
		auto gun = object<Weapon>(path);
		ASSERT_EQ(2, gun->getNumberOfDots());
		EXPECT_EQ(SharedWeaponObjectTemplate::HEAVY, gun->getArmorPiercing());
		EXPECT_EQ(ash ? SharedWeaponObjectTemplate::HEAT : SharedWeaponObjectTemplate::BLAST, gun->getDamageType());
		EXPECT_FLOAT_EQ(ash ? 19000.f : 16000.f, gun->getMinDamage(false));
		EXPECT_FLOAT_EQ(ash ? 31000.f : 26000.f, gun->getMaxDamage(false));
		EXPECT_FLOAT_EQ(ash ? 1.55f : 1.15f, gun->getAttackSpeed(false));
		EXPECT_TRUE(CombatQueueCommand::isWeaponTypeCompatible(SharedWeaponObjectTemplate::RIFLEWEAPON,
			SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON, true, path));
		for (int effect = 0; effect < 2; ++effect) {
			EXPECT_EQ(effect == 0 ? 3 : 4, gun->getDotType(effect));
			EXPECT_EQ(effect == 0 ? CreatureAttribute::HEALTH : CreatureAttribute::MIND, gun->getDotAttribute(effect));
			EXPECT_EQ(effect == 0 ? (ash ? 1800 : 1000) : (ash ? 1100 : 1500), gun->getDotStrength(effect));
			EXPECT_EQ(500, gun->getDotDuration(effect));
			EXPECT_EQ(100, gun->getDotPotency(effect));
			EXPECT_EQ(9999, gun->getDotUses(effect));
		}
	}
	auto original = object<Weapon>("object/weapon/ranged/heavy/vlu_laser_eraser.iff");
	EXPECT_EQ(0, original->getNumberOfDots());
}

TEST_F(Interaction, ActualHeavyMenuAndWireResponseApplyRealInventoryPowerup) {
	for (const char* path : {"object/weapon/ranged/heavy/vlu_laser_eraser.iff",
			"object/weapon/ranged/rifle/rifle_flame_thrower.iff",
			"object/weapon/ranged/heavy/heavy_particle_beam.iff"}) {
		auto weapon = object<Weapon>(path); put(weapon);
		ASSERT_TRUE(weapon->isSpecialHeavyWeapon() || weapon->isHeavyWeapon()) << path;
		auto pup = object<Powerup>("object/tangible/powerup/weapon/ranged.iff"); put(pup);
		pup->setType("ranged"); pup->setUses(1000);
		pup->addPowerupStat("maxDamage", "test", "test", 10.f);
		const float before = weapon->getMaxDamage(false);
		ObjectMenuResponse response(player, weapon->getObjectID(), 1);
		weapon->fillObjectMenuResponse(&response, player);
		ASSERT_NE(nullptr, response.getRadialItemByRadialID(111)) << path;
		weapon->handleObjectMenuSelect(player, 111);
		auto box = ghost->getSuiBoxFromWindowType(0).castTo<SuiListBox*>();
		ASSERT_NE(nullptr, box.get()) << path;
		ASSERT_EQ(1, box->getMenuSize());
		ASSERT_EQ(pup->getObjectID(), box->getMenuObjectID(0));
		ASSERT_NE(nullptr, box->getCallback());
		// Serialize the response fields requested by SuiListBox, then use the
		// real network parser. Caption follows row; it is NOT the selection.
		Message wire;
		wire.insertInt(box->getBoxID()); wire.insertInt(0);
		wire.insertInt(2); wire.insertInt(0);
		wire.insertUnicode(UnicodeString("0"));
		wire.insertUnicode(UnicodeString("Apply Ranged Powerup"));
		wire.setOffset(0);
		SuiEventNotificationCallback packet(nullptr, nullptr);
		packet.parse(&wire);
		auto& args = packet.*getMember(PacketArguments{});
		ASSERT_EQ(2, args.size());
		box->getCallback()->run(player, box, 0, &args);
		ASSERT_TRUE(weapon->hasPowerup()) << path;
		EXPECT_GT(weapon->getMaxDamage(), before);
		EXPECT_EQ(nullptr, pup->getParent().get().get());
		EXPECT_EQ(1000, pup->getUses());
		weapon->decreasePowerupUses(player);
		EXPECT_EQ(999, pup->getUses());
		ObjectMenuResponse powered(player, weapon->getObjectID(), 2);
		weapon->fillObjectMenuResponse(&powered, player);
		EXPECT_EQ(nullptr, powered.getRadialItemByRadialID(111));
		EXPECT_NE(nullptr, powered.getRadialItemByRadialID(71));
		ghost->removeSuiBox(box->getBoxID());
	}
}

TEST_F(Interaction, HeavyCallbackRejectsCancelledMalformedAndStaleSelections) {
	auto weapon = object<Weapon>("object/weapon/ranged/heavy/vlu_laser_eraser.iff"); put(weapon);
	auto pup = object<Powerup>("object/tangible/powerup/weapon/ranged.iff"); put(pup);
	pup->setType("ranged"); pup->setUses(1000);
	Reference<SuiListBox*> box = new SuiListBox(player);
	box->setUsingObject(weapon); box->addMenuItem("Test powerup", pup->getObjectID());
	HeavyWeaponPowerupSuiCallback callback(nullptr);
	Vector<UnicodeString> args; args.add(UnicodeString("0")); args.add(UnicodeString("Apply Ranged Powerup"));
	callback.run(player, box, 1, &args);
	EXPECT_FALSE(weapon->hasPowerup());
	for (const char* invalid : {"", "-1", "1", "9999999", "abc", "false"}) {
		args.set(0, UnicodeString(invalid)); args.set(1, UnicodeString("0"));
		callback.run(player, box, 0, &args);
		EXPECT_FALSE(weapon->hasPowerup());
	}
	args.set(0, UnicodeString("0")); args.set(1, UnicodeString("Apply Ranged Powerup"));
	pup->setParent(nullptr, false);
	callback.run(player, box, 0, &args);
	EXPECT_FALSE(weapon->hasPowerup());
	put(pup); inventory->getContainerObjects()->drop(pup->getObjectID());
	callback.run(player, box, 0, &args);
	EXPECT_FALSE(weapon->hasPowerup());
	put(pup); weapon->setParent(nullptr, false);
	callback.run(player, box, 0, &args);
	EXPECT_FALSE(weapon->hasPowerup());
}

TEST_F(Interaction, RangedPowerupActuallyChangesHeavyDamageAndCannotStack) {
	for (const char* path : {"object/weapon/ranged/heavy/vlu_laser_eraser.iff",
			"object/weapon/ranged/rifle/rifle_flame_thrower.iff"}) {
		auto weapon = object<Weapon>(path); put(weapon);
		auto pup = object<Powerup>("object/tangible/powerup/weapon/ranged.iff"); put(pup);
		pup->setType("ranged"); pup->setUses(1000);
		pup->addPowerupStat("maxDamage", "test", "test", 10.f);
		const float before = weapon->getMaxDamage(false);
		EXPECT_EQ(int(QueueCommand::SUCCESS), ApplyPowerupCommand::applyToWeapon(player, pup, weapon));
		ASSERT_TRUE(weapon->hasPowerup());
		EXPECT_GT(weapon->getMaxDamage(), before);
		EXPECT_EQ(nullptr, pup->getParent().get().get());
		EXPECT_EQ(1000, pup->getUses());
		auto second = object<Powerup>("object/tangible/powerup/weapon/ranged.iff"); put(second);
		second->setType("ranged"); second->setUses(1000);
		ApplyPowerupCommand::applyToWeapon(player, second, weapon);
		EXPECT_EQ(inventory.get(), second->getParent().get().get());
		weapon->decreasePowerupUses(player);
		EXPECT_EQ(999, pup->getUses());
		EXPECT_FALSE(HeavyWeaponPowerupSuiCallback::eligibleWeapon(player, weapon));
		EXPECT_EQ(pup.get(), weapon->removePowerup().get());
		EXPECT_EQ(before, weapon->getMaxDamage());
	}
}

TEST_F(Interaction, ExistingAnnihilatorMenuReloadPreservesCraftedStats) {
	auto weapon = object<Weapon>("object/weapon/ranged/heavy/vlu_laser_eraser.iff"); put(weapon);
	weapon->setObjectMenuComponent("TangibleObjectMenuComponent");
	weapon->setCustomObjectName(UnicodeString("My crafted weapon"), false);
	weapon->setMinDamage(1234); weapon->setMaxDamage(2345);
	weapon->setMaxCondition(50000); weapon->setConditionDamage(123, false);
	const uint64 id = weapon->getObjectID();
	// initializeTransientMembers invokes this when loading saved objects.
	// Menu pointers are transient, so no item replacement/migration is needed.
	weapon->createObjectMenuComponent();
	weapon->notifyLoadFromDatabase();
	weapon->notifyLoadFromDatabase(); // Idempotent reload.
	EXPECT_TRUE(weapon->isSpecialHeavyWeapon());
	EXPECT_EQ(id, weapon->getObjectID());
	EXPECT_EQ(1234, weapon->getMinDamage(false));
	EXPECT_EQ(2345, weapon->getMaxDamage(false));
	EXPECT_EQ(123, weapon->getConditionDamage());
	EXPECT_EQ(String("My crafted weapon"), weapon->getCustomObjectName().toString());
	ObjectMenuResponse response(player, id, 1);
	weapon->fillObjectMenuResponse(&response, player);
	EXPECT_NE(nullptr, response.getRadialItemByRadialID(111));
}

TEST_F(Interaction, ClanRewardNewWeaponsHaveTwentyFiveTimesDamageAndHeavyAP) {
	for (const char* path : {"object/weapon/ranged/pistol/vlu_black_sun_silencer.iff",
			"object/weapon/ranged/carbine/vlu_death_watch_breacher.iff"}) {
		auto weapon = object<Weapon>(path); put(weapon);
		const bool pistol = String(path).contains("silencer");
		EXPECT_FLOAT_EQ(pistol ? 11250.f : 15000.f, weapon->getMinDamage(false));
		EXPECT_FLOAT_EQ(pistol ? 22500.f : 27500.f, weapon->getMaxDamage(false));
		EXPECT_EQ(SharedWeaponObjectTemplate::HEAVY, weapon->getArmorPiercing());
	}
}

TEST_F(Interaction, ClanRewardExistingReloadIsIdempotentAndPreservesConditionAndName) {
	for (const char* path : {"object/weapon/ranged/pistol/vlu_black_sun_silencer.iff",
			"object/weapon/ranged/carbine/vlu_death_watch_breacher.iff"}) {
		auto weapon = object<Weapon>(path); put(weapon);
		weapon->impl->lightPiercing();
		weapon->setCustomObjectName(UnicodeString("My veteran reward"), false);
		weapon->setMinDamage(1234); weapon->setMaxDamage(2345);
		weapon->setMaxCondition(50000); weapon->setConditionDamage(123, false);
		const uint64 id = weapon->getObjectID();
		for (int i = 0; i < 10; ++i) {
			weapon->notifyLoadFromDatabase();
			EXPECT_FLOAT_EQ(30850.f, weapon->getMinDamage(false));
			EXPECT_FLOAT_EQ(58625.f, weapon->getMaxDamage(false));
			EXPECT_EQ(SharedWeaponObjectTemplate::HEAVY, weapon->getArmorPiercing());
		}
		EXPECT_EQ(id, weapon->getObjectID());
		EXPECT_EQ(123, weapon->getConditionDamage());
		EXPECT_EQ(String("My veteran reward"), weapon->getCustomObjectName().toString());
	}
}

TEST_F(Interaction, ClanRewardWearAndSlicingScaleExactlyButStockAndNpcWeaponsDoNot) {
	auto reward = object<Weapon>("object/weapon/ranged/pistol/vlu_black_sun_silencer.iff"); put(reward);
	auto stock = object<Weapon>("object/weapon/ranged/pistol/pistol_fwg5.iff"); put(stock);
	for (Weapon* weapon : {reward.get(), stock.get()}) {
		weapon->setMinDamage(500); weapon->setMaxDamage(1000);
		weapon->setMaxCondition(50000); weapon->setConditionDamage(40000, false);
		weapon->setSliced(true); weapon->setDamageSlice(1.3f);
	}
	const float stockMin = stock->getMinDamage(false), stockMax = stock->getMaxDamage(false);
	EXPECT_FLOAT_EQ(stockMin * 25.f, reward->getMinDamage(false));
	EXPECT_FLOAT_EQ(stockMax * 25.f, reward->getMaxDamage(false));
	player->impl->playerStatus = false; // Both weapons remain nested in inventory.
	EXPECT_FLOAT_EQ(stockMin, reward->getMinDamage(false));
	EXPECT_FLOAT_EQ(stockMax, reward->getMaxDamage(false));
	EXPECT_FLOAT_EQ(stockMin, stock->getMinDamage(false));
	player->impl->playerStatus = true;
	EXPECT_FLOAT_EQ(stockMax * 25.f, reward->getMaxDamage(false));
}

TEST_F(Interaction, ExistingMagnaguardElectrostaffReloadBecomesHeavyArmorPiercing) {
	auto weapon = object<Weapon>("object/weapon/melee/polearm/lance_staff_magna_guard.iff"); put(weapon);
	weapon->impl->lightPiercing();
	weapon->setCustomObjectName(UnicodeString("My crafted electrostaff"), false);
	weapon->setMinDamage(1234); weapon->setMaxDamage(2345);
	weapon->setMaxCondition(50000); weapon->setConditionDamage(123, false);
	const uint64 id = weapon->getObjectID();

	weapon->notifyLoadFromDatabase();
	weapon->notifyLoadFromDatabase(); // Idempotent saved-object normalization.

	EXPECT_EQ(SharedWeaponObjectTemplate::HEAVY, weapon->getArmorPiercing());
	EXPECT_EQ(id, weapon->getObjectID());
	EXPECT_EQ(1234, weapon->getMinDamage(false));
	EXPECT_EQ(2345, weapon->getMaxDamage(false));
	EXPECT_EQ(123, weapon->getConditionDamage());
	EXPECT_EQ(String("My crafted electrostaff"), weapon->getCustomObjectName().toString());
}

TEST_F(Interaction, OrdinaryMandalorianBeltIsNotAPersonalShield) {
	auto belt = object<Armor>("object/tangible/wearables/armor/mandalorian/armor_mandalorian_belt.iff");
	player->getSlottedObjects()->put("utility_belt", belt.get());
	belt->setMaxCondition(50000); belt->setConditionDamage(0, false);
	ASSERT_EQ(nullptr, CombatManager::instance()->getPSGArmor(player));
	auto weapon = object<Weapon>("object/weapon/ranged/rifle/rifle_flame_thrower.iff");
	ConditionCommand command("vluConditionTest", nullptr);
	command.setForceAttack(true); command.setDamageType(SharedWeaponObjectTemplate::KINETIC);
	CreatureAttackData data(UnicodeString(""), &command, 0);
	EXPECT_EQ(16000, conditionCombat().getArmorReduction(player, weapon, player, 16000,
		CombatManager::HIT_BODY, data));
	EXPECT_EQ(0, belt->getConditionDamage());
}

TEST_F(Interaction, ForceAndWeaponHitsPreserveMitigationWithReducedPlayerConditionLoss) {
	auto weapon = object<Weapon>("object/weapon/ranged/rifle/rifle_flame_thrower.iff");
	weapon->impl->kinetic();
	const char* paths[] = {
		"object/tangible/wearables/armor/mandalorian/armor_mandalorian_chest_plate.iff",
		"object/tangible/wearables/armor/mandalorian/armor_mandalorian_leggings.iff",
		"object/tangible/wearables/armor/mandalorian/armor_mandalorian_helmet.iff"};
	const int slots[] = {ArmorObjectTemplate::CHEST, ArmorObjectTemplate::LEGS, ArmorObjectTemplate::HEAD};
	const int hits[] = {CombatManager::HIT_BODY, CombatManager::HIT_LLEG, CombatManager::HIT_HEAD};
	for (int i = 0; i < 3; ++i) {
		auto armor = object<Armor>(paths[i]);
		armor->setMaxCondition(50000); armor->setRating(1); armor->setKinetic(50);
		player->impl->addArmor(slots[i], armor.get());
		for (bool force : {false, true}) {
			armor->setConditionDamage(0, false);
			ConditionCommand command("vluConditionTest", nullptr);
			command.setForceAttack(force); command.setDamageType(SharedWeaponObjectTemplate::KINETIC);
			CreatureAttackData data(UnicodeString(""), &command, 0);
			for (int n = 0; n < 50; ++n)
				EXPECT_EQ(8000, conditionCombat().getArmorReduction(player, weapon, player, 16000, hits[i], data));
			EXPECT_EQ(100, armor->getConditionDamage()); // Previously 10000; precisely 100x less wear.
			EXPECT_EQ(50000, armor->getMaxCondition());
			EXPECT_FALSE(armor->isBroken());
		}
		armor->setConditionDamage(0, false);
		player->impl->playerStatus = false;
		ConditionCommand command("vluConditionTest", nullptr);
		CreatureAttackData data(UnicodeString(""), &command, 0);
		EXPECT_EQ(8000, conditionCombat().getArmorReduction(player, weapon, player, 16000, hits[i], data));
		EXPECT_EQ(1600, armor->getConditionDamage()); // Non-player behavior unchanged.
		player->impl->playerStatus = true;
	}
}

TEST_F(Interaction, FractionalCombatWearAccumulatesWithoutChangingExistingCondition) {
	auto armor = object<Armor>("object/tangible/wearables/armor/mandalorian/armor_mandalorian_chest_plate.iff");
	armor->setMaxCondition(50000); armor->setConditionDamage(1234, false);
	armor->setRating(1); armor->setKinetic(50);
	player->impl->addArmor(ArmorObjectTemplate::CHEST, armor);
	auto weapon = object<Weapon>("object/weapon/ranged/rifle/rifle_flame_thrower.iff");
	weapon->impl->kinetic();
	ConditionCommand command("vluFractionalConditionTest", nullptr);
	command.setForceAttack(true); command.setDamageType(SharedWeaponObjectTemplate::KINETIC);
	CreatureAttackData data(UnicodeString(""), &command, 0);
	for (int n = 0; n < 4; ++n)
		EXPECT_EQ(1000, conditionCombat().getArmorReduction(player, weapon, player, 2000, CombatManager::HIT_BODY, data));
	EXPECT_EQ(1235, armor->getConditionDamage()); // Four 0.25 losses, not four rounded zeros/ones.
	for (int n = 0; n < 2; ++n)
		EXPECT_EQ(6000, conditionCombat().getArmorReduction(player, weapon, player, 12000, CombatManager::HIT_BODY, data));
	EXPECT_EQ(1238, armor->getConditionDamage()); // Reported 150-per-hit case now 1.5.
	EXPECT_EQ(50000, armor->getMaxCondition());
}

TEST_F(Interaction, RealPersonalShieldsRetainProtectionAndReducedWear) {
	auto weapon = object<Weapon>("object/weapon/ranged/rifle/rifle_flame_thrower.iff");
	weapon->impl->energy();
	for (const char* path : {
		"object/tangible/component/armor/shield_generator_personal.iff",
		"object/tangible/component/armor/shield_generator_personal_b.iff",
		"object/tangible/component/armor/shield_generator_personal_c.iff",
		"object/tangible/component/armor/shield_generator_personal_imperial_test.iff"}) {
		auto shield = object<Armor>(path);
		shield->setMaxCondition(50000); shield->setConditionDamage(0, false);
		shield->setRating(1); shield->setEnergy(50);
		player->getSlottedObjects()->put("utility_belt", shield.get());
		ASSERT_EQ(shield.get(), CombatManager::instance()->getPSGArmor(player)) << path;
		for (bool force : {false, true}) {
			shield->setConditionDamage(0, false);
			ConditionCommand command("vluConditionTest", nullptr);
			command.setForceAttack(force); command.setDamageType(SharedWeaponObjectTemplate::ENERGY);
			CreatureAttackData data(UnicodeString(""), &command, 0);
			EXPECT_EQ(8000, conditionCombat().getArmorReduction(player, weapon, player, 16000,
				CombatManager::HIT_BODY, data)) << path;
			EXPECT_EQ(2, shield->getConditionDamage()) << path;
			EXPECT_EQ(50000, shield->getMaxCondition()) << path;
		}
		// Preserve the existing shield vulnerabilities as well as protection.
		if (shield->isVulnerable(SharedWeaponObjectTemplate::KINETIC)) {
			shield->setConditionDamage(0, false);
			ConditionCommand command("vluConditionTest", nullptr);
			command.setForceAttack(true); command.setDamageType(SharedWeaponObjectTemplate::KINETIC);
			CreatureAttackData data(UnicodeString(""), &command, 0);
			EXPECT_EQ(16000, conditionCombat().getArmorReduction(player, weapon, player, 16000,
				CombatManager::HIT_BODY, data));
			EXPECT_EQ(0, shield->getConditionDamage());
		}
	}
}

TEST_F(Interaction, WrongPowerupAndForeignOrBaggedWeaponAreRejected) {
	auto weapon = object<Weapon>("object/weapon/ranged/heavy/vlu_laser_eraser.iff"); put(weapon);
	auto pup = object<Powerup>("object/tangible/powerup/weapon/ranged.iff"); put(pup);
	pup->setType("melee");
	EXPECT_EQ(int(QueueCommand::GENERALERROR), ApplyPowerupCommand::applyToWeapon(player, pup, weapon));
	pup->setType("ranged"); pup->setParent(nullptr, false);
	EXPECT_EQ(int(QueueCommand::GENERALERROR), ApplyPowerupCommand::applyToWeapon(player, pup, weapon));
	EXPECT_FALSE(weapon->hasPowerup());
	weapon->setParent(nullptr, false);
	EXPECT_FALSE(HeavyWeaponPowerupSuiCallback::eligibleWeapon(player, weapon));
	put(pup);
	inventory->getContainerObjects()->drop(weapon->getObjectID());
	EXPECT_EQ(int(QueueCommand::GENERALERROR), ApplyPowerupCommand::applyToWeapon(player, pup, weapon));
}

TEST_F(Interaction, StaffDropShowsLearnAndGrantsActualWeaponRecipe) {
	const char* draftPath = "object/draft_schematic/weapon/lance_magnaguard.iff";
	auto registry = SchematicMap::instance();
	ASSERT_TRUE(registry->runFile("scripts/managers/crafting/schematics.lua"));
	auto registered = registry->getGlobalObject("schematics");
	int matchingRecipes = 0;
	for (int i = 1; i <= registered.getTableSize(); ++i) {
		auto row = registered.getObjectAt(i);
		if (row.getStringField("path") == draftPath) ++matchingRecipes;
		row.pop();
	}
	registered.pop();
	ASSERT_EQ(1, matchingRecipes);
	auto draft = object<Draft>(draftPath);
	ASSERT_EQ(1, draft->getToolTab());
	ASSERT_EQ(30, draft->getComplexity());
	auto& map = SchematicMap::instance()->*getMember(RecipeMap{});
	map.put(String(draftPath).hashCode(), draft.get());
	for (const char* path : {
			"object/tangible/loot/loot_schematic/lance_magnaguard_schematic.iff"}) {
		auto item = object<Item>(path); put(item); item->setUseCount(2, false);
		auto data = dynamic_cast<LootSchematicTemplate*>(item->getObjectTemplate());
		ASSERT_NE(nullptr, data);
		EXPECT_EQ(String(draftPath), data->getTargetDraftSchematic());
		EXPECT_EQ(String("crafting_weaponsmith_master"), data->getRequiredSkill());
		EXPECT_EQ(1, data->getTargetUseCount());
		EXPECT_EQ(String("LootSchematicMenuComponent"), data->getObjectMenuComponent());
		LootSchematicMenuComponent menu;
		ObjectMenuResponse response(player, item->getObjectID(), 1);
		menu.fillObjectMenuResponse(item, &response, player);
		ASSERT_NE(nullptr, response.getRadialItemByRadialID(50));
		if (!player->hasSkill("crafting_weaponsmith_master")) {
			menu.handleObjectMenuSelect(item, player, 50);
			EXPECT_FALSE(ghost->getSchematics()->contains(draft));
			EXPECT_EQ(2, item->getUseCount());
			player->impl->master();
		}
		menu.handleObjectMenuSelect(item, player, 50);
		ASSERT_TRUE(ghost->getSchematics()->contains(draft));
		EXPECT_EQ(1, item->getUseCount());
		menu.handleObjectMenuSelect(item, player, 50);
		EXPECT_EQ(1, item->getUseCount()); // duplicate must not consume the item
		Vector<uint32> tabs; tabs.add(1);
		EXPECT_EQ(1, ghost->getSchematics()->filterSchematicList(player, &tabs, 30).size());
		EXPECT_EQ(0, ghost->getSchematics()->filterSchematicList(player, &tabs, 20).size());
		tabs.set(0, 8);
		EXPECT_EQ(0, ghost->getSchematics()->filterSchematicList(player, &tabs, 30).size());
		ObjectOutputStream persisted;
		EXPECT_TRUE(ghost->getSchematics()->toBinaryStream(&persisted));
		EXPECT_GT(persisted.size(), 0);
		// Reset only the scratch list between aliases (not a zone operation).
		ghost->getSchematics()->removeRewardedSchematic(draft);
		ghost->getSchematics()->removeAll();
	}
	map.drop(String(draftPath).hashCode());
}
} // namespace VluItemUseTests

#include "VluPlanetaryHeadquartersTest.h"
