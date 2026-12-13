#include "gtest/gtest.h"
#include "server/zone/objects/manufactureschematic/factoryblueprint/FactoryBlueprint.h"
#include "server/zone/objects/manufactureschematic/ManufactureSchematic.h"
#include "server/zone/objects/installation/factory/FactoryObject.h"
#include "server/zone/objects/factorycrate/FactoryCrate.h"
#include "server/zone/objects/tangible/component/Component.h"
#include "server/zone/objects/resource/ResourceContainer.h"
#include "server/zone/objects/factorycrate/VluComponentBatchUnits.h"

namespace {
class UnitCrateImpl : public FactoryCrateImplementation {
public:
    using FactoryCrateImplementation::readObjectMember;
    bool destroyedWorld = false, destroyedDatabase = false;
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
    void destroyObjectFromWorld(bool) override { destroyedWorld = true; }
    void destroyObjectFromDatabase(bool) override { destroyedDatabase = true; }
    uint32 remainder() const { return componentBatchRemaining; }
};
class UnitCrate : public FactoryCrate {
public:
    UnitCrateImpl* impl;
    UnitCrate() : FactoryCrate(DummyConstructorParameter::instance()) {
        impl = new UnitCrateImpl(); _setImplementation(impl); impl->attach(this);
        initializeContainerObjectsMap();
    }
};
Reference<UnitCrate*> batchCrate(TangibleObject* prototype, int batches, uint64 oid) {
    Reference<UnitCrate*> crate = new UnitCrate();
    crate->_setObjectID(oid); crate->setMaxCapacity(1000);
    crate->setUseCount(batches, false);
    crate->getContainerObjects()->put(prototype->getObjectID(), prototype);
    prototype->setParent(crate, false);
    return crate;
}
class AuditSchematicImpl : public ManufactureSchematicImplementation {
public:
    void attach(DistributedObjectStub* stub, TangibleObject* a, TangibleObject* b, TangibleObject* c) {
        _setStub(stub);
        manufactureLimit = 200;
        factoryBlueprint.addIngredient(a, 1, true);
        factoryBlueprint.addIngredient(b, 1, true);
        factoryBlueprint.addIngredient(c, 1, true);
    }
};
class AuditSchematic : public ManufactureSchematic {
public:
    AuditSchematic(TangibleObject* a, TangibleObject* b, TangibleObject* c)
        : ManufactureSchematic(DummyConstructorParameter::instance()) {
        auto impl = new AuditSchematicImpl();
        _setImplementation(impl);
        impl->attach(this, a, b, c);
    }
};
void match(BlueprintEntry* entry, SceneObject* hopper, TangibleObject* item) {
    entry->setHopper(hopper);
    entry->clearMatches();
    entry->addMatch(item);
}
Reference<TangibleObject*> hopper() {
    Reference<TangibleObject*> value = new TangibleObject();
    value->_setObjectID(9800100);
    value->initializeContainerObjectsMap();
    return value;
}
}

TEST(VluFactoryStackAudit, LooseComponentOneUnitAndTwoHundredCycles) {
    auto input = hopper();
    Reference<FactoryObject*> factory = new FactoryObject();
    Reference<Component*> component = new Component();
    component->_setObjectID(9800101);
    component->setUseCount(500, false);
    component->setParent(input, false);
    BlueprintEntry entry;
    entry.setQuantity(1);
    match(&entry, input, component);
    ASSERT_TRUE(entry.hasEnoughResources());
    entry.removeResources(factory);
    ASSERT_EQ(499, component->getUseCount());
    for (int i = 1; i < 200; ++i) {
        ASSERT_TRUE(entry.hasEnoughResources());
        entry.removeResources(factory);
    }
    EXPECT_EQ(300, component->getUseCount());
    EXPECT_EQ(input->getObjectID(), component->getParentID());
}

TEST(VluFactoryStackAudit, FactoryCrateOneUnitAndTwoHundredCycles) {
    auto input = hopper();
    Reference<FactoryObject*> factory = new FactoryObject();
    Reference<FactoryCrate*> crate = new FactoryCrate();
    crate->_setObjectID(9800102);
    crate->setMaxCapacity(1000);
    crate->setUseCount(800, false);
    crate->setParent(input, false);
    crate->initializeContainerObjectsMap();
    Reference<Component*> prototype = new Component();
    prototype->_setObjectID(9800110);
    prototype->setUseCount(1, false);
    crate->getContainerObjects()->put(prototype->getObjectID(), prototype.get());
    prototype->setParent(crate, false);
    BlueprintEntry entry;
    entry.setQuantity(1);
    match(&entry, input, crate);
    ASSERT_TRUE(entry.hasEnoughResources());
    entry.removeResources(factory);
    ASSERT_EQ(799, crate->getUseCount());
    for (int i = 1; i < 200; ++i) {
        ASSERT_TRUE(entry.hasEnoughResources());
        entry.removeResources(factory);
    }
    EXPECT_EQ(600, crate->getUseCount());
    EXPECT_EQ(input->getObjectID(), crate->getParentID());
}

