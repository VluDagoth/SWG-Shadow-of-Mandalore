// Real template/menu/state-machine tests without a production world/database.
// Included after VluItemUseRepairTest.h to reuse its isolated object factory.
#include "server/zone/Zone.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/managers/gcw/GCWManager.h"
#include "server/zone/objects/structure/components/PlanetaryHeadquartersLayout.h"
#include "server/zone/objects/building/components/GCWBaseContainerComponent.h"
#include "server/zone/objects/player/FactionStatus.h"

namespace VluPhqTests {
using namespace VluItemUseTests;
#define PHQ_OBJECT(Name, Base) \
class Name##Impl : public Base##Implementation { \
public: void attach(DistributedObjectStub* stub) { _setStub(stub); } }; \
class Name : public Base { \
public: Name() : Base(DummyConstructorParameter::instance()) { \
auto impl = new Name##Impl(); _setImplementation(impl); impl->attach(this); } };
PHQ_OBJECT(Building, BuildingObject)
PHQ_OBJECT(Cell, CellObject)
#undef PHQ_OBJECT

class WorldImpl : public ZoneImplementation {
public:
	WorldImpl() : ZoneImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class World : public Zone {
public:
	WorldImpl* impl;
	World() : Zone(DummyConstructorParameter::instance()) {
		impl = new WorldImpl(); _setImplementation(impl); impl->attach(this);
	}
};
class PlanetImpl : public PlanetManagerImplementation {
public:
	PlanetImpl() : PlanetManagerImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub, GCWManager* gcw) { _setStub(stub); gcwManager = gcw; }
};
class Planet : public PlanetManager {
public:
	Planet(GCWManager* gcw) : PlanetManager(DummyConstructorParameter::instance()) {
		auto impl = new PlanetImpl(); _setImplementation(impl); impl->attach(this, gcw);
	}
};
struct WorldPlanet {
	using type = ManagedReference<PlanetManager*> ZoneImplementation::*;
	friend type getMember(WorldPlanet);
};
template<class Tag, typename Tag::type member> struct PrivateAccess {
	friend typename Tag::type getMember(Tag) { return member; }
};
template struct PrivateAccess<WorldPlanet, &ZoneImplementation::planetManager>;
class ManagerImpl : public GCWManagerImplementation {
public:
	ManagerImpl(Zone* zone) : GCWManagerImplementation(zone) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	auto locations(const String& name) { return terminalSpawnLocations.get(name); }
	const Vector<String>& templates() { return terminalTemplates; }
	int switchCount() { return powerSwitchCount; }
};
class Manager : public GCWManager {
public:
	ManagerImpl* impl;
	Manager(Zone* zone) : GCWManager(DummyConstructorParameter::instance()) {
		impl = new ManagerImpl(zone); _setImplementation(impl); impl->attach(this);
	}
};

class Phq : public Interaction {
protected:
	Reference<World*> world;
	Reference<Manager*> gcw;
	Reference<Building*> base;
	Reference<Cell*> hall;
	Reference<Item*> control;
	Vector<Reference<Item*>> objectives;
	DestructibleBuildingDataComponent* data = nullptr;
	void prepare(const char* path) {
		player->setParent(nullptr, false); // Release the previous scratch building before replacing it.
		world = new World(); world->_setObjectID(++nextID);
		gcw = new Manager(world); gcw->loadLuaConfig();
		world->impl->*getMember(WorldPlanet{}) = new Planet(gcw);
		base = object<Building>(path);
		ASSERT_EQ(int(SceneObjectType::FACTIONBUILDING), base->getGameObjectType());
		ASSERT_EQ(int(GCWManager::PLAYERFACTIONBASE), base->getFactionBaseType());
		ASSERT_TRUE(base->isGCWBase());
		data = dynamic_cast<DestructibleBuildingDataComponent*>(base->getDataObjectComponent()->get());
		ASSERT_NE(nullptr, data);
		for (int i = 1; i <= base->getTotalCellNumber(); ++i) {
			auto cell = object<Cell>("object/cell/cell.iff");
			cell->setParent(base, false); base->addCell(cell, i);
		}
		auto layout = base->getObjectTemplate();
		control = nullptr;
		for (int i = 0; i < layout->getChildObjectsSize(); ++i) {
			auto child = layout->getChildObject(i);
			if (child->getTemplateFile() != "object/tangible/terminal/terminal_hq_imperial.iff" &&
					child->getTemplateFile() != "object/tangible/terminal/terminal_hq_rebel.iff") continue;
			ASSERT_GT(child->getCellId(), 0);
			control = object<Item>(child->getTemplateFile().toCharArray());
			control->setParent(base->getCell(child->getCellId()), false);
			base->addChildObject(control);
		}
		ASSERT_NE(nullptr, control.get());
		auto locations = gcw->impl->locations(layout->getTemplateFileName().replaceFirst("_pvp", ""));
		ASSERT_NE(nullptr, locations.get());
		ASSERT_GE(locations->size(), gcw->impl->templates().size());
		objectives.removeAll();
		for (int i = 0; i < gcw->impl->templates().size(); ++i) {
			auto placement = locations->get(i);
			ASSERT_GT(placement->getCellID(), 0);
			auto terminal = object<Item>(gcw->impl->templates().get(i).toCharArray());
			terminal->setParent(base->getCell(placement->getCellID()), false);
			terminal->initializePosition(placement->getSpawnLoc()->getX(), placement->getSpawnLoc()->getZ(), placement->getSpawnLoc()->getY());
			base->addChildObject(terminal); objectives.add(terminal);
			ASSERT_EQ(base.get(), terminal->getParentRecursively(SceneObjectType::FACTIONBUILDING).get());
		}
		base->setZone(world);
		player->impl->fixtureFaction(base->getFaction() == Factions::FACTIONIMPERIAL ? Factions::FACTIONREBEL : Factions::FACTIONIMPERIAL);
		player->setFactionStatus(FactionStatus::OVERT);
		player->impl->skill("base_bust_novice"); player->impl->skill("base_bust_security_hacker_01");
		player->impl->skill("base_bust_genetic_decrypter_01"); player->impl->skill("base_bust_power_disruptor_01");
	}
	Item* terminal(const char* name) {
		for (auto& item : objectives) if (item->getObjectTemplate()->getTemplateFileName() == name) return item;
		return nullptr;
	}
	void approach(SceneObject* item) {
		player->setParent(item->getParent().get(), false);
		player->initializePosition(item->getPositionX(), item->getPositionZ(), item->getPositionY());
		ghost->getLastValidatedPosition()->setParent(item->getParentID());
	}
};

TEST_F(Phq, StockAndBothCustomBasesUseOpposingFactionLegacyObjectives) {
	for (const char* path : {"object/building/faction_perk/hq/hq_s04_imp_pvp.iff", "object/building/faction_perk/hq/hq_s04_rebel_pvp.iff",
			"object/building/faction_perk/hq/hq_s05_imp.iff", "object/building/faction_perk/hq/hq_s05_rebel.iff"}) {
		SCOPED_TRACE(path); prepare(path); ASSERT_FALSE(HasFatalFailure());
		GCWBaseContainerComponent gate;
		data->setDefense(true);
		EXPECT_FALSE(gate.checkContainerPermission(base, player, ContainerPermissions::WALKIN, false));
		data->setDefense(false);
		EXPECT_TRUE(gate.checkContainerPermission(base, player, ContainerPermissions::WALKIN, false));
		player->setFactionStatus(FactionStatus::COVERT);
		EXPECT_FALSE(gate.checkContainerPermission(base, player, ContainerPermissions::WALKIN, false));
		player->setFactionStatus(FactionStatus::OVERT);
		for (auto& item : objectives) {
			ObjectMenuResponse hidden(player, item->getObjectID(), 1);
			item->fillObjectMenuResponse(&hidden, player);
			EXPECT_EQ(nullptr, hidden.getRadialItemByRadialID(20));
		}
		data->setState(DestructibleBuildingDataComponent::VULNERABLE);
		for (auto& item : objectives) {
			ObjectMenuResponse shown(player, item->getObjectID(), 1);
			item->fillObjectMenuResponse(&shown, player);
			EXPECT_NE(nullptr, shown.getRadialItemByRadialID(20));
		}
		auto uplink = terminal("uplink_terminal"); auto security = terminal("security_terminal");
		auto dna = terminal("override_terminal"); auto power = terminal("power_regulator");
		ASSERT_NE(nullptr, uplink); ASSERT_NE(nullptr, security); ASSERT_NE(nullptr, dna); ASSERT_NE(nullptr, power);
		approach(security); EXPECT_FALSE(gcw->canStartSlice(player, security));
		approach(uplink); EXPECT_EQ(0, uplink->handleObjectMenuSelect(player, 20));
		for (int step = 0; step < 2; ++step) {
			auto box = ghost->getSuiBoxFromWindowType(SuiWindowType::HQ_TERMINAL).castTo<SuiListBox*>();
			ASSERT_NE(nullptr, box.get()); ASSERT_NE(nullptr, box->getCallback());
			Vector<UnicodeString> args; args.add(UnicodeString(String::valueOf(data->getUplinkBand())));
			box->getCallback()->run(player, box, 0, &args);
		}
		EXPECT_TRUE(gcw->isUplinkJammed(base));
		approach(security); EXPECT_TRUE(gcw->canStartSlice(player, security));
		const auto enemyFaction = player->getFaction(); player->impl->fixtureFaction(base->getFaction());
		EXPECT_FALSE(gcw->canStartSlice(player, security)); player->impl->fixtureFaction(enemyFaction);
		gcw->completeSecuritySlice(player, security); EXPECT_TRUE(gcw->isSecurityTermSliced(base));
		// Deterministic valid DNA/power puzzles exercise the real completion paths.
		Vector<String> strand; strand.add("A"); data->setDnaStrand(strand);
		Vector<int> locks; locks.add(0); data->setDnaLocks(locks); data->setCurrentDnaChain("T");
		approach(dna); gcw->processDNASample(player, dna, 0); EXPECT_TRUE(gcw->isDNASampled(base));
		Vector<bool> switches; Vector<int> rules;
		for (int i = 0; i < gcw->impl->switchCount(); ++i) { switches.add(i > 1); rules.add((i + 1) % gcw->impl->switchCount()); }
		data->setPowerSwitchStates(switches); data->setPowerSwitchRules(rules);
		approach(power); gcw->handlePowerRegulatorSwitch(player, power, 0); EXPECT_TRUE(gcw->isPowerOverloaded(base));
		approach(control);
		ObjectMenuResponse overload(player, control->getObjectID(), 1); control->fillObjectMenuResponse(&overload, player);
		EXPECT_NE(nullptr, overload.getRadialItemByRadialID(230));
		player->impl->fixtureFaction(base->getFaction()); data->setState(DestructibleBuildingDataComponent::SHUTDOWNSEQUENCE);
		ObjectMenuResponse defend(player, control->getObjectID(), 1); control->fillObjectMenuResponse(&defend, player);
		EXPECT_NE(nullptr, defend.getRadialItemByRadialID(231));
		ObjectOutputStream saved; EXPECT_TRUE(data->toBinaryStream(&saved));
	}
}

TEST_F(Phq, ExistingCustomControlMovesOnceWithoutResettingBaseOrOtherChildren) {
	for (const char* path : {"object/building/faction_perk/hq/hq_s05_imp.iff", "object/building/faction_perk/hq/hq_s05_rebel.iff"}) {
		prepare(path); ASSERT_FALSE(HasFatalFailure()); base->setZone(nullptr);
		control->setParent(nullptr, false); control->initializePosition(30, 0, -18);
		const auto id = control->getObjectID(); const auto count = base->getChildObjects()->size();
		data->setState(DestructibleBuildingDataComponent::SLICED); data->setDefense(false);
		EXPECT_TRUE(VluPlanetaryHeadquarters::migrateControl(base));
		EXPECT_EQ(id, control->getObjectID()); EXPECT_EQ(count, base->getChildObjects()->size());
		EXPECT_EQ(base->getCell(2), control->getParent().get());
		EXPECT_FLOAT_EQ(5.30f, control->getPositionX()); EXPECT_FLOAT_EQ(1, control->getPositionZ());
		EXPECT_FLOAT_EQ(1.50f, control->getPositionY());
		EXPECT_EQ(int(DestructibleBuildingDataComponent::SLICED), data->getState()); EXPECT_FALSE(data->hasDefense());
		EXPECT_FALSE(VluPlanetaryHeadquarters::migrateControl(base));
		for (auto& item : objectives) EXPECT_EQ(base.get(), item->getParentRecursively(SceneObjectType::FACTIONBUILDING).get());
	}
}
} // namespace VluPhqTests
