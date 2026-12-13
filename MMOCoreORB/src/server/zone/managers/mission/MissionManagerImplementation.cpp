/*
 * MissionManagerImplementation.cpp
 *
 *  Created on: 21/06/2010
 *      Author: victor
 */

#include "server/zone/managers/mission/MissionManager.h"
#include "server/zone/managers/mission/VluAlbatrossMission.h"
#include "VluSmugglerBounty.h"
#include "server/zone/objects/tangible/terminal/mission/MissionTerminal.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/SurveyMissionObjective.h"
#include "server/zone/objects/mission/DestroyMissionObjective.h"
#include "server/zone/objects/mission/ForceAscendantMissionTiers.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/objects/mission/DeliverMissionObjective.h"
#include "server/zone/objects/mission/CraftingMissionObjective.h"
#include "server/zone/objects/mission/EntertainerMissionObjective.h"
#include "server/zone/objects/mission/HuntingMissionObjective.h"
#include "server/zone/objects/mission/ReconMissionObjective.h"
#include "server/zone/objects/mission/BountyMissionObjective.h"
#include "server/zone/objects/area/SpawnArea.h"
#include "server/zone/managers/resource/ResourceManager.h"
#include "templates/manager/TemplateManager.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/managers/planet/MissionTargetMap.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/name/NameManager.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/creature/CreatureTemplateManager.h"
#include "templates/mobile/LairTemplate.h"
#include "server/zone/objects/tangible/tool/SurveyTool.h"
#include "server/zone/Zone.h"
#include "server/zone/managers/stringid/StringIdManager.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/managers/visibility/VisibilityManager.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/player/sui/callbacks/MissionTargetSuiCallback.h"
#include <map>
#include <vector>

namespace {
	struct MissionOfferContext {
		ForceAscendantMissionPlacement::OfferSearch search;
		float heading = System::random(359) * (M_PI / 180.f);
		bool blocked = false;
	};
	thread_local MissionOfferContext* missionOfferContext = nullptr;
	struct MissionOfferScope {
		MissionOfferContext context;
		MissionOfferContext* previous;
		MissionOfferScope() : previous(missionOfferContext) { missionOfferContext = &context; }
		~MissionOfferScope() { missionOfferContext = previous; }
	};
	const String MISSION_TARGET_SCREENPLAY = "mission_target_choice";
	const String MISSION_TARGET_LEGACY_VARIABLE = "targetTemplate";

	String getMissionTargetVariable(const uint32 faction) {
		if (faction == Factions::FACTIONIMPERIAL)
			return "targetTemplateImperial";
		if (faction == Factions::FACTIONREBEL)
			return "targetTemplateRebel";
		return "targetTemplateGeneral";
	}

	void addUniqueMissionTarget(Vector<Reference<LairSpawn*> >& targets, LairSpawn* target) {
		if (target == nullptr)
			return;

		for (int i = 0; i < targets.size(); ++i) {
			if (targets.get(i)->getLairTemplateName() == target->getLairTemplateName())
				return;
		}

		targets.add(target);
	}

	void addMissionGroupTargets(Vector<Reference<LairSpawn*> >& targets, SpawnGroup* group) {
		if (group == nullptr)
			return;

		const Vector<Reference<LairSpawn*> >& spawnList = group->getSpawnList();
		for (int i = 0; i < spawnList.size(); ++i)
			addUniqueMissionTarget(targets, spawnList.get(i));
	}

	void addNamedMissionTarget(Vector<Reference<LairSpawn*> >& targets, const String& groupName, const String& templateName) {
		SpawnGroup* group = CreatureTemplateManager::instance()->getDestroyMissionGroup(groupName.hashCode());
		if (group == nullptr)
			return;

		const Vector<Reference<LairSpawn*> >& spawnList = group->getSpawnList();
		for (int i = 0; i < spawnList.size(); ++i) {
			LairSpawn* spawn = spawnList.get(i);
			if (spawn != nullptr && spawn->getLairTemplateName() == templateName) {
				addUniqueMissionTarget(targets, spawn);
				return;
			}
		}
	}

	String getDestroyMissionGroupName(CreatureObject* player, const uint32 faction) {
		Zone* zone = player == nullptr ? nullptr : player->getZone();
		if (zone == nullptr)
			return "";

		if (faction == Factions::FACTIONNEUTRAL)
			return zone->getZoneName() + "_destroy_missions";

		bool neutralMission = player->getFaction() == 0 || player->getFaction() != faction ||
				(player->getFactionStatus() != FactionStatus::OVERT && player->getFactionStatus() != FactionStatus::COVERT);

		if (neutralMission)
			return "factional_neutral_destroy_missions";
		if (faction == Factions::FACTIONIMPERIAL)
			return "factional_imperial_destroy_missions";

		return "factional_rebel_destroy_missions";
	}

	Vector<Reference<LairSpawn*> > getAvailableDestroyMissionTargets(CreatureObject* player, const uint32 faction) {
		Vector<Reference<LairSpawn*> > targets;
		Zone* zone = player == nullptr ? nullptr : player->getZone();
		if (zone == nullptr)
			return targets;

		String groupName = getDestroyMissionGroupName(player, faction);
		addMissionGroupTargets(targets, CreatureTemplateManager::instance()->getDestroyMissionGroup(groupName.hashCode()));

		// Preserve Genesis featured contracts as legitimate candidates while keeping
		// the menu and generator backed by the same resolved target collection.
		if (faction == Factions::FACTIONNEUTRAL) {
			addNamedMissionTarget(targets, groupName, "global_black_sun_high_value_neutral_none");
			addNamedMissionTarget(targets, groupName, "global_death_watch_high_value_neutral_none");
			if (zone->getZoneName() == "tatooine")
				addNamedMissionTarget(targets, groupName, "global_krayt_dragon_high_value_neutral_large");

			addNamedMissionTarget(targets, "yavin4_destroy_missions", "global_hutt_expeditionary_force_high_value_neutral_none");
			addNamedMissionTarget(targets, "yavin4_destroy_missions", "global_hutt_expeditionary_force_high_value_neutral_none_low");
			addNamedMissionTarget(targets, "yavin4_destroy_missions", "global_hutt_expeditionary_force_high_value_neutral_none_medium");
			addNamedMissionTarget(targets, "yavin4_destroy_missions", "global_hutt_expeditionary_force_high_value_neutral_none_hard");
			if (zone->getZoneName() == "yavin4") {
				addNamedMissionTarget(targets, "yavin4_destroy_missions", "yavin4_grueling_acklay_neutral_large");
				addNamedMissionTarget(targets, "yavin4_destroy_missions", "yavin4_geonosian_warrior_strike_team_neutral_none");
			}
		}

		return targets;
	}

	uint32 getTerminalMissionFaction(MissionTerminal* terminal) {
		if (terminal != nullptr && terminal->isImperialTerminal())
			return Factions::FACTIONIMPERIAL;
		if (terminal != nullptr && terminal->isRebelTerminal())
			return Factions::FACTIONREBEL;
		return Factions::FACTIONNEUTRAL;
	}

	String getMissionTargetDisplayName(const String& lairTemplate, LairTemplate* lair) {
		if (VluAlbatrossMission::matches(lairTemplate.toCharArray())) return VluAlbatrossMission::LABEL;
		if (auto entry=VluJediMasterAssault::find(lairTemplate.toCharArray())) return entry->label;
		if (auto entry = ForceAscendantFactionScenario::find(lairTemplate)) return entry->label;
		if (auto entry = ForceAscendantRegularScenario::find(lairTemplate)) return entry->label;
		if (auto tier = ForceAscendantMissionTiers::find(lairTemplate)) return tier->label;
		if (lairTemplate == "force_ascendant_xwing_contraband_imperial") return "Rebel Contraband X-wing";
		if (lairTemplate == "force_ascendant_lambda_capture_rebel") return "Imperial Lambda Shuttle";
		if (lairTemplate == "force_ascendant_valarian_guildhall_neutral") return "Valarian Swooper Guild Hall";
		if (lairTemplate == "force_ascendant_crime_cantina_neutral") return "Crime Boss Cantina";
		if (lairTemplate == "force_ascendant_research_recovery_neutral") return "Research Bunker";
		if (lairTemplate == "global_dark_jedi_master_neutral_none") return "Dark Jedi Master";
		if (lairTemplate == "global_light_jedi_master_neutral_none") return "Light Jedi Master";
		if (lairTemplate == "global_dark_jedi_knight_neutral_none") return "Dark Jedi Knight";
		if (lairTemplate == "global_light_jedi_knight_neutral_none") return "Light Jedi Knight";
		if (lairTemplate == "global_black_sun_high_value_neutral_none") return "Black Sun Supply Bunker";
		if (lairTemplate == "global_death_watch_high_value_neutral_none") return "Death Watch Operations Bunker";
		if (lairTemplate == "global_krayt_dragon_high_value_neutral_large") return "Krayt Dragon Hunting Pack";
		if (lairTemplate == "vlu_krayt_adolescent_hunt_neutral_large") return "Adolescent Krayt Dragon Hunt";
		if (lairTemplate == "vlu_krayt_ancient_hunt_neutral_large") return "Ancient Krayt Dragon Hunt";
		if (lairTemplate == "global_hutt_expeditionary_force_high_value_neutral_none") return "Hutt Expeditionary Barge";
		if (lairTemplate == "force_ascendant_jawa_sandcrawler_neutral_destroy") return "Jawa Smuggler Sandcrawler";
		if (lairTemplate == "force_ascendant_jawa_warband_sandcrawler_neutral_destroy") return "Jawa Warband Sandcrawler";
		if (lairTemplate == "yavin4_grueling_acklay_neutral_large") return "Primeval Acklay";
		if (lairTemplate == "yavin4_geonosian_warrior_strike_team_neutral_none") return "Geonosian Warrior Strike Team";

		if (lair != nullptr) {
			String localized = StringIdManager::instance()->getStringId(("@lair_n:" + lair->getName()).hashCode()).toString();
			if (!localized.isEmpty())
				return localized;
		}

		String readableName = lairTemplate;
		return readableName.replaceAll("_", " ");
	}

	int getFactionJediMissionBaseReward(const String& contractName) {
		if (VluJediMasterAssault::find(contractName.toCharArray())) return VluJediMasterAssault::CREDIT_REWARD;
		String lairTemplate = ForceAscendantFactionScenario::original(contractName);
		if (lairTemplate == "global_dark_jedi_master_neutral_none" ||
				lairTemplate == "global_light_jedi_master_neutral_none")
			return 500000;

		if (lairTemplate == "global_dark_jedi_knight_neutral_none" ||
				lairTemplate == "global_light_jedi_knight_neutral_none")
			return 300000;

		return 0;
	}

	String getSelectedMissionTarget(CreatureObject* player, const uint32 faction) {
		PlayerObject* ghost = player == nullptr ? nullptr : player->getPlayerObject();
		if (ghost == nullptr)
			return "";

		String selected = ghost->getScreenPlayData(MISSION_TARGET_SCREENPLAY, getMissionTargetVariable(faction));
		if (faction != Factions::FACTIONNEUTRAL) return ForceAscendantFactionScenario::replacement(selected);
		if (const auto* replacement=ForceAscendantRegularScenario::replacement(selected)) return replacement->contract;
		return selected;
	}

	LairSpawn* findAvailableMissionTarget(CreatureObject* player, const uint32 faction, const String& templateName) {
		if (templateName.isEmpty())
			return nullptr;

		Vector<Reference<LairSpawn*> > targets = getAvailableDestroyMissionTargets(player, faction);
		for (int i = 0; i < targets.size(); ++i) {
			LairSpawn* target = targets.get(i);
			if (target != nullptr && target->getLairTemplateName() == templateName)
				return target;
		}

		return nullptr;
	}

	void getMissionTargetLevelRange(LairSpawn* spawn, LairTemplate* lair, int& minimumLevel, int& maximumLevel) {
		minimumLevel = 0;
		maximumLevel = 0;

		if (lair != nullptr) {
			const VectorMap<String, int>* mobiles = lair->getMobiles();
			for (int i = 0; i < mobiles->size(); ++i) {
				CreatureTemplate* mobile = CreatureTemplateManager::instance()->getTemplate(mobiles->elementAt(i).getKey());
				if (mobile == nullptr)
					continue;
				int level = mobile->getLevel();
				if (minimumLevel == 0 || level < minimumLevel) minimumLevel = level;
				if (level > maximumLevel) maximumLevel = level;
			}

			const VectorMap<String, int>* bosses = lair->getBossMobiles();
			for (int i = 0; i < bosses->size(); ++i) {
				CreatureTemplate* mobile = CreatureTemplateManager::instance()->getTemplate(bosses->elementAt(i).getKey());
				if (mobile == nullptr)
					continue;
				int level = mobile->getLevel();
				if (minimumLevel == 0 || level < minimumLevel) minimumLevel = level;
				if (level > maximumLevel) maximumLevel = level;
			}
		}

		if (minimumLevel == 0 && spawn != nullptr) {
			minimumLevel = spawn->getMinDifficulty();
			maximumLevel = spawn->getMaxDifficulty();
		}
	}

	String getMissionTargetLevelLabel(LairSpawn* spawn, LairTemplate* lair) {
		int minimumLevel = 0;
		int maximumLevel = 0;
		getMissionTargetLevelRange(spawn, lair, minimumLevel, maximumLevel);

		if (minimumLevel == maximumLevel)
			return "CL " + String::valueOf(minimumLevel);
		return "CL " + String::valueOf(minimumLevel) + "-" + String::valueOf(maximumLevel);
	}
}

void MissionManagerImplementation::loadLuaSettings() {
	try {
		Lua* lua = new Lua();
		lua->init();

		lua->runFile("scripts/managers/mission/mission_manager.lua");

		LuaObject items = lua->getGlobalObject("crafting_mission_items");

		for (int i = 1; i <= items.getTableSize(); i++) {
			craftingMissionItems.add(items.getStringAt(i));
		}

		items.pop();

		LuaObject zones = lua->getGlobalObject("bh_target_zones");

		for (int i = 1; i <= zones.getTableSize(); i++) {
			bhTargetZones.add(zones.getStringAt(i));
		}

		zones.pop();

		LuaObject targetsAtMissionLevel = lua->getGlobalObject("bh_targets_at_mission_level");

		for (unsigned int i = 1; i <= 3; i++) {
			Vector<String> targets;
			LuaObject level = targetsAtMissionLevel.getObjectField("level" + String::valueOf(i));

			for (int j = 1; j <= level.getTableSize(); j++) {
				targets.add(level.getStringAt(j));
			}
			level.pop();

			bhTargetsAtMissionLevel.put(i, targets);
		}

		targetsAtMissionLevel.pop();

		String value = lua->getGlobalString("enable_factional_crafting_missions");

		if (value.toLowerCase() == "true") {
			enableFactionalCraftingMissions = true;
		}

		value = lua->getGlobalString("enable_factional_recon_missions");

		if (value.toLowerCase() == "true") {
			enableFactionalReconMissions = true;
		}

		value = lua->getGlobalString("enable_factional_entertainer_missions");

		if (value.toLowerCase() == "true") {
			enableFactionalEntertainerMissions = true;
		}

		value = lua->getGlobalString("enable_same_account_bounty_missions");

		if (value.toLowerCase() == "true") {
			enableSameAccountBountyMissions = true;
		}

		playerBountyKillBuffer = lua->getGlobalLong("playerBountyKillBuffer");
		playerBountyDebuffLength = lua->getGlobalLong("playerBountyDebuffLength");

		destroyMissionBaseDistance = lua->getGlobalLong("destroyMissionBaseDistance");
		destroyMissionDifficultyDistanceFactor = lua->getGlobalLong("destroyMissionDifficultyDistanceFactor");
		destroyMissionRandomDistance = lua->getGlobalLong("destroyMissionRandomDistance");
		destroyMissionDifficultyRandomDistance = lua->getGlobalLong("destroyMissionDifficultyRandomDistance");
		destroyMissionBaseReward = lua->getGlobalLong("destroyMissionBaseReward");
		destroyMissionDifficultyRewardFactor = lua->getGlobalLong("destroyMissionDifficultyRewardFactor");
		destroyMissionRandomReward = lua->getGlobalLong("destroyMissionRandomReward");
		destroyMissionDifficultyRandomReward = lua->getGlobalLong("destroyMissionDifficultyRandomReward");

		delete lua;
	}
	catch (Exception& e) {
		error(e.getMessage());
	}
}

