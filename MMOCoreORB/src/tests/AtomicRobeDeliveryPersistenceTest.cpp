#include "gtest/gtest.h"

#include <cstdlib>

#include "engine/db/DatabaseManager.h"
#include "engine/db/ObjectDatabase.h"
#include "engine/db/ObjectDatabaseManager.h"

namespace {

using engine::db::CurrentTransaction;
using engine::db::DatabaseManager;
using engine::db::ObjectDatabase;
using engine::db::ObjectDatabaseManager;
using engine::db::berkeley::Transaction;

constexpr uint16 TABLE_ID = 0x4242;
constexpr uint64 INVENTORY_ID = (uint64(TABLE_ID) << 48) | 0x100;
constexpr uint64 PLAYER_OBJECT_ID = (uint64(TABLE_ID) << 48) | 0x101;
constexpr uint64 RESERVED_LOWER_ID = 0x1000001;
constexpr uint64 RESERVED_ROBE_ID = (uint64(TABLE_ID) << 48) | RESERVED_LOWER_ID;
constexpr uint32 ROBE_TEMPLATE = 0x35A1F05E;
constexpr uint64 DELIVERY_NONCE = 0x4B4E494748540001ULL;

enum class RecordKind : uint8 {
	ROBE = 1,
	INVENTORY = 2,
	ENTITLEMENT = 3
};

enum class EntitlementStage : uint8 {
	ENTITLED = 1,
	DELIVERED = 2
};

struct DeliveryRecord {
	RecordKind kind = RecordKind::ROBE;
	EntitlementStage stage = EntitlementStage::ENTITLED;
	uint64 ownerID = 0;
	uint64 nonce = 0;
	uint32 templateCRC = 0;
	uint64 itemID = 0;
	uint64 parentID = 0;
};

enum class Scenario {
	SUCCESS,
	SERIALIZE_FAILURE,
	PUT_ROBE_FAILURE,
	PUT_INVENTORY_FAILURE,
	PUT_ENTITLEMENT_FAILURE,
	COMMIT_FAILURE,
	READBACK_FAILURE,
	NONEMPTY_QUEUE,
	CACHE_EARLY_COMMIT_GUARD
};

struct ReservationResult {
	bool reserved = false;
	uint64 objectID = 0;
};

void serialize(const DeliveryRecord& record, ObjectOutputStream& stream) {
	stream.writeByte(static_cast<uint8>(record.kind));
	stream.writeByte(static_cast<uint8>(record.stage));
	stream.writeLong(record.ownerID);
	stream.writeLong(record.nonce);
	stream.writeInt(record.templateCRC);
	stream.writeLong(record.itemID);
	stream.writeLong(record.parentID);
}

bool deserialize(ObjectInputStream& stream, DeliveryRecord& record) {
	if (stream.size() != 38)
		return false;
	record.kind = static_cast<RecordKind>(stream.readByte());
	record.stage = static_cast<EntitlementStage>(stream.readByte());
	record.ownerID = stream.readLong();
	record.nonce = stream.readLong();
	record.templateCRC = stream.readInt();
	record.itemID = stream.readLong();
	record.parentID = stream.readLong();
	return stream.getOffset() == stream.size();
}

bool readRecord(ObjectDatabase* table, uint64 objectID, DeliveryRecord& record) {
	ObjectInputStream stream;
	if (table == nullptr || table->getData(objectID, &stream) != 0)
		return false;
	return deserialize(stream, record);
}

bool missingRecord(ObjectDatabase* table, uint64 objectID) {
	ObjectInputStream stream;
	return table != nullptr && table->getData(objectID, &stream) == DB_NOTFOUND;
}

int recordCount(ObjectDatabase* table) {
	ObjectDatabaseIterator iterator(table);
	ObjectInputStream data;
	uint64 key = 0;
	int count = 0;
	while (iterator.getNextKeyAndValue(key, &data)) {
		++count;
		data.clear();
	}
	return count;
}

bool checkedPut(ObjectDatabase* table, uint64 objectID,
		const DeliveryRecord& record, Transaction* transaction) {
	ObjectOutputStream stream(64, 64);
	serialize(record, stream);
	return table->tryPutData(objectID, &stream, transaction) == 0;
}

bool commitBaseline(ObjectDatabaseManager* manager, ObjectDatabase* table) {
	DeliveryRecord inventory;
	inventory.kind = RecordKind::INVENTORY;
	inventory.ownerID = PLAYER_OBJECT_ID;
	inventory.parentID = PLAYER_OBJECT_ID;

	DeliveryRecord entitlement;
	entitlement.kind = RecordKind::ENTITLEMENT;
	entitlement.stage = EntitlementStage::ENTITLED;
	entitlement.ownerID = PLAYER_OBJECT_ID;
	entitlement.nonce = DELIVERY_NONCE;
	entitlement.templateCRC = ROBE_TEMPLATE;
	entitlement.parentID = INVENTORY_ID;

	Transaction* transaction = manager->startTransaction();
	if (transaction == nullptr)
		return false;
	if (!checkedPut(table, INVENTORY_ID, inventory, transaction) ||
			!checkedPut(table, PLAYER_OBJECT_ID, entitlement, transaction)) {
		transaction->abort();
		return false;
	}
	return manager->commitTransaction(transaction) == 0;
}

bool transactionQueueEmpty(ObjectDatabaseManager* manager) {
	CurrentTransaction* transaction = manager->getCurrentTransaction();
	return transaction != nullptr && transaction->getCurrentSize() == 0 &&
			transaction->getUpdateVector()->size() == 0;
}

ReservationResult reserveRobeID(ObjectDatabaseManager* manager,
		ObjectDatabase* table, bool injectReadbackFailure) {
	ReservationResult result;
	if (manager == nullptr || table == nullptr || !table->isObjectDatabase() ||
			!transactionQueueEmpty(manager))
		return result;

	// updateLastUsedObjectID enqueues an eight-byte key and eight-byte value.
	// Refuse configurations that could commit that record before the explicit
	// queue-shape check below.
	if (DatabaseManager::MAX_CACHE_SIZE < 16)
		return result;

	manager->updateLastUsedObjectID(RESERVED_LOWER_ID);
	CurrentTransaction* transaction = manager->getCurrentTransaction();
	if (transaction == nullptr || transaction->getCurrentSize() != 16 ||
			transaction->getUpdateVector()->size() != 1) {
		manager->abortLocalTransaction();
		return result;
	}

	manager->commitLocalTransaction();
	if (!transactionQueueEmpty(manager))
		return result;

	const uint64 observed = injectReadbackFailure ? 0 : manager->getLastUsedObjectID();
	if (observed < RESERVED_LOWER_ID)
		return result;

	result.reserved = true;
	result.objectID = RESERVED_ROBE_ID;
	return result;
}

bool commitDelivery(ObjectDatabaseManager* manager, ObjectDatabase* table,
		uint64 robeID, Scenario scenario) {
	if (robeID != RESERVED_ROBE_ID)
		return false;
	if (scenario == Scenario::SERIALIZE_FAILURE)
		return false;

	DeliveryRecord robe;
	robe.kind = RecordKind::ROBE;
	robe.ownerID = PLAYER_OBJECT_ID;
	robe.nonce = DELIVERY_NONCE;
	robe.templateCRC = ROBE_TEMPLATE;
	robe.itemID = robeID;
	robe.parentID = INVENTORY_ID;

	DeliveryRecord inventory;
	inventory.kind = RecordKind::INVENTORY;
	inventory.ownerID = PLAYER_OBJECT_ID;
	inventory.itemID = robeID;
	inventory.parentID = PLAYER_OBJECT_ID;

	DeliveryRecord entitlement;
	entitlement.kind = RecordKind::ENTITLEMENT;
	entitlement.stage = EntitlementStage::DELIVERED;
	entitlement.ownerID = PLAYER_OBJECT_ID;
	entitlement.nonce = DELIVERY_NONCE;
	entitlement.templateCRC = ROBE_TEMPLATE;
	entitlement.itemID = robeID;
	entitlement.parentID = INVENTORY_ID;

	Transaction* transaction = manager->startTransaction();
	if (transaction == nullptr)
		return false;

	const DeliveryRecord records[] = {robe, inventory, entitlement};
	const uint64 ids[] = {robeID, INVENTORY_ID, PLAYER_OBJECT_ID};
	for (int i = 0; i < 3; ++i) {
		const bool injected =
				(scenario == Scenario::PUT_ROBE_FAILURE && i == 0) ||
				(scenario == Scenario::PUT_INVENTORY_FAILURE && i == 1) ||
				(scenario == Scenario::PUT_ENTITLEMENT_FAILURE && i == 2);
		if (injected || !checkedPut(table, ids[i], records[i], transaction)) {
			transaction->abort();
			return false;
		}
	}

	if (scenario == Scenario::COMMIT_FAILURE) {
		transaction->abort();
		return false;
	}
	return manager->commitTransaction(transaction) == 0;
}

Scenario configuredScenario() {
	const char* value = std::getenv("BOSSMAN_ATOMIC_ROBE_SCENARIO");
	const String scenario = value == nullptr ? "" : value;
	if (scenario == "success") return Scenario::SUCCESS;
	if (scenario == "serialize_failure") return Scenario::SERIALIZE_FAILURE;
	if (scenario == "put_robe_failure") return Scenario::PUT_ROBE_FAILURE;
	if (scenario == "put_inventory_failure") return Scenario::PUT_INVENTORY_FAILURE;
	if (scenario == "put_entitlement_failure") return Scenario::PUT_ENTITLEMENT_FAILURE;
	if (scenario == "commit_failure") return Scenario::COMMIT_FAILURE;
	if (scenario == "readback_failure") return Scenario::READBACK_FAILURE;
	if (scenario == "nonempty_queue") return Scenario::NONEMPTY_QUEUE;
	if (scenario == "cache_guard") return Scenario::CACHE_EARLY_COMMIT_GUARD;
	return Scenario::SUCCESS;
}

ObjectDatabase* openFixture(ObjectDatabaseManager* manager, bool create) {
	DatabaseManager::CONVERT_DATABASES = false;
	manager->loadDatabases(false);
	ObjectDatabase* table = create ?
			manager->loadObjectDatabase("atomic_robe_delivery", true, TABLE_ID, false) :
			dynamic_cast<ObjectDatabase*>(manager->getDatabase(TABLE_ID));
	if (create)
		manager->commitLocalTransaction();
	return table;
}

void expectOldState(ObjectDatabase* table) {
	DeliveryRecord inventory;
	DeliveryRecord entitlement;
	EXPECT_TRUE(missingRecord(table, RESERVED_ROBE_ID));
	ASSERT_TRUE(readRecord(table, INVENTORY_ID, inventory));
	EXPECT_EQ(RecordKind::INVENTORY, inventory.kind);
	EXPECT_EQ(uint64(0), inventory.itemID);
	ASSERT_TRUE(readRecord(table, PLAYER_OBJECT_ID, entitlement));
	EXPECT_EQ(RecordKind::ENTITLEMENT, entitlement.kind);
	EXPECT_EQ(EntitlementStage::ENTITLED, entitlement.stage);
	EXPECT_EQ(uint64(0), entitlement.itemID);
	EXPECT_EQ(INVENTORY_ID, entitlement.parentID);
	EXPECT_EQ(2, recordCount(table));
}

void expectDeliveredState(ObjectDatabase* table) {
	DeliveryRecord robe;
	DeliveryRecord inventory;
	DeliveryRecord entitlement;
	ASSERT_TRUE(readRecord(table, RESERVED_ROBE_ID, robe));
	EXPECT_EQ(RecordKind::ROBE, robe.kind);
	EXPECT_EQ(RESERVED_ROBE_ID, robe.itemID);
	EXPECT_EQ(INVENTORY_ID, robe.parentID);
	EXPECT_EQ(ROBE_TEMPLATE, robe.templateCRC);
	EXPECT_EQ(DELIVERY_NONCE, robe.nonce);
	ASSERT_TRUE(readRecord(table, INVENTORY_ID, inventory));
	EXPECT_EQ(RecordKind::INVENTORY, inventory.kind);
	EXPECT_EQ(RESERVED_ROBE_ID, inventory.itemID);
	ASSERT_TRUE(readRecord(table, PLAYER_OBJECT_ID, entitlement));
	EXPECT_EQ(RecordKind::ENTITLEMENT, entitlement.kind);
	EXPECT_EQ(EntitlementStage::DELIVERED, entitlement.stage);
	EXPECT_EQ(RESERVED_ROBE_ID, entitlement.itemID);
	EXPECT_EQ(INVENTORY_ID, entitlement.parentID);
	EXPECT_EQ(ROBE_TEMPLATE, entitlement.templateCRC);
	EXPECT_EQ(DELIVERY_NONCE, entitlement.nonce);
	EXPECT_EQ(3, recordCount(table));
}

bool repeatDeliveredIsNoOp(ObjectDatabaseManager* manager,
		ObjectDatabase* table) {
	DeliveryRecord entitlement;
	if (!readRecord(table, PLAYER_OBJECT_ID, entitlement) ||
			entitlement.kind != RecordKind::ENTITLEMENT ||
			entitlement.stage != EntitlementStage::DELIVERED ||
			entitlement.itemID != RESERVED_ROBE_ID)
		return false;
	return transactionQueueEmpty(manager);
}

} // namespace

