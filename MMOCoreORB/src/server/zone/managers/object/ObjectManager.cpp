/*
 * ObjectManager.cpp
 *
 *  Created on: 13/11/2009
 *      Author: victor
 */

#include "server/zone/objects/player/FactionPointBalance.h"
#include "ObjectManager.h"
#include "server/zone/objects/creature/VluVehicleLegacyDurability.h"
#include <memory>
#include "objects.h"

#include "server/db/ServerDatabase.h"

#include "server/zone/ZoneProcessServer.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "templates/manager/TemplateManager.h"
#include "ObjectVersionUpdateManager.h"
#include "server/ServerCore.h"
#include "server/zone/objects/scene/SceneObjectType.h"
#include "DeleteCharactersTask.h"
#include "conf/ConfigManager.h"
#include "engine/orb/db/UpdateModifiedObjectsThread.h"
#include "engine/orb/db/CommitMasterTransactionThread.h"
#include "engine/db/DatabaseManager.h"
#include "engine/db/ObjectDatabase.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/VluSquadBaseLease.h"
#include "server/zone/objects/player/VluSquadBaseSite.h"
#include "server/zone/objects/player/VluSquadBaseTransaction.h"
#include "server/zone/objects/draftschematic/VluSquadCraftingPolicy.h"
#include "server/zone/objects/tangible/wearables/RobeObject.h"
#include "server/zone/objects/scene/variables/ContainerPermissions.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/wearables/ArmorObject.h"
#include "server/zone/objects/creature/VluWalkerDurability.h"
#include "server/zone/objects/creature/VluGcwUpgradePolicy.h"
#include "server/zone/objects/creature/VluRecruiterUpgradePolicy.h"
#include "server/zone/objects/creature/VluRecruiterSupport.h"
#include "server/zone/objects/tangible/component/VluRecruiterComponents.h"
#include "server/zone/objects/player/sessions/TradeSession.h"
#include "server/zone/objects/guild/GuildObject.h"
#include "server/zone/objects/creature/VluGcwCampaignPolicy.h"
#include <functional>
#include <algorithm>
#include "server/zone/objects/player/VluLootVoucherPolicy.h"
#include "server/zone/managers/faction/FactionManager.h"
#include "server/zone/objects/player/VluLootCratePolicy.h"
#include "server/zone/managers/loot/LootGroupMap.h"
#include "server/zone/managers/loot/LootManager.h"
#include "templates/LootItemTemplate.h"
#include "server/zone/objects/player/VluLootResourcePolicy.h"
#include "server/zone/managers/resource/ResourceManager.h"
#include "server/zone/managers/resource/resourcespawner/ResourceSpawner.h"
#include "server/zone/objects/resource/ResourceSpawn.h"
#include "server/zone/objects/resource/ResourceContainer.h"

using namespace engine::db;

//databaseManager->truncateDatabases();

// http://tinyurl.com/2g9mqh

#define SLOW_QUEUES_COUNT 4

const uint32 ObjectManager::serverObjectCrcHashCode = STRING_HASHCODE("SceneObject.serverObjectCRC");
const uint32 ObjectManager::_classNameHashCode = STRING_HASHCODE("_className");

ObjectManager::ObjectManager(bool initializeTemplates) : DOBObjectManager() {
	server = nullptr;

	deleteCharactersTask = new DeleteCharactersTask();

	databaseManager = ObjectDatabaseManager::instance();
	databaseManager->loadDatabases(ServerCore::truncateDatabases());

	registerObjectTypes();

	databaseManager->loadObjectDatabase("clientobjects", true, 0);
	databaseManager->loadObjectDatabase("sceneobjects", true);
	databaseManager->loadObjectDatabase("playerstructures", true);
	databaseManager->loadObjectDatabase("buffs", true);
	databaseManager->loadObjectDatabase("missionobjectives", true);
	databaseManager->loadObjectDatabase("missionobservers", true);
	databaseManager->loadObjectDatabase("cityregions", true);
	databaseManager->loadObjectDatabase("guilds", true);
	databaseManager->loadObjectDatabase("spawnareas", true);
	databaseManager->loadObjectDatabase("spawnobservers", true);
	databaseManager->loadObjectDatabase("aiobservers", true);
	databaseManager->loadObjectDatabase("events", true);
	databaseManager->loadObjectDatabase("questdata", true);
	databaseManager->loadObjectDatabase("surveys", true);
	databaseManager->loadObjectDatabase("accounts", true);
	databaseManager->loadObjectDatabase("pendingmail", true);
	databaseManager->loadObjectDatabase("credits", true);
	databaseManager->loadObjectDatabase("navareas", true, 0xFFFF, false);
	databaseManager->loadObjectDatabase("frsdata", true);
	databaseManager->loadObjectDatabase("frsmanager", true);
	databaseManager->loadObjectDatabase("frseventjournal", true);
	databaseManager->loadObjectDatabase("resourcespawns", true);
	databaseManager->loadObjectDatabase("playerbounties", true);
	databaseManager->loadObjectDatabase("mail", true);
	databaseManager->loadObjectDatabase("chatrooms", true);
	databaseManager->loadObjectDatabase("vlu_campaign", true);
	databaseManager->loadObjectDatabase("vlu_adventure", true);

	ObjectDatabaseManager::instance()->commitLocalTransaction();

	Core::getTaskManager()->initalizeDatabaseHandles();
	Core::getTaskManager()->initializeCustomQueue("slowQueue", SLOW_QUEUES_COUNT, true);

	loadLastUsedObjectID();

	setLogging(false);
	setGlobalLogging(true);

	if (initializeTemplates) {
		templateManager = TemplateManager::instance();
		templateManager->loadLuaTemplates();
	}
}

ObjectManager::~ObjectManager() {

}

void ObjectManager::registerObjectTypes() {
	debug("registering object types");
	//objectFactory.registerObject<SceneObject>(0);
	objectFactory.registerObject<TangibleObject>(6);
	objectFactory.registerObject<LairObject>(SceneObjectType::LAIR);
	objectFactory.registerObject<StaticObject>(SceneObjectType::FLORA);
	objectFactory.registerObject<SarlaccArea>(SceneObjectType::SARLACCAREA);
	objectFactory.registerObject<FsVillageArea>(SceneObjectType::FSVILLAGEAREA);
	objectFactory.registerObject<ActiveArea>(SceneObjectType::ACTIVEAREA);
	objectFactory.registerObject<BadgeActiveArea>(SceneObjectType::BADGEAREA);
	objectFactory.registerObject<MissionSpawnActiveArea>(SceneObjectType::MISSIONSPAWNAREA);
	objectFactory.registerObject<MissionReconActiveArea>(SceneObjectType::MISSIONRECONAREA);
	objectFactory.registerObject<SpawnArea>(SceneObjectType::SPAWNAREA);
	objectFactory.registerObject<CampSiteActiveArea>(SceneObjectType::CAMPAREA);
	objectFactory.registerObject<Region>(SceneObjectType::REGIONAREA);
	objectFactory.registerObject<NavArea>(SceneObjectType::NAVMESHAREA);
	objectFactory.registerObject<StaticObject>(SceneObjectType::STATICOBJECT);
	objectFactory.registerObject<Creature>(SceneObjectType::CREATURE);
	objectFactory.registerObject<NonPlayerCreatureObject>(SceneObjectType::NPCCREATURE);
	objectFactory.registerObject<NonPlayerCreatureObject>(SceneObjectType::PROBOTCREATURE);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::VENDOR);
	objectFactory.registerObject<CreatureObject>(SceneObjectType::PLAYERCREATURE);
	objectFactory.registerObject<IntangibleObject>(SceneObjectType::INTANGIBLE);
	objectFactory.registerObject<IntangibleObject>(SceneObjectType::DATA2);
	objectFactory.registerObject<TheaterObject>(SceneObjectType::THEATEROBJECT);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::EVENTPERK);
	objectFactory.registerObject<ArmorObject>(SceneObjectType::ARMOR);
	objectFactory.registerObject<ArmorObject>(SceneObjectType::BODYARMOR); //chest plates
	objectFactory.registerObject<ArmorObject>(SceneObjectType::HEADARMOR);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::MISCARMOR); // Some Belts Bando's'
	objectFactory.registerObject<ArmorObject>(SceneObjectType::LEGARMOR);
	objectFactory.registerObject<ArmorObject>(SceneObjectType::ARMARMOR);
	objectFactory.registerObject<ArmorObject>(SceneObjectType::HANDARMOR);
	objectFactory.registerObject<ArmorObject>(SceneObjectType::FOOTARMOR);
	objectFactory.registerObject<ArmorObject>(SceneObjectType::SHIELDGENERATOR);
	objectFactory.registerObject<ToolTangibleObject>(SceneObjectType::TOOL);
	objectFactory.registerObject<RepairTool>(SceneObjectType::REPAIRTOOL);
	objectFactory.registerObject<CraftingTool>(SceneObjectType::CRAFTINGTOOL);
	objectFactory.registerObject<SurveyTool>(SceneObjectType::SURVEYTOOL);
	objectFactory.registerObject<RecycleTool>(SceneObjectType::RECYCLETOOL);
	objectFactory.registerObject<AntiDecayKit>(SceneObjectType::ANTIDECAYKIT);
	objectFactory.registerObject<CraftingStation>(SceneObjectType::CRAFTINGSTATION);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::FURNITURE);
	objectFactory.registerObject<SignObject>(SceneObjectType::SIGN);
	objectFactory.registerObject<Instrument>(SceneObjectType::INSTRUMENT);
	objectFactory.registerObject<Food>(SceneObjectType::FOOD);
	objectFactory.registerObject<Drink>(SceneObjectType::DRINK);
	objectFactory.registerObject<Container>(SceneObjectType::CONTAINER);
	objectFactory.registerObject<FireworkObject>(SceneObjectType::FIREWORK);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::ITEM);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::GENERICITEM);
	objectFactory.registerObject<WearableContainerObject>(SceneObjectType::WEARABLECONTAINER);
	objectFactory.registerObject<LootkitObject>(SceneObjectType::LOOTKIT);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::CAMPKIT);
	objectFactory.registerObject<Container>(SceneObjectType::STATICLOOTCONTAINER);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::PLAYERLOOTCRATE);
	objectFactory.registerObject<PlantObject>(SceneObjectType::GROWABLEPLANT);
	objectFactory.registerObject<FsCsObject>(SceneObjectType::FSCSOBJECT);
	objectFactory.registerObject<FsBuffItem>(SceneObjectType::FSBUFFITEM);
	objectFactory.registerObject<ContractCrate>(SceneObjectType::CONTRACTCRATE);
	objectFactory.registerObject<SlicingTool>(SceneObjectType::SLICINGTOOL);
	objectFactory.registerObject<SlicingTool>(SceneObjectType::FLOWANALYZER);
	objectFactory.registerObject<SlicingTool>(SceneObjectType::MOLECULARCLAMP);
	objectFactory.registerObject<SlicingTool>(SceneObjectType::WEAPONUPGRADEKIT);
	objectFactory.registerObject<SlicingTool>(SceneObjectType::ARMORUPGRADEKIT);
	objectFactory.registerObject<PrecisionLaserKnife>(SceneObjectType::LASERKNIFE);
	objectFactory.registerObject<CellObject>(SceneObjectType::CELLOBJECT);
	objectFactory.registerObject<PlayerObject>(SceneObjectType::PLAYEROBJECT);
	objectFactory.registerObject<WaypointObject>(SceneObjectType::WAYPOINT);
	objectFactory.registerObject<WearableObject>(SceneObjectType::JEWELRY);
	objectFactory.registerObject<WearableObject>(SceneObjectType::RING);
	objectFactory.registerObject<WearableObject>(SceneObjectType::BRACELET);
	objectFactory.registerObject<WearableObject>(SceneObjectType::NECKLACE);
	objectFactory.registerObject<WearableObject>(SceneObjectType::EARRING);
	objectFactory.registerObject<Attachment>(SceneObjectType::ARMORATTACHMENT);
	objectFactory.registerObject<Attachment>(SceneObjectType::CLOTHINGATTACHMENT);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::BUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::CAPITOLBUILDING);
	objectFactory.registerObject<HospitalBuildingObject>(SceneObjectType::HOSPITALBUILDING);
	objectFactory.registerObject<TravelBuildingObject>(SceneObjectType::TRAVELBUILDING);
	objectFactory.registerObject<RecreationBuildingObject>(SceneObjectType::RECREATIONBUILDING);
	objectFactory.registerObject<TravelBuildingObject>(SceneObjectType::STARPORTBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::FACTIONBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::HOTELBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::THEATERBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::COMBATBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::COMMERCEBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::UNIVERSITYBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::GARAGEBUILDING);
	objectFactory.registerObject<BuildingObject>(SceneObjectType::SALONBUILDING);
	objectFactory.registerObject<PoiBuilding>(SceneObjectType::POIBUILDING);
	objectFactory.registerObject<TutorialBuildingObject>(SceneObjectType::TUTORIALBUILDING);
	objectFactory.registerObject<InstallationObject>(SceneObjectType::INSTALLATION);
	objectFactory.registerObject<GarageInstallation>(SceneObjectType::GARAGEINSTALLATION);
	objectFactory.registerObject<ShuttleInstallation>(SceneObjectType::SHUTTLEINSTALLATION);
	objectFactory.registerObject<HarvesterObject>(SceneObjectType::HARVESTER);
	objectFactory.registerObject<FactoryObject>(SceneObjectType::FACTORY);
	objectFactory.registerObject<GeneratorObject>(SceneObjectType::GENERATOR);
	objectFactory.registerObject<InstallationObject>(SceneObjectType::DESTRUCTIBLE);
	objectFactory.registerObject<InstallationObject>(SceneObjectType::MINEFIELD);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::WEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::MELEEWEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::PISTOL);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::RANGEDWEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::ONEHANDMELEEWEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::SPECIALHEAVYWEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::HEAVYWEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::RIFLE);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::CARBINE);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::POLEARM);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::TWOHANDMELEEWEAPON);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::MINE);
	objectFactory.registerObject<WeaponObject>(SceneObjectType::THROWNWEAPON);
	objectFactory.registerObject<MissionObject>(SceneObjectType::MISSIONOBJECT);
	objectFactory.registerObject<Terminal>(SceneObjectType::TERMINAL);
	objectFactory.registerObject<Terminal>(SceneObjectType::INSURANCE);
	objectFactory.registerObject<SpaceshipTerminal>(SceneObjectType::SPACETERMINAL);
	objectFactory.registerObject<Terminal>(SceneObjectType::SHIPPINGTERMINAL);
	objectFactory.registerObject<Terminal>(SceneObjectType::INTERACTIVETERMINAL);
	objectFactory.registerObject<MissionTerminal>(SceneObjectType::MISSIONTERMINAL);
	objectFactory.registerObject<Terminal>(SceneObjectType::BAZAAR);
	objectFactory.registerObject<Terminal>(SceneObjectType::BANK);
	objectFactory.registerObject<StartingLocationTerminal>(SceneObjectType::NEWBIETUTORIALTERMINAL);
	objectFactory.registerObject<CharacterBuilderTerminal>(SceneObjectType::CHARACTERBUILDERTERMINAL);
	objectFactory.registerObject<Terminal>(SceneObjectType::PLAYERTERMINALSTRUCTURE);
	objectFactory.registerObject<TicketCollector>(SceneObjectType::TICKETCOLLECTOR);
	objectFactory.registerObject<TicketObject>(SceneObjectType::TRAVELTICKET);
	objectFactory.registerObject<TravelTerminal>(SceneObjectType::TRAVELTERMINAL);
	objectFactory.registerObject<GuildTerminal>(SceneObjectType::GUILDTERMINAL);
	objectFactory.registerObject<Jukebox>(SceneObjectType::JUKEBOX);
	objectFactory.registerObject<ShuttleBeacon>(SceneObjectType::SHUTTLEBEACON);
	objectFactory.registerObject<FlagGame>(SceneObjectType::FLAGGAME);
	objectFactory.registerObject<LotteryDroid>(SceneObjectType::LOTTERYDROID);
	objectFactory.registerObject<ScavengerChest>(SceneObjectType::SCAVENGERCHEST);
	objectFactory.registerObject<ScavengerDroid>(SceneObjectType::SCAVENGERDROID);
	objectFactory.registerObject<GamblingTerminal>(SceneObjectType::GAMBLINGTERMINAL);
	objectFactory.registerObject<Terminal>(SceneObjectType::CLONING);
	objectFactory.registerObject<Deed>(SceneObjectType::DEED);
	objectFactory.registerObject<VehicleDeed>(SceneObjectType::VEHICLEDEED);
	objectFactory.registerObject<PetDeed>(SceneObjectType::PETDEED);
	objectFactory.registerObject<DroidDeed>(SceneObjectType::DROIDDEED);
	objectFactory.registerObject<StructureDeed>(SceneObjectType::BUILDINGDEED);
	objectFactory.registerObject<StructureDeed>(SceneObjectType::INSTALLATIONDEED);
	objectFactory.registerObject<ResourceDeed>(SceneObjectType::RESOURCEDEED);
	objectFactory.registerObject<EventPerkDeed>(SceneObjectType::EVENTPERKDEED);
	objectFactory.registerObject<VetHarvesterDeed>(SceneObjectType::VETHARVESTERDEED);
	objectFactory.registerObject<GroupObject>(SceneObjectType::GROUPOBJECT);
	objectFactory.registerObject<GuildObject>(SceneObjectType::GUILDOBJECT);
	objectFactory.registerObject<StimPack>(SceneObjectType::STIMPACK);
	objectFactory.registerObject<RangedStimPack>(SceneObjectType::RANGEDSTIMPACK);
	objectFactory.registerObject<EnhancePack>(SceneObjectType::ENHANCEPACK);
	objectFactory.registerObject<CurePack>(SceneObjectType::CUREPACK);
	objectFactory.registerObject<DotPack>(SceneObjectType::DOTPACK);
	objectFactory.registerObject<WoundPack>(SceneObjectType::WOUNDPACK);
	objectFactory.registerObject<StatePack>(SceneObjectType::STATEPACK);
	objectFactory.registerObject<RevivePack>(SceneObjectType::REVIVEPACK);
	objectFactory.registerObject<VitalityPack>(SceneObjectType::PETMEDECINE);
	objectFactory.registerObject<FsPuzzlePack>(SceneObjectType::FSPUZZLEPACK);

	//clothing
	objectFactory.registerObject<ClothingObject>(SceneObjectType::CLOTHING);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::BANDOLIER);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::BELT);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::BODYSUIT);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::CAPE);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::FOOTWEAR);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::HEADWEAR);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::EYEWEAR);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::DRESS);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::HANDWEAR);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::JACKET);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::PANTS);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::ROBE);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::SHIRT);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::VEST);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::WOOKIEGARB);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::MISCCLOTHING);
	objectFactory.registerObject<ClothingObject>(SceneObjectType::SKIRT);
	//objectFactory.registerObject<ClothingObject>(SceneObjectType::ITHOGARB);
	objectFactory.registerObject<FishingPoleObject>(SceneObjectType::FISHINGPOLE);
	objectFactory.registerObject<FishingBaitObject>(SceneObjectType::FISHINGBAIT);
	objectFactory.registerObject<FishObject>(SceneObjectType::FISH);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::TANGIBLE);
	objectFactory.registerObject<RobeObject>(SceneObjectType::CLOAK);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::TRAP);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::CAMOKIT);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::LIVESAMPLE);
	objectFactory.registerObject<VehicleControlDevice>(SceneObjectType::VEHICLECONTROLDEVICE);
	objectFactory.registerObject<PetControlDevice>(SceneObjectType::PETCONTROLDEVICE);
	objectFactory.registerObject<PetControlDevice>(SceneObjectType::DROIDCONTROLDEVICE);
	objectFactory.registerObject<ShipControlDevice>(SceneObjectType::SHIPCONTROLDEVICE);
	objectFactory.registerObject<StructureControlDevice>(SceneObjectType::STRUCTURECONTROLDEVICE);
	objectFactory.registerObject<VehicleObject>(SceneObjectType::VEHICLE);
	objectFactory.registerObject<VehicleObject>(SceneObjectType::HOVERVEHICLE);
	objectFactory.registerObject<DroidObject>(SceneObjectType::DROIDCREATURE);
	objectFactory.registerObject<ResourceSpawn>(SceneObjectType::RESOURCESPAWN);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::RESOURCECONTAINER);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ENERGYGAS);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ENERGYLIQUID);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ENERGYRADIOACTIVE);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ENERGYSOLID);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::INORGANICCHEMICAL);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::INORGANICGAS);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::INORGANICMINERAL);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::WATER);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ORGANICFOOD);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ORGANICHIDE);
	objectFactory.registerObject<ResourceContainer>(SceneObjectType::ORGANICSTRUCTURAL);
	objectFactory.registerObject<CustomIngredient>(SceneObjectType::QUESTRESOURCE);
	objectFactory.registerObject<FsCraftingComponentObject>(SceneObjectType::FSCRAFTINGCOMPONENT);
	objectFactory.registerObject<DraftSchematic>(SceneObjectType::DRAFTSCHEMATIC);
	objectFactory.registerObject<ManufactureSchematic>(SceneObjectType::MANUFACTURINGSCHEMATIC);
	objectFactory.registerObject<Component>(SceneObjectType::COMPONENT);
	objectFactory.registerObject<ArmorComponent>(SceneObjectType::ARMORCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::CHEMISTRYCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::CLOTHINGCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::COMMUNITYCRAFTINGCOMPONENT);
	objectFactory.registerObject<DroidComponent>(SceneObjectType::DROIDCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::ELECTRONICSCOMPONENT);
	objectFactory.registerObject<GeneticComponent>(SceneObjectType::GENETICCOMPONENT);
	objectFactory.registerObject<DnaComponent>(SceneObjectType::DNACOMPONENT);
	objectFactory.registerObject<LightsaberCrystalComponent>(SceneObjectType::LIGHTSABERCRYSTAL);
	objectFactory.registerObject<Component>(SceneObjectType::MELEEWEAPONCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::MUNITIONCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::RANGEDWEAPONCOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::STRUCTURECOMPONENT);
	objectFactory.registerObject<Component>(SceneObjectType::TISSUECOMPONENT);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::WEAPONPOWERUP);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::MELEEWEAPONPOWERUP);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::RANGEDWEAPONPOWERUP);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::THROWNWEAPONPOWERUP);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::HEAVYWEAPONPOWERUP);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::MINEPOWERUP);
	objectFactory.registerObject<PowerupObject>(SceneObjectType::SPECIALHEAVYWEAPONPOWERUP);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPATTACHMENT);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPREACTOR);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPENGINE);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPSHIELDGENERATOR);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPARMOR);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPWEAPON);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPWEAPONCAPACITOR);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPBOOSTER);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPDRIODINTERFACE);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPCHASSIS);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPMISSILE);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPCOUNTERMEASURE);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPWEAPONLAUNCHER);
	objectFactory.registerObject<Component>(SceneObjectType::SHIPCOUNTERMEASURELAUNCHER);
	objectFactory.registerObject<FactoryCrate>(SceneObjectType::FACTORYCRATE);
	objectFactory.registerObject<FighterShipObject>(SceneObjectType::SHIPFIGHTER);
	objectFactory.registerObject<SpaceStationObject>(SceneObjectType::SHIPSTATION);
	objectFactory.registerObject<TangibleObject>(SceneObjectType::CRYSTAL);
}

