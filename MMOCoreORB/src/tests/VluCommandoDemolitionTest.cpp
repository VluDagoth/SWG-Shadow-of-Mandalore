#include "gtest/gtest.h"
#include "server/zone/objects/structure/VluCommandoDemolitionPolicy.h"
#include "server/zone/objects/structure/VluDemolitionSnapshot.h"
#include "server/zone/objects/creature/commands/VluDemolishBuildingCommand.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/components/vendor/VendorDataComponent.h"
#include <future>

using namespace VluCommandoDemolitionPolicy;
namespace {
class EmptyBuildingImpl : public BuildingObjectImplementation {
public:
    void attach(DistributedObjectStub* stub) { _setStub(stub); totalCellNumber = 1; }
    void cellCount(int value) { totalCellNumber = value; }
    void child(SceneObject* object) { childObjects.add(object); }
    void creature(CreatureObject* object) { childCreatureObjects.add(object); }
};
class EmptyBuilding : public BuildingObject {
public:
    EmptyBuildingImpl* impl;
    EmptyBuilding() : BuildingObject(DummyConstructorParameter::instance()) {
        impl = new EmptyBuildingImpl(); _setImplementation(impl); impl->attach(this);
        initializeContainerObjectsMap();
    }
};
class EmptyCellImpl : public CellObjectImplementation {
public:
    void attach(DistributedObjectStub* stub, SceneObject* owner) { _setStub(stub); parent = owner; }
    void delayed() {
        containerObjects.setDelayedLoadOperationMode();
        VectorMap<uint64, uint64> ids;
        ids.put(719099, 719099);
        ObjectOutputStream output;
        ids.toBinaryStream(&output);
        ObjectInputStream input(output.getBuffer(), output.size());
        containerObjects.parseFromBinaryStream(&input);
    }
};
class EmptyCell : public CellObject {
public:
    EmptyCellImpl* impl;
    EmptyCell(SceneObject* owner) : CellObject(DummyConstructorParameter::instance()) {
        impl = new EmptyCellImpl(); _setImplementation(impl); impl->attach(this, owner);
        initializeContainerObjectsMap();
    }
};
class StoredItemImpl : public TangibleObjectImplementation {
public:
    bool container = false;
    void attach(DistributedObjectStub* stub, SceneObject* owner) { _setStub(stub); parent = owner; }
    void child(SceneObject* value) { childObjects.add(value); }
    void slot(SceneObject* value) { slottedObjects.put("fixture_test_slot", value); }
    void vendor() { dataObjectComponent = new VendorDataComponent(); }
    bool isContainerObject() override { return container; }
};
class StoredItem : public TangibleObject {
public:
    StoredItemImpl* impl;
    StoredItem(SceneObject* owner = nullptr) : TangibleObject(DummyConstructorParameter::instance()) {
        impl = new StoredItemImpl(); _setImplementation(impl); impl->attach(this, owner);
        initializeContainerObjectsMap();
    }
};
struct House {
    Reference<EmptyBuilding*> building = new EmptyBuilding();
    Reference<EmptyCell*> cell = new EmptyCell(building);
    House() { building->addCell(cell, 1); }
    Contents inspect() { return Inspection(building).inspect(); }
};
class SnapshotEngineWorker : public Thread {
    BuildingObject* building;
    std::promise<bool>& result;
public:
    SnapshotEngineWorker(BuildingObject* value, std::promise<bool>& promise)
        : Thread("VluDemolitionSnapshotTest"), building(value), result(promise) {}
    void run() override {
        try {
            VluDemolitionSnapshot snapshot(building);
            result.set_value(snapshot.empty());
        } catch (...) { result.set_exception(std::current_exception()); }
    }
};
Eligibility emptyEnemy() {
    Eligibility facts;
    facts.masterCommando = facts.activePlayer = facts.outdoors = facts.inRangeAndLineOfSight = true;
    facts.enemy = facts.playerBuilding = facts.ownerOnline = true;
    facts.protectedInfrastructure = false;
    return facts;
}
}

TEST(VluCommandoDemolition, EmptyRoomsPassWithoutMutatingTheBuilding) {
    House house;
    ObjectOutputStream before, after;
    house.building->writeObject(&before);
    EXPECT_EQ(Contents::Empty, house.inspect());
    house.building->writeObject(&after);
    ASSERT_EQ(before.size(), after.size());
    EXPECT_EQ(0, memcmp(before.getBuffer(), after.getBuffer(), before.size()));
}