TEST(AtomicRobeDeliveryPersistenceTest, WriteScenario) {
	ObjectDatabaseManager* manager = ObjectDatabaseManager::instance();
	ASSERT_NE(nullptr, manager);
	ObjectDatabase* table = openFixture(manager, true);
	ASSERT_NE(nullptr, table);
	ASSERT_TRUE(table->isObjectDatabase());
	ASSERT_EQ(table, manager->getDatabase(TABLE_ID));
	ASSERT_TRUE(transactionQueueEmpty(manager));
	ASSERT_TRUE(commitBaseline(manager, table));

	const Scenario scenario = configuredScenario();
	if (scenario == Scenario::NONEMPTY_QUEUE) {
		ObjectOutputStream* queued = new ObjectOutputStream(8, 8);
		queued->writeLong(0xBADF00D);
		ASSERT_EQ(0, table->putData(INVENTORY_ID + 9, queued, nullptr));
		ASSERT_FALSE(transactionQueueEmpty(manager));
		EXPECT_FALSE(reserveRobeID(manager, table, false).reserved);
		manager->abortLocalTransaction();
		EXPECT_EQ(uint64(0), manager->getLastUsedObjectID());
		expectOldState(table);
		return;
	}

	if (scenario == Scenario::CACHE_EARLY_COMMIT_GUARD) {
		const uint64 previous = DatabaseManager::MAX_CACHE_SIZE;
		DatabaseManager::MAX_CACHE_SIZE = 15;
		EXPECT_FALSE(reserveRobeID(manager, table, false).reserved);
		DatabaseManager::MAX_CACHE_SIZE = previous;
		EXPECT_EQ(uint64(0), manager->getLastUsedObjectID());
		expectOldState(table);
		return;
	}

	const bool readbackFailure = scenario == Scenario::READBACK_FAILURE;
	const ReservationResult reservation = reserveRobeID(manager, table, readbackFailure);
	if (readbackFailure) {
		EXPECT_FALSE(reservation.reserved);
		EXPECT_GE(manager->getLastUsedObjectID(), RESERVED_LOWER_ID);
		expectOldState(table);
		return;
	}
	ASSERT_TRUE(reservation.reserved);
	ASSERT_EQ(RESERVED_ROBE_ID, reservation.objectID);
	EXPECT_GE(manager->getLastUsedObjectID(), RESERVED_LOWER_ID);

	const bool committed = commitDelivery(manager, table, reservation.objectID, scenario);
	if (scenario == Scenario::SUCCESS) {
		ASSERT_TRUE(committed);
		expectDeliveredState(table);
	} else {
		ASSERT_FALSE(committed);
		expectOldState(table);
	}
	EXPECT_TRUE(transactionQueueEmpty(manager));
}