void ObjectManager::updateObjectVersion() {
	if (ObjectVersionUpdateManager::instance()->run() == 0) {
		ObjectDatabaseManager::instance()->commitLocalTransaction();

		ObjectDatabaseManager::instance()->checkpoint();
	}
}

void ObjectManager::loadLastUsedObjectID() {
	info("loading last used object id");

	uint64 storedID = databaseManager->getLastUsedObjectID();

	if (!ServerCore::truncateDatabases() && storedID != 0) {
		nextObjectID = storedID + 1;

		info() << "done loading stored id as last used object id 0x" << hex << uppercase << nextObjectID;
		return;
	}

	info("loading bruteforce last used id..");

	uint64 maxObjectID = 0;
	uint64 objectID;

	uint64 nullify = 0x0000FFFF;
	nullify = (nullify << 32) + 0xFFFFFFFF;

	for (int i = 0; i < databaseManager->getTotalDatabaseCount(); ++i) {
		LocalDatabase* database = databaseManager->getDatabase(i);

		if (!database->isObjectDatabase())
			continue;

		ObjectDatabase* db = cast<ObjectDatabase*>(database);

		String dbName =	db->getDatabaseName();

		ObjectDatabaseIterator iterator(db);

		while (iterator.getNextKey(objectID)) {
			objectID = objectID & nullify;

			if (objectID > maxObjectID)
				maxObjectID = objectID;
		}
	}

	if (nextObjectID < maxObjectID + 1)
		nextObjectID = maxObjectID + 1;

	info() << "done loading last used object id 0x" << hex << uppercase << nextObjectID;
}

void ObjectManager::loadStaticObjects() {
	Locker _locker(this);

	info("loading static objects...", true);

	ObjectDatabase* staticDatabase = databaseManager->loadObjectDatabase("clientobjects", true, 0);

	ObjectDatabaseIterator iterator(staticDatabase);

	uint32 serverObjectCRC;
	uint64 objectID;

	ObjectInputStream objectData(2000);

	while (iterator.getNextKeyAndValue(objectID, &objectData)) {
		Reference<SceneObject*> object = getObject(objectID).castMoveTo<SceneObject*>();

		if (object != nullptr)
			continue;

		if (!Serializable::getVariable<uint32>(serverObjectCrcHashCode, &serverObjectCRC, &objectData)) {
			error("unknown scene object in static database");
			continue;
		}

		if (object == nullptr) {
			object = createObject(serverObjectCRC, 0, "clientobjects", objectID);

			if (object == nullptr) {
				error("could not load object from static database");

				continue;
			}

			_locker.release();

			String logName = object->getLoggingName();

			deSerializeObject(object, &objectData);

			object->setLoggingName(logName);

			objectData.reset();
		}
	}
}

int ObjectManager::updatePersistentObject(DistributedObject* object) {
	object->_setUpdated(true);

	return 0;
}

SceneObject* ObjectManager::loadObjectFromTemplate(uint32 objectCRC) {
	Locker _locker(this);

	SceneObject* object = nullptr;

	try {
		SharedObjectTemplate* templateData = templateManager->getTemplate(objectCRC);

		if (templateData == nullptr) {
			error() << "trying to create object with unknown objectcrc 0x" << hex << (int)objectCRC;

			return nullptr;
		}

		uint32 gameObjectType = templateData->getGameObjectType();

		object = objectFactory.createObject(gameObjectType);

		if (object == nullptr) {
			error() << "creating object unknown gameObjectType " << gameObjectType;

			return nullptr;
		}

		databaseManager->addTemporaryObject(object);

		object->setServerObjectCRC(objectCRC);
		object->initializeContainerObjectsMap();
		object->loadTemplateData(templateData);

	} catch (const Exception& e) {
		error("exception caught in SceneObject* ObjectManager::loadObjectFromTemplate(uint32 objectCRC)");
		error(e.getMessage());

		e.printStackTrace();
	} catch (...) {
		error("unreported exception caught in SceneObject* ObjectManager::loadObjectFromTemplate(uint32 objectCRC)");

		throw;
	}

	return object;
}

/*ManagedObject* ObjectManager::cloneManagedObject(ManagedObject* object, bool makeTransient) {
	ObjectOutputStream objectData(500);

	object->writeObject(&objectData);
	objectData.reset();

	ObjectInputStream objectInput;
	objectData.copy(&objectInput, 0);
	objectInput.reset();

	DistributedObjectClassHelper* helper = object->_getClassHelper();
	String className = helper->getClassName();

	ManagedObject* clonedObject = nullptr;

	ObjectDatabase* database = getTable(object->getObjectID());
	String databaseName;

	if (database != nullptr) {
		database->getDatabaseName(databaseName);
	}

	if (makeTransient || !object->isPersistent()) {
		clonedObject = createObject(className, 0, databaseName);
		clonedObject->setPersistent(0);
	} else if (object->isPersistent()) {
		clonedObject = createObject(className, object->getPersistenceLevel(), databaseName);
	}

	Locker locker(clonedObject);

	clonedObject->readObject(&objectInput);
}*/

SceneObject* ObjectManager::cloneObject(SceneObject* object, bool makeTransient) {
	ObjectOutputStream objectData(500);

	(cast<ManagedObject*>(object))->writeObject(&objectData);
	objectData.reset();

	ObjectInputStream objectInput;
	objectData.copy(&objectInput, 0);
	objectInput.reset();

	uint32 serverCRC = object->getServerObjectCRC();

	SceneObject* clonedObject = nullptr;

	ObjectDatabase* database = getTable(object->getObjectID());
	String databaseName;
	uint64 oid;

	if (database != nullptr) {
		database->getDatabaseName(databaseName);

		oid = getNextObjectID(databaseName);
	} else
		oid = getNextFreeObjectID();


	clonedObject = instantiateSceneObject(serverCRC, oid, false);

	if (makeTransient || !object->isPersistent()) {
		//clonedObject = createObject(serverCRC, 0, databaseName);
		clonedObject->setPersistent(0);
	} else if (object->isPersistent()) {
		//clonedObject = createObject(serverCRC, object->getPersistenceLevel(), databaseName);
		clonedObject->setPersistent(object->getPersistenceLevel());
	}

	Locker locker(clonedObject);

	clonedObject->readObject(&objectInput);
	clonedObject->createComponents();
	clonedObject->setParent(nullptr);

	VectorMap<String, ManagedReference<SceneObject*> > slottedObjects;
	clonedObject->getSlottedObjects(slottedObjects);

	SortedVector<SceneObject*> inserted;
	inserted.setNoDuplicateInsertPlan();

	for (int i = slottedObjects.size() - 1; i >= 0; i--) {
		Reference<SceneObject*> obj = slottedObjects.elementAt(i).getValue();

		clonedObject->removeSlottedObject(i);

		if (inserted.put(obj) != -1) {
			Reference<SceneObject*> clonedChild = cloneObject(obj, makeTransient);

			clonedObject->transferObject(clonedChild, 4, false);
		}
	}

	VectorMap<uint64, ManagedReference<SceneObject*> > objects;
	clonedObject->getContainerObjects(objects);

	for (int i = objects.size() - 1; i >= 0; i--) {
		Reference<SceneObject*> obj = objects.elementAt(i).getValue();

		clonedObject->removeFromContainerObjects(i);

		Reference<SceneObject*> clonedChild = cloneObject(obj, makeTransient);

		clonedObject->transferObject(clonedChild, -1, false);
	}

	clonedObject->onCloneObject(object);

	if (clonedObject->isPersistent())
		updatePersistentObject(clonedObject);

	return clonedObject;
}