void MissionManagerImplementation::loadPlayerBounties() {
	info("Loading player bounties from playerbounties.db");

	ObjectDatabaseManager* dbManager = ObjectDatabaseManager::instance();
	ObjectDatabase* playerBountyDatabase = dbManager->loadObjectDatabase("playerbounties", true);

	if (playerBountyDatabase == nullptr) {
		error("Could not load the player bounties database.");
		return;
	}

	int i = 0;

	try {
		ObjectDatabaseIterator iterator(playerBountyDatabase);

		uint64 objectID = 0;

		while (iterator.getNextKey(objectID)) {
			Reference<PlayerBounty*> bounty = Core::getObjectBroker()->lookUp(objectID).castTo<PlayerBounty*>();

			if (bounty != nullptr) {
				++i;

				bounty->setOnline(false);

				playerBountyList.put(bounty->getTargetPlayerID(), bounty);

				if (ConfigManager::instance()->isProgressMonitorActivated())
					printf("\r\tLoading player bounties [%d] / [?]\t", i);
			} else {
				error("Failed to deserialize player bounty with objectID: " + String::valueOf(objectID));
			}
		}
	} catch (DatabaseException& e) {
		error("Database exception in MissionManager::loadPlayerBounties(): " + e.getMessage());
	}

	info(i > 0) << "Loaded " << i << " player bounties.";
}

void MissionManagerImplementation::handleMissionListRequest(MissionTerminal* missionTerminal, CreatureObject* player, int counter) {
	// newbie and statue terminals don't exist, but their templates do
	if (missionTerminal->isStatueTerminal() || missionTerminal->isNewbieTerminal()) {
		player->sendSystemMessage("@skill_teacher:skill_terminal_disabled");
		return;
	}

	if (!player->isInRange(missionTerminal, 6)) {
		StringIdChatParameter stringId("ui", "radial_out_of_range_prose"); // %TT is too far away to '%TO'.
		stringId.setTT(missionTerminal->getObjectID());
		stringId.setTO("ui_radial", "terminal_mission_list"); // List Missions
		player->sendSystemMessage(stringId);
		return;
	}

	if (missionTerminal->isBountyTerminal()) {
		if (!player->hasSkill("combat_bountyhunter_novice")) {
			player->sendSystemMessage("@mission/mission_generic:not_bounty_hunter_terminal");
			return;
		}
	}

	ManagedReference<CityRegion*> terminalCity = missionTerminal->getCityRegion().get();

	if (terminalCity != nullptr) {
		if (terminalCity.get()->isBanned(player->getObjectID())) {
			player->sendSystemMessage("@city/city:banned_services"); // You are banned from using this city's services.
			return;
		}
	}

	ManagedReference<SceneObject*> missionBag = player->getSlottedObject("mission_bag");

	if (missionBag == nullptr)
		return;

	int maximumNumberOfItemsInMissionBag = 48;


	if (enableFactionalCraftingMissions) {
		maximumNumberOfItemsInMissionBag += 6;
	}

	if (enableFactionalReconMissions) {
		maximumNumberOfItemsInMissionBag += 6;
	}

	if (enableFactionalEntertainerMissions) {
		maximumNumberOfItemsInMissionBag += 12; //Both musician and dancer.
	}

	while (missionBag->getContainerObjectsSize() < maximumNumberOfItemsInMissionBag) {
		ManagedReference<SceneObject*> mission = server->createObject(0x18e19914, 1); // empty mission
		missionBag->transferObject(mission, -1, false);
		mission->sendTo(player, true);
		//missionBag->updateToDatabaseWithoutChildren();
	}

	populateMissionList(missionTerminal, player, counter);
}

void MissionManagerImplementation::sendMissionTargetSelection(MissionTerminal* missionTerminal, CreatureObject* player) {
	if (missionTerminal == nullptr || player == nullptr ||
			(!missionTerminal->isGeneralTerminal() && !missionTerminal->isImperialTerminal() && !missionTerminal->isRebelTerminal()))
		return;

	if (!player->isInRange(missionTerminal, 6)) {
		player->sendSystemMessage("You are too far away from the mission terminal.");
		return;
	}

	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return;

	uint32 faction = getTerminalMissionFaction(missionTerminal);
	Vector<Reference<LairSpawn*> > targets = getAvailableDestroyMissionTargets(player, faction);

	// Highest-CL targets appear first. For overlapping ranges, use the lower
	// endpoint as the secondary key so the ordering remains predictable.
	for (int i = 0; i + 1 < targets.size(); ++i) {
		int highestIndex = i;
		int highestMinimum = 0;
		int highestMaximum = 0;
		LairSpawn* highestSpawn = targets.get(i);
		LairTemplate* highestLair = highestSpawn == nullptr ? nullptr :
				CreatureTemplateManager::instance()->getLairTemplate(highestSpawn->getLairTemplateName().hashCode());
		getMissionTargetLevelRange(highestSpawn, highestLair, highestMinimum, highestMaximum);

		for (int j = i + 1; j < targets.size(); ++j) {
			LairSpawn* candidateSpawn = targets.get(j);
			LairTemplate* candidateLair = candidateSpawn == nullptr ? nullptr :
					CreatureTemplateManager::instance()->getLairTemplate(candidateSpawn->getLairTemplateName().hashCode());
			int candidateMinimum = 0;
			int candidateMaximum = 0;
			getMissionTargetLevelRange(candidateSpawn, candidateLair, candidateMinimum, candidateMaximum);

			if (candidateMaximum > highestMaximum ||
					(candidateMaximum == highestMaximum && candidateMinimum > highestMinimum)) {
				highestIndex = j;
				highestMinimum = candidateMinimum;
				highestMaximum = candidateMaximum;
			}
		}

		if (highestIndex != i) {
			Reference<LairSpawn*> original = targets.get(i);
			targets.set(i, targets.get(highestIndex));
			targets.set(highestIndex, original);
		}
	}

	ManagedReference<SuiListBox*> box = new SuiListBox(player, 0);
	box->setPromptTitle("Choose Mission Target");
	box->setPromptText("Select a target for destroy missions from this terminal. The choice remains active until changed. Choose Any Target to restore normal mission selection.");
	box->setCancelButton(true, "Cancel");
	box->setUsingObject(missionTerminal);
	box->setCallback(new MissionTargetSuiCallback(server));
	box->addMenuItem("Any Target", 0);

	for (int i = 0; i < targets.size(); ++i) {
		LairSpawn* spawn = targets.get(i);
		if (spawn == nullptr)
			continue;

		const String& templateName = spawn->getLairTemplateName();
		LairTemplate* lair = CreatureTemplateManager::instance()->getLairTemplate(templateName.hashCode());
		if (lair == nullptr)
			continue;

		String label = getMissionTargetDisplayName(templateName, lair) + " - " + getMissionTargetLevelLabel(spawn, lair);
		box->addMenuItem(label, templateName.hashCode());
	}

	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
}

void MissionManagerImplementation::setMissionTargetSelection(MissionTerminal* missionTerminal, CreatureObject* player, uint32 targetCRC) {
	if (missionTerminal == nullptr || player == nullptr ||
			(!missionTerminal->isGeneralTerminal() && !missionTerminal->isImperialTerminal() && !missionTerminal->isRebelTerminal()))
		return;

	if (!player->isInRange(missionTerminal, 6)) {
		player->sendSystemMessage("You are too far away from the mission terminal.");
		return;
	}

	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return;

	uint32 faction = getTerminalMissionFaction(missionTerminal);
	String targetVariable = getMissionTargetVariable(faction);

	// The removed challenge selector must never continue affecting generation.
	ghost->deleteScreenPlayData("mission_level_choice", "levelChoice");

	if (targetCRC == 0) {
		ghost->deleteScreenPlayData(MISSION_TARGET_SCREENPLAY, targetVariable);
		ghost->deleteScreenPlayData(MISSION_TARGET_SCREENPLAY, MISSION_TARGET_LEGACY_VARIABLE);
		player->sendSystemMessage("Mission target selection reset to Any Target.");
		return;
	}

	Vector<Reference<LairSpawn*> > targets = getAvailableDestroyMissionTargets(player, faction);
	for (int i = 0; i < targets.size(); ++i) {
		LairSpawn* spawn = targets.get(i);
		if (spawn == nullptr || spawn->getLairTemplateName().hashCode() != targetCRC)
			continue;

		const String& templateName = spawn->getLairTemplateName();
		LairTemplate* lair = CreatureTemplateManager::instance()->getLairTemplate(templateName.hashCode());
		if (lair == nullptr)
			return;

		ghost->setScreenPlayData(MISSION_TARGET_SCREENPLAY, targetVariable, templateName);
		ghost->deleteScreenPlayData(MISSION_TARGET_SCREENPLAY, MISSION_TARGET_LEGACY_VARIABLE);
		player->sendSystemMessage("Mission target selected: " + getMissionTargetDisplayName(templateName, lair) + ".");
		return;
	}

	player->sendSystemMessage("That mission target is not available from this terminal on this planet.");
}

void MissionManagerImplementation::handleMissionAccept(MissionTerminal* missionTerminal, MissionObject* mission, CreatureObject* player) {
	ManagedReference<SceneObject*> missionBag = mission->getParent().get();

	if (missionBag == nullptr)
		return;

	ManagedReference<SceneObject*> bagParent = missionBag->getParent().get();

	if (bagParent != player)
		return;

	SceneObject* playerMissionBag = player->getSlottedObject("mission_bag");

	if (playerMissionBag != missionBag)
		return;

	SceneObject* datapad = player->getSlottedObject("datapad");

	if (mission->getParent().get() == datapad)
		return;

	int missionCount = 0;
	bool hasBountyMission = false;

	for (int i = 0; i < datapad->getContainerObjectsSize(); ++i) {
		SceneObject* obj = datapad->getContainerObject(i);

		if (obj->isMissionObject()) {
			++missionCount;
			MissionObject* datapadMission = cast<MissionObject*>(obj);
			if (datapadMission->getTypeCRC() == MissionTypes::BOUNTY) {
				hasBountyMission = true;
			}
		}
	}

	//Limit to six missions (only one of them can be a bounty mission and does take from the six limit)
	if (missionCount >= 6 || (hasBountyMission && mission->getTypeCRC() == MissionTypes::BOUNTY)) {
		StringIdChatParameter stringId("mission/mission_generic", "too_many_missions");
		player->sendSystemMessage(stringId);
		return;
	}

	if (mission->getTypeCRC() == MissionTypes::BOUNTY) {
		Locker listLocker(&playerBountyListMutex);

		uint64 targetID = mission->getTargetObjectId();
		if (targetID != 0) {
			PlayerBounty* bounty = playerBountyList.get(targetID);

			auto bountyTarget = server->getObject(targetID).castTo<CreatureObject*>();
			if (bounty == nullptr || !isBountyValidForPlayer(player, bounty) || !VluSmugglerBounty::valid(mission, bountyTarget)) {
				player->sendSystemMessage("Mission has expired.");
				return;
			} else {
				addBountyHunterToPlayerBounty(targetID, player->getObjectID());
			}
		}
	}

	datapad->transferObject(mission, -1, true);

	createMissionObjectives(mission, missionTerminal, player);

	player->updateToDatabaseAllObjects(false);
}

void MissionManagerImplementation::createDestroyMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<DestroyMissionObjective*> objective = new DestroyMissionObjective(mission);

	Locker locker(objective);

	objective->setLairTemplateToSpawn(mission->getTargetOptionalTemplate());
	objective->setDifficultyLevel(mission->getDifficultyLevel());
	objective->setDifficulty(mission->getDifficulty());

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createDeliverMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<DeliverMissionObjective*> objective = new DeliverMissionObjective(mission);

	Locker locker(objective);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createCraftingMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	//Check if player already got an crafting mission and what item it uses.
	SceneObject* datapad = player->getSlottedObject("datapad");

	if (datapad == nullptr) {
		return;
	}

	if (mission->getFaction() != Factions::FACTIONNEUTRAL && !enableFactionalCraftingMissions) {
		//Faction mission, but faction missions are disabled.
		return;
	}

	int datapadSize = datapad->getContainerObjectsSize();
	String missionItem = "";

	for (int i = 0; i < datapadSize; ++i) {
		if (datapad->getContainerObject(i)->isMissionObject()) {
			Reference<MissionObject*> datapadMission = datapad->getContainerObject(i).castTo<MissionObject*>();

			if (datapadMission != nullptr && datapadMission->getTypeCRC() == MissionTypes::CRAFTING && datapadMission != mission) {
				//Crafting mission found, store the item.
				missionItem = datapadMission->getTemplateString1();
			}
		}
	}

	//Pick a random item for the new mission.
	int itemNumber = System::random(craftingMissionItems.size() - 1);

	//Get next item in line if the player already got a mission with the random generated item.
	if (craftingMissionItems.get(itemNumber) == missionItem) {
		itemNumber = (itemNumber + 1) % craftingMissionItems.size();
	}

	String itemTemplate = craftingMissionItems.get(itemNumber).replaceFirst("draft_schematic/item/", "tangible/mission/");
	mission->setTargetTemplate(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/quest_item/attunement_grid.iff")));
	mission->setTemplateStrings(craftingMissionItems.get(itemNumber), itemTemplate);

	ManagedReference<CraftingMissionObjective*> objective = new CraftingMissionObjective(mission);

	Locker locker(objective);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createSurveyMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<SurveyMissionObjective*> objective = new SurveyMissionObjective(mission);

	Locker locker(objective);

	objective->setEfficiency(mission->getDifficultyLevel());

	String spawnName = mission->getTargetName();

	objective->setSpawnFamily(spawnName);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createEntertainerMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<EntertainerMissionObjective*> objective = new EntertainerMissionObjective(mission);

	Locker locker(objective);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createHuntingMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<HuntingMissionObjective*> objective = new HuntingMissionObjective(mission);

	Locker locker(objective);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createReconMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<ReconMissionObjective*> objective = new ReconMissionObjective(mission);

	Locker locker(objective);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createBountyMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	ManagedReference<BountyMissionObjective*> objective = new BountyMissionObjective(mission);

	Locker locker(objective);

	ObjectManager::instance()->persistObject(objective, 1, "missionobjectives");

	mission->setMissionObjective(objective);
	objective->activate();
}