TEST(VluFactoryStackAudit, ActualManufactureItemConsumesOneEachAndOneSchematicUse) {
    auto input = hopper();
    Reference<FactoryObject*> factory = new FactoryObject();
    Reference<Component*> a = new Component();
    Reference<Component*> b = new Component();
    Reference<Component*> c = new Component();
    a->_setObjectID(9800201); b->_setObjectID(9800202); c->_setObjectID(9800203);
    a->setCustomObjectName(UnicodeString("Audit A"), false);
    b->setCustomObjectName(UnicodeString("Audit B"), false);
    c->setCustomObjectName(UnicodeString("Audit C"), false);
    a->setSerialNumber("audit-a"); b->setSerialNumber("audit-b"); c->setSerialNumber("audit-c");
    a->setUseCount(500, false); b->setUseCount(650, false); c->setUseCount(800, false);
    a->setParent(input, false); b->setParent(input, false); c->setParent(input, false);
    Reference<AuditSchematic*> schematic = new AuditSchematic(a, b, c);
    ASSERT_EQ(3, schematic->getBlueprintSize());
    match(schematic->getBlueprintEntry(0), input, a);
    match(schematic->getBlueprintEntry(1), input, b);
    match(schematic->getBlueprintEntry(2), input, c);
    String type, missing;
    schematic->canManufactureItem(type, missing);
    ASSERT_TRUE(missing.isEmpty());
    schematic->manufactureItem(factory);
    EXPECT_EQ(199, schematic->getManufactureLimit());
    EXPECT_EQ(499, a->getUseCount()); EXPECT_EQ(649, b->getUseCount()); EXPECT_EQ(799, c->getUseCount());
    for (int i = 1; i < 200; ++i) {
        type = ""; missing = "";
        schematic->canManufactureItem(type, missing);
        ASSERT_TRUE(missing.isEmpty());
        schematic->manufactureItem(factory);
    }
    EXPECT_EQ(0, schematic->getManufactureLimit());
    EXPECT_EQ(300, a->getUseCount()); EXPECT_EQ(450, b->getUseCount()); EXPECT_EQ(600, c->getUseCount());
}

TEST(VluFactoryStackAudit, ResourceConsumptionUsesResourceQuantity) {
    auto input = hopper();
    Reference<FactoryObject*> factory = new FactoryObject();
    Reference<ResourceContainer*> resource = new ResourceContainer();
    resource->_setObjectID(9800301);
    resource->setQuantity(5000, false);
    resource->setParent(input, false);
    BlueprintEntry entry;
    entry.setQuantity(12);
    match(&entry, input, resource);
    ASSERT_TRUE(entry.hasEnoughResources());
    entry.removeResources(factory);
    EXPECT_EQ(4988, resource->getUseCount());
    for (int i = 1; i < 200; ++i) entry.removeResources(factory);
    EXPECT_EQ(2600, resource->getUseCount());
}

TEST(VluFactoryStackAudit, RepeatedBlueprintAssignmentMustNotDuplicateConsumptionEntries) {
    Reference<Component*> part = new Component();
    part->setCustomObjectName(UnicodeString("Audit part"), false);
    FactoryBlueprint source, target;
    source.addIngredient(part, 1, true);
    target = source;
    ASSERT_EQ(1, target.getCompleteSize());
    ASSERT_EQ(1, target.getConsolidatedSize());
    target = source;
    EXPECT_EQ(1, target.getCompleteSize());
    EXPECT_EQ(1, target.getConsolidatedSize());
}