void ObjectManager::persistObject(ManagedObject* object, int persistenceLevel, const String& database) {
	Locker _locker(this);

	if (object->isPersistent()) {
		//error("object is already persistent");
		return;
	}

	if (database.length() > 0) {
		uint64 objectID = object->_getObjectID();

		uint16 tableID = (uint16)(objectID >> 48);

		uint16 newDatabaseTableID = databaseManager->getDatabaseID(database);

		if (tableID != newDatabaseTableID) {
			uint64 newObjectID = getNextObjectID(database);

			object->_setObjectID(newObjectID);

			object->deploy();
		}
	} else {
		throw Exception("no database specified in ObjectManager::persistObject");
	}

	object->setPersistent(persistenceLevel);

	updatePersistentObject(object);
}

void ObjectManager::persistSceneObjectsRecursively(SceneObject* object, int persistenceLevel) {
	persistObject(object, persistenceLevel, "sceneobjects");

	SortedVector<ManagedReference<SceneObject* > >* childObjects = object->getChildObjects();

	for (int i = 0; i < childObjects->size(); i++) {
		SceneObject* childObject = childObjects->get(i).get();

		if (childObject != nullptr)
			persistSceneObjectsRecursively(childObject, persistenceLevel);
	}

	VectorMap<String, ManagedReference<SceneObject* > >* slottedObjects = object->getSlottedObjects();

	for (int i = 0; i < slottedObjects->size(); i++) {
		SceneObject* slottedObject = slottedObjects->get(i).get();

		if (slottedObject != nullptr)
			persistSceneObjectsRecursively(slottedObject, persistenceLevel);
	}

	const VectorMap<unsigned long long, ManagedReference<SceneObject* > >* containerObjects = object->getContainerObjects();

	for (int i = 0; i < containerObjects->size(); i++) {
		SceneObject* containerObject = containerObjects->get(i).get();

		if (containerObject != nullptr)
			persistSceneObjectsRecursively(containerObject, persistenceLevel);
	}
}

Reference<DistributedObjectStub*> ObjectManager::loadPersistentObject(uint64 objectID) {
	Reference<DistributedObjectStub*> object = nullptr;

	uint16 tableID = (uint16)(objectID >> 48);

	debug() << "trying to get database with table id 0x" << hex << tableID << " with obejct id 0x" << hex << objectID;

	LocalDatabase* db = databaseManager->getDatabase(tableID);

	if (db == nullptr || !db->isObjectDatabase())
		return nullptr;

	ObjectDatabase* database = cast<ObjectDatabase*>( db);

	// only for debugging proposes
	ObjectInputStream objectData(500);

	if (database->getData(objectID, &objectData, berkeley::LockMode::READ_UNCOMMITED, false, true)) {
		return nullptr;
	}

	uint32 serverObjectCRC = 0;
	String className;

	Locker _locker(this);

	DistributedObject* dobject = getObject(objectID);

	if (dobject != nullptr) {
		//error("different object already in database");
		return cast<DistributedObjectStub*>(dobject);
	}

	try {
		if (Serializable::getVariable<uint32>(serverObjectCrcHashCode, &serverObjectCRC, &objectData)) {
			object = instantiateSceneObject(serverObjectCRC, objectID, true);

			if (object == nullptr) {
				error("could not load object from database");
				return nullptr;
			}

			_locker.release();

			SceneObject* scene = object.castTo<SceneObject*>();

			String loggingName = scene->getLoggingName();
			uint32 templateObjectType = scene->getGameObjectType();

			deSerializeObject(scene, &objectData);

			scene->setGameObjectType(templateObjectType); // we dont want this to be the old one

			scene->setLoggingName(loggingName);

			scene->debug("loaded from db");
		} else if (Serializable::getVariable<String>(_classNameHashCode, &className, &objectData)) {
			object = createObject(className, false, "", objectID, false);

			if (object == nullptr) {
				error("could not load object from database");
				return nullptr;
			}

			_locker.release();

			deSerializeObject(object.castTo<ManagedObject*>(), &objectData);
		} else {
			error("could not load object from database, unknown template crc or class name");
		}
	} catch (...) {
		error("could not load object from database");

		throw;
	}

	return object;
}


void ObjectManager::deSerializeObject(ManagedObject* object, ObjectInputStream* data) {
	Locker _locker(object);

	try {
		object->readObject(data);

	//	uint32 lastSaveCRC = managedObject->getLastCRCSave();

		uint32 currentCRC = BaseProtocol::generateCRC(data);

		object->setLastCRCSave(currentCRC);

		object->notifyLoadFromDatabase();

	} catch (Exception& e) {
		error(e.getMessage());
		e.printStackTrace();

		SceneObject* sceno = cast<SceneObject*>(object);

		if (sceno) {
			String dbName;
			uint16 tableID = (uint16)(sceno->getObjectID() >> 48);
			ObjectDatabaseManager::instance()->getDatabaseName(tableID, dbName);

			error() << "could not deserialize scene object of type: " << sceno->getGameObjectType() << " from DB: " << dbName;
		} else {
			error("could not deserialize managed object from DB");
		}
	} catch (...) {
		error("could not deserialize object from DB");

		throw;
	}
}

SceneObject* ObjectManager::instantiateSceneObject(uint32 objectCRC, uint64 oid, bool createComponents) {
	SceneObject* object = nullptr;

	Locker _locker(this);

	object = loadObjectFromTemplate(objectCRC);

	if (object == nullptr)
		return nullptr;

	object->setZoneProcessServer(server);

	object->_setObjectID(oid);

	if (createComponents)
		object->createComponents();

	String logName = object->getLoggingName();

	StringBuffer newLogName;
	newLogName << logName << " 0x" << hex << uppercase << oid;

	object->setLoggingName(newLogName.toString());

	object->deploy(newLogName.toString());

	debug() << "deployed.." << newLogName;

	return object;
}

SceneObject* ObjectManager::createObject(uint32 objectCRC, int persistenceLevel, const String& database, uint64 oid, bool initializeTransientMembers) {
	SceneObject* object = nullptr;

	loadTable(database, oid);

	if (oid == 0) {
		oid = getNextObjectID(database);
	}

	object = instantiateSceneObject(objectCRC, oid, true);

	if (object == nullptr) {
		error() << "could not create object CRC = 0x" << hex << objectCRC << " template:" << templateManager->getTemplateFile(objectCRC);
		return nullptr;
	}

	object->setPersistent(persistenceLevel);

	// Mark new clan reward armor before its first save. Database loading follows
	// instantiateSceneObject/deSerializeObject instead, so old records retain the
	// constructor's false marker until their one-time wear-preserving migration.
	if (object->isArmorObject())
		cast<ArmorObject*>(object)->normalizeVluClanCondition();

	// Database loads use instantiateSceneObject/deSerializeObject, bypassing
	// this fresh-object stamp. Preserve later crafting quality across reloads.
	VluVehicleLegacyDurability::markNew(object);

	if (initializeTransientMembers)
		object->initializeTransientMembers();

	if (persistenceLevel > 0) {
		updatePersistentObject(object);
	}

	return object;
}

ManagedObject* ObjectManager::createObject(const String& className, int persistenceLevel, const String& database, uint64 oid, bool initializeTransientMembers) {
	ManagedObject* object = nullptr;

	Locker _locker(this);

	DistributedObjectBroker* broker = DistributedObjectBroker::instance();

	object = cast<ManagedObject*>(broker->createObjectStub(className, ""));
	DistributedObjectServant* servant = broker->createObjectServant(className, object);

	loadTable(database, oid);

	if (oid == 0) {
		oid = getNextObjectID(database);
	}

	object->_setObjectID(oid);

	servant->_serializationHelperMethod();

	object->setPersistent(persistenceLevel);

	if (initializeTransientMembers)
		object->initializeTransientMembers();

	object->deploy();

	databaseManager->addTemporaryObject(object);

	if (persistenceLevel > 0) {
		updatePersistentObject(object);
	}

	return object;
}

void ObjectManager::createObjectID(const String& name, DistributedObjectStub* object) {
	Locker _locker(this);

	uint64 objectid = object->_getObjectID();

	if (objectid == 0) {
		objectid = getNextFreeObjectID();
		object->_setObjectID(objectid);
	}

	if (name.isEmpty()) {
		/*if (object->_getName().isEmpty())*/ {
			StringBuffer orbname;
			orbname << "_OrbObject" << objectid;

			object->_setName(orbname.toString());
		}
	} else
		object->_setName(name);
}

uint64 ObjectManager::getNextObjectID(const String& database) {
	uint64 oid = 0;

	if (database.length() > 0) {
		uint16 tableID;

		tableID = databaseManager->getDatabaseID(database);

		oid += tableID;

		oid = oid << 48;
	}

	oid += getNextFreeObjectID();

	return oid;
}

uint64 ObjectManager::getNextFreeObjectID() {
	//assert(DistributedObjectBroker::instance()->isRootBroker());

	return DOBObjectManager::getNextFreeObjectID();
//	its saved every 5min, that should be enough
//	databaseManager->updateLastUsedObjectID(val);

	//return nextObjectID;
}

namespace {
const char* const EARNED_FRS_GCW_DATABASE = "frseventjournal";

bool readGcwJournalRecord(ObjectDatabase* table, uint64 key, String& value) {
	ObjectInputStream stream;
	const int result = table->getData(key, &stream);
	if (result == DB_NOTFOUND) {
		value = "";
		return true;
	}
	if (result != 0)
		return false;
	try {
		TypeInfo<String>::parseFromBinaryStream(&value, &stream);
	} catch (...) {
		return false;
	}
	return stream.getOffset() == stream.size();
}
}

bool ObjectManager::readVluCampaignJournal(uint64 account, String& value) {
	if (account > 0xffffffffULL) return false;
	Locker locker(this);
	if (databaseManager == nullptr) return false;
	auto table = databaseManager->loadObjectDatabase("vlu_campaign", false);
	if (table == nullptr || !table->isObjectDatabase()) return false;
	const uint64 key = (uint64(databaseManager->getDatabaseID("vlu_campaign")) << 48) | (account * 2 + 1);
	return readGcwJournalRecord(table, key, value);
}

bool ObjectManager::commitVluCampaignJournal(CreatureObject* player, const String& expected,
		const String& replacement, int points, const String& faction) {
	if (replacement.isEmpty() || replacement.length() > 1024 * 1024 || expected.length() > 1024 * 1024 ||
		expected == replacement || points < 0 || points > 250) return false;
	if (player == nullptr && (points != 0 || faction != "world")) return false;
	if (player != nullptr && (!player->isPlayerCreature() || !player->isPersistent())) return false;
	// World checkpoints deliberately have no creature; Locker cannot take null.
	std::unique_ptr<Locker> playerLocker(player == nullptr ? nullptr : new Locker(player));
	PlayerObject* ghost = player == nullptr ? nullptr : player->getPlayerObject();
	if (player != nullptr && (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline() ||
		ghost->getAccountID() == 0 ||
		(faction != "imperial" && faction != "rebel") ||
		(faction == "imperial" ? !player->isImperial() : !player->isRebel()))) return false;
	std::unique_ptr<Locker> ghostLocker(ghost == nullptr ? nullptr : new Locker(ghost, player));
	const String currency = "gcw_currency_" + faction;
	const String previousProgress = ghost == nullptr ? String("") : ghost->getScreenPlayData("VluGcwCampaign", faction);
	VluGcwCampaignPolicy::State progress;
	if (!previousProgress.isEmpty() && !VluGcwCampaignPolicy::decode(previousProgress.toCharArray(), progress)) return false;
	const int balance = ghost == nullptr ? 0 : ghost->getExperience(currency);
	if (balance < 0 || balance > 2000000000 - points * 50 || progress.points > 2000000000 - points) return false;
	const bool dirty = ghost != nullptr && ghost->_isUpdated();
	const bool hadBalance = ghost != nullptr && ghost->getExperienceList()->contains(currency);
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr) return false;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
	auto table = databaseManager->loadObjectDatabase("vlu_campaign", false);
	if (table == nullptr || !table->isObjectDatabase()) return false;
	const uint64 account = ghost == nullptr ? 0 : ghost->getAccountID();
	const uint64 key = (uint64(databaseManager->getDatabaseID("vlu_campaign")) << 48) | (account * 2 + 1);
	String observed;
	if (!readGcwJournalRecord(table, key, observed) || observed != expected) return false;
	auto ghostTable = ghost == nullptr ? nullptr : getTable(ghost->getObjectID());
	if (ghost != nullptr && (ghostTable == nullptr || !ghostTable->isObjectDatabase())) return false;
	auto rollback = [&] {
		if (ghost == nullptr || points == 0) return;
		if (hadBalance) ghost->setVluGcwPurchaseBalance(currency, balance); else ghost->removeExperience(currency, false);
		if (previousProgress.isEmpty()) ghost->deleteScreenPlayData("VluGcwCampaign", faction);
		else ghost->setScreenPlayData("VluGcwCampaign", faction, previousProgress);
		ghost->_setUpdated(dirty);
	};
	ObjectOutputStream record(4096,4096), playerData(4096,4096);
	String writable = replacement;
	try {
		TypeInfo<String>::toBinaryStream(&writable, &record);
		if (ghost != nullptr && points > 0) {
			progress.points += points;
			ghost->setScreenPlayData("VluGcwCampaign", faction, VluGcwCampaignPolicy::encode(progress).c_str());
			ghost->setVluGcwPurchaseBalance(currency, balance + points * 50);
			ghost->writeObject(&playerData);
		}
	} catch (...) { rollback(); return false; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return false; }
	const int first = table->tryPutData(key, &record, transaction);
	const int second = first == 0 && ghost != nullptr && points > 0 ?
		ghostTable->tryPutData(ghost->getObjectID(), &playerData, transaction) : first;
	if (first != 0 || second != 0) {
		const int aborted = transaction->abort(); rollback();
		if (first == DB_RUNRECOVERY || second == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY) fatal("Campaign journal requires recovery");
		return false;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) { rollback(); if (committed == DB_RUNRECOVERY) fatal("Campaign commit requires recovery"); return false; }
	if (!readGcwJournalRecord(table, key, observed) || observed != replacement) fatal("Campaign journal durable readback failed");
	if (ghost != nullptr && points > 0) {
		ObjectInputStream readback;
		if (ghostTable->getData(ghost->getObjectID(), &readback) != 0 || readback.size() != playerData.size() ||
			memcmp(readback.getBuffer(), playerData.getBuffer(), playerData.size()) != 0) fatal("Campaign player durable readback failed");
		ghost->setLastCRCSave(BaseProtocol::generateCRC(&playerData)); ghost->_setUpdated(false);
	}
	managerLocker.release();
	if (ghost != nullptr && points > 0) ghost->notifyExperience(currency);
	return true;
}

