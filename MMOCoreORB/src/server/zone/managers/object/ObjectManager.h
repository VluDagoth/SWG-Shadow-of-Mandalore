/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef OBJECTMANAGER_H_
#define OBJECTMANAGER_H_

#include "server/zone/ZoneProcessServer.h"

#include "server/zone/objects/scene/SceneObject.h"

#include "SceneObjectFactory.h"

class TemplateManager;
class DeleteCharactersTask;

namespace server {
namespace zone {
namespace objects {
namespace creature {
class CreatureObject;
}
namespace player { class PlayerObject; }
}
}
}

namespace server {
namespace zone {

	namespace managers {
	namespace object {

	enum class EarnedFrsRobeDeliveryCode {
		DELIVERED,
		NO_PENDING_ENTITLEMENT,
		DISABLED,
		INVALID_PLAYER,
		NOT_YET_ELIGIBLE,
		INVENTORY_UNAVAILABLE,
		INVENTORY_FULL,
		BUSY,
		CORRUPT_STATE,
		RESERVATION_FAILED,
		CREATION_FAILED,
		PERSISTENCE_FAILED
	};

	struct EarnedFrsRobeDeliveryResult {
		EarnedFrsRobeDeliveryCode code = EarnedFrsRobeDeliveryCode::CORRUPT_STATE;
		uint64 itemID = 0;
		uint64 rewardNonce = 0;
		int rewardRank = -1;
	};

	class ObjectManager : public DOBObjectManager, public Singleton<ObjectManager>, public Object {
		Reference<ZoneProcessServer*> server;

		TemplateManager* templateManager = nullptr;

		int galaxyId = 0;
		Reference<ResultSet*> charactersSaved;

		AtomicInteger saveCounter;

		Reference<DeleteCharactersTask*> deleteCharactersTask;

		static const uint32 serverObjectCrcHashCode;
		static const uint32 _classNameHashCode;

	public:
		SceneObjectFactory<SceneObject* (), uint32> objectFactory;

	private:
		uint64 deliverVluJournalItem(server::zone::objects::creature::CreatureObject* player,
				const String& templatePath, const String& expectedLedger, const String& replacementLedger,
				const String& journalNamespace);
		/**
		 * Loads the highest object id without the highest 16 bits that specify the table.
		 */
		void loadLastUsedObjectID();

		void registerObjectTypes();
		SceneObject* loadObjectFromTemplate(uint32 objectCRC);
		void deSerializeObject(ManagedObject* object, ObjectInputStream* data);

		SceneObject* instantiateSceneObject(uint32 objectCRC, uint64 oid, bool createComponents);

		//ManagedObject* cloneManagedObject(ManagedObject* object, bool makeTransient = false);


	public:
		ObjectManager(bool initializeTemplates = true);
		~ObjectManager();

		bool contains(uint32 objectCRC) const {
			return objectFactory.containsObject(objectCRC);
		}

		void loadStaticObjects();

		// object methods
		SceneObject* createObject(uint32 objectCRC, int persistenceLevel, const String& database, uint64 oid = 0, bool initializeTransientMembers = true);

		ManagedObject* createObject(const String& className, int persistenceLevel, const String& database, uint64 oid = 0, bool initializeTransientMembers = true);

		void createObjectID(const String& name, DistributedObjectStub* object);

		/**
		 * Returns a clone of the passed object with new object id
		 * if the passed object is persistent, the new object will be too
		 */
		SceneObject* cloneObject(SceneObject* object, bool makeTransient = false);

		/**
		 * Assigns a new persistent object id, stores in the specified database
		 */
		void persistObject(ManagedObject* object, int persistenceLevel, const String& database);

		// persists a sceneObject and all of it's child, slotted, and container objects, recursively
		void persistSceneObjectsRecursively(SceneObject* object, int persistenceLevel);

		void printInfo();
		String getInfo();

		Reference<DistributedObjectStub*> loadPersistentObject(uint64 objectID);
		int updatePersistentObject(DistributedObject* object);
		int destroyObjectFromDatabase(uint64 objectID);

		uint64 getNextObjectID(const String& database);

		uint64 getNextFreeObjectID();

		// Commits the robe, direct inventory link, and PlayerObject journal
		// advance together before the item is sent to a client.
		EarnedFrsRobeDeliveryResult deliverPendingEarnedFrsRobe(
				server::zone::objects::creature::CreatureObject* player);