TEST(VluCommandoDemolition, CommandRejectsMissingActorAndNpcWithoutAccessingWorld) {
    VluDemolishBuildingCommand command("demolishbuilding", nullptr);
    EXPECT_NE(int(QueueCommand::SUCCESS), command.doQueueCommand(nullptr, 0, ""));
    Reference<CreatureObject*> npc = new CreatureObject();
    EXPECT_NE(int(QueueCommand::SUCCESS), command.doQueueCommand(npc, 0, ""));
}

TEST(VluCommandoDemolition, StableSnapshotRejectsStoredObjectsAndZeroIdentitySealing) {
    House house;
    {
        VluDemolitionSnapshot snapshot(house.building);
        EXPECT_TRUE(snapshot.empty());
        EXPECT_FALSE(snapshot.seal()); // Unpersisted fixture IDs may never be sealed.
    }
    Reference<StoredItem*> item = new StoredItem(house.cell);
    house.cell->putInContainer(item, 719010);
    VluDemolitionSnapshot snapshot(house.building);
    EXPECT_FALSE(snapshot.empty());
    EXPECT_FALSE(snapshot.seal());
}

TEST(VluCommandoDemolition, SealedCellRejectsIncomingObjectsWithoutTouchingOtherCells) {
    House target, other;
    target.building->_setObjectID(719011);
    target.cell->_setObjectID(719012);
    Reference<StoredItem*> item = new StoredItem(other.cell);
    other.cell->putInContainer(item, 719013);
    {
        VluDemolitionSnapshot snapshot(target.building);
        ASSERT_TRUE(snapshot.empty());
        ASSERT_TRUE(snapshot.seal());
    }
    target.cell->putInContainer(item, 719013);
    EXPECT_EQ(0, target.cell->getContainerObjectsSize());
    EXPECT_FALSE(target.cell->transferObject(item, -1, false));
    EXPECT_EQ(other.cell.get(), item->getParent().get());
    item->setParent(target.cell, false);
    EXPECT_EQ(other.cell.get(), item->getParent().get());
    EXPECT_EQ(1, other.cell->getContainerObjectsSize());
    VluStructureTransferGate::Snapshot cleanup;
    ASSERT_TRUE(cleanup.acquired());
    EXPECT_TRUE(cleanup.unseal({719011, 719012}));
}

TEST(VluCommandoDemolition, UnloadedContentsAreRefusedWithoutLoading) {
    House house;
    house.cell->impl->delayed();
    ASSERT_FALSE(house.cell->isContainerLoaded());
    {
        VluDemolitionSnapshot snapshot(house.building);
        EXPECT_FALSE(snapshot.empty());
        EXPECT_FALSE(snapshot.seal());
    }
    EXPECT_FALSE(house.cell->isContainerLoaded());
}