bool ObjectManager::readEarnedFrsGcwJournal(String& value) {
	Locker managerLocker(this);
	ObjectDatabase* table = dynamic_cast<ObjectDatabase*>(
			databaseManager->getDatabase(databaseManager->getDatabaseID(
					EARNED_FRS_GCW_DATABASE)));
	if (table == nullptr || !table->isObjectDatabase())
		return false;
	const uint64 key = (uint64(databaseManager->getDatabaseID(
			EARNED_FRS_GCW_DATABASE)) << 48) | 1;
	return readGcwJournalRecord(table, key, value);
}

bool ObjectManager::checkpointVluKnightReset(CreatureObject* player, bool includeCreature) {
	if (player == nullptr || !player->isPlayerCreature() || !player->isPersistent())
		return false;
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent())
		return false;
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr)
		return false;
	CurrentTransaction* local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0)
		return false; // Never commit or abort another caller's queued work.
	ObjectDatabase* ghostTable = getTable(ghost->getObjectID());
	ObjectDatabase* playerTable = getTable(player->getObjectID());
	if (ghostTable == nullptr || playerTable == nullptr ||
			!ghostTable->isObjectDatabase() || !playerTable->isObjectDatabase())
		return false;
	ObjectOutputStream ghostData(4096, 4096), playerData(4096, 4096);
	try {
		ghost->writeObject(&ghostData);
		if (includeCreature)
			player->writeObject(&playerData);
	} catch (...) {
		return false;
	}
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr)
		return false;
	const int ghostPut = ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction);
	const int playerPut = ghostPut == 0 && includeCreature ?
			playerTable->tryPutData(player->getObjectID(), &playerData, transaction) : ghostPut;
	if (ghostPut != 0 || playerPut != 0) {
		const int aborted = transaction->abort();
		if (ghostPut == DB_RUNRECOVERY || playerPut == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			fatal("Berkeley DB requires recovery after Vlu Knight reset checkpoint failure");
		return false;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		if (committed == DB_RUNRECOVERY)
			fatal("Berkeley DB requires recovery after Vlu Knight reset commit failure");
		return false;
	}
	ObjectInputStream observedGhost, observedPlayer;
	if (ghostTable->getData(ghost->getObjectID(), &observedGhost) != 0 ||
			observedGhost.size() != ghostData.size() ||
			memcmp(observedGhost.getBuffer(), ghostData.getBuffer(), ghostData.size()) != 0)
		fatal("Committed Vlu Knight reset ghost failed exact readback");
	if (includeCreature && (playerTable->getData(player->getObjectID(), &observedPlayer) != 0 ||
			observedPlayer.size() != playerData.size() ||
			memcmp(observedPlayer.getBuffer(), playerData.getBuffer(), playerData.size()) != 0))
		fatal("Committed Vlu Knight reset creature failed exact readback");
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&ghostData));
	ghost->_setUpdated(false);
	if (includeCreature) {
		player->setLastCRCSave(BaseProtocol::generateCRC(&playerData));
		player->_setUpdated(false);
	}
	return true;
}

int ObjectManager::openVluLootCrate(CreatureObject* player, SceneObject* scene) {
	// Local helper: called only after the common ownership/state/capacity guards.
	auto deliverVluMaterialCrate = [&](SceneObject* inventory, SceneObject* scene) -> int {
	auto zone = player->getZoneServer();
	if (zone == nullptr) return 3;
	auto resources = zone->getResourceManager();
	if (resources == nullptr || resources->getResourceSpawner() == nullptr) return 3;
	const bool ownResourceLock = !resources->isLockedByCurrentThread();
	if (ownResourceLock && !resources->tryWLock()) return 3;
	struct ManagerRelease {
		ResourceManager* manager; bool owned;
		~ManagerRelease() { if (owned) manager->unlock(); }
	} resourceRelease{resources, ownResourceLock};
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr || DatabaseManager::MAX_CACHE_SIZE < 16) return 3;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return 3;
	auto crate = static_cast<TangibleObject*>(scene);
	auto table = getTable(crate->getObjectID());
	if (table == nullptr || !table->isObjectDatabase() || table != getTable(inventory->getObjectID())) return 3;
	std::vector<ManagedReference<ResourceSpawn*>> spawns;
	std::vector<ResourceSpawn*> acquired;
	struct SpawnRelease {
		std::vector<ResourceSpawn*>& objects;
		~SpawnRelease() { for (auto i = objects.rbegin(); i != objects.rend(); ++i) (*i)->unlock(); }
	} spawnRelease{acquired};
	for (const char* type : VluLootResourcePolicy::types()) {
		ManagedReference<ResourceSpawn*> spawn = resources->getResourceSpawner()->getRecycledVersionByType(String(type));
		if (spawn == nullptr || !spawn->isPersistent()) return 5;
		if (!spawn->isLockedByCurrentThread()) {
			if (!spawn->tryWLock()) return 3; // Never wait with inventory/manager locks held.
			acquired.push_back(spawn);
		}
		if (spawn->getType() != String(type)) return 5;
		auto spawnTable = getTable(spawn->getObjectID());
		if (spawnTable == nullptr || !spawnTable->isObjectDatabase()) return 3;
		spawns.push_back(spawn);
	}
	const bool inventoryWasUpdated = inventory->_isUpdated(), crateWasUpdated = crate->_isUpdated();
	std::vector<ManagedReference<ResourceContainer*>> rewards;
	auto rollback = [&]() {
		Locker containerLocker(inventory->getContainerLock());
		for (auto& reward : rewards) {
			if (inventory->getContainerObjects()->get(reward->getObjectID()) == reward) {
				inventory->getContainerObjects()->drop(reward->getObjectID());
				reward->setParent(nullptr); reward->setContainmentType(4);
			}
			// Same reference-release contract as ordinary resource destruction.
			if (reward->getSpawnObject() != nullptr) reward->getSpawnObject()->decreaseContainerReferenceCount();
			reward->setPersistent(0); reward->_setUpdated(false); reward->undeploy();
		}
		crate->setUseCount(1, false);
		inventory->_setUpdated(inventoryWasUpdated); crate->_setUpdated(crateWasUpdated);
	};
	uint64 highestID = 0;
	try {
		for (auto& spawn : spawns) {
			ManagedReference<ResourceContainer*> reward = spawn->createResource(VluLootResourcePolicy::units).get();
			if (reward == nullptr) { rollback(); return 5; }
			rewards.push_back(reward);
			if (!reward->isPersistent() || table != getTable(reward->getObjectID()) ||
					reward->getParent() != nullptr || reward->getQuantity() != VluLootResourcePolicy::units ||
					reward->getSpawnObject() != spawn) { rollback(); return 5; }
			highestID = std::max(highestID, reward->getObjectID() & uint64(0x0000FFFFFFFFFFFFULL));
			highestID = std::max(highestID, spawn->getObjectID() & uint64(0x0000FFFFFFFFFFFFULL));
			String error;
			if (inventory->canAddObject(reward, -1, error) != 0 ||
					!inventory->transferObject(reward, -1, false, false, false)) { rollback(); return 2; }
		}
	} catch (...) { rollback(); return 5; }
	if (highestID == 0 || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) { rollback(); return 3; }
	databaseManager->updateLastUsedObjectID(highestID);
	if (local->getCurrentSize() != 16 || local->getUpdateVector()->size() != 1) {
		databaseManager->abortLocalTransaction(); rollback(); return 3;
	}
	databaseManager->commitLocalTransaction();
	if (local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0 ||
			databaseManager->getLastUsedObjectID() < highestID) { rollback(); return 3; }
	std::vector<ManagedReference<SceneObject*>> durable;
	for (auto& spawn : spawns) durable.push_back(spawn.get());
	for (auto& reward : rewards) durable.push_back(reward.get());
	durable.push_back(inventory); durable.push_back(crate);
	std::vector<std::unique_ptr<ObjectOutputStream>> data;
	try {
		crate->setUseCount(0, false);
		for (auto& object : durable) {
			data.emplace_back(new ObjectOutputStream(4096,4096)); object->writeObject(data.back().get());
		}
	} catch (...) { rollback(); return 3; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return 3; }
	int written = 0;
	for (size_t i = 0; i < durable.size() && written == 0; ++i)
		written = getTable(durable[i]->getObjectID())->tryPutData(durable[i]->getObjectID(), data[i].get(), transaction);
	if (written != 0) {
		const int aborted = transaction->abort(); rollback();
		if (written == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after Vlu material crate write failure");
		return 3;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		rollback();
		if (committed == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after Vlu material crate commit failure");
		return 3;
	}
	for (size_t i = 0; i < durable.size(); ++i) {
		ObjectInputStream observed;
		if (getTable(durable[i]->getObjectID())->getData(durable[i]->getObjectID(), &observed) != 0 ||
				observed.size() != data[i]->size() || memcmp(observed.getBuffer(), data[i]->getBuffer(), data[i]->size()) != 0)
			fatal("Committed Vlu material crate failed exact durable readback");
		durable[i]->setLastCRCSave(BaseProtocol::generateCRC(data[i].get())); durable[i]->_setUpdated(false);
	}
	managerLocker.release();
	for (auto& reward : rewards) reward->sendTo(player, true, false);
	crate->destroyObjectFromWorld(true); crate->destroyObjectFromDatabase(true);
	player->sendSystemMessage("Material crate opened. Twelve stacks of 1,000 recycled resources have been delivered.");
	return 1;
	};
	if (player == nullptr || scene == nullptr || !player->isPlayerCreature() ||
			!player->isPersistent() || !scene->isPersistent() || !scene->isTangibleObject()) return 0;
	Locker playerLocker(player);
	auto ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isOnline() || player->isDead() || player->isIncapacitated() ||
			player->isInCombat() || player->getActiveSession(SessionFacadeType::TRADE) != nullptr) return 0;
	auto inventory = player->getSlottedObject("inventory");
	if (inventory == nullptr || !inventory->isPersistent()) return 0;
	Locker inventoryLocker(inventory, player);
	Locker crateLocker(scene, player);
	if (scene->getParent().get() != inventory || scene->getObjectTemplate() == nullptr ||
			inventory->getContainerObjects()->get(scene->getObjectID()) != scene ||
			!inventory->checkContainerPermission(player, ContainerPermissions::MOVEOUT) ||
			!inventory->checkContainerPermission(player, ContainerPermissions::MOVEIN)) return 0;
	// Cross-lock acquisition may briefly release the player lock; recheck state.
	if (player->getSlottedObject("inventory") != inventory || player->getPlayerObject() != ghost ||
			!ghost->isOnline() || player->isDead() || player->isIncapacitated() || player->isInCombat() ||
			player->getActiveSession(SessionFacadeType::TRADE) != nullptr) return 0;
	auto plan = VluLootCratePolicy::rewards(scene->getObjectTemplate()->getFullTemplateString().toCharArray());
	const bool materialCrate = VluLootResourcePolicy::accepts(scene->getObjectTemplate()->getFullTemplateString().toCharArray());
	if ((!materialCrate && plan.empty()) || plan.size() > VluLootCratePolicy::maximumRewards) return 0;
	if (scene->getObjectTemplate()->getFullTemplateString() == "object/tangible/item/loot_crates/base_crate.iff") {
		auto parent = player->getRootParent();
		if (parent != nullptr && parent->isBuildingObject()) return 6;
	}
	auto crate = static_cast<TangibleObject*>(scene);
	if (crate->getUseCount() != 1) return 4;
	const size_t rewardCount = materialCrate ? VluLootResourcePolicy::types().size() : plan.size();
	if (inventory->getContainerObjects()->size() + rewardCount > inventory->getContainerVolumeLimit()) return 2;
	if (materialCrate) return deliverVluMaterialCrate(inventory, scene);
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr || templateManager == nullptr ||
			DatabaseManager::MAX_CACHE_SIZE < 16 || server == nullptr || server->getZoneServer() == nullptr) return 3;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return 3;
	auto table = getTable(crate->getObjectID());
	if (table == nullptr || !table->isObjectDatabase() || table != getTable(inventory->getObjectID())) return 3;
	auto loot = server->getZoneServer()->getLootManager();
	if (loot == nullptr) return 3;
	auto groups = LootGroupMap::instance();
	std::vector<const LootItemTemplate*> definitions;
	for (const auto& reward : plan) {
		// Dedicated normalized pools never replace existing creature loot groups.
		String selected("vlu_supply_");
		selected += reward.group;
		std::vector<String> visited;
		while (groups->lootGroupExists(selected)) {
			if (visited.size() >= 64 || std::find(visited.begin(), visited.end(), selected) != visited.end()) return 5;
			visited.push_back(selected);
			auto group = groups->getLootGroupTemplate(selected);
			if (group == nullptr) return 5;
			selected = group->getLootGroupEntryForRoll(System::random(9999999) + 1);
		}
		auto definition = groups->getLootItemTemplate(selected);
		if (definition == nullptr) return 5;
		const String path = definition->getDirectObjectTemplate();
		if (!path.beginsWith("object/tangible/") && !path.beginsWith("object/weapon/")) return 5;
		auto object = templateManager->getTemplate(path.hashCode());
		if (object == nullptr || object->getFullTemplateString() != path || object->getChildObjectsSize() != 0) return 5;
		definitions.push_back(definition);
	}
	const bool inventoryWasUpdated = inventory->_isUpdated(), crateWasUpdated = crate->_isUpdated();
	std::vector<ManagedReference<TangibleObject*>> rewards;
	auto rollback = [&]() {
		Locker containerLocker(inventory->getContainerLock());
		for (auto& reward : rewards) {
			if (inventory->getContainerObjects()->get(reward->getObjectID()) == reward) {
				inventory->getContainerObjects()->drop(reward->getObjectID());
				reward->setParent(nullptr); reward->setContainmentType(4);
			}
			reward->setPersistent(0); reward->_setUpdated(false); reward->undeploy();
		}
		crate->setUseCount(1, false);
		inventory->_setUpdated(inventoryWasUpdated); crate->_setUpdated(crateWasUpdated);
	};
	uint64 highestID = 0;
	try {
		for (size_t i = 0; i < definitions.size(); ++i) {
			ManagedReference<TangibleObject*> reward = loot->createLootObject(definitions[i], plan[i].level, true);
			if (reward == nullptr) { rollback(); return 5; }
			rewards.push_back(reward);
			if (!reward->isPersistent() || table != getTable(reward->getObjectID()) ||
					reward->getParent() != nullptr || reward->getContainerObjects()->size() != 0 ||
					!VluLootCratePolicy::safeRewardUseCount(definitions[i]->getDirectObjectTemplate().toCharArray(), reward->getUseCount())) {
				rollback(); return 5;
			}
			highestID = std::max(highestID, reward->getObjectID() & uint64(0x0000FFFFFFFFFFFFULL));
			String error;
			if (inventory->canAddObject(reward, -1, error) != 0 ||
					!inventory->transferObject(reward, -1, false, false, false)) { rollback(); return 2; }
		}
	} catch (...) { rollback(); return 5; }
	if (highestID == 0 || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) {
		rollback(); return 3;
	}
	// Reserve IDs durably first. Gaps after a failure are safe; reusing an ID is not.
	databaseManager->updateLastUsedObjectID(highestID);
	if (local->getCurrentSize() != 16 || local->getUpdateVector()->size() != 1) {
		databaseManager->abortLocalTransaction(); rollback(); return 3;
	}
	databaseManager->commitLocalTransaction();
	if (local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0 ||
			databaseManager->getLastUsedObjectID() < highestID) { rollback(); return 3; }
	std::vector<std::unique_ptr<ObjectOutputStream>> data;
	ObjectOutputStream inventoryData(4096,4096), crateData(4096,4096);
	try {
		for (auto& reward : rewards) {
			data.emplace_back(new ObjectOutputStream(4096,4096)); reward->writeObject(data.back().get());
		}
		crate->setUseCount(0, false);
		inventory->writeObject(&inventoryData); crate->writeObject(&crateData);
	} catch (...) { rollback(); return 3; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return 3; }
	int written = 0;
	for (size_t i = 0; i < rewards.size() && written == 0; ++i)
		written = table->tryPutData(rewards[i]->getObjectID(), data[i].get(), transaction);
	if (written == 0) written = table->tryPutData(inventory->getObjectID(), &inventoryData, transaction);
	if (written == 0) written = table->tryPutData(crate->getObjectID(), &crateData, transaction);
	if (written != 0) {
		const int aborted = transaction->abort(); rollback();
		if (written == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after Vlu crate write failure");
		return 3;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		rollback();
		if (committed == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after Vlu crate commit failure");
		return 3;
	}
	auto verify = [&](SceneObject* object, ObjectOutputStream& expected) {
		ObjectInputStream observed;
		if (table->getData(object->getObjectID(), &observed) != 0 || observed.size() != expected.size() ||
				memcmp(observed.getBuffer(), expected.getBuffer(), expected.size()) != 0)
			fatal("Committed Vlu crate failed exact durable readback");
		object->setLastCRCSave(BaseProtocol::generateCRC(&expected)); object->_setUpdated(false);
	};
	for (size_t i = 0; i < rewards.size(); ++i) verify(rewards[i], *data[i]);
	verify(inventory, inventoryData); verify(crate, crateData);
	managerLocker.release();
	for (auto& reward : rewards) reward->sendTo(player, true, false);
	crate->destroyObjectFromWorld(true); crate->destroyObjectFromDatabase(true);
	player->sendSystemMessage("Crate opened. All rewards have been delivered to your inventory.");
	return 1;
}

int ObjectManager::redeemVluFactionVoucher(CreatureObject* player, SceneObject* scene) {
	if (player == nullptr || scene == nullptr || !player->isPlayerCreature() ||
			!player->isPersistent() || !scene->isPersistent() || !scene->isTangibleObject()) return 0;
	Locker playerLocker(player);
	auto ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline() ||
			player->isDead() || player->isIncapacitated() || player->isInCombat() ||
			player->getActiveSession(SessionFacadeType::TRADE) != nullptr) return 0;
	Locker ghostLocker(ghost, player);
	auto inventory = player->getSlottedObject("inventory");
	if (inventory == nullptr || !inventory->isPersistent()) return 0;
	Locker inventoryLocker(inventory, player);
	Locker voucherLocker(scene, player);
	if (scene->getParent().get() != inventory || scene->getObjectTemplate() == nullptr ||
			inventory->getContainerObjects()->get(scene->getObjectID()) != scene ||
			!inventory->checkContainerPermission(player, ContainerPermissions::MOVEOUT)) return 0;
	if (player->getSlottedObject("inventory") != inventory || player->getPlayerObject() != ghost ||
			!ghost->isOnline() || player->isDead() || player->isIncapacitated() || player->isInCombat() ||
			player->getActiveSession(SessionFacadeType::TRADE) != nullptr) return 0;
	const auto name = VluLootVoucherPolicy::faction(scene->getObjectTemplate()->getFullTemplateString().toCharArray());
	if (name == nullptr) return 0;
	const String faction(name);
	auto voucher = static_cast<TangibleObject*>(scene);
	if (!VluLootVoucherPolicy::canRedeem(voucher->getUseCount())) return 4;
	const auto previous = FactionPointBalance::snapshot(ghost, faction);
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr) return 3;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return 3;
	auto ghostTable = getTable(ghost->getObjectID());
	auto voucherTable = getTable(voucher->getObjectID());
	if (ghostTable == nullptr || voucherTable == nullptr ||
			!ghostTable->isObjectDatabase() || !voucherTable->isObjectDatabase()) return 3;
	const bool ghostWasUpdated = ghost->_isUpdated(), voucherWasUpdated = voucher->_isUpdated();
	auto restore = [&]() {
		FactionPointBalance::restore(ghost, faction, previous);
		voucher->setUseCount(1, false);
		ghost->_setUpdated(ghostWasUpdated); voucher->_setUpdated(voucherWasUpdated);
	};
	ObjectOutputStream ghostData(4096, 4096), voucherData(4096, 4096);
	try {
		FactionPointBalance::add(ghost, faction, VluLootVoucherPolicy::award);
		// setUseCount does not destroy the item; decreaseUseCount would.
		voucher->setUseCount(0, false);
		ghost->writeObject(&ghostData); voucher->writeObject(&voucherData);
	} catch (...) { restore(); return 3; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { restore(); return 3; }
	const int first = ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction);
	const int second = first == 0 ? voucherTable->tryPutData(voucher->getObjectID(), &voucherData, transaction) : first;
	if (first != 0 || second != 0) {
		const int aborted = transaction->abort(); restore();
		if (first == DB_RUNRECOVERY || second == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu faction voucher write failure");
		return 3;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		restore();
		if (committed == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after Vlu faction voucher commit failure");
		return 3;
	}
	auto verify = [&](ObjectDatabase* table, uint64 id, ObjectOutputStream& expected) {
		ObjectInputStream observed;
		if (table->getData(id, &observed) != 0 || observed.size() != expected.size() ||
				memcmp(observed.getBuffer(), expected.getBuffer(), expected.size()) != 0)
			fatal("Committed Vlu faction voucher failed exact durable readback");
	};
	verify(ghostTable, ghost->getObjectID(), ghostData);
	verify(voucherTable, voucher->getObjectID(), voucherData);
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&ghostData)); ghost->_setUpdated(false);
	voucher->setLastCRCSave(BaseProtocol::generateCRC(&voucherData)); voucher->_setUpdated(false);
	managerLocker.release();
	// Crash before removal leaves a durable zero-use item, never another award.
	voucher->destroyObjectFromWorld(true);
	voucher->destroyObjectFromDatabase(true);
	player->sendSystemMessage("Redeemed voucher for 1,000 " + faction + " faction standing.");
	return 1;
}