void MissionManagerImplementation::createMissionObjectives(MissionObject* mission, MissionTerminal* missionTerminal, CreatureObject* player) {
	uint32 missionType = mission->getTypeCRC();

	switch (missionType) {
	case MissionTypes::SURVEY:
		createSurveyMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::DESTROY:
		createDestroyMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::DELIVER:
		createDeliverMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::HUNTING:
		createHuntingMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::RECON:
		createReconMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::BOUNTY:
		createBountyMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::CRAFTING:
		createCraftingMissionObjectives(mission, missionTerminal, player);
		break;
	case MissionTypes::DANCER:
	case MissionTypes::MUSICIAN:
		createEntertainerMissionObjectives(mission, missionTerminal, player);
		break;
	default:
		break;
	}
}

void MissionManagerImplementation::removeMission(MissionObject* mission, CreatureObject* player) {
	ManagedReference<MissionObject*> ref = mission;

	ManagedReference<SceneObject*> missionParent = mission->getParent().get();
	SceneObject* datapad = player->getSlottedObject("datapad");

	if (missionParent != datapad)
		return;

	uint64 targetId = 0;

	if (mission->getTypeCRC() == MissionTypes::BOUNTY) {
		targetId = mission->getTargetObjectId();
		removeBountyHunterFromPlayerBounty(targetId, player->getObjectID());
	}

	Locker mlocker(mission);

	mission->destroyObjectFromWorld(true);
	mission->sendDestroyTo(player);

	mission->destroyObjectFromDatabase(true);
	player->updateToDatabaseAllObjects(false);

	mlocker.release();

	if (targetId != 0) {
		ManagedReference<CreatureObject*> target = server->getObject(targetId).castTo<CreatureObject*>();

		if (target != nullptr)
			target->sendPvpStatusTo(player);
	}

	if (player->isGrouped() && player->getGroup() != nullptr) {
		Reference<GroupObject*> group = player->getGroup();

		Locker locker(group);

		group->scheduleUpdateNearestMissionForGroup(player->getPlanetCRC());
	}
}

void MissionManagerImplementation::handleMissionAbort(MissionObject* mission, CreatureObject* player) {
	if (player->isIncapacitated()) {
		player->sendSystemMessage("You cannot abort a mission while incapacitated.");
		return;
	}

	if (player->isInCombat()) {
		player->sendSystemMessage("You cannot abort a mission while in combat.");
		return;
	}

	ManagedReference<PlayerObject*> ghost = player->getPlayerObject();

	if (mission->getTypeCRC() == MissionTypes::BOUNTY && ghost != nullptr && ghost->hasBhTef()) {
		player->sendSystemMessage("You cannot abort a bounty hunter mission this soon after being in combat with the mission target.");
		return;
	}

	mission->abort();

	removeMission(mission, player);
}

void MissionManagerImplementation::populateMissionList(MissionTerminal* missionTerminal, CreatureObject* player, int counter) {
	MissionOfferScope offerScope;
	bool slicer = missionTerminal->isSlicer(player);
	bool destroyTerminal = missionTerminal->isGeneralTerminal() || missionTerminal->isImperialTerminal() || missionTerminal->isRebelTerminal();

	if (destroyTerminal) {
		uint32 faction = getTerminalMissionFaction(missionTerminal);
		String selectedTarget = getSelectedMissionTarget(player, faction);
		if (!selectedTarget.isEmpty() && findAvailableMissionTarget(player, faction, selectedTarget) == nullptr) {
			player->sendSystemMessage("No missions are available for the selected target from this terminal on this planet. Choose another Mission Target or select Any Target.");
		}
	}

	if (missionTerminal->isGeneralTerminal()) {
		randomizeGeneralTerminalMissions(player, counter, slicer);
	} else if (missionTerminal->isArtisanTerminal()) {
		randomizeArtisanTerminalMissions(player, counter, slicer);
	} else if (missionTerminal->isEntertainerTerminal()) {
		randomizeEntertainerTerminalMissions(player, counter, slicer);
	} else if (missionTerminal->isScoutTerminal()) {
		randomizeScoutTerminalMissions(player, counter, slicer);
	} else if (missionTerminal->isBountyTerminal()) {
		randomizeBountyTerminalMissions(player, counter);
	} else if (missionTerminal->isImperialTerminal()) {
		randomizeFactionTerminalMissions(player, counter, slicer, Factions::FACTIONIMPERIAL);
	} else if (missionTerminal->isRebelTerminal()) {
		randomizeFactionTerminalMissions(player, counter, slicer, Factions::FACTIONREBEL);
	}

	// Remove the Slicer from the List. They have received their one time mission reward increase.
	if (offerScope.context.search.exhausted)
		player->sendSystemMessage("The safe-site search reached its work limit. Available missions are listed; refresh or try a terminal nearer the edge of town for more.");
	else if (offerScope.context.blocked)
		player->sendSystemMessage("Some missions could not find a clear deployment site in the selected search area. Available safe missions are listed; refresh or try a terminal nearer the edge of town for more.");
	if (slicer)
		missionTerminal->removeSlicer(player);

}

void MissionManagerImplementation::randomizeGeneralTerminalMissions(CreatureObject* player, int counter, bool slicer) {
	SceneObject* missionBag = player->getSlottedObject("mission_bag");
	int bagSize = missionBag->getContainerObjectsSize();
	bool targetFiltered = !getSelectedMissionTarget(player, Factions::FACTIONNEUTRAL).isEmpty();

	for (int i = 0; i < bagSize; ++i) {
		Reference<MissionObject*> mission = missionBag->getContainerObject(i).castTo<MissionObject*>( );

		Locker locker(mission);

		//Clear mission type before calling mission generators.
		mission->setTypeCRC(0);

		if (targetFiltered && i < 24) {
			randomizeGenericDestroyMission(player, mission, Factions::FACTIONNEUTRAL, -1);
		} else if (i < 12) {
			randomizeGenericDestroyMission(player, mission, Factions::FACTIONNEUTRAL, i < 6 ? i : -1);
		} else if (i < 24) {
			randomizeGenericDeliverMission(player, mission, Factions::FACTIONNEUTRAL);
		}

		if (slicer) {
			mission->setRewardCredits(mission->getRewardCredits() * 1.5);
		}

		float cityBonus = 1.f + player->getSkillMod("private_spec_missions") / 100.f;
		mission->setRewardCredits(mission->getRewardCredits() * cityBonus);

		mission->setRefreshCounter(counter, true);
	}
}

void MissionManagerImplementation::randomizeArtisanTerminalMissions(CreatureObject* player, int counter, bool slicer) {
	SceneObject* missionBag = player->getSlottedObject("mission_bag");
	int bagSize = missionBag->getContainerObjectsSize();

	for (int i = 0; i < bagSize; ++i) {
		Reference<MissionObject*> mission = missionBag->getContainerObject(i).castTo<MissionObject*>( );

		Locker locker(mission);

		//Clear mission type before calling mission generators.
		mission->setTypeCRC(0);

		if (i < 6) {
			randomizeGenericSurveyMission(player, mission, Factions::FACTIONNEUTRAL);
		} else if (i < 12) {
			randomizeGenericCraftingMission(player, mission, Factions::FACTIONNEUTRAL);
		}

		if (slicer) {
			mission->setRewardCredits(mission->getRewardCredits() * 1.5);
		}

		float cityBonus = 1.f + player->getSkillMod("private_spec_missions") / 100.f;
		mission->setRewardCredits(mission->getRewardCredits() * cityBonus);

		mission->setRefreshCounter(counter, true);
	}
}

void MissionManagerImplementation::randomizeEntertainerTerminalMissions(CreatureObject* player, int counter, bool slicer) {
	SceneObject* missionBag = player->getSlottedObject("mission_bag");
	int bagSize = missionBag->getContainerObjectsSize();

	for (int i = 0; i < bagSize; ++i) {
		Reference<MissionObject*> mission = missionBag->getContainerObject(i).castTo<MissionObject*>( );

		Locker locker(mission);

		//Clear mission type before calling mission generators.
		mission->setTypeCRC(0);

		if (i < 6) {
			randomizeGenericEntertainerMission(player, mission, Factions::FACTIONNEUTRAL, MissionTypes::DANCER);
		} else if (i < 12) {
			randomizeGenericEntertainerMission(player, mission, Factions::FACTIONNEUTRAL, MissionTypes::MUSICIAN);
		}

		if (slicer) {
			mission->setRewardCredits(mission->getRewardCredits() * 1.5);
		}

		float cityBonus = 1.f + player->getSkillMod("private_spec_missions") / 100.f;
		mission->setRewardCredits(mission->getRewardCredits() * cityBonus);

		mission->setRefreshCounter(counter, true);
	}
}

void MissionManagerImplementation::randomizeScoutTerminalMissions(CreatureObject* player, int counter, bool slicer) {
	SceneObject* missionBag = player->getSlottedObject("mission_bag");
	int bagSize = missionBag->getContainerObjectsSize();

	for (int i = 0; i < bagSize; ++i) {
		Reference<MissionObject*> mission = missionBag->getContainerObject(i).castTo<MissionObject*>( );

		Locker locker(mission);

		//Clear mission type before calling mission generators.
		mission->setTypeCRC(0);

		if (i < 6) {
			randomizeGenericReconMission(player, mission, Factions::FACTIONNEUTRAL);
		} else if (i < 12) {
			randomizeGenericHuntingMission(player, mission, Factions::FACTIONNEUTRAL);
		}

		if (slicer) {
			mission->setRewardCredits(mission->getRewardCredits() * 1.5);
		}

		float cityBonus = 1.f + player->getSkillMod("private_spec_missions") / 100.f;
		mission->setRewardCredits(mission->getRewardCredits() * cityBonus);

		mission->setRefreshCounter(counter, true);
	}
}

void MissionManagerImplementation::randomizeBountyTerminalMissions(CreatureObject* player, int counter) {
	SceneObject* missionBag = player->getSlottedObject("mission_bag");
	int bagSize = missionBag->getContainerObjectsSize();

	Vector<ManagedReference<PlayerBounty*>> potentialTargets = getPotentialPlayerBountyTargets(player);

	for (int i = 0; i < bagSize; ++i) {
		Reference<MissionObject*> mission = missionBag->getContainerObject(i).castTo<MissionObject*>( );

		Locker locker(mission);

		//Clear mission type before calling mission generators.
		mission->setTypeCRC(0);

		if (i < 10) {
			randomizeGenericBountyMission(player, mission, Factions::FACTIONNEUTRAL, &potentialTargets);
		}

		// Reserve the first three NPC slots for the featured million-credit
		// contracts. Never replace a real player bounty occupying a slot.
		if (i < 3 && mission->getMissionLevel() == 3 && mission->getTargetObjectId() == 0) {
			static const char* featuredTemplates[] = {"bh_han_solo", "bh_luke_skywalker", "bh_mara_jade"};
			static const char* featuredNames[] = {"Han Solo", "Luke Skywalker", "Mara Jade"};

			mission->setTargetOptionalTemplate(featuredTemplates[i]);
			mission->setMissionTargetName(featuredNames[i]);
			mission->setMissionDifficulty(907);
		}

		float cityBonus = 1.f + player->getSkillMod("private_spec_missions") / 100.f;
		mission->setRewardCredits(mission->getRewardCredits() * cityBonus);

		String targetTemplate = mission->getTargetOptionalTemplate();
		bool featuredContract = targetTemplate == "bh_han_solo" ||
				targetTemplate == "bh_luke_skywalker" || targetTemplate == "bh_mara_jade";
		bool playerContract = mission->getTargetObjectId() != 0;

		// Featured contracts have an exact payout. Player contracts remain just
		// below them, while ordinary NPC missions retain the ten-times increase.
		if (featuredContract)
			mission->setRewardCredits(1000000);
		else if (playerContract)
			mission->setRewardCredits(Math::min(950000, mission->getRewardCredits()));
		else
			mission->setRewardCredits(mission->getRewardCredits() * 10);

		mission->setRefreshCounter(counter, true);
	}
}

void MissionManagerImplementation::randomizeFactionTerminalMissions(CreatureObject* player, int counter, bool slicer, const uint32 faction) {
	SceneObject* missionBag = player->getSlottedObject("mission_bag");
	int bagSize = missionBag->getContainerObjectsSize();
	bool targetFiltered = !getSelectedMissionTarget(player, faction).isEmpty();
	int targetFilteredMissionSlots = 12;

	if (enableFactionalCraftingMissions)
		targetFilteredMissionSlots += 6;
	if (enableFactionalReconMissions)
		targetFilteredMissionSlots += 6;
	if (enableFactionalEntertainerMissions)
		targetFilteredMissionSlots += 12;

	int numberOfCraftingMissions = 0;
	int numberOfReconMissions = 0;
	int numberOfDancerMissions = 0;
	int numberOfMusicianMissions = 0;

	for (int i = 0; i < bagSize; ++i) {
		Reference<MissionObject*> mission = missionBag->getContainerObject(i).castTo<MissionObject*>( );

		Locker locker(mission);

		//Clear mission type before calling mission generators.
		mission->setTypeCRC(0);

		if (targetFiltered) {
			if (i < targetFilteredMissionSlots)
				randomizeGenericDestroyMission(player, mission, faction, -1);
		} else if (i < 6) {
			randomizeGenericDestroyMission(player, mission, faction, i);
		} else if (i < 12) {
			randomizeGenericDeliverMission(player, mission, faction);
		} else {
			if (enableFactionalCraftingMissions && numberOfCraftingMissions < 6) {
				randomizeGenericCraftingMission(player, mission, faction);
				numberOfCraftingMissions++;
			} else if (enableFactionalReconMissions && numberOfReconMissions < 6) {
				randomizeGenericReconMission(player, mission, faction);
				numberOfReconMissions++;
			} else if (enableFactionalEntertainerMissions && numberOfDancerMissions < 6) {
				randomizeGenericEntertainerMission(player, mission, faction, MissionTypes::DANCER);
				numberOfDancerMissions++;
			} else if (enableFactionalEntertainerMissions && numberOfMusicianMissions < 6) {
				randomizeGenericEntertainerMission(player, mission, faction, MissionTypes::MUSICIAN);
				numberOfMusicianMissions++;
			}
		}

		if (slicer) {
			mission->setRewardCredits(mission->getRewardCredits() * 1.5);
		}

		float cityBonus = 1.f + player->getSkillMod("private_spec_missions") / 100.f;
		mission->setRewardCredits(mission->getRewardCredits() * cityBonus);

		String targetTemplate = ForceAscendantFactionScenario::original(mission->getTargetOptionalTemplate());
		bool fixedMasterReward = targetTemplate == "global_dark_jedi_master_neutral_none" ||
				targetTemplate == "global_light_jedi_master_neutral_none";

		// Preserve the pre-existing exact Master contract payout. Knight contract
		// rewards are base values and receive the normal terminal modifiers.
		if (VluJediMasterAssault::find(targetTemplate.toCharArray()))
			mission->setRewardCredits(VluJediMasterAssault::CREDIT_REWARD);
		else if (fixedMasterReward)
			mission->setRewardCredits(500000);
		else
			mission->setRewardCredits(mission->getRewardCredits() * 10);

		mission->setRefreshCounter(counter, true);
	}
}

