#include "gtest/gtest.h"
#include "server/zone/objects/scene/InventoryLock.h"
#include "server/zone/objects/player/sessions/crafting/CraftedItemName.h"
#include "conf/ConfigManager.h"
#include "server/zone/managers/components/ComponentManager.h"
#include "server/zone/objects/scene/components/ZoneComponent.h"

namespace {
class DisposalPlayerImplementation : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		creditObject = new CreditObject();
	}
};

class DisposalPlayer : public CreatureObject {
public:
	DisposalPlayer() : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new DisposalPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class DisposalImplementation : public TangibleObjectImplementation {
public:
	using TangibleObjectImplementation::readObjectMember;
	int databaseDeletes = 0;
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void destroyObjectFromDatabase(bool recursive) override { ++databaseDeletes; }
};

class DisposalProbe : public TangibleObject {
public:
	int worldDeletes = 0;
	DisposalImplementation* implementation;
	DisposalProbe() : TangibleObject(DummyConstructorParameter::instance()) {
		implementation = new DisposalImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class DisposalZone : public ZoneComponent {
public:
	void destroyObjectFromWorld(SceneObject* item, bool notify) const override {
		auto probe = dynamic_cast<DisposalProbe*>(item);
		if (probe != nullptr) ++probe->worldDeletes;
		auto parent = item->getParent().get();
		if (parent != nullptr) parent->getContainerObjects()->drop(item->getObjectID());
		item->setParent(nullptr, false);
	}
};

class InventoryLockTest : public ::testing::Test {
protected:
	uint64 nextID = 9200000;
	Reference<CreatureObject*> player;
	Reference<DisposalProbe*> inventory;
	Reference<DisposalProbe*> item() {
		Reference<DisposalProbe*> result = new DisposalProbe();
		result->_setObjectID(++nextID);
		result->initializeContainerObjectsMap();
		auto data = TemplateManager::instance()->getTemplate(String("object/weapon/ranged/pistol/pistol_cdef.iff").hashCode());
		result->loadTemplateData(data);
		result->setZoneComponent("InventoryLockTestZone");
		return result;
	}
	void put(SceneObject* parent, SceneObject* child) {
		parent->getContainerObjects()->put(child->getObjectID(), child);
		child->setParent(parent, false);
	}
	void SetUp() override {
		ConfigManager::instance()->loadConfigData();
		if (TemplateManager::instance()->loadedTemplatesCount == 0) TemplateManager::instance()->loadLuaTemplates();
		if (ComponentManager::instance()->getComponent<ZoneComponent*>("InventoryLockTestZone") == nullptr)
			ComponentManager::instance()->putComponent("InventoryLockTestZone", new DisposalZone());
		player = new DisposalPlayer();
		player->_setObjectID(++nextID);
		player->loadTemplateData(TemplateManager::instance()->getTemplate(String("object/creature/player/human_male.iff").hashCode()));
		player->initializeContainerObjectsMap();
		inventory = item();
		player->getSlottedObjects()->put("inventory", inventory.get());
		inventory->setParent(player, false);
	}
};
}

TEST_F(InventoryLockTest, LockUnlockChecksOwnershipAndPreservesNoTrade) {
	auto weapon = item(); put(inventory, weapon);
	EXPECT_FALSE(weapon->isDisposalLocked());
	weapon->setForceNoTrade(true);
	EXPECT_TRUE(InventoryLock::change(player, weapon, true));
	EXPECT_TRUE(weapon->isDisposalLocked());
	Reference<CreatureObject*> stranger = new CreatureObject();
	stranger->_setObjectID(++nextID);
	stranger->loadTemplateData(TemplateManager::instance()->getTemplate(String("object/creature/player/human_male.iff").hashCode()));
	EXPECT_FALSE(InventoryLock::change(stranger, weapon, false));
	EXPECT_TRUE(weapon->isDisposalLocked());
	EXPECT_TRUE(InventoryLock::change(player, weapon, false));
	EXPECT_TRUE(weapon->isForceNoTrade());
	EXPECT_FALSE(InventoryLock::canManage(player, inventory));
	EXPECT_FALSE(InventoryLock::canManage(player, player));
}

TEST_F(InventoryLockTest, ActualWipeLoopTerminatesAndRetainsNestedLocks) {
	auto ordinary = item(), locked = item(), bag = item(), nested = item();
	put(inventory, ordinary); put(inventory, locked); put(inventory, bag); put(bag, nested);
	locked->setDisposalLocked(true); nested->setDisposalLocked(true);
	int retained = -1;
	EXPECT_EQ(1, InventoryLock::wipeInventory(inventory, retained));
	EXPECT_EQ(2, retained);
	EXPECT_EQ(1, ordinary->worldDeletes); EXPECT_EQ(1, ordinary->implementation->databaseDeletes);
	EXPECT_EQ(0, locked->worldDeletes); EXPECT_EQ(0, bag->worldDeletes); EXPECT_EQ(0, nested->implementation->databaseDeletes);
	EXPECT_EQ(2, inventory->getContainerObjectsSize());
	EXPECT_EQ(0, InventoryLock::wipeInventory(inventory, retained));
	EXPECT_EQ(2, retained);
	locked->setDisposalLocked(false); nested->setDisposalLocked(false);
	EXPECT_EQ(2, InventoryLock::wipeInventory(inventory, retained));
	EXPECT_EQ(0, retained);
}

TEST_F(InventoryLockTest, AncestorLocksAndManualTransferAreEnforcedWithoutBlockingConsumption) {
	auto bag = item(), component = item(), otherBag = item();
	put(inventory, bag); put(bag, component); put(inventory, otherBag);
	bag->setDisposalLocked(true);
	EXPECT_TRUE(InventoryLock::isProtected(component));
	EXPECT_TRUE(InventoryLock::canUserTransfer(player, component, otherBag));
	EXPECT_TRUE(InventoryLock::canUserTransfer(player, bag, player));
	auto external = item();
	EXPECT_FALSE(InventoryLock::canUserTransfer(player, component, external));
	EXPECT_FALSE(InventoryLock::canUserTransfer(player, bag, external));
	// Generic quest/crafting destruction remains callable, rather than a silent
	// no-op after the caller has already granted a reward or consumed input.
	component->destroyObjectFromWorld(true); component->destroyObjectFromDatabase(true);
	EXPECT_EQ(1, component->worldDeletes); EXPECT_EQ(1, component->implementation->databaseDeletes);
}

TEST_F(InventoryLockTest, SerializedLockFieldRoundTripsWithDeterministicNewDefaults) {
	auto source = item(), loaded = item();
	EXPECT_FALSE(loaded->isDisposalLocked());
	source->setDisposalLocked(true);
	ObjectOutputStream output(500);
	static_cast<ManagedObject*>(source.get())->writeObject(&output);
	output.reset();
	ObjectInputStream input;
	output.copy(&input, 0); input.reset();
	// Exercise the generated writer and named-field reader, without deserializing
	// unrelated ZoneReference data (which requires a running ServerCore world).
	bool found = false;
	uint16 fields = input.readShort();
	for (int i = 0; i < fields; ++i) {
		uint32 name = input.readInt();
		uint32 size = input.readInt();
		int start = input.getOffset();
		if (name == String("SceneObject.disposalLocked").hashCode()) {
			ASSERT_FALSE(found);
			ASSERT_TRUE(loaded->implementation->readObjectMember(&input, name));
			found = true;
		}
		input.setOffset(start + size);
	}
	ASSERT_TRUE(found);
	EXPECT_TRUE(loaded->isDisposalLocked());
	loaded->setDisposalLocked(false);
	EXPECT_FALSE(loaded->isDisposalLocked());
	EXPECT_TRUE(source->isDisposalLocked());
}

TEST_F(InventoryLockTest, StaleJunkSelectionDoesNotPayOrDeleteLockedItem) {
	auto junk = item(); put(inventory, junk);
	junk->setDisposalLocked(true);
	int before = player->getCashCredits();
	EXPECT_EQ(0, InventoryLock::sellJunk(player, junk, 20));
	EXPECT_EQ(before, player->getCashCredits());
	EXPECT_EQ(0, junk->worldDeletes); EXPECT_EQ(0, junk->implementation->databaseDeletes);
	EXPECT_EQ(0, InventoryLock::sellJunk(nullptr, junk, 20));
}

TEST_F(InventoryLockTest, UnlockedJunkSalePaysAndDeletesExactlyOnce) {
	auto junk = item(); put(inventory, junk);
	junk->setJunkValue(50);
	String noCrafter;
	junk->setCraftersName(noCrafter);
	junk->setMaxCondition(1000, false);
	junk->setConditionDamage(0, false);
	int before = player->getCashCredits();
	EXPECT_EQ(1000, InventoryLock::sellJunk(player, junk, 20));
	EXPECT_EQ(before + 1000, player->getCashCredits());
	EXPECT_EQ(1, junk->worldDeletes); EXPECT_EQ(1, junk->implementation->databaseDeletes);
	EXPECT_EQ(0, InventoryLock::sellJunk(player, junk, 20));
	EXPECT_EQ(before + 1000, player->getCashCredits());
	EXPECT_EQ(1, junk->worldDeletes); EXPECT_EQ(1, junk->implementation->databaseDeletes);
}

TEST(CraftedItemNameTest, ValidRgbNamesResetAndHaveCleanPlainLabels) {
	String result;
	ASSERT_TRUE(CraftedItemName::normalize("\\#FF8800Forged Blade", result));
	EXPECT_EQ(String("\\#FF8800Forged Blade\\#."), result);
	EXPECT_EQ(String("Forged Blade"), CraftedItemName::plain(result));
	ASSERT_TRUE(CraftedItemName::normalize("\\#aa00FFTwo \\#00FFFFColors\\#.", result));
	EXPECT_EQ(String("Two Colors"), CraftedItemName::plain(result));
	ASSERT_TRUE(CraftedItemName::normalize("Normal Name", result));
	EXPECT_EQ(String("Normal Name"), result);
	ASSERT_TRUE(CraftedItemName::normalize("", result));
	EXPECT_TRUE(result.isEmpty());
}

TEST(CraftedItemNameTest, RejectsMalformedMarkupControlTextAndInvisibleNames) {
	String result;
	for (const char* value : {"\\#FF00", "\\#GG0000Name", "\\#pcontrast2 Name", "\\@bad", "\\#FFFFFF", "   ", "Bad\nName"})
		EXPECT_FALSE(CraftedItemName::normalize(value, result)) << value;
	String longName;
	for (int i = 0; i < 129; ++i) longName += "a";
	EXPECT_FALSE(CraftedItemName::normalize(longName, result));
	EXPECT_EQ(String("Red"), CraftedItemName::plain("\\#FF0000Red\\#."));
}