uint64 ObjectManager::deliverVluGcwPurchaseItem(CreatureObject* player,
		const String& templatePath, const String& expectedLedger, const String& replacementLedger) {
	return deliverVluJournalItem(player, templatePath, expectedLedger, replacementLedger, "VluGcwPurchase");
}

uint64 ObjectManager::deliverVluAdventureItem(CreatureObject* player,
		const String& templatePath, const String& expectedLedger, const String& replacementLedger) {
	return deliverVluJournalItem(player, templatePath, expectedLedger, replacementLedger, "VluAdventure");
}

uint64 ObjectManager::deliverVluJournalItem(CreatureObject* player,
		const String& templatePath, const String& expectedLedger, const String& replacementLedger,
		const String& journalNamespace) {
	// Internal server-script API; the verified catalogue supplies templatePath.
	// No arbitrary client template or client-authored ledger may reach this API.
	if ((journalNamespace != "VluGcwPurchase" && journalNamespace != "VluAdventure") ||
			player == nullptr || !player->isPlayerCreature() || !player->isPersistent() ||
			expectedLedger.isEmpty() || expectedLedger.length() > 16384 ||
			replacementLedger.isEmpty() || replacementLedger.length() > 16384 ||
			expectedLedger == replacementLedger || templatePath.length() > 256 ||
			(!templatePath.beginsWith("object/tangible/") && !templatePath.beginsWith("object/weapon/")))
		return 0;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline() ||
			player->isDead() || player->isIncapacitated() || player->isInCombat())
		return 0;
	Locker ghostLocker(ghost, player);
	if (ghost->getScreenPlayData(journalNamespace, "ledger") != expectedLedger)
		return 0;
	ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");
	if (inventory == nullptr || !inventory->isPersistent() || inventory->getParent().get() != player)
		return 0;
	Locker inventoryLocker(inventory, player);
	if (!inventory->checkContainerPermission(player, ContainerPermissions::MOVEIN) ||
			inventory->getContainerObjects()->size() >= inventory->getContainerVolumeLimit())
		return 0;
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr || templateManager == nullptr ||
			DatabaseManager::MAX_CACHE_SIZE < 16)
		return 0;
	CurrentTransaction* local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0)
		return 0;
	const uint32 crc = templatePath.hashCode();
	auto definition = templateManager->getTemplate(crc);
	if (definition == nullptr || definition->getFullTemplateString() != templatePath ||
			definition->getChildObjectsSize() != 0)
		return 0; // Child object persistence is deliberately outside this API.
	const uint64 id = getNextObjectID("sceneobjects");
	const uint64 lowerID = id & 0x0000FFFFFFFFFFFFULL;
	if (id == 0 || lowerID == 0)
		return 0;
	databaseManager->updateLastUsedObjectID(lowerID);
	if (local->getCurrentSize() != 16 || local->getUpdateVector()->size() != 1) {
		databaseManager->abortLocalTransaction();
		return 0;
	}
	databaseManager->commitLocalTransaction();
	if (local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0 ||
			databaseManager->getLastUsedObjectID() < lowerID)
		return 0;
	ManagedReference<SceneObject*> item = createObject(crc, 1, "sceneobjects", id, true);
	if (item == nullptr)
		return 0;
	Locker itemLocker(item, inventory);
	const bool inventoryWasUpdated = inventory->_isUpdated(), ghostWasUpdated = ghost->_isUpdated();
	bool linked = false;
	auto rollback = [&]() {
		if (linked) {
			Locker containerLocker(inventory->getContainerLock());
			if (inventory->getContainerObjects()->get(id) == item)
				inventory->getContainerObjects()->drop(id);
			item->setParent(nullptr);
			item->setContainmentType(4);
		}
		ghost->setScreenPlayData(journalNamespace, "ledger", expectedLedger);
		inventory->_setUpdated(inventoryWasUpdated); ghost->_setUpdated(ghostWasUpdated);
		item->setPersistent(0); item->_setUpdated(false);
		// Undeployment removes the servant backing the object's lock. Release
		// our lock first so its destructor cannot unlock an undeployed object.
		itemLocker.release();
		item->undeploy();
	};
	if (item->getObjectID() != id || !item->isPersistent() || !item->isTangibleObject()) {
		rollback(); return 0;
	}
	if (!VluRecruiterComponents::initialize(item,templatePath)) { rollback(); return 0; }
	String error;
	if (inventory->canAddObject(item, -1, error) != 0 ||
			!inventory->transferObject(item, -1, false, false, false)) {
		rollback(); return 0;
	}
	linked = true;
	ghost->setScreenPlayData(journalNamespace, "ledger", replacementLedger);
	auto table = getTable(id);
	if (table == nullptr || !table->isObjectDatabase() || table != getTable(inventory->getObjectID()) ||
			table != getTable(ghost->getObjectID()) || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) {
		rollback(); return 0;
	}
	ObjectOutputStream itemData(4096, 4096), inventoryData(4096, 4096), ghostData(4096, 4096);
	try {
		item->writeObject(&itemData); inventory->writeObject(&inventoryData); ghost->writeObject(&ghostData);
	} catch (...) {
		rollback(); return 0;
	}
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return 0; }
	const int itemPut = table->tryPutData(id, &itemData, transaction);
	const int inventoryPut = itemPut == 0 ? table->tryPutData(inventory->getObjectID(), &inventoryData, transaction) : itemPut;
	const int ghostPut = inventoryPut == 0 ? table->tryPutData(ghost->getObjectID(), &ghostData, transaction) : inventoryPut;
	if (itemPut != 0 || inventoryPut != 0 || ghostPut != 0) {
		const int aborted = transaction->abort(); rollback();
		if (itemPut == DB_RUNRECOVERY || inventoryPut == DB_RUNRECOVERY || ghostPut == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu GCW delivery write failure");
		return 0;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		rollback();
		if (committed == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu GCW delivery commit failure");
		return 0;
	}
	auto verify = [&](uint64 objectID, ObjectOutputStream& expected) {
		ObjectInputStream observed;
		if (table->getData(objectID, &observed) != 0 || observed.size() != expected.size() ||
				memcmp(observed.getBuffer(), expected.getBuffer(), expected.size()) != 0)
			fatal("Committed Vlu GCW delivery failed exact durable readback");
	};
	verify(id, itemData); verify(inventory->getObjectID(), inventoryData); verify(ghost->getObjectID(), ghostData);
	item->setLastCRCSave(BaseProtocol::generateCRC(&itemData));
	inventory->setLastCRCSave(BaseProtocol::generateCRC(&inventoryData));
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&ghostData));
	item->_setUpdated(false); inventory->_setUpdated(false); ghost->_setUpdated(false);
	managerLocker.release();
	item->sendTo(player, true, false);
	return id;
}