void MissionManagerImplementation::randomizeGenericDestroyMission(CreatureObject* player, MissionObject* mission, const uint32 faction, int featuredSlot) {
	Zone* zone = player->getZone();

	if (zone == nullptr) {
		return;
	}

	LairSpawn* randomLairSpawn = nullptr;
	String selectedTarget = getSelectedMissionTarget(player, faction);

	if (!selectedTarget.isEmpty())
		randomLairSpawn = findAvailableMissionTarget(player, faction, selectedTarget);

	if (!selectedTarget.isEmpty() && randomLairSpawn == nullptr)
		return;

	String featuredTemplate;
	String featuredMissionGroup;

	// General terminals always expose Black Sun, Death Watch, and Hutt
	// Expeditionary Force missions. Krayts remain Tatooine-only, while Acklay
	// and Geonosian Warrior contracts are available only on Yavin IV.
	bool validGeneralFeaturedSlot = featuredSlot >= 0 && featuredSlot < 6 &&
			(featuredSlot == 0 || featuredSlot == 1 || featuredSlot == 3 ||
			(featuredSlot == 2 && zone->getZoneName() == "tatooine") ||
			(featuredSlot >= 4 && zone->getZoneName() == "yavin4"));

	if (selectedTarget.isEmpty() && faction == Factions::FACTIONNEUTRAL && validGeneralFeaturedSlot) {
		static const char* featuredTemplates[] = {
			"global_black_sun_high_value_neutral_none",
			"global_death_watch_high_value_neutral_none",
			"global_krayt_dragon_high_value_neutral_large",
			"global_hutt_expeditionary_force_high_value_neutral_none",
			"yavin4_grueling_acklay_neutral_large",
			"yavin4_geonosian_warrior_strike_team_neutral_none"
		};
		featuredTemplate = featuredTemplates[featuredSlot];
		featuredMissionGroup = featuredSlot >= 3 ? "yavin4_destroy_missions" : zone->getZoneName() + "_destroy_missions";
	} else if (selectedTarget.isEmpty() && featuredSlot >= 0 && featuredSlot <= 2 && player->getFaction() == faction) {
		if (faction == Factions::FACTIONREBEL) {
			featuredTemplate = featuredSlot == 2 ? VluJediMasterAssault::featured(true, featuredSlot) : featuredSlot == 0 ? "global_dark_jedi_master_neutral_none" :
					"global_dark_jedi_knight_neutral_none";
			featuredMissionGroup = "factional_rebel_destroy_missions";
		} else if (faction == Factions::FACTIONIMPERIAL) {
			featuredTemplate = featuredSlot == 2 ? VluJediMasterAssault::featured(false, featuredSlot) : featuredSlot == 0 ? "global_light_jedi_master_neutral_none" :
					"global_light_jedi_knight_neutral_none";
			featuredMissionGroup = "factional_imperial_destroy_missions";
		}
	}

	if (faction != Factions::FACTIONNEUTRAL)
		featuredTemplate = ForceAscendantFactionScenario::replacement(featuredTemplate);
	else if (const auto* replacement=ForceAscendantRegularScenario::replacement(featuredTemplate))
		featuredTemplate = replacement->contract;

	if (selectedTarget.isEmpty() && !featuredTemplate.isEmpty()) {
		SpawnGroup* group = CreatureTemplateManager::instance()->getDestroyMissionGroup(featuredMissionGroup.hashCode());

		if (group != nullptr) {
			const Vector<Reference<LairSpawn*> >& spawnList = group->getSpawnList();

			for (int i = 0; i < spawnList.size(); ++i) {
				LairSpawn* spawn = spawnList.get(i);

				if (spawn != nullptr && spawn->getLairTemplateName() == featuredTemplate) {
					randomLairSpawn = spawn;
					break;
				}
			}
		}
	}

	if (selectedTarget.isEmpty() && randomLairSpawn == nullptr)
		randomLairSpawn = getRandomLairSpawn(player, faction, MissionTypes::DESTROY);

	if (randomLairSpawn == nullptr) {
		return;
	}

	String lairTemplate = randomLairSpawn->getLairTemplateName();
	LairTemplate* lairTemplateObject = CreatureTemplateManager::instance()->getLairTemplate(lairTemplate.hashCode());

	if (lairTemplateObject == nullptr) {
		return;
	}

	int playerLevel = server->getPlayerManager()->calculatePlayerLevel(player);
	int maxDiff = randomLairSpawn->getMaxDifficulty();
	int minDiff = randomLairSpawn->getMinDifficulty();
	int difficultyLevel = System::random(maxDiff - minDiff) + minDiff;
	int difficulty = (difficultyLevel - minDiff) / ((maxDiff > (minDiff + 5) ? maxDiff - minDiff : 5) / 5);

	if (difficulty == 5)
		difficulty = 4;

	int diffDisplay = difficultyLevel + 7;
	if (player->isGrouped())
		diffDisplay += player->getGroup()->getGroupLevel();
	else
		diffDisplay += playerLevel;

	String building = lairTemplateObject->getMissionBuilding(difficulty);

	if (building.isEmpty()) {
		return;
	}

	SharedObjectTemplate* templateObject = TemplateManager::instance()->getTemplate(building.hashCode());

	if (templateObject == nullptr || !templateObject->isSharedTangibleObjectTemplate()) {
		error("incorrect template object in randomizeDestroyMission " + building);
		return;
	}

	NameManager* nm = processor->getNameManager();

	String dir;
	float dirChoice = 0.0f;
	PlayerObject* ghost = player->getPlayerObject();

	if (ghost != nullptr) {
		dir = ghost->getScreenPlayData("mission_direction_choice", "directionChoice");
		dirChoice = Float::valueOf(dir);
	}
	if (!ForceAscendantMissionPlacement::selectedDirection(dirChoice)) dirChoice=0;
	const float originX=player->getWorldPositionX(),originY=player->getWorldPositionY();

	Vector3 startPos;

	bool foundPosition = false;
	if (ForceAscendantMissionSite::scenario(lairTemplate) || ForceAscendantMissionSite::eliteKrayt(lairTemplate)) {
		MissionOfferContext fallback;
		auto& context = missionOfferContext == nullptr ? fallback : *missionOfferContext;
		const float size = ForceAscendantMissionSite::clearance(lairTemplate, randomLairSpawn->getSize());
		// Do not reuse a kind-zero offer cache entry that omitted the required exit.
		const int kind = VluJediMasterAssault::find(lairTemplate.toCharArray()) ? -2 : ForceAscendantFieldMission::kind(lairTemplate);
		const float heading = dirChoice == 0 ? context.heading : ForceAscendantMissionPlacement::directionHeading(dirChoice);
		float x=0, y=0;
		foundPosition = ForceAscendantMissionPlacement::searchOffers(
			originX,originY,heading,ForceAscendantMissionSite::jantaOutdoor(lairTemplate) ||
				ForceAscendantMissionSite::eliteKrayt(lairTemplate),
			[&](float nx,float ny) {
				if (!ForceAscendantMissionPlacement::inDirection(nx,ny,originX,originY,dirChoice)) return false;
				return context.search.validate(nx,ny,size,kind,[&]() {
					float exitX=0,exitY=0;
					return ForceAscendantMissionSite::valid(zone,lairTemplate,size,nx,ny,exitX,exitY);
				},ForceAscendantMissionSite::requiresLevelGround(lairTemplate));
			},x,y);
		if (!foundPosition) { context.blocked=true; return; }
		context.search.accept(x,y);
		startPos=Vector3(x,y,0);
	}
	// Stock lairs must pass the SAME environmental checks as activation. Keep
	// the legacy randomized near-distance candidates first, then search a
	// bounded wider area instead of offering a waypoint inside a no-spawn site.
	MissionOfferContext stockFallback;
	auto& stockContext = missionOfferContext == nullptr ? stockFallback : *missionOfferContext;
	const bool stockLair = !foundPosition;
	const float stockSize = randomLairSpawn->getSize();
	auto stockSiteValid = [&](float x,float y) {
		if (!ForceAscendantMissionPlacement::inDirection(x,y,originX,originY,dirChoice)) return false;
		const float minimumOffer = zone->getZoneName() == "dathomir" ? 1000.f : 900.f;
		if (std::hypot(x-originX,y-originY) < minimumOffer-0.01f) return false;
		// Separate stock cache entries from kind-zero demolition exit checks.
		return stockContext.search.validate(x,y,stockSize,-1,[&]() {
			float exitX=0,exitY=0;
			return ForceAscendantMissionSite::valid(zone,lairTemplate,stockSize,x,y,exitX,exitY);
		});
	};
	int maximumNumberOfTries = 20;
	while (!foundPosition && maximumNumberOfTries-- > 0) {
		foundPosition = true;

		int distance = destroyMissionBaseDistance + destroyMissionDifficultyDistanceFactor * difficultyLevel;
		distance += System::random(destroyMissionRandomDistance) + System::random(destroyMissionDifficultyRandomDistance * difficultyLevel);
		// Keep the provisional waypoint at least 900 metres away so the legacy
		// lair's final 150-metre adjustment cannot put the encounter inside 750.
		// Dathomir permits a 200-metre adjustment and keeps its extra 100-metre
		// outpost clearance. This applies on every planet and to ordinary lairs,
		// including the two high-level Krayt contracts.
		distance = Math::max(900, Math::min(distance, 1200));
		if (zone->getZoneName() == "dathomir")
			distance += 100;

		float direction = 0.0f;

		if (dirChoice != 0) {
			int variation = System::random(3) - 1;
			direction = dirChoice + variation;

			if (direction < 0)
				direction += 360;
			else if (direction >= 360)
				direction -= 360;

			// getWorldCoordinate() treats its angle as relative to the player's current
			// facing, not an absolute compass direction - that made a chosen direction
			// (e.g. "North") actually depend on which way the player happened to be
			// looking. Compute the absolute world position directly instead, using the
			// same convention as mission_direction_choice.lua (0 = North/+Y, 90 = West/-X,
			// 180 = South/-Y, 270 = East/+X).
			float angleRads = direction * (M_PI / 180.0f);
			float absAngle = angleRads + (M_PI / 2.0f);

			float newX = player->getWorldPositionX() + (cos(absAngle) * distance);
			float newY = player->getWorldPositionY() + (sin(absAngle) * distance);

			startPos = Vector3(newX, newY, 0.0f);
		} else {
			direction = System::random(360);
			startPos = player->getWorldCoordinate((float)distance, direction, false);
		}

		foundPosition = stockSiteValid(startPos.getX(), startPos.getY());
	}

	if (!foundPosition) {
		float x=0,y=0;
		const float heading = dirChoice == 0 ? stockContext.heading : ForceAscendantMissionPlacement::directionHeading(dirChoice);
		foundPosition = ForceAscendantMissionPlacement::searchOffers(originX,originY,heading,true,stockSiteValid,x,y);
		if (!foundPosition) { stockContext.blocked=true; return; }
		startPos=Vector3(x,y,0);
	}
	if (stockLair) stockContext.search.accept(startPos.getX(),startPos.getY());

	int randTexts = System::random(34) + 1;

	mission->setMissionNumber(randTexts);

	mission->setStartPosition(startPos.getX(), startPos.getY(), zone->getZoneName());
	mission->setPlacementDirection(dirChoice,originX,originY);
	mission->setCreatorName(nm->makeCreatureName());

	mission->setMissionTargetName(getMissionTargetDisplayName(lairTemplate, lairTemplateObject));

	mission->setTargetTemplate(templateObject);
	mission->setTargetOptionalTemplate(lairTemplate);

	int reward = destroyMissionBaseReward + destroyMissionDifficultyRewardFactor * difficultyLevel;
	reward += System::random(destroyMissionRandomReward) + System::random(destroyMissionDifficultyRandomReward * difficultyLevel);

	// Fixed boss payouts, regardless of the formula-scaled reward above.
	if (lairTemplate == "dathomir_rancor_ancient_bull_lair_neutral_large") {
		reward = 60000;
	} else if (lairTemplate == "dathomir_rancor_enraged_bull_lair_neutral_large_boss_01") {
		reward = 50000;
	} else if (lairTemplate == "global_black_sun_high_value_neutral_none") {
		reward = 200000;
	} else if (lairTemplate == "global_death_watch_high_value_neutral_none") {
		reward = 250000;
	} else if (lairTemplate == "global_krayt_dragon_high_value_neutral_large" ||
			lairTemplate == "vlu_krayt_adolescent_hunt_neutral_large" ||
			lairTemplate == "vlu_krayt_ancient_hunt_neutral_large") {
		reward = 300000;
	} else if (lairTemplate == "global_hutt_expeditionary_force_high_value_neutral_none") {
		reward = 150000;
	} else if (lairTemplate == "yavin4_grueling_acklay_neutral_large") {
		reward = 500000;
	} else if (lairTemplate == "yavin4_geonosian_warrior_strike_team_neutral_none") {
		reward = 350000;
	}

	int jediBaseReward = getFactionJediMissionBaseReward(lairTemplate);
	if (jediBaseReward > 0)
		reward = jediBaseReward;

	mission->setRewardCredits(reward);

	mission->setMissionDifficulty(difficultyLevel, diffDisplay, difficulty);
	mission->setSize(randomLairSpawn->getSize());
	if (auto entry = ForceAscendantFactionScenario::find(lairTemplate))
		mission->setSize(ForceAscendantFactionScenario::clearance(*entry));
	// Mission-only clearance for the new facilities; do not change world lairs.
	if (lairTemplate == "global_hutt_expeditionary_force_high_value_neutral_none")
		mission->setSize(60);
	else if (lairTemplate == "global_death_watch_high_value_neutral_none")
		mission->setSize(40);
	mission->setFaction(faction);

	int factionPointsReward = randomLairSpawn->getMinDifficulty();
	if (factionPointsReward > 32)
	{
		factionPointsReward = 32;
	}

	String messageDifficulty;
	String missionType;

	if (difficulty < 2)
		messageDifficulty = "_easy";
	else if (difficulty == 2)
		messageDifficulty = "_medium";
	else
		messageDifficulty = "_hard";

	String groupSuffix;

	if (lairTemplateObject->getMobType() == LairTemplate::NPC){
		missionType = "_npc";
		groupSuffix =" camp.";
	}else{
		missionType = "_creature";
		groupSuffix = " lair.";

	}
	const VectorMap<String, int>* mobiles = lairTemplateObject->getMobiles();
	String mobileName ="mysterious";

	if (mobiles->size() > 0){
		mobileName = mobiles->elementAt(0).getKey();
	}

	//mission->setMissionTitle("mission/mission_destroy_neutral" + messageDifficulty + missionType, "m" + String::valueOf(randTexts) + "t");
	mission->setMissionTitle("CL" + String::valueOf(diffDisplay), " Destroy the " + mobileName.replaceAll("_", " ") + groupSuffix);
	if (VluAlbatrossMission::matches(lairTemplate.toCharArray()))
		mission->setMissionTitle("CL" + String::valueOf(diffDisplay), " Destroy the Peko Peko Albatross Eyrie.");
	mission->setMissionDescription("mission/mission_destroy_neutral" +  messageDifficulty + missionType, "m" + String::valueOf(randTexts) + "d");


	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		mission->setRewardFactionPointsImperial(factionPointsReward * 2);
		mission->setRewardFactionPointsRebel(-factionPointsReward);
		generateRandomFactionalDestroyMissionDescription(player, mission, "imperial");
		if (lairTemplate == "force_ascendant_rebel_weapons_depot_imperial_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "imperial_rebel_weapons_depot_title");
			mission->setMissionDescription("mission/force_ascendant", "imperial_rebel_weapons_depot_description");
			mission->setMissionTargetName("Rebel Weapons Depot");
		} else if (lairTemplate == "force_ascendant_rebel_grounded_freighter_imperial_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "imperial_rebel_grounded_freighter_title");
			mission->setMissionDescription("mission/force_ascendant", "imperial_rebel_grounded_freighter_description");
			mission->setMissionTargetName("Grounded Rebel YT-1300");
		} else if (lairTemplate == "force_ascendant_rebel_command_bunker_imperial_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "imperial_rebel_command_bunker_title");
			mission->setMissionDescription("mission/force_ascendant", "imperial_rebel_command_bunker_description");
			mission->setMissionTargetName("Rebel Command Bunker");
		} else if (lairTemplate == "force_ascendant_rebel_elite_operations_bunker_imperial_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "imperial_rebel_elite_bunker_title");
			mission->setMissionDescription("mission/force_ascendant", "imperial_rebel_elite_bunker_description");
			mission->setMissionTargetName("Rebel Elite Operations Bunker");
		}
		break;
	case Factions::FACTIONREBEL:
		mission->setRewardFactionPointsImperial(-factionPointsReward);
		mission->setRewardFactionPointsRebel(factionPointsReward * 2);
		generateRandomFactionalDestroyMissionDescription(player, mission, "rebel");
		if (lairTemplate == "force_ascendant_imperial_supply_depot_rebel_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "rebel_imperial_supply_depot_title");
			mission->setMissionDescription("mission/force_ascendant", "rebel_imperial_supply_depot_description");
			mission->setMissionTargetName("Imperial Supply Depot");
		} else if (lairTemplate == "force_ascendant_imperial_atat_rebel_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "rebel_imperial_atat_title");
			mission->setMissionDescription("mission/force_ascendant", "rebel_imperial_atat_description");
			mission->setMissionTargetName("Disabled Imperial AT-AT");
		} else if (lairTemplate == "force_ascendant_imperial_command_bunker_rebel_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "rebel_imperial_command_bunker_title");
			mission->setMissionDescription("mission/force_ascendant", "rebel_imperial_command_bunker_description");
			mission->setMissionTargetName("Imperial Command Bunker");
		} else if (lairTemplate == "force_ascendant_imperial_elite_operations_bunker_rebel_destroy") {
			mission->setMissionTitle("mission/force_ascendant", "rebel_imperial_elite_bunker_title");
			mission->setMissionDescription("mission/force_ascendant", "rebel_imperial_elite_bunker_description");
			mission->setMissionTargetName("Imperial Elite Operations Bunker");
		}
		break;
	default:
		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(0);
		{
			String key;
			if (lairTemplate == "global_hutt_expeditionary_force_high_value_neutral_none") key = "hutt_expeditionary_barge";
			else if (lairTemplate == "global_black_sun_high_value_neutral_none") key = "black_sun_supply_bunker";
			else if (lairTemplate == "global_death_watch_high_value_neutral_none") key = "death_watch_operations_bunker";
			else if (lairTemplate == "force_ascendant_jawa_sandcrawler_neutral_destroy") key = "jawa_smuggler_sandcrawler";
			else if (lairTemplate == "force_ascendant_jawa_warband_sandcrawler_neutral_destroy") key = "jawa_warband_sandcrawler";
			if (!key.isEmpty()) {
				mission->setMissionTitle("mission/force_ascendant", key + "_title");
				mission->setMissionDescription("mission/force_ascendant", key + "_description");
			}
		}
		break;
	}

	// These five contracts have real field-operation objectives rather than
	// generic lair text. Existing faction rewards and other titles are untouched.
	String fieldKey;
	String fieldName;
	if (lairTemplate == "force_ascendant_xwing_contraband_imperial") { fieldKey = "xwing_contraband"; fieldName = "Rebel Contraband X-wing"; }
	else if (lairTemplate == "force_ascendant_lambda_capture_rebel") { fieldKey = "lambda_capture"; fieldName = "Imperial Lambda Shuttle"; }
	else if (lairTemplate == "force_ascendant_valarian_guildhall_neutral") { fieldKey = "valarian_guildhall"; fieldName = "Valarian Swooper Guild Hall"; }
	else if (lairTemplate == "force_ascendant_crime_cantina_neutral") { fieldKey = "crime_cantina"; fieldName = "Crime Boss Cantina"; }
	else if (lairTemplate == "force_ascendant_research_recovery_neutral") { fieldKey = "research_recovery"; fieldName = "Research Bunker"; }
	if (!fieldKey.isEmpty()) {
		mission->setMissionTitle("mission/force_ascendant", fieldKey + "_title");
		mission->setMissionDescription("mission/force_ascendant", fieldKey + "_description");
		mission->setMissionTargetName(fieldName);
	}
	if (auto tier = ForceAscendantMissionTiers::find(lairTemplate)) {
		mission->setMissionTitle("mission/force_ascendant", String(tier->key) + "_title");
		mission->setMissionDescription("mission/force_ascendant", String(tier->key) + "_description");
		mission->setMissionTargetName(tier->label);
	}
	if (auto entry = ForceAscendantRegularScenario::find(lairTemplate)) {
		mission->setMissionTitle("mission/force_ascendant", String(entry->key) + "_title");
		mission->setMissionDescription("mission/force_ascendant", String(entry->key) + "_description");
		mission->setMissionTargetName(entry->label);
	}
	if (auto entry = ForceAscendantFactionScenario::find(lairTemplate)) {
		mission->setMissionTitle("mission/force_ascendant", String(entry->key) + "_title");
		mission->setMissionDescription("mission/force_ascendant", String(entry->key) + "_description");
		mission->setMissionTargetName(entry->label);
	}
	if (auto entry=VluJediMasterAssault::find(lairTemplate.toCharArray())) {
		mission->setMissionTitle("mission/vlu_master_assault", String(entry->key)+"_title");
		mission->setMissionDescription("mission/vlu_master_assault", String(entry->key)+"_description");
		mission->setMissionTargetName(entry->label);
	}
	mission->setTypeCRC(MissionTypes::DESTROY);
}