TEST(VluFactoryStackAudit, CratedComponentBatchMustNotSpendEightHundredUnitsForOneIngredient) {
    auto input = hopper();
    Reference<FactoryObject*> factory = new FactoryObject();
    Reference<FactoryCrate*> crate = new FactoryCrate();
    crate->_setObjectID(9800401);
    crate->initializeContainerObjectsMap();
    crate->setMaxCapacity(1000);
    crate->setUseCount(2, false);
    crate->setParent(input, false);
    Reference<Component*> batch = new Component();
    batch->_setObjectID(9800402);
    batch->setUseCount(800, false);
    batch->setParent(crate, false);
    crate->getContainerObjects()->put(batch->getObjectID(), batch.get());
    ASSERT_EQ(batch.get(), crate->getPrototype().get());
    BlueprintEntry entry;
    entry.setQuantity(1);
    match(&entry, input, crate);
    ASSERT_TRUE(entry.hasEnoughResources());
    entry.removeResources(factory);
    // This documents the mismatch between crate item count and component units.
    // It is not proof the player's input was a crated batch.
    EXPECT_EQ(1599, crate->getIngredientUnitCount());
    EXPECT_EQ(800, batch->getUseCount());
}

TEST(VluFactoryComponentUnits, TwoHundredCyclesFromExistingSingleBatchCrates) {
    auto input = hopper();
    Reference<FactoryObject*> factory = new FactoryObject();
    Reference<Component*> a = new Component(), b = new Component(), c = new Component();
    a->_setObjectID(9800501); b->_setObjectID(9800502); c->_setObjectID(9800503);
    a->setCustomObjectName(UnicodeString("Suspension"), false);
    b->setCustomObjectName(UnicodeString("Duration"), false);
    c->setCustomObjectName(UnicodeString("Controller"), false);
    a->setSerialNumber("a"); b->setSerialNumber("b"); c->setSerialNumber("c");
    a->setUseCount(500, false); b->setUseCount(650, false); c->setUseCount(800, false);
    auto ca = batchCrate(a, 1, 9800511), cb = batchCrate(b, 1, 9800512), cc = batchCrate(c, 1, 9800513);
    ca->setParent(input, false); cb->setParent(input, false); cc->setParent(input, false);
    Reference<AuditSchematic*> schematic = new AuditSchematic(a, b, c);
    match(schematic->getBlueprintEntry(0), input, ca);
    match(schematic->getBlueprintEntry(1), input, cb);
    match(schematic->getBlueprintEntry(2), input, cc);
    for (int i = 0; i < 200; ++i) {
        String type, missing;
        schematic->canManufactureItem(type, missing);
        ASSERT_TRUE(missing.isEmpty());
        schematic->manufactureItem(factory);
        EXPECT_EQ(199-i, schematic->getManufactureLimit());
        EXPECT_EQ(499-i, ca->getIngredientUnitCount());
        EXPECT_EQ(649-i, cb->getIngredientUnitCount());
        EXPECT_EQ(799-i, cc->getIngredientUnitCount());
    }
    EXPECT_EQ(1, ca->getUseCount());
    EXPECT_EQ(500, a->getUseCount());
}

TEST(VluFactoryComponentUnits, CrossesBatchBoundaryWithoutDiscardingPartialBatch) {
    Reference<Component*> part = new Component(); part->_setObjectID(9800601); part->setUseCount(500, false);
    auto crate = batchCrate(part, 2, 9800602);
    ASSERT_TRUE(crate->consumeIngredientUnits(499, false));
    EXPECT_EQ(501, crate->getIngredientUnitCount()); EXPECT_EQ(1, crate->impl->remainder());
    ASSERT_TRUE(crate->consumeIngredientUnits(1, false));
    EXPECT_EQ(500, crate->getIngredientUnitCount()); EXPECT_EQ(1, crate->getUseCount());
    EXPECT_EQ(0, crate->impl->remainder());
    ASSERT_TRUE(crate->consumeIngredientUnits(499, false));
    EXPECT_EQ(1, crate->getIngredientUnitCount());
    ASSERT_TRUE(crate->consumeIngredientUnits(1, false));
    EXPECT_EQ(0, crate->getIngredientUnitCount());
    EXPECT_TRUE(crate->impl->destroyedWorld); EXPECT_TRUE(crate->impl->destroyedDatabase);
    EXPECT_FALSE(crate->consumeIngredientUnits(1, false));
}

TEST(VluFactoryComponentUnits, MedicineChargesDoNotMultiplyFactoryItemCount) {
    Reference<TangibleObject*> medicine = new TangibleObject(); medicine->_setObjectID(9800701);
    medicine->setUseCount(800, false);
    auto crate = batchCrate(medicine, 2, 9800702);
    EXPECT_EQ(2, crate->getIngredientUnitCount());
    ASSERT_TRUE(crate->consumeIngredientUnits(1, false));
    EXPECT_EQ(1, crate->getIngredientUnitCount()); EXPECT_EQ(800, medicine->getUseCount());
}