bool ObjectManager::commitVluAdventureState(CreatureObject* player,
		const String& expectedLedger, const String& replacementLedger) {
	if (player == nullptr || !player->isPlayerCreature() || !player->isPersistent() ||
			expectedLedger.length() > 16384 || replacementLedger.isEmpty() ||
			replacementLedger.length() > 16384 || expectedLedger == replacementLedger)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline())
		return false;
	// Progress and timeout recovery can be recorded during combat/death. Item
	// delivery remains subject to the stricter shared inventory delivery gates.
	Locker ghostLocker(ghost, player);
	const String dataNamespace = "VluAdventure";
	if (ghost->getScreenPlayData(dataNamespace, "ledger") != expectedLedger)
		return false;
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr)
		return false;
	CurrentTransaction* local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0)
		return false;
	ObjectDatabase* table = getTable(ghost->getObjectID());
	if (table == nullptr || !table->isObjectDatabase())
		return false;
	const bool wasUpdated = ghost->_isUpdated();
	auto restoreMemory = [&]() {
		if (expectedLedger.isEmpty()) ghost->deleteScreenPlayData(dataNamespace, "ledger");
		else ghost->setScreenPlayData(dataNamespace, "ledger", expectedLedger);
		ghost->_setUpdated(wasUpdated);
	};
	ObjectOutputStream data(4096, 4096);
	try {
		ghost->setScreenPlayData(dataNamespace, "ledger", replacementLedger);
		ghost->writeObject(&data);
	} catch (...) { restoreMemory(); return false; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { restoreMemory(); return false; }
	const int written = table->tryPutData(ghost->getObjectID(), &data, transaction);
	if (written != 0) {
		const int aborted = transaction->abort(); restoreMemory();
		if (written == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu adventure journal write failure");
		return false;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		restoreMemory();
		if (committed == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu adventure journal commit failure");
		return false;
	}
	ObjectInputStream observed;
	if (table->getData(ghost->getObjectID(), &observed) != 0 || observed.size() != data.size() ||
			memcmp(observed.getBuffer(), data.getBuffer(), data.size()) != 0)
		fatal("Committed Vlu adventure journal failed exact durable readback");
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&data));
	ghost->_setUpdated(false);
	return true;
}

bool ObjectManager::applyVluGcwPurchaseUpgrade(CreatureObject* player,
		SceneObject* scene, const String& kind, const String& expectedLedger, const String& replacementLedger) {
	const std::string family=VluRecruiterUpgradePolicy::family(kind.toCharArray());
	const String specialization=VluRecruiterUpgradePolicy::mode(kind.toCharArray()).c_str();
	const bool specialized=!family.empty();
	const bool fieldEscape = kind == "reward_field_escape";
	const bool escape = kind == "reward_escape" || fieldEscape;
	const bool support = kind == "support_healing" || kind == "support_resupply" ||
		kind == "support_shield" || kind == "support_ammunition" || escape;
	// Internal trusted recipe API. The caller advances an already-paid ledger;
	// target stats and that receipt are committed in the SAME transaction.
	if (player == nullptr || scene == nullptr || !player->isPlayerCreature() ||
			!player->isPersistent() || !scene->isPersistent() || !scene->isTangibleObject() ||
			(!support && (expectedLedger.isEmpty() || replacementLedger.isEmpty() || expectedLedger == replacementLedger)) ||
			expectedLedger.length() > 16384 || replacementLedger.length() > 16384 ||
			(!support && !specialized && kind != "weapon_power" && kind != "armor_resistance" && kind != "walker_plating" && kind != "walker_cooling"))
		return false;
	if (support && expectedLedger != replacementLedger) return false;
	Locker playerLocker(player);
	auto ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline() || player->isDead() ||
			player->isIncapacitated() || (!escape && player->isInCombat()) || player->isRidingMount() ||
			player->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
			player->getActiveSession(SessionFacadeType::CRAFTING) != nullptr ||
			player->getActiveSession(SessionFacadeType::SLICING) != nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	if (ghost->getScreenPlayData("VluGcwPurchase", "ledger") != expectedLedger) return false;
	Locker targetLocker(scene, player);
	if (!ghost->isOnline() || player->isDead() || player->isIncapacitated() || (!escape && player->isInCombat()) ||
			player->isRidingMount() || player->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
			player->getActiveSession(SessionFacadeType::CRAFTING) != nullptr ||
			player->getActiveSession(SessionFacadeType::SLICING) != nullptr) return false;
	auto target = scene->asTangibleObject();
	auto inventory = player->getSlottedObject("inventory");
	auto walker = scene->asCreatureObject();
	const bool hullUpgrade = kind.beginsWith("walker_");
	if (family=="hireling") {
		if (!VluRecruiterSupport::owned(walker,player) || walker->getZone()!=player->getZone() ||
			!player->isInRange(walker,8) || walker->isInCombat()) return false;
	} else if (hullUpgrade) {
		if (!VluWalkerDurability::matches(walker) || walker->getLinkedCreature() != player ||
				walker->getZone() != player->getZone() || !player->isInRange(walker, 8) ||
				walker->isInCombat() || walker->isDisabled() || walker->hasRidingCreature() ||
				walker->getParentID() != player->getParentID()) return false;
	} else if (inventory == nullptr || target->getParent().get() != inventory || target->isBroken()) return false;
	const String cooldownNamespace = escape ? "VluFactionEquipment" : "VluGcwSupport";
	const String cooldownKey = escape ? "escapeReady" : "nextDeploy";
	const String oldSupportCooldown = ghost->getScreenPlayData(cooldownNamespace, cooldownKey);
	const uint64 now = System::getTime();
	if (support) {
		if (escape) {
			if (ghost->isAFK() || player->isInvisible() ||
				(fieldEscape ? (!player->isImperial() && !player->isRebel()) :
				ghost->getScreenPlayData("VluFactionMembership", "black_sun") != "1") ||
				target->getObjectTemplate() == nullptr || target->getObjectTemplate()->getFullTemplateString() !=
					(fieldEscape ? "object/tangible/loot/misc/vlu_field_escape.iff" : "object/tangible/loot/misc/vlu_black_sun_escape.iff")) return false;
		} else if ((!player->isImperial() && !player->isRebel()) || player->getParentID() != 0 ||
				target->getObjectTemplate() == nullptr || target->getObjectTemplate()->getFullTemplateString() !=
				"object/tangible/loot/misc/vlu_gcw_" + kind + ".iff") return false;
		if (!oldSupportCooldown.isEmpty()) {
			try {
				const std::string text = oldSupportCooldown.toCharArray();
				const auto deadline = std::stoull(text);
				if (std::to_string(deadline) != text || text.size() > 12 || now < deadline) return false;
			} catch (...) { return false; }
		}
	}
	if (specialized && family=="weapon" && (!target->isWeaponObject() || cast<WeaponObject*>(target)->isJediWeapon())) return false;
	if (specialized && family=="armor" && !target->isArmorObject()) return false;
	const String key = specialized ? String("vlu_recruiter_")+family.c_str()+"_mode" : "vlu_gcw_upgrade_" + kind;
	const String previous = target->getLuaStringData(key);
	if (specialized && previous==specialization) return false;
	const int level = specialized ? 0 : VluGcwUpgradePolicy::tier(previous.toCharArray());
	if (level < 0 || level >= VluGcwUpgradePolicy::MAX_TIER) return false;
	if (support && level != 0) return false; // Every field controller is one-use.
	std::function<void()> apply, undo;
	if (kind == "weapon_power") {
		if (!target->isWeaponObject()) return false;
		// Damage getters include slicing, wear, crystals and temporary powerups.
		// Never write those derived numbers back into raw weapon damage.
		apply = [] {}; undo = [] {};
	} else if (kind == "armor_resistance") {
		if (!target->isArmorObject()) return false;
		apply = [] {}; undo = [] {}; // Preserve raw protection/slicing/weaknesses.
	} else if (kind == "walker_plating") {
		const int oldMaximum = target->getMaxCondition();
		const float oldDamage = target->getConditionDamage();
		if (oldMaximum <= 0 || !std::isfinite(oldDamage) || oldDamage < 0 || oldDamage >= oldMaximum) return false;
		const int nextMaximum = VluGcwUpgradePolicy::walkerMaximum(level + 1);
		if (nextMaximum <= oldMaximum) return false;
		const float nextDamage = std::ceil(double(nextMaximum) * oldDamage / oldMaximum);
		apply = [=] { target->setMaxCondition(nextMaximum, false); target->setConditionDamage(nextDamage, false); };
		undo = [=] { target->setMaxCondition(oldMaximum, false); target->setConditionDamage(oldDamage, false); };
	} else {
		apply = [] {}; undo = [] {}; // Cooldown consumer reads the durable tier.
	}
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr) return false;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
	auto targetTable = getTable(target->getObjectID()), ghostTable = getTable(ghost->getObjectID());
	if (targetTable == nullptr || ghostTable == nullptr || !targetTable->isObjectDatabase() || !ghostTable->isObjectDatabase()) return false;
	const bool targetDirty = target->_isUpdated(), ghostDirty = ghost->_isUpdated();
	auto rollback = [&] {
		undo();
		if (previous.isEmpty()) target->deleteLuaStringData(key); else target->setLuaStringData(key, previous);
		ghost->setScreenPlayData("VluGcwPurchase", "ledger", expectedLedger);
		if (support) {
			if (oldSupportCooldown.isEmpty()) ghost->deleteScreenPlayData(cooldownNamespace, cooldownKey);
			else ghost->setScreenPlayData(cooldownNamespace, cooldownKey, oldSupportCooldown);
		}
		if (hullUpgrade) VluWalkerDurability::sync(walker, false);
		target->_setUpdated(targetDirty); ghost->_setUpdated(ghostDirty);
	};
	ObjectOutputStream targetData(4096,4096), ghostData(4096,4096);
	try {
		apply(); target->setLuaStringData(key, specialized ? specialization : String::valueOf(level + 1));
		ghost->setScreenPlayData("VluGcwPurchase", "ledger", replacementLedger);
		if (support) ghost->setScreenPlayData(cooldownNamespace, cooldownKey, String::valueOf(now + (escape ? 180 : 3600)));
		if (hullUpgrade) VluWalkerDurability::sync(walker, false);
		target->writeObject(&targetData); ghost->writeObject(&ghostData);
	} catch (...) { rollback(); return false; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return false; }
	const int first = targetTable->tryPutData(target->getObjectID(), &targetData, transaction);
	const int second = first == 0 ? ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction) : first;
	if (first != 0 || second != 0) {
		const int aborted = transaction->abort(); rollback();
		if (first == DB_RUNRECOVERY || second == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after GCW upgrade write failure");
		return false;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		rollback(); if (committed == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after GCW upgrade commit failure");
		return false;
	}
	auto verify = [&](SceneObject* object, ObjectOutputStream& expected, ObjectDatabase* table) {
		ObjectInputStream observed;
		if (table->getData(object->getObjectID(), &observed) != 0 || observed.size() != expected.size() ||
				memcmp(observed.getBuffer(), expected.getBuffer(), expected.size()) != 0)
			fatal("Committed GCW upgrade failed exact durable readback");
		object->setLastCRCSave(BaseProtocol::generateCRC(&expected)); object->_setUpdated(false);
	};
	verify(target, targetData, targetTable); verify(ghost, ghostData, ghostTable);
	return true;
}

bool ObjectManager::commitVluSquadBase(CreatureObject* player, SceneObject* scene) {
	if (player == nullptr || scene == nullptr || !player->isPlayerCreature() ||
		!player->isPersistent() || !scene->isPersistent() || !scene->isTangibleObject()) return false;
	Locker playerLocker(player);
	auto ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent()) return false;
	Locker ghostLocker(ghost, player);
	Locker kitLocker(scene, player);
	if (!VluSquadBaseSite::valid(player)) return false;
	auto kit = scene->asTangibleObject();
	auto inventory = player->getSlottedObject("inventory");
	auto zone = player->getZone();
	const int duration = VluSquadBaseLease::duration(scene->getServerObjectCRC());
	if (duration == 0 || !VluSquadCraftingPolicy::mayCraft(player, scene->getServerObjectCRC()) ||
		!ghost->isOnline() || player->isDead() || player->isIncapacitated() || !player->isStanding() ||
		player->isInCombat() || player->isRidingMount() || player->getParentID() != 0 ||
		player->isSwimming() || player->isInWater() || zone == nullptr ||
		player->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
		player->getActiveSession(SessionFacadeType::CRAFTING) != nullptr ||
		player->getActiveSession(SessionFacadeType::SLICING) != nullptr ||
		inventory == nullptr || kit->getParent().get() != inventory || kit->isBroken() || kit->getUseCount() != 1)
		return false;
	if (duration >= 3000 && ((!player->isImperial() && !player->isRebel()) || player->getFactionStatus() != FactionStatus::OVERT)) return false;
	const String key = "vlu_squad_base_spent";
	if (!kit->getLuaStringData(key).isEmpty()) return false;
	const String previous = ghost->getScreenPlayData("VluSquadBase", "nextDeploy");
	const uint64 now = System::getTime();
	if (!VluSquadBaseLease::available(previous.toCharArray(), now)) return false;
	// World placement/construction must succeed before this trusted controller API.
	// The consumed kit remains a spent object; deleting it is not part of the
	// transaction and cannot make it reusable following a crash or reconnect.
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr) return false;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
	auto kitTable = getTable(kit->getObjectID()), ghostTable = getTable(ghost->getObjectID());
	if (kitTable == nullptr || ghostTable == nullptr || !kitTable->isObjectDatabase() || !ghostTable->isObjectDatabase()) return false;
	const bool kitDirty = kit->_isUpdated(), ghostDirty = ghost->_isUpdated();
	auto rollback = [&] {
		kit->deleteLuaStringData(key);
		if (previous.isEmpty()) ghost->deleteScreenPlayData("VluSquadBase", "nextDeploy");
		else ghost->setScreenPlayData("VluSquadBase", "nextDeploy", previous);
		kit->_setUpdated(kitDirty); ghost->_setUpdated(ghostDirty);
	};
	ObjectOutputStream kitData(4096,4096), ghostData(4096,4096);
	try {
		kit->setLuaStringData(key, "1");
		ghost->setScreenPlayData("VluSquadBase", "nextDeploy", String::valueOf(now + duration));
		kit->writeObject(&kitData); ghost->writeObject(&ghostData);
	} catch (...) { rollback(); return false; }
	const int committed = VluSquadBaseTransaction::commitPair(databaseManager,
		[&](auto transaction) { return kitTable->tryPutData(kit->getObjectID(), &kitData, transaction); },
		[&](auto transaction) { return ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction); });
	if (committed != 0) {
		rollback(); if (committed == DB_RUNRECOVERY) fatal("Berkeley DB recovery required after Squad Leader base commit failure");
		return false;
	}
	auto verify = [&](SceneObject* object, ObjectOutputStream& expected, ObjectDatabase* table) {
		ObjectInputStream observed;
		if (table->getData(object->getObjectID(), &observed) != 0 || observed.size() != expected.size() ||
			memcmp(observed.getBuffer(), expected.getBuffer(), expected.size()) != 0)
			fatal("Committed Squad Leader base lease failed exact durable readback");
		object->setLastCRCSave(BaseProtocol::generateCRC(&expected)); object->_setUpdated(false);
	};
	verify(kit, kitData, kitTable); verify(ghost, ghostData, ghostTable);
	return true;
}