void MissionManagerImplementation::randomizeGenericSurveyMission(CreatureObject* player, MissionObject* mission, const uint32 faction) {
	int maxLevel = 50;
	int minLevel = 50;
	Zone* playerZone = player->getZone();

	if (playerZone == nullptr)
		return;

	long long surveySkill = player->getSkillMod("surveying");
	if (surveySkill > 30) {
		maxLevel += 10;
	}
	if (surveySkill > 50) {
		maxLevel += 10;
	}
	if (surveySkill > 70) {
		maxLevel += 10;
	}
	if (surveySkill > 90) {
		maxLevel += 10;
	}
	if (surveySkill > 100) {
		//Max mission level is 95.
		maxLevel += 5;
	}

	//Mission level used as needed concentration in increments of 5. I.e. 50, 55, 60 etc. up to 95.
	int randLevel = minLevel + 5 * System::random((maxLevel - minLevel) / 5);

	if (randLevel > maxLevel)
		randLevel = maxLevel;

	ResourceManager* manager = server->getResourceManager();

	String zoneName = playerZone->getZoneName();

	Vector<ManagedReference<ResourceSpawn*> > resources;

	int toolType = SurveyTool::MINERAL;

	//75 % mineral, 25 % chemical.
	if (System::random(3) == 0) {
		toolType = SurveyTool::CHEMICAL;
	}

	manager->getResourceListByType(resources, toolType, zoneName);

	ManagedReference<ResourceSpawn*> spawn = resources.get(System::random(resources.size() - 1));
	uint32 containerCRC = spawn->getContainerCRC();
	SharedObjectTemplate* templateObject = TemplateManager::instance()->getTemplate(containerCRC);

	NameManager* nm = processor->getNameManager();

	int texts = System::random(50);

	if (texts == 0)
		texts = 1;

	mission->setMissionTargetName(spawn->getSurveyMissionSpawnFamilyName());
	mission->setTargetTemplate(templateObject);

	//Reward depending on mission level.
	mission->setRewardCredits(400 + (randLevel - minLevel) * 20 + System::random(100));

	mission->setFaction(faction);

	mission->setMissionDifficulty(randLevel);
	mission->setStartPosition(player->getPositionX(), player->getPositionY(), playerZone->getZoneName());
	mission->setMissionTitle("mission/mission_npc_survey_neutral_easy", "m" + String::valueOf(texts) + "t");
	mission->setMissionDescription("mission/mission_npc_survey_neutral_easy", "m" + String::valueOf(texts) + "o");
	mission->setCreatorName(nm->makeCreatureName());

	mission->setTypeCRC(MissionTypes::SURVEY);
}

void MissionManagerImplementation::randomizeGenericBountyMission(CreatureObject* player, MissionObject* mission, const uint32 faction, Vector<ManagedReference<PlayerBounty*>>* potentialTargets) {
	mission->setSmugglerBountyExpiry(0);
	if (!player->hasSkill("combat_bountyhunter_novice")) {
		player->sendSystemMessage("@mission/mission_generic:not_bounty_hunter_terminal");
		return;
	}

	Zone* playerZone = player->getZone();

	if (playerZone == nullptr) {
		return;
	}

	int level = 1;
	int randomTexts = 25;
	if (player->hasSkill("combat_bountyhunter_investigation_03")) {
		level = 3;
	} else if (player->hasSkill("combat_bountyhunter_investigation_01")) {
		level = 2;
		randomTexts = 50;
	}

	NameManager* nm = processor->getNameManager();

	bool playerTarget = false;
	int size = potentialTargets->size();

	if (level == 3 && size > 0) {
		// Fill terminal slots with eligible player contracts before generating
		// NPC contracts. A random roll here allowed valid player and Jedi bounties
		// to disappear from an entire terminal refresh.
		playerTarget = true;
	}

	mission->setStartPosition(player->getPositionX(), player->getPositionY(), playerZone->getZoneName());

	mission->setTargetTemplate(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/mission_bounty_target.iff")));

	mission->setMissionLevel(level);
	mission->setFaction(faction);

	if (playerTarget) {
		int index = System::random(size - 1);

		PlayerBounty* target = potentialTargets->get(index);

		potentialTargets->removeElementAt(index);

		if (target != nullptr) {
			mission->setTargetObjectId(target->getTargetPlayerID());
			mission->setEndPosition(0, 0, "", true);
			mission->setTargetOptionalTemplate("");

			ManagedReference<CreatureObject*> creature = server->getObject(target->getTargetPlayerID()).castTo<CreatureObject*>();
			String name = "";

			if (creature != nullptr) {
				name = creature->getFirstName() + " " + creature->getLastName();
				name = name.trim();
			}

			mission->setMissionTargetName(name);
			mission->setMissionDifficulty(75);
			mission->setRewardCredits(getRealBountyReward(creature, target));

			// Mission titles are StringIds, not arbitrary display strings. Use a
			// client-resolvable STF for each player-contract class and let the target
			// name field identify the actual player on the terminal listing.
			bool jediTarget = creature != nullptr && creature->hasSkill("force_title_jedi_rank_02");
			int randTexts = 0;
			String stfFile = jediTarget ? "mission/mission_bounty_jedi" :
					"mission/mission_bounty_neutral_hard";

			UnicodeString numberOfEntries = StringIdManager::instance()->getStringId(String::hashCode("@" + stfFile  + ":" + "number_of_entries"));

			if (!numberOfEntries.isEmpty()) {
				randTexts = System::random(Integer::valueOf(numberOfEntries.toString()) - 1) + 1;
			} else {
				int fallbackEntries = jediTarget ? 6 : 25;
				randTexts = (target->getTargetPlayerID() % fallbackEntries) + 1;
			}

			mission->setMissionNumber(randTexts);

			UnicodeString possibleCreatorName = StringIdManager::instance()->getStringId(String::hashCode("@" + stfFile + ":m" + String::valueOf(randTexts) + "o"));
			String creatorName = "";


			if (!possibleCreatorName.isEmpty()) {
				creatorName = possibleCreatorName.toString();
			} else {
				creatorName = nm->makeCreatureName();
			}

			mission->setCreatorName(creatorName);
			mission->setMissionTitle(stfFile, "m" + String::valueOf(randTexts) + "t");
			mission->setMissionDescription(stfFile, "m" + String::valueOf(randTexts) + "d");
			mission->setMissionDescription("mission/vlu_hunter_guild", jediTarget ? "jedi" : "player");
			if (VluSmugglerBounty::active(creature)) {
				mission->setSmugglerBountyExpiry(creature->getScreenPlayState("vluSmugglerBountyUntil"));
				mission->setRewardCredits(VluSmugglerBounty::deposit);
				mission->setMissionTitle("mission/vlu_smuggler_bounty", "title");
				mission->setMissionDescription("mission/vlu_hunter_guild", "smuggler");
				mission->setCreatorName("Underworld Interception Bureau");
			}
		}
	} else {
		//mission->setMissionTargetName(nm->makeCreatureName());
		String tarName = nm->makeCreatureName();
		mission->setMissionTargetName(tarName);

		String planet = playerZone->getZoneName();
		if (level == 3 && bhTargetZones.size() > 0) {
			planet = getRandomBountyPlanet();
		}

		Vector3 endPos = getRandomBountyTargetPosition(player, planet);
		mission->setEndPosition(endPos.getX(), endPos.getY(), planet, true);

		String targetTemplate = bhTargetsAtMissionLevel.get((unsigned int)level).get(System::random(bhTargetsAtMissionLevel.get((unsigned int)level).size() - 1));
		mission->setTargetOptionalTemplate(targetTemplate);

		CreatureTemplate* creoTemplate = CreatureTemplateManager::instance()->getTemplate(mission->getTargetOptionalTemplate());

		int reward = 1000;
		int creoLevel = 1;

		if (creoTemplate != nullptr) {
			creoLevel = creoTemplate->getLevel();
		}

		if (level == 1) {
			reward = creoLevel * (200 + System::random(200));
		} else if (level == 2) {
			reward = creoLevel * (250 + System::random(250));
		} else if (level == 3) {
			reward = creoLevel * (300 + System::random(300));
		}

		mission->setRewardCredits(reward);

		String diffString = "easy";

		if (level == 3) {
			diffString = "hard";
		} else if (level == 2) {
			diffString = "medium";
		}

		mission->setTargetObjectId(0);

		// Set the Title, Creator, and Description of the mission.

		int randTexts = 0;

		String stfFile = "mission/mission_bounty_neutral_";

		UnicodeString numberOfEntries = StringIdManager::instance()->getStringId(String::hashCode("@" + stfFile + diffString + ":" + "number_of_entries"));

		if (!numberOfEntries.isEmpty()) {
			randTexts =  System::random(Integer::valueOf(numberOfEntries.toString()) - 1) + 1;
		} else {
			randTexts = System::random(randomTexts - 1) + 1;
		}

		mission->setMissionNumber(randTexts);
		mission->setMissionDifficulty(3 * creoLevel + 7);
		int level = 3 * creoLevel +7;

		UnicodeString possibleCreatorName = StringIdManager::instance()->getStringId(String::hashCode("@" + stfFile + diffString + ":" + "m" + String::valueOf(randTexts) + "o"));
		String creatorName = "";


		if (!possibleCreatorName.isEmpty()) {
			creatorName = possibleCreatorName.toString();
		} else {
			creatorName = nm->makeCreatureName();
		}

		mission->setCreatorName(creatorName);
		//mission->setMissionTitle(stfFile + diffString, "m" + String::valueOf(randTexts) + "t");
		mission->setMissionTitle("Level:" + String::valueOf(level), " End the life of " + tarName);
		mission->setMissionDescription(stfFile + diffString, "m" + String::valueOf(randTexts) + "d");
	}

	mission->setTypeCRC(MissionTypes::BOUNTY);
}

void MissionManagerImplementation::randomizeGenericDeliverMission(CreatureObject* player, MissionObject* mission, const uint32 faction) {
	//Randomize in city or between city missions.
	bool inTownMission = true;
	if (System::random(1) == 1) {
		inTownMission = false;
	}

	if (!randomGenericDeliverMission(player, mission, inTownMission, faction)) {
		//In town or out of town mission failed try the other sort of mission instead.
		inTownMission = !inTownMission;
		randomGenericDeliverMission(player, mission, inTownMission, faction);
	}
}

String MissionManagerImplementation::getDeliveryMissionFileName(const uint32 faction) {
	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		return "mission/mission_deliver_imperial_easy";
	case Factions::FACTIONREBEL:
		return "mission/mission_deliver_rebel_easy";
	default:
		return "mission/mission_deliver_neutral_easy";
	}
}