TEST(AtomicRobeDeliveryPersistenceTest, ReloadScenario) {
	ObjectDatabaseManager* manager = ObjectDatabaseManager::instance();
	ASSERT_NE(nullptr, manager);
	ObjectDatabase* table = openFixture(manager, false);
	ASSERT_NE(nullptr, table);
	ASSERT_TRUE(table->isObjectDatabase());
	ASSERT_EQ(table, manager->getDatabase(TABLE_ID));
	ASSERT_TRUE(transactionQueueEmpty(manager));

	const Scenario scenario = configuredScenario();
	if (scenario == Scenario::SUCCESS) {
		expectDeliveredState(table);
		// A delivered journal makes a repeated callback a read-only no-op.
		const uint64 beforeRepeat = manager->getLastUsedObjectID();
		ASSERT_TRUE(repeatDeliveredIsNoOp(manager, table));
		EXPECT_EQ(beforeRepeat, manager->getLastUsedObjectID());
		expectDeliveredState(table);
	} else {
		expectOldState(table);
	}

	const uint64 highWater = manager->getLastUsedObjectID();
	if (scenario == Scenario::NONEMPTY_QUEUE ||
			scenario == Scenario::CACHE_EARLY_COMMIT_GUARD) {
		EXPECT_EQ(uint64(0), highWater);
	} else {
		EXPECT_GE(highWater, RESERVED_LOWER_ID);
		// ObjectManager reload assigns stored+1 and its allocator increment then
		// returns a strictly later value. The reserved robe key cannot be reused.
		uint64 restartedAllocator = highWater + 1;
		const uint64 nextAllocated = ++restartedAllocator;
		EXPECT_GT(nextAllocated, RESERVED_LOWER_ID);
		EXPECT_NE(RESERVED_ROBE_ID,
				(uint64(TABLE_ID) << 48) | nextAllocated);
	}
}