bool ObjectManager::contributeVluGcwGuild(CreatureObject* player, uint64 guildID,
		int amount, const String& expectedLedger, const String& replacementLedger, const String& currency) {
	if (player == nullptr || !player->isPlayerCreature() || !player->isPersistent() ||
			(amount != 10000 && amount != 100000) || expectedLedger.isEmpty() || replacementLedger.isEmpty() ||
			expectedLedger == replacementLedger || expectedLedger.length() > 16384 || replacementLedger.length() > 16384)
		return false;
	Locker playerLocker(player);
	auto ghost = player->getPlayerObject();
	ManagedReference<GuildObject*> guild = player->getGuildObject().get();
	if (ghost == nullptr || guild == nullptr || guild->getObjectID() != guildID || !guild->isPersistent() ||
			!ghost->isPersistent() || !ghost->isOnline() || player->isDead() || player->isIncapacitated() ||
			player->isInCombat() || player->isRidingMount() || (!player->isImperial() && !player->isRebel())) return false;
	Locker ghostLocker(ghost, player); Locker guildLocker(guild, player);
	if (player->getGuildObject().get() != guild || !guild->hasMember(player->getObjectID()) ||
			!ghost->isOnline() || player->isDead() || player->isIncapacitated() || player->isInCombat() || player->isRidingMount() ||
			!((currency == "gcw_currency_imperial" && player->isImperial()) || (currency == "gcw_currency_rebel" && player->isRebel())) ||
			ghost->getScreenPlayData("VluGcwPurchase", "ledger") != expectedLedger) return false;
	const bool imperial = player->isImperial();
	const int old = guild->getVluGcwProjectPoints(imperial);
	if (old < 0 || old > 2000000000 - amount) return false;
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr) return false;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
	auto guildTable = getTable(guildID), ghostTable = getTable(ghost->getObjectID());
	if (guildTable == nullptr || ghostTable == nullptr || !guildTable->isObjectDatabase() || !ghostTable->isObjectDatabase()) return false;
	const bool guildDirty = guild->_isUpdated(), ghostDirty = ghost->_isUpdated();
	auto rollback = [&] {
		guild->setVluGcwProjectPoints(imperial, old);
		ghost->setScreenPlayData("VluGcwPurchase", "ledger", expectedLedger);
		guild->_setUpdated(guildDirty); ghost->_setUpdated(ghostDirty);
	};
	ObjectOutputStream guildData(4096,4096), ghostData(4096,4096);
	try {
		guild->setVluGcwProjectPoints(imperial, old + amount);
		ghost->setScreenPlayData("VluGcwPurchase", "ledger", replacementLedger);
		guild->writeObject(&guildData); ghost->writeObject(&ghostData);
	} catch (...) { rollback(); return false; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return false; }
	const int first = guildTable->tryPutData(guildID, &guildData, transaction);
	const int second = first == 0 ? ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction) : first;
	if (first != 0 || second != 0) {
		const int aborted = transaction->abort(); rollback();
		if (first == DB_RUNRECOVERY || second == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY) fatal("GCW guild contribution requires database recovery");
		return false;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) { rollback(); if (committed == DB_RUNRECOVERY) fatal("GCW guild contribution commit requires database recovery"); return false; }
	auto verify = [&](SceneObject* object, ObjectOutputStream& expected, ObjectDatabase* table) {
		ObjectInputStream observed;
		if (table->getData(object->getObjectID(), &observed) != 0 || observed.size() != expected.size() ||
				memcmp(observed.getBuffer(), expected.getBuffer(), expected.size()) != 0) fatal("GCW guild contribution durable readback failed");
		object->setLastCRCSave(BaseProtocol::generateCRC(&expected)); object->_setUpdated(false);
	};
	verify(guild, guildData, guildTable); verify(ghost, ghostData, ghostTable);
	return true;
}

bool ObjectManager::recordVluGcwCampaignVictory(CreatureObject* player, uint64 opponentAccount, const String& faction) {
	if (player == nullptr || !player->isPlayerCreature() || !player->isPersistent() || opponentAccount == 0 ||
			(faction != "imperial" && faction != "rebel")) return true;
	Locker playerLocker(player); auto ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent() || ghost->getAccountID() == opponentAccount ||
			ghost->getAccountID() == 0) return true;
	Locker ghostLocker(ghost, player);
	const String old = ghost->getScreenPlayData("VluGcwCampaign", faction);
	std::string replacement;
	if (!VluGcwCampaignPolicy::victory(old.toCharArray(), System::getTime()/86400, opponentAccount, replacement)) return true;
	if (replacement == old.toCharArray()) return true;
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr) return false;
	auto local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
	auto table = getTable(ghost->getObjectID());
	if (table == nullptr || !table->isObjectDatabase()) return false;
	const bool dirty = ghost->_isUpdated();
	auto rollback = [&] {
		if (old.isEmpty()) ghost->deleteScreenPlayData("VluGcwCampaign", faction);
		else ghost->setScreenPlayData("VluGcwCampaign", faction, old);
		ghost->_setUpdated(dirty);
	};
	ObjectOutputStream data(4096,4096);
	try { ghost->setScreenPlayData("VluGcwCampaign", faction, replacement.c_str()); ghost->writeObject(&data); }
	catch (...) { rollback(); return false; }
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) { rollback(); return false; }
	const int written = table->tryPutData(ghost->getObjectID(), &data, transaction);
	if (written != 0) {
		const int aborted = transaction->abort(); rollback();
		if (written == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY) fatal("GCW campaign checkpoint requires database recovery");
		return false;
	}
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) { rollback(); if (committed == DB_RUNRECOVERY) fatal("GCW campaign commit requires database recovery"); return false; }
	ObjectInputStream observed;
	if (table->getData(ghost->getObjectID(), &observed) != 0 || observed.size() != data.size() ||
			memcmp(observed.getBuffer(), data.getBuffer(), data.size()) != 0) fatal("GCW campaign durable readback failed");
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&data)); ghost->_setUpdated(false);
	return true;
}

bool ObjectManager::commitVluGcwPurchaseState(CreatureObject* player,
		const String& currency, int expectedBalance, int replacementBalance,
		const String& expectedLedger, const String& replacementLedger) {
	const bool factionPoints = currency == "faction_points_imperial" || currency == "faction_points_rebel";
	const bool imperialCurrency = currency == "gcw_currency_imperial" || currency == "faction_points_imperial";
	if (player == nullptr || !player->isPlayerCreature() || !player->isPersistent() ||
			(!factionPoints && currency != "gcw_currency_imperial" && currency != "gcw_currency_rebel") ||
			expectedBalance < 0 || expectedBalance > 2000000000 || replacementBalance < 0 ||
			replacementBalance > expectedBalance || expectedLedger.length() > 16384 ||
			replacementLedger.isEmpty() || replacementLedger.length() > 16384 ||
			expectedLedger == replacementLedger)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline() ||
			player->isDead() || player->isIncapacitated() || player->isInCombat())
		return false;
	Locker ghostLocker(ghost, player);
	if (replacementBalance != expectedBalance &&
			((imperialCurrency && !player->isImperial()) ||
			 (!imperialCurrency && !player->isRebel()) || (factionPoints && replacementBalance < 200)))
		return false;
	const String dataNamespace = "VluGcwPurchase";
	const String dataKey = "ledger";
	const int balance = factionPoints ? (imperialCurrency ? ghost->getFactionStandingList()->getImperialPoints() :
		ghost->getFactionStandingList()->getRebelPoints()) : ghost->getExperience(currency);
	const String faction = imperialCurrency ? "imperial" : "rebel";
	const auto previous = factionPoints ? FactionPointBalance::snapshot(ghost, faction) : FactionPointBalance::Snapshot{};
	if (balance != expectedBalance ||
			ghost->getScreenPlayData(dataNamespace, dataKey) != expectedLedger)
		return false;
	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr)
		return false;
	CurrentTransaction* local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0)
		return false; // Never commit another caller's buffered work.
	ObjectDatabase* table = getTable(ghost->getObjectID());
	if (table == nullptr || !table->isObjectDatabase())
		return false;
	const bool hadBalance = factionPoints || ghost->getExperienceList()->contains(currency);
	const bool wasUpdated = ghost->_isUpdated();
	auto restoreMemory = [&]() {
		if (factionPoints)
			FactionPointBalance::restore(ghost, faction, previous);
		else if (hadBalance)
			ghost->setVluGcwPurchaseBalance(currency, expectedBalance);
		else
			ghost->removeExperience(currency, false);
		if (expectedLedger.isEmpty())
			ghost->deleteScreenPlayData(dataNamespace, dataKey);
		else
			ghost->setScreenPlayData(dataNamespace, dataKey, expectedLedger);
		ghost->_setUpdated(wasUpdated);
	};
	ObjectOutputStream data(4096, 4096);
	try {
		if (factionPoints)
			FactionPointBalance::add(ghost, faction, replacementBalance - expectedBalance);
		else if (!ghost->setVluGcwPurchaseBalance(currency, replacementBalance))
			return false;
		ghost->setScreenPlayData(dataNamespace, dataKey, replacementLedger);
		ghost->writeObject(&data);
	} catch (...) {
		restoreMemory();
		return false;
	}
	auto transaction = databaseManager->startTransaction();
	if (transaction == nullptr) {
		restoreMemory();
		return false;
	}
	const int written = table->tryPutData(ghost->getObjectID(), &data, transaction);
	if (written != 0) {
		const int aborted = transaction->abort();
		restoreMemory();
		if (written == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu GCW purchase write failure");
		return false;
	}
	// commitTransaction consumes the handle on success AND failure.
	const int committed = databaseManager->commitTransaction(transaction);
	if (committed != 0) {
		restoreMemory();
		if (committed == DB_RUNRECOVERY)
			fatal("Berkeley DB recovery required after Vlu GCW purchase commit failure");
		return false;
	}
	ObjectInputStream observed;
	if (table->getData(ghost->getObjectID(), &observed) != 0 || observed.size() != data.size() ||
			memcmp(observed.getBuffer(), data.getBuffer(), data.size()) != 0)
		fatal("Committed Vlu GCW purchase failed exact durable readback");
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&data));
	ghost->_setUpdated(false);
	managerLocker.release();
	if (!factionPoints) ghost->notifyExperience(currency); // Never award XP for standing purchases.
	return true;
}

bool ObjectManager::commitEarnedFrsGcwJournal(const String& expected,
		const String& replacement, PlayerObject* ghost) {
	if (replacement.isEmpty() || replacement.length() > 1024 * 1024)
		return false;

	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr)
		return false;
	CurrentTransaction* local = databaseManager->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 ||
			local->getUpdateVector()->size() != 0)
		return false;

	const uint16 tableID = databaseManager->getDatabaseID(EARNED_FRS_GCW_DATABASE);
	ObjectDatabase* journalTable = dynamic_cast<ObjectDatabase*>(
			databaseManager->getDatabase(tableID));
	const uint64 journalKey = (uint64(tableID) << 48) | 1;
	String current;
	if (journalTable == nullptr || !journalTable->isObjectDatabase() ||
			!readGcwJournalRecord(journalTable, journalKey, current) ||
			current != expected)
		return false;

	ObjectDatabase* ghostTable = nullptr;
	ObjectOutputStream ghostData(4096, 4096);
	if (ghost != nullptr) {
		ghostTable = getTable(ghost->getObjectID());
		if (ghost->getObjectID() == 0 || !ghost->isPersistent() ||
				ghostTable == nullptr || !ghostTable->isObjectDatabase())
			return false;
		try {
			ghost->writeObject(&ghostData);
		} catch (...) {
			return false;
		}
	}

	ObjectOutputStream journalData(4096, 4096);
	String writableReplacement = replacement;
	TypeInfo<String>::toBinaryStream(&writableReplacement, &journalData);
	engine::db::berkeley::Transaction* transaction = databaseManager->startTransaction();
	if (transaction == nullptr)
		return false;
	const int journalPut = journalTable->tryPutData(journalKey, &journalData, transaction);
	const int ghostPut = journalPut == 0 && ghost != nullptr ?
			ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction) : journalPut;
	if (journalPut != 0 || (ghost != nullptr && ghostPut != 0)) {
		const int abortResult = transaction->abort();
		if (journalPut == DB_RUNRECOVERY || ghostPut == DB_RUNRECOVERY ||
				abortResult == DB_RUNRECOVERY)
			fatal("Berkeley DB requires recovery after earned-FRS GCW journal put failure");
		return false;
	}
	const int commitResult = databaseManager->commitTransaction(transaction);
	if (commitResult != 0) {
		if (commitResult == DB_RUNRECOVERY)
			fatal("Berkeley DB requires recovery after earned-FRS GCW journal commit failure");
		return false;
	}

	String observed;
	if (!readGcwJournalRecord(journalTable, journalKey, observed) || observed != replacement) {
		if (ghost != nullptr)
			fatal("Committed earned-FRS GCW player transaction failed exact readback");
		return false;
	}
	if (ghost != nullptr) {
		ObjectInputStream observedGhost;
		if (ghostTable->getData(ghost->getObjectID(), &observedGhost) != 0 ||
				observedGhost.size() != ghostData.size() ||
				memcmp(observedGhost.getBuffer(), ghostData.getBuffer(), ghostData.size()) != 0)
			fatal("Committed earned-FRS GCW PlayerObject failed exact readback");
		ghost->setLastCRCSave(BaseProtocol::generateCRC(&ghostData));
		ghost->_setUpdated(false);
	}
	return true;
}