TEST(VluCommandoDemolition, BusyObjectIsRefusedWithoutWaitingOrReleasingCallerLock) {
    House house;
    Locker owner(house.cell);
    std::promise<bool> promise;
    auto result = promise.get_future();
    SnapshotEngineWorker worker(house.building, promise);
    worker.start();
    EXPECT_EQ(std::future_status::ready, result.wait_for(std::chrono::seconds(1)));
    worker.join();
    EXPECT_FALSE(result.get());
    EXPECT_TRUE(house.cell->isLockedByCurrentThread());
}
TEST(VluCommandoDemolition, LooseItemsAndEmptyPlayerContainersBlock) {
    House house;
    Reference<StoredItem*> item = new StoredItem(house.cell);
    house.cell->putInContainer(item, 1);
    EXPECT_EQ(Contents::StoredItems, house.inspect());
    item->impl->container = true;
    EXPECT_TRUE(item->isContainerObject());
    EXPECT_EQ(Contents::StoredItems, house.inspect());
    EXPECT_EQ(1, house.cell->getContainerObjectsSize());
}
TEST(VluCommandoDemolition, IntrinsicEmptyFixturesAreAllowedButTheirInventoriesAreNot) {
    House house;
    Reference<StoredItem*> terminal = new StoredItem(house.cell);
    house.building->impl->child(terminal);
    house.cell->putInContainer(terminal, 1);
    Inspection inspection(house.building);
    EXPECT_EQ(Contents::Empty, inspection.inspect());
    Reference<StoredItem*> stored = new StoredItem(terminal);
    terminal->putInContainer(stored, 2);
    EXPECT_EQ(Contents::StoredItems, inspection.inspect()); // same inspector, new state
    EXPECT_EQ(1, terminal->getContainerObjectsSize());
}
TEST(VluCommandoDemolition, ExteriorFixtureContentsBlockToo) {
    House house;
    Reference<StoredItem*> fixture = new StoredItem();
    Reference<StoredItem*> contents = new StoredItem(fixture);
    fixture->putInContainer(contents, 1);
    house.building->impl->child(fixture);
    EXPECT_EQ(Contents::StoredItems, house.inspect());
}
TEST(VluCommandoDemolition, VendorAndSlottedFixtureContentsBlock) {
    House house;
    Reference<StoredItem*> vendor = new StoredItem(house.cell);
    vendor->impl->vendor();
    ASSERT_TRUE(vendor->isVendor());
    house.cell->putInContainer(vendor, 1);
    EXPECT_EQ(Contents::Occupied, house.inspect());
    House other;
    Reference<StoredItem*> fixture = new StoredItem();
    Reference<StoredItem*> contents = new StoredItem(fixture);
    fixture->impl->slot(contents);
    other.building->impl->child(fixture);
    EXPECT_EQ(Contents::StoredItems, other.inspect());
}
TEST(VluCommandoDemolition, MissingCellsAndWrongParentsFailClosed) {
    House house;
    house.building->impl->cellCount(2);
    EXPECT_EQ(Contents::Incomplete, house.inspect());
    Reference<EmptyCell*> other = new EmptyCell(nullptr);
    house.building->addCell(other, 2);
    EXPECT_EQ(Contents::Incomplete, house.inspect());
    house.building->impl->cellCount(0);
    EXPECT_EQ(Contents::Incomplete, house.inspect());
}
TEST(VluCommandoDemolition, UnknownRootItemsAndExtraCellsFailClosed) {
    House house;
    Reference<StoredItem*> item = new StoredItem(house.building);
    house.building->putInContainer(item, 10);
    EXPECT_EQ(Contents::StoredItems, house.inspect());
    House other;
    Reference<EmptyCell*> extra = new EmptyCell(other.building);
    other.building->putInContainer(extra, 20);
    EXPECT_EQ(Contents::Incomplete, other.inspect());
    House hidden;
    Reference<EmptyCell*> unmapped = new EmptyCell(hidden.building);
    hidden.building->addCell(unmapped, 2); // metadata still claims only one cell
    EXPECT_EQ(Contents::Incomplete, hidden.inspect());
}
TEST(VluCommandoDemolition, FixturesWithForeignParentsAreNotProofOfEmptiness) {
    House house;
    Reference<StoredItem*> foreign = new StoredItem();
    Reference<StoredItem*> fixture = new StoredItem(foreign);
    house.building->impl->child(fixture);
    EXPECT_EQ(Contents::Incomplete, house.inspect());
}
TEST(VluCommandoDemolition, CreatureFixturesAreNeverTreatedAsEmpty) {
    House house;
    Reference<CreatureObject*> creature = new CreatureObject();
    house.building->impl->child(creature);
    EXPECT_EQ(Contents::Occupied, house.inspect());
    House exterior;
    exterior.building->impl->creature(creature);
    EXPECT_EQ(Contents::Occupied, exterior.inspect());
}
TEST(VluCommandoDemolition, CyclicFixturesAndExcessiveCellCountsFailClosed) {
    House house;
    Reference<StoredItem*> fixture = new StoredItem();
    fixture->impl->child(fixture);
    house.building->impl->child(fixture);
    EXPECT_EQ(Contents::Incomplete, house.inspect());
    house.building->impl->cellCount(513);
    EXPECT_EQ(Contents::TooComplex, house.inspect());
    fixture->getChildObjects()->removeAll(); // release synthetic self-reference
}
TEST(VluCommandoDemolition, EveryPlayerAdmissionGateIsRequired) {
    auto facts = emptyEnemy();
    EXPECT_EQ(Target::EmptyPlayerBuilding, eligible(facts, Contents::Empty));
    for (bool Eligibility::* field : {&Eligibility::masterCommando, &Eligibility::activePlayer,
         &Eligibility::outdoors, &Eligibility::inRangeAndLineOfSight, &Eligibility::enemy,
         &Eligibility::playerBuilding, &Eligibility::ownerOnline}) {
        auto rejected = facts; rejected.*field = false;
        EXPECT_EQ(Target::None, eligible(rejected, Contents::Empty));
    }
    facts.protectedInfrastructure = true;
    EXPECT_EQ(Target::None, eligible(facts, Contents::Empty));
}
TEST(VluCommandoDemolition, FactionLabelDoesNotBypassBaseGatesOrStoredBelongings) {
    auto facts = emptyEnemy();
    facts.playerBuilding = facts.ownerOnline = false;
    facts.factionBuilding = true;
    EXPECT_EQ(Target::None, eligible(facts, Contents::Empty));
    facts.factionDestructionGatesPassed = true;
    EXPECT_EQ(Target::FactionBuilding, eligible(facts, Contents::Empty));
    for (Contents state : {Contents::StoredItems, Contents::Occupied, Contents::Incomplete, Contents::TooComplex})
        EXPECT_EQ(Target::None, eligible(facts, state));
}
