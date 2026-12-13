#include "gtest/gtest.h"
#include "server/ServerCore.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/region/CityRegion.h"
#include "server/zone/objects/waypoint/WaypointObject.h"
#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "templates/params/OptionBitmask.h"
#include "server/zone/objects/creature/commands/FindMyTrainerCommand.h"
#include <vector>

namespace {
// Detached native objects; no running zone, account database or network.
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
struct ZoneName {
    using type = String ZoneImplementation::*;
    friend type member(ZoneName);
};
template<class Tag, typename Tag::type value> struct PrivateAccess {
    friend typename Tag::type member(Tag) { return value; }
};
template struct PrivateAccess<ZoneName, &ZoneImplementation::zoneName>;
class WorldImpl : public ZoneImplementation {
public:
    WorldImpl() : ZoneImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* stub, const String& name) {
        _setStub(stub); this->*member(ZoneName{}) = name;
    }
};
class World : public Zone {
public:
    explicit World(const String& name) : Zone(DummyConstructorParameter::instance()) {
        auto impl = new WorldImpl(); _setImplementation(impl); impl->attach(this,name);
    }
};
class TrainerImpl : public CreatureObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class Trainer : public CreatureObject {
public:
    Trainer() : CreatureObject(DummyConstructorParameter::instance()) {
        auto impl = new TrainerImpl(); _setImplementation(impl); impl->attach(this);
    }
};
template<class T> T* retain(T* value) {
    // Keep detached world fixtures alive until process exit; never invoke world
    // teardown or database services from a unit-test destructor.
    static auto* objects = new std::vector<Reference<T*>>();
    objects->push_back(value); return value;
}
Trainer* trainer(const char* planet, bool converse=true) {
    auto* value=retain(new Trainer());
    value->initializeContainerObjectsMap();
    if (planet != nullptr) value->setZone(retain(new World(planet)));
    value->setOptionsBitmask(converse ? uint32(OptionBitmask::CONVERSE) : 0u, false);
    value->initializePosition(412.8f,5.1f,-2829.2f);
    return value;
}
Ghost* ghost() {
    auto* value=retain(new Ghost());
    String planet = "chandrila";
    value->setTrainerZoneName(planet);
    value->setTrainerCoordinates(Vector3(412.8f,5.1f,-2829.2f));
    return value;
}
}

TEST(VluJediTrainerPlanets, ExactlyTheOriginalTenAreAllowedAndPreserved) {
    for (const char* name : {"corellia","dantooine","dathomir","endor","lok",
                            "naboo","rori","talus","tatooine","yavin4"}) {
        EXPECT_TRUE(FindMyTrainerCommand::isOriginalTrainerPlanet(name)) << name;
        EXPECT_FALSE(FindMyTrainerCommand::needsTrainerAssignment(name,true)) << name;
        EXPECT_TRUE(FindMyTrainerCommand::needsTrainerAssignment(name,false)) << name;
    }
}
TEST(VluJediTrainerPlanets, CustomTutorialSpaceBlankAndUnknownAssignmentsNeedRepair) {
    for (const char* name : {"chandrila","mandalore","hoth","taanab","hutta",
                            "tutorial","space_tatooine","dungeon1","","unknown",
                            "Tatooine","tatooine_extra","mustafar","kashyyyk"}) {
        EXPECT_FALSE(FindMyTrainerCommand::isOriginalTrainerPlanet(name)) << name;
        EXPECT_TRUE(FindMyTrainerCommand::needsTrainerAssignment(name,true)) << name;
        EXPECT_TRUE(FindMyTrainerCommand::needsTrainerAssignment(name,false)) << name;
    }
}
TEST(VluJediTrainerPlanets, EmptyAndIneligiblePoolsTerminateWithoutChangingAssignment) {
    auto* player=ghost();
    Vector<ManagedReference<SceneObject*>> candidates;
    EXPECT_FALSE(FindMyTrainerCommand::assignJediTrainer(player,candidates));
    candidates.add(nullptr);
    candidates.add(player); // Non-creature.
    candidates.add(trainer(nullptr));
    candidates.add(trainer("chandrila"));
    candidates.add(trainer("tutorial"));
    candidates.add(trainer("tatooine",false));
    EXPECT_FALSE(FindMyTrainerCommand::assignJediTrainer(player,candidates));
    EXPECT_EQ(0,candidates.size());
    EXPECT_EQ(String("chandrila"),player->getTrainerZoneName());
    EXPECT_FLOAT_EQ(412.8f,player->getTrainerCoordinates().getX());
    EXPECT_FALSE(FindMyTrainerCommand::setJediTrainer(nullptr));
    EXPECT_FALSE(FindMyTrainerCommand::assignJediTrainer(nullptr,candidates));
}
TEST(VluJediTrainerPlanets, ExistingCustomAssignmentIsReplacedByOriginalPlanetCandidate) {
    for (const char* name : {"corellia","dantooine","dathomir","endor","lok",
                            "naboo","rori","talus","tatooine","yavin4"}) {
        auto* player=ghost();
        auto* valid=trainer(name);
        valid->initializePosition(100,7,200);
        Vector<ManagedReference<SceneObject*>> candidates;
        for (const char* excluded : {"chandrila","mandalore","hoth","taanab","hutta"})
            candidates.add(trainer(excluded));
        candidates.add(valid);
        ASSERT_TRUE(FindMyTrainerCommand::assignJediTrainer(player,candidates));
        EXPECT_EQ(String(name),player->getTrainerZoneName());
        const auto expected=valid->getWorldPosition();
        const auto actual=player->getTrainerCoordinates();
        EXPECT_FLOAT_EQ(expected.getX(),actual.getX());
        EXPECT_FLOAT_EQ(expected.getY(),actual.getY());
        EXPECT_FLOAT_EQ(expected.getZ(),actual.getZ());
    }
}