EarnedFrsRobeDeliveryResult ObjectManager::deliverPendingEarnedFrsRobe(
		CreatureObject* player) {
	EarnedFrsRobeDeliveryResult result;
	if (player == nullptr || !player->isPlayerCreature() || player->getObjectID() == 0) {
		result.code = EarnedFrsRobeDeliveryCode::INVALID_PLAYER;
		return result;
	}

	Locker playerLocker(player);
	const bool playerWasUpdated = player->_isUpdated();
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->getFrsData() == nullptr || ghost->getObjectID() == 0) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::INVALID_PLAYER;
		return result;
	}
	Locker ghostLocker(ghost, player);

	if (!EarnedFrsState::isEnabled() &&
			ghost->getScreenPlayData(EarnedFrsState::dataNamespace(), "snapshot").isEmpty()) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::DISABLED;
		return result;
	}

	const int authoritativeRank = EarnedFrsState::authoritativeRank(player);
	const int council = ghost->getFrsData()->getCouncilType();
	if (authoritativeRank < 0 || (council != 1 && council != 2) ||
			ghost->getFrsData()->getRank() != authoritativeRank) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::CORRUPT_STATE;
		return result;
	}

	const String encoded = ghost->getScreenPlayData(
			EarnedFrsState::dataNamespace(), EarnedFrsState::robeEntitlementsKey());
	if (encoded.isEmpty()) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::NO_PENDING_ENTITLEMENT;
		return result;
	}

	std::vector<EarnedFrsState::RobeEntitlement> entitlements;
	if (!EarnedFrsState::decodeRobeEntitlements(encoded.toCharArray(), entitlements)) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::CORRUPT_STATE;
		return result;
	}

	EarnedFrsState::RobeEntitlement pending;
	bool hasPending = false;
	bool hasEligiblePending = false;
	for (const auto& entitlement : entitlements) {
		// Validate the whole bounded journal before selecting an entry. A bad
		// later record must not be hidden by a valid first entitlement.
		if (entitlement.playerID != player->getObjectID() ||
				entitlement.council != council ||
				EarnedFrsState::canonicalRobeTemplate(
						entitlement.council, entitlement.rewardRank) == nullptr) {
			player->_setUpdated(playerWasUpdated);
			result.code = EarnedFrsRobeDeliveryCode::CORRUPT_STATE;
			return result;
		}
		if (entitlement.state != EarnedFrsState::RobeEntitlementState::ENTITLED)
			continue;
		hasPending = true;
		if (!hasEligiblePending && entitlement.rewardRank <= authoritativeRank) {
			pending = entitlement;
			hasEligiblePending = true;
		}
	}

	if (!hasPending) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::NO_PENDING_ENTITLEMENT;
		return result;
	}
	if (!hasEligiblePending) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::NOT_YET_ELIGIBLE;
		return result;
	}

	result.rewardNonce = pending.rewardNonce;
	result.rewardRank = pending.rewardRank;

	ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");
	if (inventory == nullptr || inventory->getObjectID() == 0 ||
			!inventory->isPersistent() || inventory->getParent().get() != player) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::INVENTORY_UNAVAILABLE;
		return result;
	}
	Locker inventoryLocker(inventory, player);

	if (!inventory->checkContainerPermission(player, ContainerPermissions::MOVEIN)) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::INVENTORY_UNAVAILABLE;
		return result;
	}

	VectorMap<uint64, ManagedReference<SceneObject*> >* inventoryObjects =
			inventory->getContainerObjects();
	if (inventoryObjects->size() >= inventory->getContainerVolumeLimit()) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::INVENTORY_FULL;
		return result;
	}
	for (int index = 0; index < inventoryObjects->size(); ++index) {
		SceneObject* existing = inventoryObjects->get(index);
		if (existing == nullptr || !existing->isRobeObject())
			continue;
		Locker existingLocker(existing, inventory);
		RobeObject* existingRobe = cast<RobeObject*>(existing);
		if (existingRobe->getFrsDeliveryPlayerID() == pending.playerID &&
				existingRobe->getFrsDeliveryNonce() == pending.rewardNonce) {
			player->_setUpdated(playerWasUpdated);
			result.code = EarnedFrsRobeDeliveryCode::CORRUPT_STATE;
			return result;
		}
	}

	Locker managerLocker(this);
	if (objectUpdateInProgress || databaseManager == nullptr ||
			DatabaseManager::MAX_CACHE_SIZE < 16) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::BUSY;
		return result;
	}

	CurrentTransaction* localTransaction = databaseManager->getCurrentTransaction();
	if (localTransaction == nullptr || localTransaction->getCurrentSize() != 0 ||
			localTransaction->getUpdateVector()->size() != 0) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::BUSY;
		return result;
	}

	const uint64 robeID = getNextObjectID("sceneobjects");
	const uint64 reservedLowerID = robeID & 0x0000FFFFFFFFFFFFULL;
	if (robeID == 0 || reservedLowerID == 0) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::RESERVATION_FAILED;
		return result;
	}

	databaseManager->updateLastUsedObjectID(reservedLowerID);
	if (localTransaction->getCurrentSize() != 16 ||
			localTransaction->getUpdateVector()->size() != 1) {
		databaseManager->abortLocalTransaction();
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::RESERVATION_FAILED;
		return result;
	}
	databaseManager->commitLocalTransaction();
	if (localTransaction->getCurrentSize() != 0 ||
			localTransaction->getUpdateVector()->size() != 0 ||
			databaseManager->getLastUsedObjectID() < reservedLowerID) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::RESERVATION_FAILED;
		return result;
	}

	const String templatePath(pending.objectTemplate.c_str());
	const uint32 templateCRC = templatePath.hashCode();
	SharedObjectTemplate* templateData = templateManager == nullptr ? nullptr :
			templateManager->getTemplate(templateCRC);
	if (templateData == nullptr || templateData->getFullTemplateString() != templatePath ||
			templateData->getChildObjectsSize() != 0) {
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::CREATION_FAILED;
		return result;
	}

	ManagedReference<SceneObject*> sceneRobe = createObject(
			templateCRC, 1, "sceneobjects", robeID, true);
	if (sceneRobe == nullptr || sceneRobe->getObjectID() != robeID ||
			!sceneRobe->isRobeObject() || !sceneRobe->isPersistent()) {
		if (sceneRobe != nullptr) {
			sceneRobe->setPersistent(0);
			sceneRobe->_setUpdated(false);
			sceneRobe->undeploy();
		}
		player->_setUpdated(playerWasUpdated);
		result.code = EarnedFrsRobeDeliveryCode::CREATION_FAILED;
		return result;
	}

	RobeObject* robe = cast<RobeObject*>(sceneRobe.get());
	Locker robeLocker(robe, inventory);
	const bool inventoryWasUpdated = inventory->_isUpdated();
	const bool ghostWasUpdated = ghost->_isUpdated();
	bool linked = false;
	EarnedFrsState::RobeEntitlement delivered;

	auto rollbackMemory = [&]() {
		if (linked) {
			Locker containerLocker(inventory->getContainerLock());
			VectorMap<uint64, ManagedReference<SceneObject*> >* objects =
					inventory->getContainerObjects();
			if (objects->get(robeID) == robe)
				objects->drop(robeID);
			robe->setParent(nullptr);
			robe->setContainmentType(4);
		}
		if (delivered.state == EarnedFrsState::RobeEntitlementState::DELIVERED &&
				delivered.itemID != 0)
			EarnedFrsState::rollbackRobeEntitlementLocked(ghost, delivered);
		inventory->_setUpdated(inventoryWasUpdated);
		ghost->_setUpdated(ghostWasUpdated);
		player->_setUpdated(playerWasUpdated);
		robe->setPersistent(0);
		robe->_setUpdated(false);
		robe->undeploy();
	};

	String errorDescription;
	if (inventory->canAddObject(robe, -1, errorDescription) != 0 ||
			!inventory->transferObject(robe, -1, false, false, false)) {
		rollbackMemory();
		result.code = EarnedFrsRobeDeliveryCode::INVENTORY_FULL;
		return result;
	}
	linked = true;
	robe->setFrsDeliveryPlayerID(pending.playerID);
	robe->setFrsDeliveryNonce(pending.rewardNonce);
	if (!EarnedFrsState::markRobeEntitlementDeliveredLocked(
			ghost, pending, robeID, inventory->getObjectID(), delivered)) {
		rollbackMemory();
		result.code = EarnedFrsRobeDeliveryCode::CORRUPT_STATE;
		return result;
	}

	ObjectDatabase* robeTable = getTable(robeID);
	ObjectDatabase* inventoryTable = getTable(inventory->getObjectID());
	ObjectDatabase* ghostTable = getTable(ghost->getObjectID());
	if (robeTable == nullptr || inventoryTable == nullptr || ghostTable == nullptr ||
			!robeTable->isObjectDatabase() || !inventoryTable->isObjectDatabase() ||
			!ghostTable->isObjectDatabase() || robeTable != inventoryTable ||
			robeTable != ghostTable || localTransaction->getCurrentSize() != 0 ||
			localTransaction->getUpdateVector()->size() != 0) {
		rollbackMemory();
		result.code = EarnedFrsRobeDeliveryCode::PERSISTENCE_FAILED;
		return result;
	}

	ObjectOutputStream robeData(4096, 4096);
	ObjectOutputStream inventoryData(4096, 4096);
	ObjectOutputStream ghostData(4096, 4096);
	try {
		robe->writeObject(&robeData);
		inventory->writeObject(&inventoryData);
		ghost->writeObject(&ghostData);
	} catch (...) {
		rollbackMemory();
		result.code = EarnedFrsRobeDeliveryCode::PERSISTENCE_FAILED;
		return result;
	}

	engine::db::berkeley::Transaction* transaction = databaseManager->startTransaction();
	if (transaction == nullptr) {
		rollbackMemory();
		result.code = EarnedFrsRobeDeliveryCode::PERSISTENCE_FAILED;
		return result;
	}

	const int robePut = robeTable->tryPutData(robeID, &robeData, transaction);
	const int inventoryPut = robePut == 0 ? inventoryTable->tryPutData(
			inventory->getObjectID(), &inventoryData, transaction) : robePut;
	const int ghostPut = robePut == 0 && inventoryPut == 0 ? ghostTable->tryPutData(
			ghost->getObjectID(), &ghostData, transaction) : inventoryPut;
	if (robePut != 0 || inventoryPut != 0 || ghostPut != 0) {
		const int abortResult = transaction->abort();
		rollbackMemory();
		if (robePut == DB_RUNRECOVERY || inventoryPut == DB_RUNRECOVERY ||
				ghostPut == DB_RUNRECOVERY || abortResult == DB_RUNRECOVERY)
			fatal("Berkeley DB requires recovery after earned-FRS robe delivery put failure");
		result.code = EarnedFrsRobeDeliveryCode::PERSISTENCE_FAILED;
		return result;
	}

	// commitTransaction/DB_TXN::commit consumes the transaction handle on every
	// return. Berkeley DB 5.3 defines nonzero commit as an aborted transaction;
	// never attempt a second abort through the deleted wrapper.
	const int commitResult = databaseManager->commitTransaction(transaction);
	if (commitResult != 0) {
		rollbackMemory();
		if (commitResult == DB_RUNRECOVERY)
			fatal("Berkeley DB requires recovery after earned-FRS robe delivery commit failure");
		result.code = EarnedFrsRobeDeliveryCode::PERSISTENCE_FAILED;
		return result;
	}

	robe->setLastCRCSave(BaseProtocol::generateCRC(&robeData));
	inventory->setLastCRCSave(BaseProtocol::generateCRC(&inventoryData));
	ghost->setLastCRCSave(BaseProtocol::generateCRC(&ghostData));
	robe->_setUpdated(false);
	inventory->_setUpdated(false);
	ghost->_setUpdated(false);
	player->_setUpdated(playerWasUpdated);

	result.code = EarnedFrsRobeDeliveryCode::DELIVERED;
	result.itemID = robeID;
	managerLocker.release();
	robe->sendTo(player, true, false);
	return result;
}

ObjectDatabase* ObjectManager::loadTable(const String& database, uint64 objectID) {
	ObjectDatabase* table = nullptr;

	if (database.length() > 0) {
		if (objectID != 0) {
			uint16 tableID = (uint16) (objectID >> 48);

			table = databaseManager->loadObjectDatabase(database, true, tableID);
		} else {
			table = databaseManager->loadObjectDatabase(database, true);
		}
	}

	return table;
}

int ObjectManager::destroyObjectFromDatabase(uint64 objectID) {
	Locker _locker(this);

	Reference<DistributedObject*> obj = getObject(objectID);

	if (obj == nullptr)
		obj = loadPersistentObject(objectID);

	if (obj != nullptr) {
		//setLogging(true);
		//info("Marking " + String::valueOf(objectID) + " for deletion deletion", true);
	//	setLogging(false);
		obj->_setMarkedForDeletion(true);

	}

	return 1;
}

void ObjectManager::printInfo() {
	info(true) << "total objects in map " << localObjectDirectory.getSize();
}

String ObjectManager::getInfo() {
	StringBuffer msg;
	msg << "total objects in map " << localObjectDirectory.getSize();
	return msg.toString();
}

void ObjectManager::onUpdateModifiedObjectsToDatabase() {
	galaxyId = -1;

	if (server != nullptr && server->getZoneServer() != nullptr) {
		galaxyId = server->getZoneServer()->getGalaxyID();

		//characters_dirty chars
		try {
			const static auto query = "SELECT * FROM characters_dirty WHERE galaxy_id = " + String::valueOf(galaxyId);

			charactersSaved = ServerDatabase::instance()->executeQuery(query);
		} catch (const Exception& e) {
			error(e.getMessage());
		}
	}
}

void ObjectManager::onCommitData() {
	if (charactersSaved != nullptr) {
		try {
			StringBuffer query;
			query << "REPLACE INTO characters (character_oid, account_id, galaxy_id, firstname, surname, race, gender, template) VALUES";

			StringBuffer deleteQuery;
			deleteQuery << "DELETE FROM characters_dirty WHERE ";

			bool first = true;

			int count = 0;

			while (charactersSaved->next()) {
				if (!first) {
					query << ",";
					deleteQuery << " OR ";
				}

				query << "(" << charactersSaved->getUnsignedLong(0) << ", " << charactersSaved->getInt(1) << ", "
						<< charactersSaved->getInt(2) << ", " << "\'" << String(charactersSaved->getString(3)).escapeString() << "\', "
						<< "\'" << String(charactersSaved->getString(4)).escapeString() << "\', " << charactersSaved->getInt(5) << ", "
						<< charactersSaved->getInt(6) << ", \'" << String(charactersSaved->getString(7)).escapeString() << "')";

				deleteQuery << "character_oid = " << charactersSaved->getUnsignedLong(0) << " AND galaxy_id = " << galaxyId;

				first = false;
				++count;
			}

			if (count > 0) {
				ServerDatabase::instance()->executeStatement(query.toString());
				ServerDatabase::instance()->executeStatement(deleteQuery.toString());
			}
		} catch (Exception& e) {
			System::out << e.getMessage();
		}
	}

	//Spawn the delete characters task.
	if (deleteCharactersTask != nullptr && !deleteCharactersTask->isScheduled()) {
		deleteCharactersTask->updateDeletedCharacters();
		int mins = ConfigManager::instance()->getPurgeDeletedCharacters();
		deleteCharactersTask->schedule(mins * 60 * 1000);
	}
}

void ObjectManager::cancelDeleteCharactersTask() {
	if (deleteCharactersTask->isScheduled()) {
		deleteCharactersTask->cancel();
	}

	deleteCharactersTask = nullptr;
}

void ObjectManager::stopUpdateModifiedObjectsThreads() {
	for (int i = updateModifiedObjectsThreads.size() - 1; i >= 0; --i) {
		engine::ORB::UpdateModifiedObjectsThread* thread = updateModifiedObjectsThreads.get(i);
		thread->stopWork();
		delete thread;
	}
}

void ObjectManager::shutdown() {
	stopUpdateModifiedObjectsThreads();
	CommitMasterTransactionThread::instance()->shutdown();
	databaseManager->closeDatabases();
	databaseManager->finalizeInstance();
	databaseManager = nullptr;
	server = nullptr;
	charactersSaved = nullptr;
	templateManager = nullptr;
}