int MissionManagerImplementation::getDeliverMissionNumberOfMissions(const uint32 faction) {
	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		return 24;
	case Factions::FACTIONREBEL:
		return 24;
	default:
		return 29;
	}
}

int MissionManagerImplementation::getDeliverMissionSpawnType(const uint32 faction) {
	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		return NpcSpawnPoint::IMPERIALSPAWN;
	case Factions::FACTIONREBEL:
		return NpcSpawnPoint::REBELSPAWN;
	default:
		return NpcSpawnPoint::NEUTRALSPAWN;
	}
}

bool MissionManagerImplementation::randomGenericDeliverMission(CreatureObject* player, MissionObject* mission, bool inTownMission, const uint32 faction) {
	//Get the current planet and position of the player.
	ManagedReference<Zone*> zone = player->getZone();

	if (zone == nullptr)
		return false;

	String planetName = zone->getZoneName();

	Vector3 playerPosition = player->getWorldPosition();
	playerPosition.setZ(0);
	Vector3* startPosition = &playerPosition;

	//Lock spawn point map for the search.
	Locker missionSpawnLocker(&missionNpcSpawnMap);

	//Find a spawn point in current city.
	float minDistance = 10.0f;
	float maxDistance = 300.0f;
	auto startNpc = missionNpcSpawnMap.getRandomNpcSpawnPoint(planetName.hashCode(), startPosition,
			getDeliverMissionSpawnType(faction), minDistance, maxDistance);

	if (startNpc == nullptr) {
		//Couldn't find a suitable spawn point.
		return false;
	}

	// Keep both delivery endpoints local to the position used to generate the
	// mission. Local deliveries stay closer; the former inter-city variant now
	// uses the outer portion of the same bounded 500-meter area.
	const Vector3* endPosition = startPosition;
	minDistance = inTownMission ? 15.0f : 300.0f;
	maxDistance = inTownMission ? 300.0f : 500.0f;

	const NpcSpawnPoint* endNpc = nullptr;
	int retries = 10;
	while ((endNpc == nullptr || endNpc == startNpc) && (retries > 0)) {
		endNpc = missionNpcSpawnMap.getRandomNpcSpawnPoint(planetName.hashCode(), endPosition,
				getDeliverMissionSpawnType(faction), minDistance, maxDistance);
		retries--;
	}

	if (endNpc == nullptr || endNpc == startNpc) {
		//Couldn't find a suitable spawn point.
		return false;
	}

	//Randomize mission description strings/delivery object.
	int randomTexts = System::random(getDeliverMissionNumberOfMissions(faction)) + 1;

	//Setup mission object.
	mission->setMissionNumber(randomTexts);

	NameManager* nm = processor->getNameManager();
	mission->setCreatorName(nm->makeCreatureName());
	mission->setMissionTargetName(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/mission_datadisk.iff"))->getObjectName());

	String planet = zone->getZoneName();
	mission->setStartPosition(startNpc->getPosition()->getX(), startNpc->getPosition()->getY(), planet, true);
	mission->setEndPosition(endNpc->getPosition()->getX(), endNpc->getPosition()->getY(), planet);

	mission->setTargetTemplate(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/mission_datadisk.iff")));

	int baseCredits = 40;
	int deliverDistanceCredits = (playerPosition.distanceTo(*(startNpc->getPosition())) + startNpc->getPosition()->distanceTo(*(endNpc->getPosition()))) / 10;

	mission->setRewardCredits(baseCredits + deliverDistanceCredits);

	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		mission->setRewardFactionPointsImperial(5);
		mission->setRewardFactionPointsRebel(0);
		break;
	case Factions::FACTIONREBEL:
		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(5);
		break;
	default:
		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(0);
		break;
	}

	mission->setMissionDifficulty(5);
	mission->setMissionTitle(getDeliveryMissionFileName(faction), "m" + String::valueOf(randomTexts) + "t");
	mission->setMissionDescription(getDeliveryMissionFileName(faction), "m" + String::valueOf(randomTexts) + "d");

	mission->setTypeCRC(MissionTypes::DELIVER);
	mission->setFaction(faction);

	return true;
}

NpcSpawnPoint* MissionManagerImplementation::getFreeNpcSpawnPoint(unsigned const int planetCRC, const float x, const float y, const int spawnType, const float maxRange) {
	Locker missionSpawnLocker(&missionNpcSpawnMap);

	Vector3 pos(x, y, 0);

	//First try for an exact match
	auto npc = missionNpcSpawnMap.findSpawnAt(planetCRC, &pos);

	if (npc != nullptr && npc->getInUse() == 0 && (npc->getSpawnType() & spawnType) == spawnType) {
		return npc;
	}

	//Next try to find a free NPC spawn point in a circle with a radius of max.
	float min = 0.0f;
	float max = 50.0f;

	while (max <= maxRange) {
		npc = missionNpcSpawnMap.getRandomNpcSpawnPoint(planetCRC, &pos, spawnType, min, max);
		if (npc != nullptr && npc->getInUse() == 0) {
			return npc;
		} else {
			//No free NPC spawn point found, double the search area radius.
			max *= 2;
		}
	}

	//Couldn't find any free NPC spawn point.
	return nullptr;
}

void MissionManagerImplementation::randomizeGenericCraftingMission(CreatureObject* player, MissionObject* mission, const uint32 faction) {
	//Create a random neutral delivery mission that can be modified.
	randomizeGenericDeliverMission(player, mission, faction);

	if (mission->getTypeCRC() != MissionTypes::DELIVER) {
		//Failed to create mission.
		return;
	}

	//Modify the delivery mission to be a crafting mission.
	int maximumMissionNumber;
	String fileName = "";

	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		maximumMissionNumber = 34;
		fileName = "mission/mission_npc_crafting_imperial_easy";
		break;
	case Factions::FACTIONREBEL:
		maximumMissionNumber = 34;
		fileName = "mission/mission_npc_crafting_rebel_easy";
		break;
	default:
		maximumMissionNumber = 49;
		fileName = "mission/mission_npc_crafting_neutral_easy";
		break;
	}

	mission->setTargetTemplate(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/quest_item/attunement_grid.iff")));

	int missionNumber = System::random(maximumMissionNumber) + 1;
	mission->setMissionTitle(fileName, "m" + String::valueOf(missionNumber) + "t");
	mission->setMissionDescription(fileName, "m" + String::valueOf(missionNumber) + "d");

	mission->setTypeCRC(MissionTypes::CRAFTING);
}

void MissionManagerImplementation::randomizeGenericEntertainerMission(CreatureObject* player, MissionObject* mission, const uint32 faction, const uint32 missionType) {
	//Generate difficulty for mission. How far away missions can be.
	int difficulty = 2;

	int randomRange = System::random(difficulty - 1) + 1;

	Zone* zone = player->getZone();

	if (zone == nullptr)
		return;

	PlanetManager* pmng = zone->getPlanetManager();
	MissionTargetMap* performanceLocations = pmng->getPerformanceLocations();
	if (performanceLocations->size() <= 0) {
		return;
	}

	SceneObject* target = performanceLocations->getRandomTargetInRange(player, 500.f);
	if (target == nullptr || !target->isStructureObject()) {
		return;
	}

	NameManager* nm = processor->getNameManager();

	String missionString = "musician";
	if (missionType == MissionTypes::DANCER) {
		missionString = "dancer";
	}

	int numberOfMissions = 49;
	if (faction != Factions::FACTIONNEUTRAL) {
		numberOfMissions = 34;
	}
	int randTexts = System::random(numberOfMissions) + 1;

	mission->setMissionNumber(randTexts);
	mission->setCreatorName(nm->makeCreatureName());

	mission->setStartPosition(target->getPositionX(), target->getPositionY(), zone->getZoneName());

	if (missionType == MissionTypes::DANCER) {
		mission->setMissionTargetName("@ui_mission:dancer_tab");
	} else {
		mission->setMissionTargetName("@ui_mission:musician_tab");
	}

	mission->setTargetTemplate(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/building/general/mun_all_guild_theater_s01.iff")));

	int distanceReward = player->getWorldPosition().distanceTo(target->getPosition()) / 10;

	mission->setRewardCredits(100 + distanceReward + System::random(100));

	mission->setFaction(faction);

	switch (faction) {
	case Factions::FACTIONIMPERIAL:
		mission->setRewardFactionPointsImperial(5);
		mission->setRewardFactionPointsRebel(0);
		mission->setMissionTitle("mission/mission_npc_" + missionString + "_imperial_easy", "m" + String::valueOf(randTexts) + "t");
		mission->setMissionDescription("mission/mission_npc_" + missionString + "_imperial_easy", "m" + String::valueOf(randTexts) + "o");
		break;
	case Factions::FACTIONREBEL:
		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(5);
		mission->setMissionTitle("mission/mission_npc_" + missionString + "_rebel_easy", "m" + String::valueOf(randTexts) + "t");
		mission->setMissionDescription("mission/mission_npc_" + missionString + "_rebel_easy", "m" + String::valueOf(randTexts) + "o");
		break;
	default:
		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(0);
		mission->setMissionTitle("mission/mission_npc_" + missionString + "_neutral_easy", "m" + String::valueOf(randTexts) + "t");
		mission->setMissionDescription("mission/mission_npc_" + missionString + "_neutral_easy", "m" + String::valueOf(randTexts) + "o");
		break;
	}

	mission->setMissionDifficulty(5 * randomRange);

	mission->setTypeCRC(missionType);
}

void MissionManagerImplementation::randomizeGenericHuntingMission(CreatureObject* player, MissionObject* mission, const uint32 faction) {
	LairSpawn* randomLairSpawn = getRandomLairSpawn(player, Factions::FACTIONNEUTRAL, MissionTypes::HUNTING);

	if (randomLairSpawn == nullptr) {
		return;
	}

	Zone* playerZone = player->getZone();

	if (playerZone == nullptr) {
		return;
	}

	LairTemplate* lairTemplate = CreatureTemplateManager::instance()->getLairTemplate(randomLairSpawn->getLairTemplateName().hashCode());

	if (lairTemplate == nullptr) {
		return;
	}

	const VectorMap<String, int>* mobiles = lairTemplate->getMobiles();

	if (mobiles->size() == 0) {
		return;
	}

	String mobileName = mobiles->elementAt(0).getKey();

	CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(mobileName);

	if (creatureTemplate == nullptr) {
		return;
	}

	const Vector<String>& templatesNames = creatureTemplate->getTemplates();

	if (templatesNames.size() == 0) {
		return;
	}

	const String& serverTemplate = templatesNames.get(0);

	SharedObjectTemplate* sharedTemplate = TemplateManager::instance()->getTemplate(serverTemplate.hashCode());

	if (sharedTemplate == nullptr) {
		return;
	}

	mission->setTemplateStrings(mobileName, mobileName);

	NameManager* nm = processor->getNameManager();

	int randTexts = System::random(7) + 1;

	String creatorName = nm->makeCreatureName();

	debug() << "creator name " << creatorName;

	mission->setMissionNumber(randTexts);
	mission->setCreatorName(creatorName);

	mission->setStartPosition(player->getPositionX(), player->getPositionY(), playerZone->getZoneName());

	mission->setMissionTargetName(creatureTemplate->getObjectName());
	mission->setTargetTemplate(sharedTemplate);

	//50% easy missions, 33% medium missions, 17% hard missions.
	int difficulty = System::random(5) + 1;
	String diffString;
	if (difficulty <= 3) {
		difficulty = 1;
		diffString = "easy";
	} else if (difficulty <= 5) {
		difficulty = 2;
		diffString = "medium";
	} else {
		difficulty = 3;
		diffString = "hard";
	}

	int baseReward = 500 + (difficulty * 100 * randomLairSpawn->getMinDifficulty());
	mission->setRewardCredits(baseReward + System::random(100));
	mission->setMissionDifficulty(difficulty);
	mission->setMissionTitle("mission/mission_npc_hunting_neutral_" + diffString, "m" + String::valueOf(randTexts) + "t");
	mission->setMissionDescription("mission/mission_npc_hunting_neutral_" + diffString, "m" + String::valueOf(randTexts) + "o");

	mission->setTypeCRC(MissionTypes::HUNTING);
	mission->setFaction(faction);
}

void MissionManagerImplementation::randomizeGenericReconMission(CreatureObject* player, MissionObject* mission, const uint32 faction) {
	bool foundPosition = false;
	Vector3 position;

	Zone* playerZone = player->getZone();

	if (playerZone == nullptr) {
		return;
	}

	int maximumNumberOfTries = 50;
	while (!foundPosition && maximumNumberOfTries-- > 0) {
		// Recon is the other generated outdoor mission destination. Keep it
		// outside the same 750-metre floor on every eligible planet; the wider
		// search also helps clear the existing 1-km travel-point exclusion.
		position = player->getWorldCoordinate(System::random(750) +
				(int)ForceAscendantMissionPlacement::MINIMUM_ENCOUNTER_DISTANCE,
				(float)System::random(360), false);

		//Check if it is a position where you can build and away from any travel points.
		if (playerZone->getPlanetManager()->isBuildingPermittedAt(position.getX(), position.getY(), nullptr)) {
			Reference<PlanetTravelPoint*> travelPoint = playerZone->getPlanetManager()->getNearestPlanetTravelPoint(position);

			if (travelPoint != nullptr && travelPoint->getArrivalPosition().distanceTo(position) > 1000.0f) {
				foundPosition = true;
			}
		}
	}

	if (!foundPosition) {
		return;
	}

	NameManager* nm = processor->getNameManager();


	mission->setCreatorName(nm->makeCreatureName());

	mission->setMissionTargetName(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/mission_recon_target.iff"))->getObjectName());
	mission->setTargetTemplate(TemplateManager::instance()->getTemplate(STRING_HASHCODE("object/tangible/mission/mission_recon_target.iff")));

	mission->setStartPosition(position.getX(), position.getY(), playerZone->getZoneName());

	int reward = position.distanceTo(player->getWorldPosition()) / 5;

	mission->setRewardCredits(50 + reward);

	switch (faction) {
	case Factions::FACTIONIMPERIAL:
	{
		int randTexts = System::random(48)+1; // There are actually 50 imperial recon missions including bugged m19
		if (randTexts >= 19)
			  randTexts++;

		mission->setMissionNumber(randTexts);

		mission->setRewardFactionPointsImperial(10);
		mission->setRewardFactionPointsRebel(0);
		mission->setMissionTitle("mission/mission_npc_recon_imperial_easy", "m" + String::valueOf(randTexts) + "t");
		mission->setMissionDescription("mission/mission_npc_recon_imperial_easy", "m" + String::valueOf(randTexts) + "o");
		break;
	}
	case Factions::FACTIONREBEL:
	{
		int randTexts = System::random(49) + 1;
		mission->setMissionNumber(randTexts);

		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(10);
		mission->setMissionTitle("mission/mission_npc_recon_rebel_easy", "m" + String::valueOf(randTexts) + "t");
		mission->setMissionDescription("mission/mission_npc_recon_rebel_easy", "m" + String::valueOf(randTexts) + "o");
		break;
	}
	default:
	{
		int randTexts = System::random(24) + 1;
		mission->setMissionNumber(randTexts);

		mission->setRewardFactionPointsImperial(0);
		mission->setRewardFactionPointsRebel(0);
		mission->setMissionTitle("mission/mission_npc_recon_neutral_easy", "m" + String::valueOf(randTexts) + "t");
		mission->setMissionDescription("mission/mission_npc_recon_neutral_easy", "m" + String::valueOf(randTexts) + "o");
		break;
	}
	}

	mission->setMissionDifficulty(1);

	mission->setFaction(faction);

	mission->setTypeCRC(MissionTypes::RECON);
}

void MissionManagerImplementation::generateRandomFactionalDestroyMissionDescription(CreatureObject* player, MissionObject* mission, const String& faction) {
	String difficultyString = faction;
	int randomMax;

	if (player->getFaction() == Factions::FACTIONIMPERIAL || player->getFaction() == Factions::FACTIONREBEL) {
		if (player->getFactionStatus() == FactionStatus::OVERT || player->getFactionStatus() == FactionStatus::COVERT) {
			difficultyString += "_military";
			randomMax = 49;
		} else {
			difficultyString += "_non_military";
			randomMax = 12;
		}
	} else {
		difficultyString += "_non_military";
		randomMax = 12;
	}

	int difficulty = mission->getDifficultyLevel();

	if (difficulty < 20) {
		difficultyString += "_easy";
	} else if (difficulty < 40) {
		difficultyString += "_medium";
		randomMax = 49;
	} else {
		difficultyString += "_hard";
		randomMax = (randomMax < 50) ? 25 : 50;
	}

	int randomNumber = System::random(randomMax) + 1;

	mission->setMissionTitle("mission/mission_destroy_" + difficultyString, "m" + String::valueOf(randomNumber) + "t");
	mission->setMissionDescription("mission/mission_destroy_" +  difficultyString, "m" + String::valueOf(randomNumber) + "d");
}

void MissionManagerImplementation::createSpawnPoint(CreatureObject* player, const String& spawnTypes) {
	if (player == nullptr) {
		return;
	}

	if (player->getParentID() != 0 || spawnTypes == "") {
		//player->sendSystemMessage("Mission NPC spawns cannot be placed inside buildings.");
		String text = "Player position = " + player->getPosition().toString() + ", direction = " + String::valueOf(player->getDirection()->getRadians()) + ", cell id = " + String::valueOf(player->getParentID());
		player->sendSystemMessage(text);
		return;
	}

	Reference<NpcSpawnPoint* > npc = new NpcSpawnPoint(player, spawnTypes);
	if (npc != nullptr && npc->getSpawnType() != 0) {
		//Lock mission spawn points.
		Locker missionSpawnLocker(&missionNpcSpawnMap);

		String message;
		auto returnedNpc = missionNpcSpawnMap.findSpawnAt(player->getPlanetCRC(), npc->getPosition());
		if (returnedNpc != nullptr) {
			message = "NPC spawn point to close to existing spawn point at coordinates " + returnedNpc->getPosition()->toString() + " of spawn type " + String::valueOf(returnedNpc->getSpawnType());
		} else {
			returnedNpc = missionNpcSpawnMap.addSpawnPoint(player->getPlanetCRC(), npc);
			if (returnedNpc == nullptr) {
				message = "Could not create spawn point here since the planet does not exist.";
			} else if (*returnedNpc->getPosition() == *npc->getPosition()) {
				message = "NPC spawn point created at coordinates " + npc->getPosition()->toString() + " of spawn type " + String::valueOf(npc->getSpawnType());
				missionNpcSpawnMap.saveSpawnPoints();
				missionNpcSpawnMap.loadSpawnPointsFromLua();
			} else {
				message = "NPC spawn point to close to existing spawn point at coordinates " + returnedNpc->getPosition()->toString() + " of spawn type " + String::valueOf(returnedNpc->getSpawnType());
			}
		}
		player->sendSystemMessage(message);
	} else {
		player->sendSystemMessage("Incorrect parameters. /createMissionElement [spawn type(s)] - (spawn types supported: neutral, imperial, rebel, bhtarget, nospawn)");
	}
}

void MissionManagerImplementation::removeSpawnPoint(CreatureObject* player, const String& spawnTypes) {
	if (player == nullptr) {
		return;
	}

	if (player->getParentID() != 0 || spawnTypes == "") {
		String text = "Player position = " + player->getPosition().toString() + ", direction = " + String::valueOf(player->getDirection()->getRadians()) + ", cell id = " + String::valueOf(player->getParentID());
		player->sendSystemMessage(text);
		return;
	}

	Reference<NpcSpawnPoint* > npc = new NpcSpawnPoint(player, spawnTypes);
	if (npc != nullptr && npc->getSpawnType() != 0) {
		//Lock mission spawn points.
		Locker missionSpawnLocker(&missionNpcSpawnMap);

		String message;
		auto returnedNpc = getFreeNpcSpawnPoint(player->getPlanetCRC(), player->getWorldPositionX(), player->getWorldPositionY(), npc->getSpawnType());
		if (returnedNpc != nullptr) {
			message = "NPC spawn point removed at coordinates " + returnedNpc->getPosition()->toString() + " of spawn type " + String::valueOf(returnedNpc->getSpawnType());
			missionNpcSpawnMap.removeSpawnPoint(player->getPlanetCRC(), returnedNpc);
			missionNpcSpawnMap.saveSpawnPoints();
		} else {
			message = "No NPC spawn point found close to coordinates " + player->getPosition().toString() + " of spawn type " + spawnTypes;
		}
		player->sendSystemMessage(message);
	} else {
		player->sendSystemMessage("Incorrect parameters.");
	}
}

LairSpawn* MissionManagerImplementation::getRandomLairSpawn(CreatureObject* player, const uint32 faction, unsigned int type) {
	Zone* zone = player->getZone();

	if (zone == nullptr)
		return nullptr;

	const Vector<Reference<LairSpawn*> >* availableLairList = nullptr;
	int minLevelCeiling = 20;

	if (type == MissionTypes::DESTROY) {
		String missionGroup;

		if (faction == Factions::FACTIONNEUTRAL) {
			missionGroup = zone->getZoneName() + "_destroy_missions";
		} else {
			bool neutralMission = true;

			if (player->getFaction() != 0 && player->getFaction() == faction) {
				if (player->getFactionStatus() == FactionStatus::OVERT || player->getFactionStatus() == FactionStatus::COVERT) {
					neutralMission = false;
				}
			}

			if (neutralMission) {
				missionGroup = "factional_neutral_destroy_missions";
			} else if (faction == Factions::FACTIONIMPERIAL) {
				missionGroup = "factional_imperial_destroy_missions";
			} else {
				missionGroup = "factional_rebel_destroy_missions";
			}
		}

		SpawnGroup* destroyMissionGroup = CreatureTemplateManager::instance()->getDestroyMissionGroup(missionGroup.hashCode());

		if (destroyMissionGroup == nullptr) {
			return nullptr;
		}

		availableLairList = &destroyMissionGroup->getSpawnList();
		minLevelCeiling = destroyMissionGroup->getMinLevelCeiling();

	} else if (type == MissionTypes::HUNTING) {
		CreatureManager* creatureManager = zone->getCreatureManager();
		auto worldAreas = creatureManager->getWorldSpawnAreas();

		ManagedReference<SpawnArea*> spawnArea = nullptr;

		if (worldAreas == nullptr || worldAreas->size() == 0) {
			return nullptr;
		}

		int rand = System::random(worldAreas->size() - 1);

		spawnArea = worldAreas->get(rand);

		if (spawnArea == nullptr) {
			return nullptr;
		}

		availableLairList = spawnArea->getSpawnList();
	}

	if (availableLairList == nullptr || availableLairList->size() == 0) {
		return nullptr;
	}

	bool foundLair = false;
	int counter = availableLairList->size();
	int playerLevel = server->getPlayerManager()->calculatePlayerLevel(player);

	if (player->isGrouped()) {
		playerLevel = player->getGroup()->getGroupLevel();
	}

	LairSpawn* lairSpawn = nullptr;

	int minLevel;

	// Cap the minimum to prevent a high-level group from losing access to a
	// planet's normal mission pool. Target selection is handled independently.
	minLevel = Math::min(playerLevel - 5, minLevelCeiling);

	// Each regular replacement family has exactly one random-pool ticket. The
	// selected tier follows the group level when eligible, while explicit SUI
	// selections above remain exact. Non-regular rows retain their old tickets.
	if (type == MissionTypes::DESTROY && faction == Factions::FACTIONNEUTRAL) {
		std::vector<LairSpawn*> candidates;
		std::map<std::string, int> regularIndex;
		std::vector<int> regularRank;
		const int desiredTier = playerLevel >= 120 ? 2 : (playerLevel >= 50 ? 1 : 0);
		for (int i=0;i<availableLairList->size();++i) {
			LairSpawn* candidate=availableLairList->get(i);
			if (candidate==nullptr || candidate->getMinDifficulty()>playerLevel+5 || candidate->getMaxDifficulty()<minLevel) continue;
			const auto* regular=ForceAscendantRegularScenario::find(candidate->getLairTemplateName());
			if (regular==nullptr) { candidates.push_back(candidate); regularRank.push_back(-1); continue; }
			int rank=String(regular->contract).endsWith("_hard") ? 2 : String(regular->contract).endsWith("_medium") ? 1 : 0;
			std::string family=regular->original;
			auto existing=regularIndex.find(family);
			if (existing==regularIndex.end()) { regularIndex[family]=candidates.size(); candidates.push_back(candidate); regularRank.push_back(rank); }
			else if (abs(rank-desiredTier)<abs(regularRank[existing->second]-desiredTier)) { candidates[existing->second]=candidate; regularRank[existing->second]=rank; }
		}
		if (!candidates.empty()) return candidates[System::random(candidates.size()-1)];
	}

	//Try to pick random lair within playerLevel +-5;
	while (counter > 0 && !foundLair) {
		LairSpawn* randomLairSpawn = availableLairList->get(System::random(availableLairList->size() - 1));
		if (randomLairSpawn != nullptr) {
			if (randomLairSpawn->getMinDifficulty() <= (playerLevel + 5) && randomLairSpawn->getMaxDifficulty() >= minLevel) {
				if (type == MissionTypes::DESTROY) {
					lairSpawn = randomLairSpawn;
					foundLair = true;
				} else {
					LairTemplate* lairTemp = CreatureTemplateManager::instance()->getLairTemplate(randomLairSpawn->getLairTemplateName().hashCode());

					if (lairTemp->getMobType() == LairTemplate::CREATURE) {
						lairSpawn = randomLairSpawn;
						foundLair = true;
					}
				}
			}
		}

		--counter;
	}

	if (!foundLair) {
		//No random lair found, iterate through all lairs and find the first within playerLevel +-5;
		for (int i = 0; i < availableLairList->size(); i++) {
			LairSpawn* randomLairSpawn = availableLairList->get(i);
			if (randomLairSpawn->getMinDifficulty() <= (playerLevel + 5) && randomLairSpawn->getMaxDifficulty() >= minLevel) {
				if (type == MissionTypes::DESTROY) {
					lairSpawn = randomLairSpawn;
					foundLair = true;
					break;
				} else {
					LairTemplate* lairTemp = CreatureTemplateManager::instance()->getLairTemplate(randomLairSpawn->getLairTemplateName().hashCode());

					if (lairTemp->getMobType() == LairTemplate::CREATURE) {
						lairSpawn = randomLairSpawn;
						foundLair = true;
						break;
					}
				}
			}
		}
	}

	if (!foundLair) {
		//There are no lairs within playerLevel +-5, pick the first lair below playerLevel +5
		for (int i = 0; i < availableLairList->size(); i++) {
			LairSpawn* randomLairSpawn = availableLairList->get(i);
			if (randomLairSpawn->getMinDifficulty() <= (playerLevel + 5)) {
				if (type == MissionTypes::DESTROY) {
					lairSpawn = randomLairSpawn;
					break;
				} else {
					LairTemplate* lairTemp = CreatureTemplateManager::instance()->getLairTemplate(randomLairSpawn->getLairTemplateName().hashCode());

					if (lairTemp->getMobType() == LairTemplate::CREATURE) {
						lairSpawn = randomLairSpawn;
						break;
					}
				}
			}
		}
	}

	return lairSpawn;
}

Vector3 MissionManagerImplementation::getRandomBountyTargetPosition(CreatureObject* player, const String& planet) {
	Vector3 position;

	// Use the zone the target is on.

	Zone* targetZone = server->getZone(planet);

	if (targetZone == nullptr) {
		return position;
	}

	position = targetZone->getPlanetManager()->getRandomSpawnPoint();

	return position;
}

Reference<MissionObject*> MissionManagerImplementation::getBountyHunterMission(CreatureObject* player) {
	ManagedReference<SceneObject*> datapad = player->getSlottedObject("datapad");

	if (datapad != nullptr) {
		VectorMap<uint64, ManagedReference<SceneObject*> > objects;
		datapad->getContainerObjects(objects);

		for (int i = 0; i < objects.size(); i++) {
			if (objects.get(i)->isMissionObject()) {
				Reference<MissionObject*> mission = objects.get(i).castTo<MissionObject*>();

				if (mission != nullptr && mission->getTypeCRC() == MissionTypes::BOUNTY) {
					return mission;
				}
			}
		}
	}

	return nullptr;
}

void MissionManagerImplementation::addPlayerToBountyList(uint64 targetId, int reward) {
	Locker listLocker(&playerBountyListMutex);

	if (!playerBountyList.contains(targetId)) {
		PlayerBounty* bounty = new PlayerBounty(targetId, reward);
		ObjectManager::instance()->persistObject(bounty, 1, "playerbounties");
		playerBountyList.put(targetId, bounty);

		info("Adding player " + String::valueOf(targetId) + " to bounty hunter list.", true);
	}
}

void MissionManagerImplementation::removePlayerFromBountyList(uint64 targetId) {
	Locker listLocker(&playerBountyListMutex);

	if (playerBountyList.contains(targetId)) {

		PlayerBounty* target = playerBountyList.get(targetId);

		playerBountyList.remove(playerBountyList.find(targetId));

		const SortedVector<uint64>* bountyHunters = target->getBountyHunters();

		for (int i = bountyHunters->size() - 1; i >= 0; i--) {
			failPlayerBountyMission(bountyHunters->get(i));
		}

		ObjectManager::instance()->destroyObjectFromDatabase(target->_getObjectID());
		info(true) << "Removing player " << targetId << " from bounty hunter list.";
	}
}

void MissionManagerImplementation::clearPlayerBountyMissions(uint64 targetId) {
	Locker listLocker(&playerBountyListMutex);

	if (playerBountyList.contains(targetId)) {

		PlayerBounty* target = playerBountyList.get(targetId);

		const SortedVector<uint64>* bountyHunters = target->getBountyHunters();

		for (int i = bountyHunters->size() - 1; i >= 0; i--) {
			info("Removing BH mission belonging to: " + String::valueOf(bountyHunters->get(i)), true);
			failPlayerBountyMission(bountyHunters->get(i));	
		}
	}
}

void MissionManagerImplementation::updatePlayerBountyReward(uint64 targetId, int reward) {
	Locker listLocker(&playerBountyListMutex);

	if (playerBountyList.contains(targetId)) {
		// Funding callers may publish in a different order than their target
		// updates. Resolve the authoritative saved contribution at publication.
		auto target = server->getObject(targetId).castTo<CreatureObject*>();
		if (target != nullptr && target->getScreenPlayState("playerFundedBounty") > 0 &&
				target->getPlayerObject() != nullptr)
			reward = target->getPlayerObject()->calculateBhReward();
		playerBountyList.get(targetId)->setReward(reward);
	}
}

void MissionManagerImplementation::updatePlayerBountyOnlineStatus(uint64 targetId, bool status) {
	Locker listLocker(&playerBountyListMutex);

	if (playerBountyList.contains(targetId)) {
		playerBountyList.get(targetId)->setOnline(status);

		if (status)
			info("Player jedi is now online: " + String::valueOf(targetId), true);
		else
			info("Player jedi is now offline: " + String::valueOf(targetId), true);
	}
}

void MissionManagerImplementation::addBountyHunterToPlayerBounty(uint64 targetId, uint64 bountyHunterId) {
	Locker listLocker(&playerBountyListMutex);

	playerBountyList.get(targetId)->addBountyHunter(bountyHunterId);
}

void MissionManagerImplementation::removeBountyHunterFromPlayerBounty(uint64 targetId, uint64 bountyHunterId) {
	Locker listLocker(&playerBountyListMutex);

	if (playerBountyList.contains(targetId)) {
		playerBountyList.get(targetId)->removeBountyHunter(bountyHunterId);
	}
}

Vector<ManagedReference<PlayerBounty*>> MissionManagerImplementation::getPotentialPlayerBountyTargets(CreatureObject* player) {
	Locker listLocker(&playerBountyListMutex);

	Vector<ManagedReference<PlayerBounty*>> potentialTargets;

	for (int i = 0; i < playerBountyList.size(); i++) {
		PlayerBounty* playerBounty = playerBountyList.get(i);

		if (isBountyValidForPlayer(player, playerBounty))
			potentialTargets.add(playerBounty);
	}

	return potentialTargets;
}

bool MissionManagerImplementation::isBountyValidForPlayer(CreatureObject* player, PlayerBounty* bounty) {
	if (!bounty->isOnline())
		return false;

	uint64 targetId = bounty->getTargetPlayerID();
	uint64 playerId = player->getObjectID();

	if (targetId == playerId)
		return false;

	if (playerBountyKillBuffer > 0) {
		uint64 lastBountyKill = bounty->getLastBountyKill();

		Time currentTime;
		uint64 curTime = currentTime.getMiliTime();

		if (lastBountyKill > 0 && (curTime - lastBountyKill) < playerBountyKillBuffer)
			return false;

	}

	ManagedReference<CreatureObject*> creature = server->getObject(targetId).castTo<CreatureObject*>();

	if (creature == nullptr || !creature->isOnline())
		return false;

	// Jedi contracts support a focused group of no more than three hunters.
	// Ordinary player bounties retain their existing five-hunter capacity.
	int maximumActiveMissions = creature->hasSkill("force_title_jedi_rank_02") ? 3 : 5;
	if (bounty->numberOfActiveMissions() >= maximumActiveMissions)
		return false;

	auto targetGhost = creature->getPlayerObject();
	float terminalVisibilityThreshold = VisibilityManager::instance()->getTerminalVisThreshold();

	if (targetGhost == nullptr || (creature->getScreenPlayState("deathBounty") <= 0 &&
			creature->getScreenPlayState("playerFundedBounty") <= 0 &&
			!VluSmugglerBounty::active(creature) &&
			targetGhost->getVisibility() < terminalVisibilityThreshold))
		return false;

	auto playerGhost = player->getPlayerObject();

	if (playerGhost == nullptr)
		return false;

	uint64 accountId = playerGhost->getAccountID();

	if ((!enableSameAccountBountyMissions || VluSmugglerBounty::active(creature)) && targetGhost->getAccountID() == accountId)
		return false;

	auto hunters = bounty->getBountyHunters();

	for (int j = 0; j < hunters->size(); j++) {
		ManagedReference<CreatureObject*> hunter = server->getObject(hunters->get(j)).castTo<CreatureObject*>();

		if (hunter != nullptr) {
			auto hunterGhost = hunter->getPlayerObject();

			if (hunterGhost != nullptr && hunterGhost->getAccountID() == accountId)
				return false;
		}
	}

	return true;
}

void MissionManagerImplementation::completePlayerBounty(uint64 targetId, uint64 bountyHunter) {
	Locker listLocker(&playerBountyListMutex);

	if (playerBountyList.contains(targetId)) {
		PlayerBounty* target = playerBountyList.get(targetId);

		Time currentTime;

		uint64 curTime = currentTime.getMiliTime();
		target->setLastBountyKill(curTime);
		uint64 lastDebuff = target->getLastBountyDebuff();

		if (curTime-lastDebuff > playerBountyDebuffLength)
			target->setLastBountyDebuff(curTime);

		Vector<uint64> activeBountyHunters;

		for (int i = 0; i < target->getBountyHunters()->size(); i++)
			activeBountyHunters.add(target->getBountyHunters()->get(i));

		auto bhSize = activeBountyHunters.size();
		ManagedReference<CreatureObject*> targetCreature = server->getObject(targetId).castTo<CreatureObject*>();
		ManagedReference<CreatureObject*> completingHunter = server->getObject(bountyHunter).castTo<CreatureObject*>();
		bool cooperativeJediBounty = targetCreature != nullptr &&
				targetCreature->hasSkill("force_title_jedi_rank_02");

		for (int i = 0; i < bhSize; i++) {
			if (activeBountyHunters.get(i) != bountyHunter) {
				ManagedReference<CreatureObject*> otherHunter =
						server->getObject(activeBountyHunters.get(i)).castTo<CreatureObject*>();
				bool groupedParticipant = cooperativeJediBounty && completingHunter != nullptr &&
						otherHunter != nullptr && completingHunter->getGroupID() != 0 &&
						completingHunter->getGroupID() == otherHunter->getGroupID() &&
						completingHunter->isInRange(otherHunter, 128.0f);

				// Nearby group members receive their own PLAYERKILLED observer event
				// and complete independently; unrelated hunters still lose the race.
				if (!groupedParticipant)
					failPlayerBountyMission(activeBountyHunters.get(i));
			} else {
				ManagedReference<CreatureObject*> creo = server->getObject(activeBountyHunters.get(i)).castTo<CreatureObject*>();
				auto ghost = creo->getPlayerObject();

				if (ghost != nullptr)
					ghost->schedulePvpTefRemovalTask(false, true, false);
			}
		}
	}
}

void MissionManagerImplementation::failPlayerBountyMission(uint64 bountyHunter) {
	ManagedReference<CreatureObject*> creature = server->getObject(bountyHunter).castTo<CreatureObject*>();

	if (creature != nullptr) {
		Locker creatureLock(creature);

		Reference<MissionObject*> mission = getBountyHunterMission(creature);

		if (mission != nullptr) {
			ManagedReference<BountyMissionObjective*> objective = cast<BountyMissionObjective*>(mission->getMissionObjective());

			if (objective != nullptr) {
				ManagedReference<CreatureObject*> player = objective->getPlayerOwner();

				if (player != nullptr) {
					player->sendSystemMessage("@mission/mission_generic:failed");

					auto ghost = player->getPlayerObject();
					
					if (ghost != nullptr)
						ghost->schedulePvpTefRemovalTask(false, true, false);
				}

				objective->fail();
			}
		}
	}
}

Vector<uint64> MissionManagerImplementation::getHuntersHuntingTarget(uint64 targetId) {
	Vector<uint64> values;

	Locker listLocker(&playerBountyListMutex);

	const PlayerBounty* list = playerBountyList.get(targetId);

	if (list != nullptr)
		values = *list->getBountyHunters();

	return values;
}

void MissionManagerImplementation::allocateMissionNpcs(NpcSpawnPoint* target, NpcSpawnPoint* destination, TerrainManager* terrainManager, CreatureManager* creatureManager) {
	//Lock mission spawn points.
	Locker missionSpawnLocker(&missionNpcSpawnMap);

	target->allocateNpc(terrainManager, creatureManager);
	destination->allocateNpc(terrainManager, creatureManager);
}

void MissionManagerImplementation::freeMissionNpc(AiAgent* npc) {
	//Lock mission spawn points.
	Locker missionSpawnLocker(&missionNpcSpawnMap);
	Vector3 pos = npc->getPosition();
	pos.setZ(0);
	NpcSpawnPoint* point = missionNpcSpawnMap.findSpawnAt(npc->getPlanetCRC(), &pos);

	if (point != nullptr)
		point->freeNpc(_this.getReferenceUnsafeStaticCast());
}

void MissionManagerImplementation::despawnMissionNpc(NpcSpawnPoint* npc) {
	//Lock mission spawn points.
	if (npc == nullptr)
		return;

	Locker missionSpawnLocker(&missionNpcSpawnMap);
	npc->despawnNpc();
}

void MissionManagerImplementation::deactivateMissions(CreatureObject* player) {
	if (player == nullptr) {
		return;
	}

	SceneObject* datapad = player->getSlottedObject("datapad");

	if (datapad == nullptr) {
		return;
	}

	int datapadSize = datapad->getContainerObjectsSize();

	for (int i = datapadSize - 1; i >= 0; --i) {
		if (datapad->getContainerObject(i)->isMissionObject()) {
			Reference<MissionObject*> mission = datapad->getContainerObject(i).castTo<MissionObject*>();

			if (mission != nullptr) {
				//Check if it is target or destination NPC
				MissionObjective* objective = mission->getMissionObjective();
				if (objective != nullptr) {
					Locker locker(objective);
					objective->deactivate();
				}
			}
		}
	}
}

int MissionManagerImplementation::getRealBountyReward(CreatureObject* creo, PlayerBounty* bounty)  {
	if (creo == nullptr || bounty == nullptr)
		return 0;

	if (System::getMiliTime() - bounty->getLastBountyDebuff() < playerBountyDebuffLength) {
		ManagedReference<PlayerObject*> player = creo->getPlayerObject();
		if (player == nullptr)
			return 0;

		if (player->getJediState() >= 4)
			return 50000;
		else
			return 25000;
	}
	return bounty->getReward();
}

String MissionManagerImplementation::getRandomBountyPlanet() {
	int randomNumber = System::random(bhTargetZones.size() - 1);
	return bhTargetZones.get(randomNumber);
}

bool MissionManagerImplementation::sendPlayerBountyDebug(CreatureObject* creature, CreatureObject* target) {
	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

	if (ghost == nullptr)
		return false;

	ManagedReference<PlayerObject*> targetGhost = target->getPlayerObject();

	if (targetGhost == nullptr)
		return false;

	Locker listLocker(&playerBountyListMutex);

	PlayerBounty* playerBounty = playerBountyList.get(target->getObjectID());

	ManagedReference<SuiListBox*> box = new SuiListBox(creature, 0);
	box->setPromptTitle("Jedi Visibility");
	String promptText = "Player: " + target->getFirstName() + "\n" + "Visibility: " + String::valueOf(targetGhost->getVisibility()) + "\n";

	if (playerBounty == nullptr) {
		promptText += "-- No player bounty data --\n";
	} else {
		promptText += "-- Bounty Data --\n";
		promptText += "Current Reward: " + String::valueOf(getRealBountyReward(target, playerBounty)) + "\n";
		promptText += "Bounty Reward: " + String::valueOf(playerBounty->getReward()) + "\n";
		String onlineStatus = playerBounty->isOnline() ? "True" : "False";
		promptText += "Online Status: " + onlineStatus + "\n";
		int activeCount = playerBounty->numberOfActiveMissions();
		promptText += "Active Bounty Count: " + String::valueOf(activeCount) + "\n";
		if (activeCount > 0) {
			promptText += "\nPlayers holding active bounties:";
			ManagedReference<PlayerManager*> playerManager = creature->getZoneServer()->getPlayerManager();

			const SortedVector<uint64>* bountyHunters = playerBounty->getBountyHunters();

			for (int i = 0; i < bountyHunters->size(); i++) {
				String name = playerManager->getPlayerName(bountyHunters->get(i));

				if (name.isEmpty())
					box->addMenuItem("Unknown player");
				else
					box->addMenuItem(name);
			}
		}
	}

	box->setPromptText(promptText);
	box->setUsingObject(target);
	box->setForceCloseDisabled();
	ghost->addSuiBox(box);
	creature->sendMessage(box->generateMessage());

	return true;
}