		// Checked synchronous storage for the single bounded GCW event journal.
		bool readEarnedFrsGcwJournal(String& value);
		// Synchronously compare-and-swap one player's GCW ledger and balance.
		// No reward is granted here; delivery must consume its entitlement atomically.
		bool commitVluGcwPurchaseState(server::zone::objects::creature::CreatureObject* player,
				const String& currency, int expectedBalance, int replacementBalance,
				const String& expectedLedger, const String& replacementLedger);
		uint64 deliverVluGcwPurchaseItem(server::zone::objects::creature::CreatureObject* player,
				const String& templatePath, const String& expectedLedger, const String& replacementLedger);
		// Separate trusted-script journal: never spends or changes GCW balances.
		bool commitVluAdventureState(server::zone::objects::creature::CreatureObject* player,
				const String& expectedLedger, const String& replacementLedger);
		uint64 deliverVluAdventureItem(server::zone::objects::creature::CreatureObject* player,
				const String& templatePath, const String& expectedLedger, const String& replacementLedger);
		// Exact allowlisted voucher only: spent marker and faction standing are
		// committed together before cosmetic removal. 1=success,2=cap,3=retry,4=spent.
		int redeemVluFactionVoucher(server::zone::objects::creature::CreatureObject* player,
				server::zone::objects::scene::SceneObject* voucher);
		// All rewards, inventory links and spent crate committed as one unit.
		int openVluLootCrate(server::zone::objects::creature::CreatureObject* player,
				server::zone::objects::scene::SceneObject* crate);
		bool applyVluGcwPurchaseUpgrade(server::zone::objects::creature::CreatureObject* player,
				server::zone::objects::scene::SceneObject* target, const String& kind,
				const String& expectedLedger, const String& replacementLedger);
		// One-use field kit and player-wide deployment lease commit together.
		bool commitVluSquadBase(server::zone::objects::creature::CreatureObject* player,
				server::zone::objects::scene::SceneObject* kit);
		bool contributeVluGcwGuild(server::zone::objects::creature::CreatureObject* player,
				uint64 guildID, int amount, const String& expectedLedger, const String& replacementLedger, const String& currency);
		bool recordVluGcwCampaignVictory(server::zone::objects::creature::CreatureObject* player,
				uint64 opponentAccount, const String& faction);
		bool readVluCampaignJournal(uint64 account, String& value);
		bool commitVluCampaignJournal(server::zone::objects::creature::CreatureObject* player,
				const String& expected, const String& replacement, int points, const String& faction);
		bool commitEarnedFrsGcwJournal(const String& expected, const String& replacement,
				server::zone::objects::player::PlayerObject* ghost = nullptr);

		// Caller holds player and ghost locks. Synchronous one-time reset journal
		// checkpoint; the final checkpoint saves both projections atomically.
		bool checkpointVluKnightReset(server::zone::objects::creature::CreatureObject* player,
				bool includeCreature);

		void onUpdateModifiedObjectsToDatabase();

		void onCommitData();

		void cancelDeleteCharactersTask();

		void stopUpdateModifiedObjectsThreads();

		void shutdown();

		bool isObjectUpdateInProgress() const {
			return objectUpdateInProgress;
		}

		ObjectDatabase* loadTable(const String& database, uint64 objectID = 0);

		void updateObjectVersion();

		inline void setZoneProcessor(ZoneProcessServer* srv) {
			server = srv;
		}

		template<typename ClassType> void getPersistentObjectsSerializedVariable(const uint32 variableHashCode, ClassType* address, uint64 objectID) {
			uint16 tableID = (uint16)(objectID >> 48);

			LocalDatabase* db = databaseManager->getDatabase(tableID);

			if (db == nullptr || !db->isObjectDatabase())
				return;

			ObjectDatabase* database = cast<ObjectDatabase*>( db);

			ObjectInputStream objectData(500);

			if (database->getData(objectID, &objectData, berkeley::LockMode::READ_UNCOMMITED, false, true)) {
				return;
			}

			try {
				if (!Serializable::getVariable<ClassType>(variableHashCode, address, &objectData)) {
					error("could not get object variable from database, unknown variable hashcode: " + String::valueOf(variableHashCode));
				}
			} catch (...) {
				error("could not find object in database");

				throw;
			}
		}
	};

}
}
}
}

using namespace server::zone::managers::object;

#endif /*OBJECTMANAGER_H_*/