TEST(VluFactoryComponentUnits, InsufficientAndZeroConsumptionAreNonMutating) {
    Reference<Component*> part = new Component(); part->_setObjectID(9800801); part->setUseCount(650, false);
    auto crate = batchCrate(part, 1, 9800802);
    EXPECT_FALSE(crate->consumeIngredientUnits(651, false));
    EXPECT_FALSE(crate->consumeIngredientUnits(0, false));
    EXPECT_EQ(650, crate->getIngredientUnitCount()); EXPECT_EQ(0, crate->impl->remainder());
}

TEST(VluFactoryComponentUnits, MixedCrateAndLooseMatchesSpendOnlyRequiredUnits) {
    auto input = hopper(); Reference<FactoryObject*> factory = new FactoryObject();
    Reference<Component*> part = new Component(), loose = new Component();
    part->_setObjectID(9800901); part->setUseCount(650, false);
    loose->_setObjectID(9800902); loose->setUseCount(800, false); loose->setParent(input, false);
    auto crate = batchCrate(part, 1, 9800903); crate->setParent(input, false);
    BlueprintEntry entry; entry.setQuantity(1200); entry.setHopper(input);
    entry.addMatch(crate); entry.addMatch(loose);
    ASSERT_TRUE(entry.hasEnoughResources()); entry.removeResources(factory);
    EXPECT_EQ(0, crate->getUseCount()); EXPECT_EQ(250, loose->getUseCount());
}

TEST(VluFactoryComponentUnits, MovedMatchIsNotConsumedOutsideHopper) {
    auto input = hopper(); Reference<FactoryObject*> factory = new FactoryObject();
    Reference<Component*> moved = new Component(), valid = new Component();
    moved->setUseCount(500, false); valid->setUseCount(500, false); valid->setParent(input, false);
    BlueprintEntry entry; entry.setQuantity(1); entry.setHopper(input); entry.addMatch(moved); entry.addMatch(valid);
    ASSERT_TRUE(entry.hasEnoughResources()); entry.removeResources(factory);
    EXPECT_EQ(500, moved->getUseCount()); EXPECT_EQ(499, valid->getUseCount());
}

TEST(VluFactoryComponentUnits, PersistedRemainderUsesNativeMemberSerialization) {
    Reference<Component*> part = new Component(); part->_setObjectID(9801001); part->setUseCount(800, false);
    part->initializeContainerObjectsMap();
    auto crate = batchCrate(part, 2, 9801002);
    ASSERT_TRUE(crate->consumeIngredientUnits(123, false));
    ObjectOutputStream saved(500); crate->writeObject(&saved);
    ObjectInputStream loaded; saved.copy(&loaded, 0); loaded.reset();
    auto restored = batchCrate(part, 2, 9801003);
    const uint16 fields = loaded.readShort(); bool found = false;
    for (int i = 0; i < fields; ++i) {
        const uint32 id = loaded.readInt(); const uint32 size = loaded.readInt(); const int end = loaded.getOffset() + size;
        if (id == STRING_HASHCODE("FactoryCrate.componentBatchRemaining")) {
            ASSERT_TRUE(restored->impl->readObjectMember(&loaded, id)); found = true;
        }
        loaded.setOffset(end);
    }
    ASSERT_TRUE(found); EXPECT_EQ(677, restored->impl->remainder());
    EXPECT_EQ(1477, restored->getIngredientUnitCount());
}

TEST(VluFactoryComponentUnits, SplittingAndInventoryExtractionConserveUnits) {
    using namespace VluComponentBatchUnits;
    State partial; ASSERT_TRUE(consume(8, 800, 0, 1, partial));
    EXPECT_EQ(6399, available(partial.items, 800, partial.remainder));
    // Stock split leaves the partial front in the original; new batches are full.
    EXPECT_EQ(6399, available(5, 800, partial.remainder) + available(3, 800, 0));
    const auto extracted = firstItem(partial.items, 800, partial.remainder);
    EXPECT_EQ(799, extracted);
    EXPECT_EQ(6399, extracted + available(partial.items-1, 800, 0));
}

TEST(VluFactoryComponentUnits, WideCountsCannotOverflowAndCorruptRemaindersFailClosed) {
    using namespace VluComponentBatchUnits;
    EXPECT_EQ(uint64_t(4000000000ULL), available(1000000, 4000, 0));
    EXPECT_EQ(0, available(2, 800, 801));
    State next{77,77}; EXPECT_FALSE(consume(2, 800, 801, 1, next));
    EXPECT_EQ(77, next.items); EXPECT_EQ(77, next.remainder);
}
