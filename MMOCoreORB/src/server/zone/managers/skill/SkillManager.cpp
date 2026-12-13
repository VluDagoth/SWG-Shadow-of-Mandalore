/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.
 */

#include "SkillManager.h"
#include "SkillModManager.h"
#include "PerformanceManager.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/badges/Badge.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/jedi/JediManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"
#include "templates/manager/TemplateManager.h"
#include "templates/datatables/DataTableIff.h"
#include "templates/datatables/DataTableRow.h"
#include "server/zone/managers/crafting/schematicmap/SchematicMap.h"
#include "server/zone/packets/creature/CreatureObjectDeltaMessage4.h"
#include "server/zone/managers/mission/MissionManager.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/frs/EarnedFrsState.h"

static int getEffectiveSkillPointCost(const Skill* skill) {
	// This server intentionally has no skill-point cap. Keep all learning,
	// surrender, and consistency paths at zero cost so trainers can continue
	// teaching after the normal 250-point budget has been exhausted.
	return 0;
}

static int getEffectiveSkillXpCost(const Skill* skill) {
	// The Demolitionist line uses combat_rangedspecialize_heavy, whose current
	// configured XP limit is 300,000. Require that full cap at every rank.
	if (skill != nullptr && skill->getSkillName().beginsWith("combat_commando_heavyweapon_speed_"))
		return 300000;

	return skill == nullptr ? 0 : skill->getXpCost();
}

static bool isRetiredDarkForceWarriorSkill(const String& skillName) {
	return skillName == "frs_post9_dark" || skillName.beginsWith("frs_post9_dark_");
}

static bool isLegacyFrsOrDisciplineSkill(const String& skillName) {
	return skillName == "frs_post9" || skillName.beginsWith("frs_post9_") ||
			skillName == "force_discipline" || skillName.beginsWith("force_discipline_");
}

static bool isUnavailableLegacyJediSkill(const String& skillName, CreatureObject* creature) {
	return isRetiredDarkForceWarriorSkill(skillName) ||
			(creature != nullptr && EarnedFrsState::isEnabledFor(creature) &&
			isLegacyFrsOrDisciplineSkill(skillName));
}

static void getForceResonanceHarvesterSchematics(Vector<String>& schematics) {
	schematics.add("object/draft_schematic/structure/personal_force_harvester.iff");
	schematics.add("object/draft_schematic/structure/personal_force_chemical_harvester.iff");
	schematics.add("object/draft_schematic/structure/personal_force_water_harvester.iff");
	schematics.add("object/draft_schematic/structure/personal_force_gas_harvester.iff");
	schematics.add("object/draft_schematic/structure/personal_force_flora_harvester.iff");
	schematics.add("object/draft_schematic/structure/personal_force_wind_harvester.iff");
	schematics.add("object/draft_schematic/structure/personal_force_solar_harvester.iff");
}

SkillManager::SkillManager()
	: Logger("SkillManager") {

	rootNode = new Skill();

	performanceManager = new PerformanceManager();

	apprenticeshipEnabled = false;
}

SkillManager::~SkillManager() {
	delete performanceManager;
}

int SkillManager::includeFile(lua_State* L) {
	String filename = Lua::getStringParameter(L);
	Lua::runFile("scripts/skills/" + filename, L);

	return 0;
}

int SkillManager::addSkill(lua_State* L) {
	LuaObject obj(L);
	SkillManager::instance()->loadSkill(&obj);
	obj.pop();

	return 0;
}

int SkillManager::applySkillOverride(lua_State* L) {
	LuaObject obj(L);
	SkillManager::instance()->overrideSkill(&obj);
	obj.pop();

	return 0;
}

void SkillManager::loadLuaConfig() {
	Lua* lua = new Lua();
	lua->init();

	lua->runFile("scripts/managers/skill_manager.lua");

	apprenticeshipEnabled = lua->getGlobalByte("apprenticeshipEnabled");

	delete lua;
	lua = nullptr;
}

void SkillManager::loadClientData() {
	IffStream* iffStream = TemplateManager::instance()->openIffFile("datatables/skill/skills.iff");

	if (iffStream == nullptr) {
		error("Could not load skills.");
		return;
	}

	DataTableIff dtiff;
	dtiff.readObject(iffStream);

	delete iffStream;

	for (int i = 0; i < dtiff.getTotalRows(); ++i) {
		DataTableRow* row = dtiff.getRow(i);

		Reference<Skill*> skill = new Skill();
		skill->parseDataTableRow(row);

		// Give Carbineer a progressive defensive line comparable to the other
		// elite ranged professions: +5 melee/ranged defense per support box and
		// another +5 at master, for +25 of each when fully mastered.
		const String& loadedSkillName = skill->getSkillName();
		if (loadedSkillName.beginsWith("combat_carbine_support_") || loadedSkillName == "combat_carbine_master") {
			skill->addSkillModifier("melee_defense", 5);
			skill->addSkillModifier("ranged_defense", 5);
		}

		Skill* parent = skillMap.get(skill->getParentName().hashCode());

		if (parent == nullptr)
			parent = rootNode;

		parent->addChild(skill);

		if (skillMap.put(skill->getSkillName().hashCode(), skill) != nullptr) {
			fatal("overwriting skill name");
		}

		//Load the abilities of the skill into the ability map.
		const auto& commands = skill->commands;

		for (int i = 0; i < commands.size(); ++i) {
			const auto& command = commands.get(i);

			if (!abilityMap.containsKey(command)) {
				abilityMap.put(command, new Ability(command));
			}
		}
	}

	loadFromLua();

	//If the admin ability isn't in the ability map, then we want to add it manually.
	if (!abilityMap.containsKey("admin"))
		abilityMap.put("admin", new Ability("admin"));

	// These are not listed in skills.iff and need to be added manually
	if (!abilityMap.containsKey("startMusic+palaceencore"))
		abilityMap.put("startMusic+palaceencore", new Ability("startMusic+palaceencore"));
	if (!abilityMap.containsKey("startMusic+western"))
		abilityMap.put("startMusic+western", new Ability("startMusic+western"));
	if (!abilityMap.containsKey("startDance+theatrical"))
		abilityMap.put("startDance+theatrical", new Ability("startDance+theatrical"));
	if (!abilityMap.containsKey("startDance+theatrical2"))
		abilityMap.put("startDance+theatrical2", new Ability("startDance+theatrical2"));
	if (!abilityMap.containsKey("findmytrainer"))
		abilityMap.put("findmytrainer", new Ability("findmytrainer"));
	if (!abilityMap.containsKey("propellingBoots"))
		abilityMap.put("propellingBoots", new Ability("propellingBoots"));

	// Keep obsolete teaching markers resolvable while reading older saved
	// characters. Current rank rows no longer grant them; earned-mode login
	// reconciliation removes these markers without touching real Force powers.
	const char* retiredTeachings[] = {"force_warrior_light", "force_warrior_dark"};
	for (const char* name : retiredTeachings) {
		if (!abilityMap.containsKey(name))
			abilityMap.put(name, new Ability(name));
	}

	loadXpLimits();

	info(true) << "Successfully loaded " << skillMap.size() <<
	       	" skills and " << abilityMap.size() << " abilities.";
}

void SkillManager::loadFromLua() {
	Lua* lua = new Lua();
	lua->init();
	lua->registerFunction("includeFile", &includeFile);
	lua->registerFunction("addSkill", &addSkill);
	lua->registerFunction("applySkillOverride", &applySkillOverride);

	lua->runFile("scripts/skills/serverobjects.lua");
	if (!lua->runFile("scripts/managers/vlu_skill_overrides.lua"))
		fatal("Unable to load the authoritative Vlu skill overrides; refusing to continue with stale Jedi skill data.");

	delete lua;
}

void SkillManager::loadSkill(LuaObject* luaSkill) {
	Reference<Skill*> skill = new Skill();
	skill->parseLuaObject(luaSkill);
	Skill* parent = skillMap.get(skill->getParentName().hashCode());

	if(parent == nullptr) {
		parent = rootNode;
	}

	parent->addChild(skill);
	skillMap.put(skill->getSkillName().hashCode(), skill);

	Vector<String> commands = skill->commands;

	for(int i = 0; i < commands.size(); ++i) {
		String command = commands.get(i);

		if(!abilityMap.containsKey(command)) {
			abilityMap.put(command, new Ability(command));
		}
	}

}

void SkillManager::overrideSkill(LuaObject* skillOverride) {
	if (skillOverride == nullptr || !skillOverride->isValidTable())
		return;

	const String skillName = skillOverride->getStringField("skillName");
	Skill* skill = getSkill(skillName);

	if (skill == nullptr) {
		fatal("Vlu skill override references missing skill: " + skillName);
		return;
	}

	if (skillOverride->getIntField("replaceSkillPoints") != 0)
		skill->pointsRequired = skillOverride->getIntField("skillPointsRequired");

	LuaObject commands = skillOverride->getObjectField("commands");
	if (commands.isValidTable()) {
		skill->commands.removeAll();

		for (int i = 1; i <= commands.getTableSize(); ++i) {
			const String command = commands.getStringAt(i);
			if (command.isEmpty())
				continue;

			skill->commands.add(command);
			if (!abilityMap.containsKey(command))
				abilityMap.put(command, new Ability(command));
		}
	}
	commands.pop();

	LuaObject modifiers = skillOverride->getObjectField("skillModifiers");
	if (modifiers.isValidTable()) {
		skill->skillModifiers.removeAll();

		for (int i = 1; i <= modifiers.getTableSize(); ++i) {
			LuaObject modifier = modifiers.getObjectAt(i);
			if (modifier.isValidTable()) {
				const String name = modifier.getStringAt(1);
				const int value = modifier.getIntAt(2);
				if (!name.isEmpty())
					skill->skillModifiers.put(name, value);
			}
			modifier.pop();
		}
	}
	modifiers.pop();

	LuaObject schematics = skillOverride->getObjectField("schematicsGranted");
	if (schematics.isValidTable()) {
		skill->schematicsGranted.removeAll();

		for (int i = 1; i <= schematics.getTableSize(); ++i) {
			const String schematic = schematics.getStringAt(i);
			if (!schematic.isEmpty())
				skill->schematicsGranted.add(schematic);
		}
	}
	schematics.pop();

	info() << "Applied Vlu skill override: " << skillName;
}

void SkillManager::loadXpLimits() {
	IffStream* iffStream = TemplateManager::instance()->openIffFile("datatables/skill/xp_limits.iff");

	if (iffStream == nullptr) {
		error("Could not load skills.");
		return;
	}

	DataTableIff dtiff;
	dtiff.readObject(iffStream);

	delete iffStream;

	for (int i = 0; i < dtiff.getTotalRows(); ++i) {
		DataTableRow* row = dtiff.getRow(i);

		String type;
		int value;
		row->getValue(0, type);
		row->getValue(1, value);
		defaultXpLimits.put(type, value);

		debug() << type << ": " << value;
	}
}

void SkillManager::addAbility(PlayerObject* ghost, const String& abilityName, bool notifyClient) {
	Ability* ability = abilityMap.get(abilityName);

	if (ability != nullptr) {
		ghost->addAbility(ability, notifyClient);

		if (abilityName == "admin" && ghost->hasGodMode()) {
			ManagedReference<CreatureObject*> player =
					ghost->getParent().get().castTo<CreatureObject*>();
			PersonalJediTrials::Manager::instance().notifyAdminModeActivated(player);
		}
	}
}

void SkillManager::removeAbility(PlayerObject* ghost, const String& abilityName, bool notifyClient) {
	Ability* ability = abilityMap.get(abilityName);

	if (ability != nullptr)
		ghost->removeAbility(ability, notifyClient);
}

void SkillManager::addAbilities(PlayerObject* ghost, const Vector<String>& abilityNames, bool notifyClient) {
	Vector<Ability*> abilities;
	bool grantsAdmin = false;

	for (int i = 0; i < abilityNames.size(); ++i) {
		const String& abilityName = abilityNames.get(i);

		Ability* ability = abilityMap.get(abilityName);

		if (ability != nullptr && !ghost->hasAbility(abilityName)) {
			abilities.add(ability);
			grantsAdmin = grantsAdmin || abilityName == "admin";
		}
	}

	ghost->addAbilities(abilities, notifyClient);

	if (grantsAdmin && ghost->hasGodMode()) {
		ManagedReference<CreatureObject*> player =
				ghost->getParent().get().castTo<CreatureObject*>();
		PersonalJediTrials::Manager::instance().notifyAdminModeActivated(player);
	}
}

void SkillManager::removeAbilities(PlayerObject* ghost, const Vector<String>& abilityNames, bool notifyClient) {
	Vector<Ability*> abilities;

	for (int i = 0; i < abilityNames.size(); ++i) {
		const String& abilityName = abilityNames.get(i);

		Ability* ability = abilityMap.get(abilityName);

		if (ability != nullptr && ghost->hasAbility(abilityName))
			abilities.add(ability);
	}

	ghost->removeAbilities(abilities, notifyClient);
}

/*bool SkillManager::checkPrerequisiteSkill(const String& skillName, CreatureObject* creature) {
	return true;
}*/

bool SkillManager::awardSkill(const String& skillName, CreatureObject* creature, bool notifyClient, bool awardRequiredSkills, bool noXpRequired, bool bypassPadawanProfessionLock) {
	auto skill = skillMap.get(skillName.hashCode());

	if (skill == nullptr)
		return false;

	Locker locker(creature);
	if (isUnavailableLegacyJediSkill(skillName, creature)) {
		creature->sendSystemMessage("@custom_knight_frs:retired_progression_unavailable");
		return false;
	}

	//Check for required skills.
	auto requiredSkills = skill->getSkillsRequired();
	for (int i = 0; i < requiredSkills->size(); ++i) {
		const String& requiredSkillName = requiredSkills->get(i);
		auto requiredSkill = skillMap.get(requiredSkillName.hashCode());

		if (requiredSkill == nullptr)
			continue;

		if (awardRequiredSkills)
			awardSkill(requiredSkillName, creature, notifyClient, awardRequiredSkills, noXpRequired, bypassPadawanProfessionLock);

		if (!creature->hasSkill(requiredSkillName))
			return false;
	}

	if (!canLearnSkill(skillName, creature, noXpRequired, bypassPadawanProfessionLock)) {
		return false;
	}

	//Check for precluded skills.
	auto skillsPrecluded = skill->getSkillsPrecluded();
	for (int i = 0; i < skillsPrecluded->size(); ++i) {
		const String& precludedSkillName = skillsPrecluded->get(i);
		Skill* precludedSkill = skillMap.get(precludedSkillName.hashCode());

		if (precludedSkill == NULL) {
			continue;
		}

		if (creature->hasSkill(precludedSkillName)) {
			return false;
		}
	}


	//If they already have the skill, then return true.
	if (creature->hasSkill(skill->getSkillName()))
		return true;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

	if (ghost != nullptr) {
		// Forced/server awards do not consume the player's ordinary skill-point
		// budget; they are progression grants rather than trainer purchases.
		if (!noXpRequired)
			ghost->addSkillPoints(-getEffectiveSkillPointCost(skill));

		//Witdraw experience.
		if (!noXpRequired) {
			ghost->addExperience(skill->getXpType(), -getEffectiveSkillXpCost(skill), true);
		}

		creature->addSkill(skill, notifyClient);

		// Only Padawan Masters earned after this overhaul receive the forward-lock
		// marker. Existing Masters are deliberately grandfathered and left alone.
		if (skillName == "jedi_padawan_master")
			ghost->setScreenPlayData("CustomJediUnlock", "padawanMasterMigrationClass", "post");

		// Only an ordinary XP/skill-point purchase is a legitimate first-time
		// Attunement accomplishment. Character Builder, admin/system grants and
		// recursively forced prerequisites all use one or both exclusion flags.
		if (!noXpRequired && !awardRequiredSkills)
			JediManager::instance()->notifyCustomSkillLearned(creature, skill->getSkillName());

		//Add skill modifiers
		auto skillModifiers = skill->getSkillModifiers();

		for (int i = 0; i < skillModifiers->size(); ++i) {
			auto entry = &skillModifiers->elementAt(i);
			creature->addSkillMod(SkillModManager::SKILLBOX, entry->getKey(), entry->getValue(), notifyClient);

		}

		//Add abilities
		auto abilityNames = skill->getAbilities();
		addAbilities(ghost, *abilityNames, notifyClient);
		if (skill->isGodOnly()) {
			for (int i = 0; i < abilityNames->size(); ++i) {
				const String& ability = abilityNames->get(i);
				StringIdChatParameter params;
				params.setTU(ability);
				params.setStringId("ui", "skill_command_acquired_prose");

				creature->sendSystemMessage(params);
			}
		}

		//Add draft schematic groups
		auto schematicsGranted = skill->getSchematicsGranted();
		SchematicMap::instance()->addSchematics(ghost, *schematicsGranted, notifyClient);

		//Update maximum experience.
		updateXpLimits(ghost);


		// Update Force Power Max.
		ghost->recalculateForcePower();

		ManagedReference<PlayerManager*> playerManager = creature->getZoneServer()->getPlayerManager();

		if (skillName.contains("master")) {
			if (playerManager != nullptr) {
				const Badge* badge = BadgeList::instance()->get(skillName);

				if (badge == nullptr && skillName == "crafting_shipwright_master") {
					badge = BadgeList::instance()->get("crafting_shipwright");
				}

				if (badge != nullptr) {
					playerManager->awardBadge(ghost, badge);
				}
			}
		}

		const SkillList* list = creature->getSkillList();

		int totalSkillPointsWasted = 250;

		for (int i = 0; i < list->size(); ++i) {
			Skill* skill = list->get(i);

			totalSkillPointsWasted -= getEffectiveSkillPointCost(skill);
		}

		if (!noXpRequired && ghost->getSkillPoints() != totalSkillPointsWasted) {
			creature->error("skill points mismatch calculated: " + String::valueOf(totalSkillPointsWasted) + " found: " + String::valueOf(ghost->getSkillPoints()));
			ghost->setSkillPoints(totalSkillPointsWasted);
		}

		if (playerManager != nullptr) {
			creature->setLevel(playerManager->calculatePlayerLevel(creature));
		}

		if (skill->getSkillName().contains("force_sensitive") && skill->getSkillName().contains("_04"))
			JediManager::instance()->onFSTreeCompleted(creature, skill->getSkillName());

		MissionManager* missionManager = creature->getZoneServer()->getMissionManager();

		if (skill->getSkillName() == "combat_bountyhunter_investigation_03"){
			if (missionManager != NULL)
				missionManager->addPlayerToBountyList(creature->getObjectID(), ghost->calculateBhReward());
		}

		// Bounty hunters get free access to healing (Medic) and Ranger abilities as soon as they enter the profession.
		if (skill->getSkillName() == "combat_bountyhunter_novice") {
			awardSkill("science_medic_master", creature, notifyClient, true, true);
			awardSkill("outdoors_ranger_master", creature, notifyClient, true, true);
		}

		// Master Tailors can craft the Jedi Padawan and Jedi Knight robes - these schematics
		// aren't part of the baked skills.iff schematicsGranted list, so grant them here.
		if (skill->getSkillName() == "crafting_tailor_master") {
			Vector<String> jediRobeSchematics;
			jediRobeSchematics.add("object/draft_schematic/clothing/clothing_robe_jedi_padawan.iff");
			jediRobeSchematics.add("object/draft_schematic/clothing/clothing_robe_jedi_knight.iff");

			SchematicMap::instance()->addSchematics(ghost, jediRobeSchematics, notifyClient);
		}

		// Verified custom weapons are permanent Master Weaponsmith schematics.
		if (skill->getSkillName() == "crafting_weaponsmith_master") {
			Vector<String> customWeapons;
			customWeapons.add("object/draft_schematic/weapon/carbine_proton.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_alliance_needler.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_charric.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_kun_massassi.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_republic_sfor.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_dc15.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_proton.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_geo_drill.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_ld1.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_massassi_ink.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_tc22_blaster.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_dp23.iff");
			customWeapons.add("object/draft_schematic/weapon/pistol_heroic_sd.iff");
			customWeapons.add("object/draft_schematic/weapon/pistol_intimidator.iff");
			customWeapons.add("object/draft_schematic/weapon/pistol_renegade.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_p41_splitjaw.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_p42_hexmaw.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_p43_thunderclap.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_c42_cyclone.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_c43_rackhound.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_r41_dreadwake.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_r42_tempest.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_r43_ironclap.iff");

			for (int i = 0; i < customWeapons.size(); ++i) {
				DraftSchematic* schematic = SchematicMap::instance()->get(customWeapons.get(i).hashCode());

				if (schematic != nullptr && !ghost->hasSchematic(schematic))
					ghost->addRewardedSchematic(schematic, SchematicList::QUEST, -1, notifyClient);
			}
		}

		// The Force Resonance Harvester is a permanent Master Architect schematic.
		if (skill->getSkillName() == "crafting_architect_master") {
			Vector<String> schematics;
			getForceResonanceHarvesterSchematics(schematics);
			for (int i = 0; i < schematics.size(); ++i) {
				DraftSchematic* schematic = SchematicMap::instance()->get(schematics.get(i).hashCode());
				if (schematic != nullptr && !ghost->hasSchematic(schematic))
					ghost->addRewardedSchematic(schematic, SchematicList::QUEST, -1, notifyClient);
			}
		}

		if (skill->getSkillName() == "force_title_jedi_novice" && ghost->getJediState() < 1)
			ghost->setJediState(1, notifyClient);

		if (skill->getSkillName() == "force_title_jedi_rank_02") {
			if (ghost->getJediState() < 2)
				ghost->setJediState(2, notifyClient);

			addAbility(ghost, "findmytrainer", notifyClient);
		} else if (skill->getSkillName().contains("jedi")) {
			if (missionManager != nullptr)
				missionManager->updatePlayerBountyReward(creature->getObjectID(), ghost->calculateBhReward());
		} else if (skill->getSkillName().contains("squadleader")) {
			Reference<GroupObject*> group = creature->getGroup();

			if (group != nullptr && group->getLeader() == creature) {
				Core::getTaskManager()->executeTask([group] () {
					Locker locker(group);

					group->removeGroupModifiers();
					group->addGroupModifiers();
				}, "UpdateGroupModsLambda");
			}
		}
	}

	/// Update client with new values for things like Terrain Negotiation
	CreatureObjectDeltaMessage4* msg4 = new CreatureObjectDeltaMessage4(creature);
	msg4->updateAccelerationMultiplierBase();
	msg4->updateAccelerationMultiplierMod();
	msg4->updateSpeedMultiplierBase();
	msg4->updateSpeedMultiplierMod();
	msg4->updateRunSpeed();
	msg4->updateTerrainNegotiation();
	msg4->close();
	creature->sendMessage(msg4);

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);

	return true;
}

void SkillManager::removeSkillRelatedMissions(CreatureObject* creature, Skill* skill) {
	if(skill->getSkillName().hashCode() == STRING_HASHCODE("combat_bountyhunter_investigation_03")) {
		ManagedReference<ZoneServer*> zoneServer = creature->getZoneServer();
		if(zoneServer != nullptr) {
			ManagedReference<MissionManager*> missionManager = zoneServer->getMissionManager();
			if(missionManager != nullptr) {
				missionManager->failPlayerBountyMission(creature->getObjectID());
			}
		}
	}
}

bool SkillManager::surrenderSkill(const String& skillName, CreatureObject* creature, bool notifyClient, bool checkFrs) {
	Skill* skill = skillMap.get(skillName.hashCode());

	if (skill == nullptr)
		return false;

	Locker locker(creature);

	//If they have already surrendered the skill, then return true.
	if (!creature->hasSkill(skill->getSkillName()))
		return true;

	const SkillList* skillList = creature->getSkillList();

	for (int i = 0; i < skillList->size(); ++i) {
		Skill* checkSkill = skillList->get(i);

		if (checkSkill->isRequiredSkillOf(skill))
			return false;
	}

	if (skillName.beginsWith("force_") && !(JediManager::instance()->canSurrenderSkill(creature, skillName)))
		return false;

	removeSkillRelatedMissions(creature, skill);

	creature->removeSkill(skill, notifyClient);

	//Remove skill modifiers
	auto skillModifiers = skill->getSkillModifiers();

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

	for (int i = 0; i < skillModifiers->size(); ++i) {
		auto entry = &skillModifiers->elementAt(i);
		creature->removeSkillMod(SkillModManager::SKILLBOX, entry->getKey(), entry->getValue(), notifyClient);

	}

	if (ghost != nullptr) {
		//Give the player the used skill points back.
		ghost->addSkillPoints(getEffectiveSkillPointCost(skill));

		//Remove abilities but only if the creature doesn't still have a skill that grants the
		//ability.  Some abilities are granted by multiple skills. For example Dazzle for dancers
		//and musicians.
		auto skillAbilities = skill->getAbilities();
		if (skillAbilities->size() > 0) {
			SortedVector<String> abilitiesLost;
			for (int i = 0; i < skillAbilities->size(); i++) {
				abilitiesLost.put(skillAbilities->get(i));
			}
			for (int i = 0; i < skillList->size(); i++) {
				Skill* remainingSkill = skillList->get(i);
				auto remainingAbilities = remainingSkill->getAbilities();
				for(int j = 0; j < remainingAbilities->size(); j++) {
					if (abilitiesLost.contains(remainingAbilities->get(j))) {
						abilitiesLost.drop(remainingAbilities->get(j));
						if (abilitiesLost.size() == 0) {
							break;
						}
					}
				}
			}
			if (abilitiesLost.size() > 0) {
				removeAbilities(ghost, abilitiesLost, notifyClient);
				if (skillName.beginsWith("jedi_")) {
					for (const char* ability : {"formSoresu","formDjemSo","formAtaru","ataruLeap","forceRage","forceFocus","forceSurge"}) {
						if (!ghost->hasAbility(ability)) creature->removeBuff(String(ability).toLowerCase().hashCode());
					}
					if (!ghost->hasAbility("forceStealth3") && !creature->checkCooldownRecovery("jediDisguiseActive")) {
						creature->updateCooldownTimer("jediDisguiseActive",0);
						creature->broadcastPvpStatusBitmask();
					}
				}
			}
		}

		//Remove draft schematic groups
		auto schematicsGranted = skill->getSchematicsGranted();
		SchematicMap::instance()->removeSchematics(ghost, *schematicsGranted, notifyClient);

		if (skill->getSkillName() == "crafting_weaponsmith_master") {
			Vector<String> customWeapons;
			customWeapons.add("object/draft_schematic/weapon/carbine_proton.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_alliance_needler.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_charric.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_kun_massassi.iff");
			customWeapons.add("object/draft_schematic/weapon/carbine_republic_sfor.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_dc15.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_proton.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_geo_drill.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_ld1.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_massassi_ink.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_tc22_blaster.iff");
			customWeapons.add("object/draft_schematic/weapon/rifle_dp23.iff");
			customWeapons.add("object/draft_schematic/weapon/pistol_heroic_sd.iff");
			customWeapons.add("object/draft_schematic/weapon/pistol_intimidator.iff");
			customWeapons.add("object/draft_schematic/weapon/pistol_renegade.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_p41_splitjaw.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_p42_hexmaw.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_p43_thunderclap.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_c42_cyclone.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_c43_rackhound.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_r41_dreadwake.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_r42_tempest.iff");
			customWeapons.add("object/draft_schematic/weapon/vlu_r43_ironclap.iff");

			for (int i = 0; i < customWeapons.size(); ++i) {
				DraftSchematic* schematic = SchematicMap::instance()->get(customWeapons.get(i).hashCode());

				if (schematic != nullptr && ghost->hasSchematic(schematic))
					ghost->removeRewardedSchematic(schematic, notifyClient);
			}
		}

		if (skill->getSkillName() == "crafting_architect_master") {
			Vector<String> schematics;
			getForceResonanceHarvesterSchematics(schematics);
			for (int i = 0; i < schematics.size(); ++i) {
				DraftSchematic* schematic = SchematicMap::instance()->get(schematics.get(i).hashCode());
				if (schematic != nullptr && ghost->hasSchematic(schematic))
					ghost->removeRewardedSchematic(schematic, notifyClient);
			}
		}

		//Update maximum experience.
		updateXpLimits(ghost);

		FrsManager* frsManager = creature->getZoneServer()->getFrsManager();

		if (checkFrs && frsManager->isFrsEnabled()) {
			frsManager->handleSkillRevoked(creature, skillName);
		}

		/// Update Force Power Max
		ghost->recalculateForcePower();

		const SkillList* list = creature->getSkillList();

		int totalSkillPointsWasted = 250;

		for (int i = 0; i < list->size(); ++i) {
			Skill* skill = list->get(i);

			totalSkillPointsWasted -= getEffectiveSkillPointCost(skill);
		}

		if (ghost->getSkillPoints() != totalSkillPointsWasted) {
			creature->error("skill points mismatch calculated: " + String::valueOf(totalSkillPointsWasted) + " found: " + String::valueOf(ghost->getSkillPoints()));
			ghost->setSkillPoints(totalSkillPointsWasted);
		}

		ManagedReference<PlayerManager*> playerManager = creature->getZoneServer()->getPlayerManager();
		if (playerManager != nullptr) {
			creature->setLevel(playerManager->calculatePlayerLevel(creature));
		}

		MissionManager* missionManager = creature->getZoneServer()->getMissionManager();

		if (skill->getSkillName() == "combat_bountyhunter_investigation_03"){
			if (missionManager != NULL) {
				if (creature->getScreenPlayState("deathBounty") > 0 ||
						creature->getScreenPlayState("playerFundedBounty") > 0 ||
						creature->hasSkill("combat_bountyhunter_investigation_03"))
					missionManager->updatePlayerBountyReward(creature->getObjectID(), ghost->calculateBhReward());
				else
					missionManager->removePlayerFromBountyList(creature->getObjectID());
			}
		}

		if (skill->getSkillName() == "force_title_jedi_rank_02") {
			removeAbility(ghost, "findmytrainer", notifyClient);

			if (missionManager != nullptr) {
				if (creature->getScreenPlayState("deathBounty") > 0 ||
						creature->getScreenPlayState("playerFundedBounty") > 0 ||
						creature->hasSkill("combat_bountyhunter_investigation_03"))
					missionManager->updatePlayerBountyReward(creature->getObjectID(), ghost->calculateBhReward());
				else
					missionManager->removePlayerFromBountyList(creature->getObjectID());
			}
		} else if (skill->getSkillName().contains("force_discipline")) {
			if (missionManager != nullptr)
				missionManager->updatePlayerBountyReward(creature->getObjectID(), ghost->calculateBhReward());
		} else if (skill->getSkillName().contains("squadleader")) {
			Reference<GroupObject*> group = creature->getGroup();

			if (group != nullptr && group->getLeader() == creature) {
				Core::getTaskManager()->executeTask([group] () {
					Locker locker(group);

					group->removeGroupModifiers();

					if (group->hasSquadLeader())
						group->addGroupModifiers();
				}, "UpdateGroupModsLambda2");
			}
		}
	}

	/// Update client with new values for things like Terrain Negotiation
	CreatureObjectDeltaMessage4* msg4 = new CreatureObjectDeltaMessage4(creature);
	msg4->updateAccelerationMultiplierBase();
	msg4->updateAccelerationMultiplierMod();
	msg4->updateSpeedMultiplierBase();
	msg4->updateSpeedMultiplierMod();
	msg4->updateRunSpeed();
	msg4->updateTerrainNegotiation();
	msg4->close();
	creature->sendMessage(msg4);

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);
	JediManager::instance()->onSkillRevoked(creature, skill);

	return true;
}

void SkillManager::surrenderAllSkills(CreatureObject* creature, bool notifyClient, bool removeForceProgression) {
	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

	const SkillList* skillList = creature->getSkillList();

	Vector<String> listOfNames;
	skillList->getStringList(listOfNames);
	SkillList copyOfList;

	copyOfList.loadFromNames(listOfNames);

	for (int i = 0; i < copyOfList.size(); i++) {
		Skill* skill = copyOfList.get(i);

		if (getEffectiveSkillPointCost(skill) >= 0) {
			if (!removeForceProgression and (skill->getSkillName().contains("force_") || skill->getSkillName().contains("jedi_")))
				continue;

			if (skill->getSkillName().contains("admin_"))
				continue;

			removeSkillRelatedMissions(creature, skill);

			creature->removeSkill(skill, notifyClient);

			//Remove skill modifiers
			auto skillModifiers = skill->getSkillModifiers();

			for (int i = 0; i < skillModifiers->size(); ++i) {
				auto entry = &skillModifiers->elementAt(i);
				creature->removeSkillMod(SkillModManager::SKILLBOX, entry->getKey(), entry->getValue(), notifyClient);
			}

			if (ghost != nullptr) {
				//Give the player the used skill points back.
				ghost->addSkillPoints(getEffectiveSkillPointCost(skill));

				//Remove abilities
				auto abilityNames = skill->getAbilities();
				removeAbilities(ghost, *abilityNames, notifyClient);

				//Remove draft schematic groups
				auto schematicsGranted = skill->getSchematicsGranted();
				SchematicMap::instance()->removeSchematics(ghost, *schematicsGranted, notifyClient);
				JediManager::instance()->onSkillRevoked(creature, skill);
			}
		}
	}

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);

	if (ghost != nullptr) {
		//Update maximum experience.
		updateXpLimits(ghost);

		/// update force
		ghost->recalculateForcePower();
	}

	ManagedReference<PlayerManager*> playerManager = creature->getZoneServer()->getPlayerManager();
	if (playerManager != nullptr) {
		creature->setLevel(playerManager->calculatePlayerLevel(creature));
	}

	MissionManager* missionManager = creature->getZoneServer()->getMissionManager();
	if (missionManager != nullptr) {
		if (creature->getScreenPlayState("deathBounty") > 0 ||
				creature->getScreenPlayState("playerFundedBounty") > 0)
			missionManager->updatePlayerBountyReward(creature->getObjectID(), ghost->calculateBhReward());
		else
			missionManager->removePlayerFromBountyList(creature->getObjectID());
	}

	Reference<GroupObject*> group = creature->getGroup();

	if (group != nullptr && group->getLeader() == creature) {
		Core::getTaskManager()->executeTask([group] () {
			Locker locker(group);

			group->removeGroupModifiers();
		}, "UpdateGroupModsLambda3");
	}
}

void SkillManager::awardDraftSchematics(Skill* skill, PlayerObject* ghost, bool notifyClient) {
	if (ghost != nullptr) {
		//Add draft schematic groups
		auto schematicsGranted = skill->getSchematicsGranted();
		SchematicMap::instance()->addSchematics(ghost, *schematicsGranted, notifyClient);
	}
}

void SkillManager::updateXpLimits(PlayerObject* ghost) {
	if (ghost == nullptr || !ghost->isPlayerObject()) {
		return;
	}

	VectorMap<String, int>* xpTypeCapList = ghost->getXpTypeCapList();
	xpTypeCapList->removeAll();

	//Iterate over the player skills and update xp limits accordingly.
	ManagedReference<CreatureObject*> player = ghost->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();

	if(player == nullptr)
		return;

	const SkillList* playerSkillBoxList = player->getSkillList();

	for(int i = 0; i < playerSkillBoxList->size(); ++i) {
		Skill* skillBox = playerSkillBoxList->get(i);

		if (skillBox == nullptr || skillBox->getXpCap() == 0)
			continue;

		if (!xpTypeCapList->contains(skillBox->getXpType())) {
			xpTypeCapList->put(skillBox->getXpType(), skillBox->getXpCap());
		} else if (xpTypeCapList->get(skillBox->getXpType()) < skillBox->getXpCap()) {
			xpTypeCapList->get(skillBox->getXpType()) = skillBox->getXpCap();
		}
	}

	//Add defaults when no skill box caps exist
	for (int i = 0; i < defaultXpLimits.size(); ++i) {
		String xpType = defaultXpLimits.elementAt(i).getKey();
		int xpLimit = defaultXpLimits.elementAt(i).getValue();

		if (!xpTypeCapList->contains(xpType))
			xpTypeCapList->put(xpType, xpLimit);
	}

	// Core3 serializes XP and its caps as signed 32-bit integers. Use a ceiling
	// close to that storage limit for every XP type, which is effectively
	// unlimited in normal play while leaving arithmetic headroom.
	static constexpr int UNLIMITED_XP_CAP = 2000000000;
	for (int i = 0; i < xpTypeCapList->size(); ++i)
		xpTypeCapList->elementAt(i).getValue() = UNLIMITED_XP_CAP;

	// Include dynamically introduced XP types that are already on the player,
	// even when they are absent from the stock xp_limits table.
	DeltaVectorMap<String, int>* experienceList = ghost->getExperienceList();

	for (int i = 0; i < experienceList->size(); ++i) {
		String xpType = experienceList->getKeyAt(i);
		if (!xpTypeCapList->contains(xpType))
			xpTypeCapList->put(xpType, UNLIMITED_XP_CAP);

		if (experienceList->get(xpType) > xpTypeCapList->get(xpType)) {
			ghost->addExperience(xpType, xpTypeCapList->get(xpType) - experienceList->get(xpType), true);
		}
	}
}

bool SkillManager::isPadawanMasterAllowedSkill(const Skill* skill) const {
	if (skill == nullptr)
		return true;

	const String& skillName = skill->getSkillName();

	// These are the only player-facing progression families retained after
	// Padawan Master. The entire Politician chain is intentionally preserved so
	// Jedi mayors keep every prerequisite and city-management ability.
	if (skillName == "jedi" || skillName.beginsWith("jedi_") ||
		skillName == "force_sensitive" || skillName.beginsWith("force_sensitive_") ||
		skillName == "force_rank" || skillName.beginsWith("force_rank_") ||
		skillName == "force_title" || skillName.beginsWith("force_title_") ||
		skillName == "force_discipline" || skillName.beginsWith("force_discipline_") ||
		skillName == "social_politician" || skillName.beginsWith("social_politician_"))
		return true;

	// Required species, language, common, utility and administrator skills are
	// infrastructure rather than ordinary professions. God-only skills are also
	// retained; they cannot be learned through normal player training.
	if (skill->isGodOnly() || skill->isHidden() || skillName == "common_knowledge" ||
		skillName == "species" || skillName.beginsWith("species_") ||
		skillName == "social_language" || skillName.beginsWith("social_language_") ||
		skillName == "utility" || skillName.beginsWith("utility_") ||
		skillName.beginsWith("admin_"))
		return true;

	return false;
}

int SkillManager::getPadawanOrdinarySkillPointsUsed(CreatureObject* creature) const {
	if (creature == nullptr)
		return 0;

	const SkillList* skills = creature->getSkillList();
	int used = 0;

	for (int i = 0; i < skills->size(); ++i) {
		Skill* skill = skills->get(i);
		if (skill != nullptr && !isPadawanMasterAllowedSkill(skill))
			used += Math::max(0, skill->getSkillPointsRequired());
	}

	return used;
}

bool SkillManager::hasPadawanProhibitedSkills(CreatureObject* creature) const {
	if (creature == nullptr)
		return false;

	const SkillList* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		if (!isPadawanMasterAllowedSkill(skills->get(i)))
			return true;
	}

	return false;
}

void SkillManager::reconcileAbilitiesFromLearnedSkills(CreatureObject* creature, PlayerObject* ghost,
		const Vector<String>& controlledAbilities) {
	if (creature == nullptr || ghost == nullptr)
		return;

	const SkillList* learnedSkills = creature->getSkillList();
	for (int abilityIndex = 0; abilityIndex < controlledAbilities.size(); ++abilityIndex) {
		const String& abilityName = controlledAbilities.get(abilityIndex);
		bool shouldHaveAbility = false;

		for (int skillIndex = 0; skillIndex < learnedSkills->size() && !shouldHaveAbility; ++skillIndex) {
			Skill* learned = learnedSkills->get(skillIndex);
			const Vector<String>* abilities = learned == nullptr ? nullptr : learned->getAbilities();
			shouldHaveAbility = abilities != nullptr && abilities->contains(abilityName);
		}

		if (shouldHaveAbility && !ghost->hasAbility(abilityName))
			addAbility(ghost, abilityName, false);
		else if (!shouldHaveAbility && ghost->hasAbility(abilityName))
			removeAbility(ghost, abilityName, false);
	}
}

void SkillManager::grantFrsRankEightForceRun(CreatureObject* creature) {
	if (creature == nullptr)
		return;
	auto ghost = creature->getPlayerObject();
	if (ghost == nullptr || ghost->hasAbility("forceRun3"))
		return;
	const auto* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		Skill* skill = skills->get(i);
		if (skill == nullptr)
			continue;
		const String& name = skill->getSkillName();
		if ((name == "force_rank_light_rank_08" || name == "force_rank_dark_rank_08") &&
				skill->getAbilities()->contains("forceRun3")) {
			addAbility(ghost, "forceRun3", false);
			return;
		}
	}
}

void SkillManager::migratePadawanTreeOverhaul(CreatureObject* creature) {
	if (creature == nullptr || !creature->hasSkill("jedi_padawan_novice"))
		return;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
	if (ghost == nullptr || ghost->getScreenPlayData("CustomJediUnlock", "padawanTreeOverhaulVersion") == "2")
		return;

	// Reconcile commands from every redesigned box already owned. Ability lists
	// are de-duplicated by PlayerObject, making this safe for later Jedi who also
	// receive one of these commands from another legitimate skill.
	const SkillList* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr && learned->getSkillName().beginsWith("jedi_padawan_"))
			addAbilities(ghost, *learned->getAbilities(), false);
	}

	Vector<String> movedPadawanAbilities;
	movedPadawanAbilities.add("animalScare");
	movedPadawanAbilities.add("animalCalm");
	movedPadawanAbilities.add("animalAttack");
	movedPadawanAbilities.add("jediMindTrick");
	movedPadawanAbilities.add("forceSpeed1");
	movedPadawanAbilities.add("forceResistDisease");
	movedPadawanAbilities.add("forceResistPoison");
	movedPadawanAbilities.add("cert_onehandlightsaber_gen1");
	movedPadawanAbilities.add("cert_onehandlightsaber_gen2");
	reconcileAbilitiesFromLearnedSkills(creature, ghost, movedPadawanAbilities);

	// These two modifiers are entirely new at Padawan Master; seed them before
	// the normal verifier recomputes every changed Padawan modifier from the
	// authoritative skill definitions.
	if (creature->hasSkill("jedi_padawan_master")) {
		creature->addSkillMod(SkillModManager::SKILLBOX, "knockdown_defense", 75, false);
		creature->addSkillMod(SkillModManager::SKILLBOX, "posture_change_down_defense", 75, false);
	}

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);

	// Remove the old accelerated Padawan saber groups, then rebuild schematic
	// access from every skill the character actually owns under the new data.
	Vector<String> retiredPadawanSaberGroups;
	for (int generation = 1; generation <= 5; ++generation)
		retiredPadawanSaberGroups.add(String("craftSaberOneHand") + String::valueOf(generation));
	SchematicMap::instance()->removeSchematics(ghost, retiredPadawanSaberGroups, false);
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr)
			awardDraftSchematics(learned, ghost, false);
	}

	ghost->recalculateForcePower();
	ghost->setScreenPlayData("CustomJediUnlock", "padawanTreeOverhaulVersion", "2");
}

void SkillManager::migrateJourneymanTreeOverhaul(CreatureObject* creature) {
	if (creature == nullptr || (!creature->hasSkill("jedi_light_side_journeyman_novice") &&
			!creature->hasSkill("jedi_dark_side_journeyman_novice")))
		return;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
	if (ghost == nullptr || ghost->getScreenPlayData("CustomJediUnlock", "journeymanTreeOverhaulVersion") == "2")
		return;

	// Rebuild the commands, modifiers and schematics held by existing Jedi from
	// the same authoritative overrides used for newly trained boxes.
	const SkillList* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr && (learned->getSkillName().beginsWith("jedi_light_side_journeyman_") ||
				learned->getSkillName().beginsWith("jedi_dark_side_journeyman_")))
			addAbilities(ghost, *learned->getAbilities(), false);
	}

	Vector<String> movedJourneymanAbilities;
	movedJourneymanAbilities.add("forceArmor1");
	movedJourneymanAbilities.add("forceShield1");
	movedJourneymanAbilities.add("forceSpeed2");
	movedJourneymanAbilities.add("transferForce");
	movedJourneymanAbilities.add("forceIntimidate1");
	movedJourneymanAbilities.add("forceChoke");
	movedJourneymanAbilities.add("forceArmor2");
	movedJourneymanAbilities.add("forceShield2");
	movedJourneymanAbilities.add("forceLightningCone1");
	movedJourneymanAbilities.add("totalHealSelf");
	movedJourneymanAbilities.add("forceWeaken1");
	movedJourneymanAbilities.add("cert_onehandlightsaber_gen3");
	movedJourneymanAbilities.add("cert_onehandlightsaber_gen4");
	movedJourneymanAbilities.add("cert_twohandlightsaber_gen1");
	movedJourneymanAbilities.add("cert_twohandlightsaber_gen2");
	movedJourneymanAbilities.add("cert_twohandlightsaber_gen3");
	reconcileAbilitiesFromLearnedSkills(creature, ghost, movedJourneymanAbilities);

	// These modifiers are new at Journeyman Master. Seed them before the normal
	// verifier recalculates the complete SKILLBOX group from authoritative data;
	// compareMods corrects an existing value but does not create a missing key.
	if (creature->hasSkill("jedi_light_side_journeyman_master") ||
			creature->hasSkill("jedi_dark_side_journeyman_master")) {
		creature->addSkillMod(SkillModManager::SKILLBOX, "lightsaber_toughness", 50, false);
		creature->addSkillMod(SkillModManager::SKILLBOX, "knockdown_defense", 50, false);
		creature->addSkillMod(SkillModManager::SKILLBOX, "posture_change_down_defense", 50, false);
	}

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);

	Vector<String> retiredJourneymanSaberGroups;
	for (int generation = 1; generation <= 5; ++generation)
		retiredJourneymanSaberGroups.add(String("craftSaberTwoHand") + String::valueOf(generation));
	SchematicMap::instance()->removeSchematics(ghost, retiredJourneymanSaberGroups, false);
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr)
			awardDraftSchematics(learned, ghost, false);
	}

	ghost->recalculateForcePower();
	ghost->setScreenPlayData("CustomJediUnlock", "journeymanTreeOverhaulVersion", "2");
}

void SkillManager::reconcileJediDisciplines(CreatureObject* creature) {
	auto ghost = creature->getPlayerObject();
	if (!ghost || !creature->hasSkill("jedi_padawan_novice") ||
			ghost->getScreenPlayData("JediDisciplines", "revision") == "1") return;
	const auto* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		auto skill = skills->get(i);
		if (!skill || !skill->getSkillName().beginsWith("jedi_")) continue;
		addAbilities(ghost,*skill->getAbilities(),false);
		awardDraftSchematics(skill,ghost,false);
	}
	SkillModManager::instance()->verifySkillBoxSkillMods(creature,true);
	ghost->recalculateForcePower();
	ghost->setScreenPlayData("JediDisciplines", "revision", "1");
}

void SkillManager::migrateMasterTreeOverhaul(CreatureObject* creature) {
	if (creature == nullptr || (!creature->hasSkill("jedi_light_side_master_novice") &&
			!creature->hasSkill("jedi_dark_side_master_novice")))
		return;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
	if (ghost == nullptr || ghost->getScreenPlayData("CustomJediUnlock", "masterTreeOverhaulVersion") == "1")
		return;

	const SkillList* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr && (learned->getSkillName().beginsWith("jedi_light_side_master_") ||
				learned->getSkillName().beginsWith("jedi_dark_side_master_")))
			addAbilities(ghost, *learned->getAbilities(), false);
	}

	Vector<String> controlledAbilities;
	controlledAbilities.add("forceRun2");
	controlledAbilities.add("forceResistStates");
	controlledAbilities.add("forceKnockdown3");
	controlledAbilities.add("forceIntimidate2");
	controlledAbilities.add("forceLightningCone2");
	controlledAbilities.add("forceWeaken2");
	controlledAbilities.add("totalHealOther");
	controlledAbilities.add("forceSpeed2");
	controlledAbilities.add("forceArmor1");
	controlledAbilities.add("forceArmor2");
	controlledAbilities.add("forceShield1");
	controlledAbilities.add("forceShield2");
	controlledAbilities.add("forceChoke");
	controlledAbilities.add("forceIntimidate1");
	controlledAbilities.add("forceLightningCone1");
	controlledAbilities.add("forceWeaken1");
	controlledAbilities.add("totalHealSelf");
	controlledAbilities.add("cert_onehandlightsaber_gen4");
	controlledAbilities.add("cert_twohandlightsaber_gen4");
	controlledAbilities.add("cert_polearmlightsaber_gen4");
	reconcileAbilitiesFromLearnedSkills(creature, ghost, controlledAbilities);

	// New modifier names must exist in the aggregate SKILLBOX map before the
	// normal verifier can reconcile their exact totals from learned boxes.
	creature->addSkillMod(SkillModManager::SKILLBOX, "intimidate_defense", 1, false);
	if (creature->hasSkill("jedi_light_side_master_force_power_02") ||
			creature->hasSkill("jedi_dark_side_master_force_power_02"))
		creature->addSkillMod(SkillModManager::SKILLBOX, "forceintimidate_accuracy", 1, false);
	if (creature->hasSkill("jedi_light_side_master_novice") || creature->hasSkill("jedi_dark_side_master_novice")) {
		creature->addSkillMod(SkillModManager::SKILLBOX, "knockdown_defense", 1, false);
		creature->addSkillMod(SkillModManager::SKILLBOX, "posture_change_down_defense", 1, false);
	}
	SkillModManager::instance()->verifySkillBoxSkillMods(creature);

	Vector<String> retiredMasterSaberGroups;
	retiredMasterSaberGroups.add("craftSaberOneHand4");
	retiredMasterSaberGroups.add("craftSaberTwoHand4");
	retiredMasterSaberGroups.add("craftSaberPoleArm4");
	SchematicMap::instance()->removeSchematics(ghost, retiredMasterSaberGroups, false);
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr)
			awardDraftSchematics(learned, ghost, false);
	}

	ghost->recalculateForcePower();
	ghost->setScreenPlayData("CustomJediUnlock", "masterTreeOverhaulVersion", "1");
}

void SkillManager::migrateProfessionDefenseOverhaul(CreatureObject* creature) {
	if (creature == nullptr)
		return;

	bool hasAffectedProfession = false;
	const SkillList* skills = creature->getSkillList();
	for (int i = 0; i < skills->size(); ++i) {
		Skill* learned = skills->get(i);
		if (learned != nullptr && (learned->getSkillName().beginsWith("combat_carbine_") ||
				learned->getSkillName().beginsWith("combat_bountyhunter_") ||
				learned->getSkillName().beginsWith("outdoors_squadleader_") ||
				learned->getSkillName().beginsWith("outdoors_ranger_") ||
				learned->getSkillName().beginsWith("outdoors_creaturehandler_") ||
				learned->getSkillName()=="outdoors_bio_engineer_master" ||
				learned->getSkillName().beginsWith("combat_polearm_") ||
				learned->getSkillName().beginsWith("combat_commando_") ||
				learned->getSkillName().beginsWith("combat_smuggler_"))) {
			hasAffectedProfession = true;
			break;
		}
	}

	if (!hasAffectedProfession)
		return;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
	if (ghost == nullptr)
		return;

	if (creature->isPlayerCreature() && creature->hasSkill("outdoors_bio_engineer_master")) {
		Vector<String> groups;
		groups.add("vluBeastSupplies");
		SchematicMap::instance()->addSchematics(ghost, groups, false);
	}

	// Master abilities and persisted aggregate skill modifiers can become stale
	// independently of the learned skill list. Reconcile them on every load;
	// the version marker remains diagnostic rather than suppressing repair.
	if (creature->hasSkill("combat_bountyhunter_master") && !ghost->hasAbility("propellingBoots"))
		addAbility(ghost, "propellingBoots", false);

	// Existing characters persist the aggregate modifier map. Seed only names
	// missing from that map so the verifier can rebuild exact totals from the
	// authoritative skills they currently own without perturbing healthy data.
	SkillModList* skillModList = creature->getSkillModList();
	if (skillModList == nullptr)
		return;

	Vector<String> defensiveModifiers;
	// Reconcile newly granted Commando commands and previously missing modifier
	// names from actual learned boxes, never grant untrained tiers or NPC skills.
	if (creature->isPlayerCreature()) {
		for (int i = 0; i < skills->size(); ++i) {
			Skill* learned = skills->get(i);
			if (learned == nullptr || !(learned->getSkillName().beginsWith("combat_commando_") ||
				learned->getSkillName().beginsWith("combat_bountyhunter_") ||
				learned->getSkillName().beginsWith("combat_polearm_") ||
				learned->getSkillName().beginsWith("outdoors_creaturehandler_"))) continue;
			addAbilities(ghost, *learned->getAbilities(), false);
			const auto* modifiers = learned->getSkillModifiers();
			for (int j = 0; j < modifiers->size(); ++j)
				defensiveModifiers.add(modifiers->elementAt(j).getKey());
		}
	}
	defensiveModifiers.add("melee_defense");
	defensiveModifiers.add("ranged_defense");
	defensiveModifiers.add("dodge");
	defensiveModifiers.add("block");
	defensiveModifiers.add("knockdown_defense");
	defensiveModifiers.add("posture_change_down_defense");
	defensiveModifiers.add("stun_defense");
	defensiveModifiers.add("dizzy_defense");
	defensiveModifiers.add("blind_defense");
	defensiveModifiers.add("intimidate_defense");
	// These generalized offensive modifiers can be absent from existing Rangers'
	// persisted aggregates. Seed the group before exact learned-skill reconciliation.
	if (creature->hasSkill("outdoors_ranger_novice")) {
		defensiveModifiers.add("counterattack");
		defensiveModifiers.add("melee_accuracy");
		defensiveModifiers.add("ranged_accuracy");
		defensiveModifiers.add("melee_speed");
		defensiveModifiers.add("ranged_speed");
	}
	for (int i = 0; i < defensiveModifiers.size(); ++i) {
		const String& modifier = defensiveModifiers.get(i);
		SkillModGroup* skillBoxMods = skillModList->getSkillModGroup(SkillModManager::SKILLBOX);
		if (skillBoxMods == nullptr || !skillBoxMods->contains(modifier))
			creature->addSkillMod(SkillModManager::SKILLBOX, modifier, 1, false);
	}

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);

	if (creature->hasSkill("combat_bountyhunter_master") && !ghost->hasAbility("block_bypass")) {
		addAbility(ghost, "block_bypass", false);
	}

	ghost->setScreenPlayData("VluProfessionBalance", "defenseOverhaulVersion", "3");
}

void SkillManager::migrateRetiredDarkForceWarriorTree(CreatureObject* creature) {
	if (creature == nullptr)
		return;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
	if (ghost == nullptr)
		return;

	// Remove dependent boxes first so the normal surrender path can clean up
	// commands, modifiers, schematics, certifications and Force totals safely.
	Vector<String> retiredSkills;
	retiredSkills.add("frs_post9_dark_master");

	const char* branches[] = {"lightsaber", "healing", "enhancer", "powers"};
	for (int branch = 0; branch < 4; ++branch) {
		for (int rank = 4; rank >= 1; --rank) {
			String skillName = "frs_post9_dark_";
			skillName += branches[branch];
			skillName += rank < 10 ? "_0" : "_";
			skillName += String::valueOf(rank);
			retiredSkills.add(skillName);
		}
	}

	retiredSkills.add("frs_post9_dark_novice");
	retiredSkills.add("frs_post9_dark");

	bool removedAny = false;
	for (int i = 0; i < retiredSkills.size(); ++i) {
		const String& skillName = retiredSkills.get(i);
		if (!creature->hasSkill(skillName))
			continue;

		if (!surrenderSkill(skillName, creature, false, false)) {
			warning() << "Unable to retire Dark Force Warrior skill " << skillName
					<< " from player " << creature->getObjectID();
			return;
		}

		removedAny = true;
	}

	if (isRetiredDarkForceWarriorSkill(ghost->getTitle()))
		ghost->setTitle("", false);

	ghost->setScreenPlayData("VluSkillRetirement", "darkForceWarriorVersion", "1");

	if (removedAny)
		creature->sendSystemMessage("The retired Dark Force Warrior profession and its granted effects have been removed from your character.");
}

bool SkillManager::reconcileEarnedPost9LightAndGen5(CreatureObject* creature, bool notifyClient) {
	if (creature == nullptr || !EarnedFrsState::isEnabledFor(creature))
		return true;

	ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
	if (ghost == nullptr)
		return false;

	// Display-only remnants, not trainable powers. This is safe even when
	// uncertain historical Gen5 evidence correctly defers the tree migration.
	const char* retiredTeachings[] = {"force_warrior_light", "force_warrior_dark"};
	for (const char* name : retiredTeachings) {
		if (ghost->hasAbility(name))
			removeAbility(ghost, name, notifyClient);
	}

	const String legacyGen5Outcome = ghost->getScreenPlayData(
			EarnedFrsState::dataNamespace(), "legacyGen5Entitlement");
	if (legacyGen5Outcome != "0" && legacyGen5Outcome != "1") {
		warning() << "Deferring Light post-9 retirement for player "
				<< creature->getObjectID()
				<< ": legacy Gen5 evidence is not terminal";
		return false;
	}
	const bool provenLegacyGen5 = EarnedFrsState::hasLegacyGen5Entitlement(creature);
	if (legacyGen5Outcome == "1" && !provenLegacyGen5) {
		warning() << "Deferring Light post-9 retirement for player "
				<< creature->getObjectID()
				<< ": legacy Gen5 evidence contradicts current membership";
		return false;
	}

	// Remove dependent boxes first. The standard surrender path removes each
	// box's commands, modifiers, schematics, certifications, and Force totals
	// while preserving grants that are still supplied by another learned box.
	Vector<String> retiredSkills;
	retiredSkills.add("frs_post9_light_master");

	const char* branches[] = {"lightsaber", "healing", "enhancer", "powers"};
	for (int branch = 0; branch < 4; ++branch) {
		for (int rank = 4; rank >= 1; --rank) {
			String skillName = "frs_post9_light_";
			skillName += branches[branch];
			skillName += rank < 10 ? "_0" : "_";
			skillName += String::valueOf(rank);
			retiredSkills.add(skillName);
		}
	}

	retiredSkills.add("frs_post9_light_novice");
	retiredSkills.add("frs_post9_light");

	bool removedAny = false;
	for (int i = 0; i < retiredSkills.size(); ++i) {
		const String& skillName = retiredSkills.get(i);
		if (!creature->hasSkill(skillName))
			continue;

		if (!surrenderSkill(skillName, creature, notifyClient, false)) {
			warning() << "Unable to retire Light post-9 skill " << skillName
					<< " from player " << creature->getObjectID();
			return false;
		}

		removedAny = true;
	}

	for (int i = 0; i < retiredSkills.size(); ++i) {
		if (creature->hasSkill(retiredSkills.get(i)))
			return false;
	}

	if (ghost->getTitle() == "frs_post9_light" ||
			ghost->getTitle().beginsWith("frs_post9_light_"))
		ghost->setTitle("", notifyClient);

	// The same validated capture outcome gates the established Dark cleanup.
	// This must precede the final controlled Gen5 projection because surrendering
	// the old Dark saber box can revoke the grandfathered certifications/groups.
	migrateRetiredDarkForceWarriorTree(creature);
	const SkillList* learnedAfterRetirement = creature->getSkillList();
	for (int i = 0; i < learnedAfterRetirement->size(); ++i) {
		Skill* learned = learnedAfterRetirement->get(i);
		if (learned != nullptr && isRetiredDarkForceWarriorSkill(
				learned->getSkillName()))
			return false;
	}

	// These are deliberately the complete controlled Gen5 allowlist. A stale
	// pre-reset rank-11 skill can repopulate its schematic groups while loading,
	// so this routine is invoked again after final rank projection below.
	Vector<String> gen5Abilities;
	gen5Abilities.add("cert_onehandlightsaber_gen5");
	gen5Abilities.add("cert_twohandlightsaber_gen5");
	gen5Abilities.add("cert_polearmlightsaber_gen5");

	Vector<String> gen5SchematicGroups;
	gen5SchematicGroups.add("craftSaberOneHand5");
	gen5SchematicGroups.add("craftSaberTwoHand5");
	gen5SchematicGroups.add("craftSaberPoleArm5");

	const bool entitled = EarnedFrsState::authoritativeRank(creature) == 11 ||
			provenLegacyGen5;
	if (entitled)
		addAbilities(ghost, gen5Abilities, notifyClient);
	else
		removeAbilities(ghost, gen5Abilities, notifyClient);
	for (int i = 0; i < gen5Abilities.size(); ++i) {
		if (ghost->hasAbility(gen5Abilities.get(i)) != entitled)
			return false;
	}

	// PlayerObject's removal rebuilds from every currently learned skill plus
	// rewarded schematics. This preserves unrelated rewards and limited-use
	// drafts; the entitled projection is then restored from the exact allowlist.
	SchematicMap::instance()->removeSchematics(ghost, gen5SchematicGroups, notifyClient);
	if (entitled)
		SchematicMap::instance()->addSchematics(ghost, gen5SchematicGroups, notifyClient);

	SkillModManager::instance()->verifySkillBoxSkillMods(creature);
	ghost->setScreenPlayData("ForceAscendantSkillRetirement", "post9LightVersion", "1");

	if (removedAny)
		creature->sendSystemMessage("@custom_knight_frs:retired_light_removed");

	return true;
}

bool SkillManager::canLearnSkill(const String& skillName, CreatureObject* creature, bool noXpRequired, bool bypassPadawanProfessionLock) {
	Skill* skill = skillMap.get(skillName.hashCode());

	if (skill == nullptr) {
		return false;
	}

	// The post-9 Dark Force Warrior profession is retired. This authoritative
	// check covers trainers, the profession UI, character builders and direct
	// server awards, including paths that bypass normal XP requirements.
if (isUnavailableLegacyJediSkill(skillName, creature)) {
		creature->sendSystemMessage("@custom_knight_frs:retired_progression_unavailable");
		return false;
	}

	//If they already have the skill, then return false.
	if (creature->hasSkill(skillName)) {
		return false;
	}

	if (!fulfillsSkillPrerequisites(skillName, creature)) {
		return false;
	}

	if (!bypassPadawanProfessionLock) {
		if (skillName == "jedi_padawan_master") {
			const int ordinaryPointsUsed = getPadawanOrdinarySkillPointsUsed(creature);
			if (ordinaryPointsUsed > 0) {
				creature->sendSystemMessage("@custom_knight_frs:padawan_master_skill_points");
				return false;
			}

			if (hasPadawanProhibitedSkills(creature)) {
				creature->sendSystemMessage("@custom_knight_frs:padawan_master_professions");
				return false;
			}
		}

		ManagedReference<PlayerObject*> playerObject = creature->getPlayerObject();
		const bool isNewPadawanMaster = playerObject != nullptr &&
			playerObject->getScreenPlayData("CustomJediUnlock", "padawanMasterMigrationClass") == "post";

		if (creature->hasSkill("jedi_padawan_master") && isNewPadawanMaster && !isPadawanMasterAllowedSkill(skill)) {
			creature->sendSystemMessage("@custom_knight_frs:padawan_master_training_limit");
			return false;
		}
	}

	ManagedReference<PlayerObject* > ghost = creature->getPlayerObject();
	if (ghost != nullptr) {
		//Check if player has enough xp to learn the skill.
		if (!noXpRequired) {
			if (ghost->getExperience(skill->getXpType()) < getEffectiveSkillXpCost(skill)) {
				return false;
			}
		}

		// Forced/server awards use noXpRequired and must also bypass the normal
		// skill-point budget. Otherwise recursive awards of mastered trees stop
		// partway through even though the server explicitly granted them.
		if (!noXpRequired && ghost->getSkillPoints() < getEffectiveSkillPointCost(skill)) {
			return false;
		}
	} else {
		//Could not retrieve player object.
		return false;
	}

	//Check for precluded skills.
	auto skillsPrecluded = skill->getSkillsPrecluded();
	for (int i = 0; i < skillsPrecluded->size(); ++i) {
		const String& precludedSkillName = skillsPrecluded->get(i);
		Skill* precludedSkill = skillMap.get(precludedSkillName.hashCode());

		if (precludedSkill == NULL) {
			continue;
		}

		if (creature->hasSkill(precludedSkillName)) {
			return false;
		}
	}



	return true;
}

bool SkillManager::fulfillsSkillPrerequisitesAndXp(const String& skillName, CreatureObject* creature) {
	if (isUnavailableLegacyJediSkill(skillName, creature))
		return false;

	if (!fulfillsSkillPrerequisites(skillName, creature)) {
		return false;
	}

	Skill* skill = skillMap.get(skillName.hashCode());

	if (skill == nullptr) {
		return false;
	}

	ManagedReference<PlayerObject* > ghost = creature->getPlayerObject();
	if (ghost != nullptr) {
		//Check if player has enough xp to learn the skill.
		int xpCost = getEffectiveSkillXpCost(skill);
		if (xpCost > 0 && ghost->getExperience(skill->getXpType()) < xpCost) {
			return false;
		}
	}

	//Check for precluded skills.
	auto skillsPrecluded = skill->getSkillsPrecluded();
	for (int i = 0; i < skillsPrecluded->size(); ++i) {
		const String& precludedSkillName = skillsPrecluded->get(i);
		Skill* precludedSkill = skillMap.get(precludedSkillName.hashCode());

		if (precludedSkill == NULL) {
			continue;
		}

		if (creature->hasSkill(precludedSkillName)) {
			return false;
		}
	}


	return true;
}

bool SkillManager::fulfillsSkillPrerequisites(const String& skillName, CreatureObject* creature) {
	if (isUnavailableLegacyJediSkill(skillName, creature))
		return false;

	Skill* skill = skillMap.get(skillName.hashCode());

	if (skill == nullptr) {
		return false;
	}

	if (skillName.contains("admin_") && !(creature->getPlayerObject()->getAdminLevel() > 0)) {
		return false;
	}

	auto requiredSpecies = skill->getSpeciesRequired();
	if (requiredSpecies->size() > 0) {
		bool foundSpecies = false;
		for (int i = 0; i < requiredSpecies->size(); i++) {
			if (creature->getSpeciesName() == requiredSpecies->get(i)) {
				foundSpecies = true;
				break;
			}
		}
		if (!foundSpecies) {
			return false;
		}
	}

	//Check for required skills.
	auto requiredSkills = skill->getSkillsRequired();
	for (int i = 0; i < requiredSkills->size(); ++i) {
		const String& requiredSkillName = requiredSkills->get(i);
		Skill* requiredSkill = skillMap.get(requiredSkillName.hashCode());

		if (requiredSkill == nullptr) {
			continue;
		}

		if (!creature->hasSkill(requiredSkillName)) {
			return false;
		}
	}

	//Check for precluded skills.
	auto skillsPrecluded = skill->getSkillsPrecluded();
	for (int i = 0; i < skillsPrecluded->size(); ++i) {
		const String& precludedSkillName = skillsPrecluded->get(i);
		Skill* precludedSkill = skillMap.get(precludedSkillName.hashCode());

		if (precludedSkill == NULL) {
			continue;
		}

		if (creature->hasSkill(precludedSkillName)) {
			return false;
		}
	}


	PlayerObject* ghost = creature->getPlayerObject();
	if (ghost == nullptr) {
		return false;
	}

	// Jedi title skills are the durable source of progression. Older scripts,
	// migrations, and server grants may leave the auxiliary numeric state stale.
	int effectiveJediState = ghost->getJediState();

	if (creature->hasSkill("force_title_jedi_rank_03"))
		effectiveJediState = Math::max(effectiveJediState, 4);
	else if (creature->hasSkill("force_title_jedi_rank_02"))
		effectiveJediState = Math::max(effectiveJediState, 2);
	else if (creature->hasSkill("force_title_jedi_novice"))
		effectiveJediState = Math::max(effectiveJediState, 1);

	if (effectiveJediState < skill->getJediStateRequired())
		return false;

	if (ghost->isPrivileged())
		return true;

	if (skillName.beginsWith("force_")) {
		return JediManager::instance()->canLearnSkill(creature, skillName);
	}

	return true;
}

int SkillManager::getForceSensitiveSkillCount(CreatureObject* creature, bool includeNoviceMasterBoxes) {
	const SkillList* skills =  creature->getSkillList();
	int forceSensitiveSkillCount = 0;

	for (int i = 0; i < skills->size(); ++i) {
		const String& skillName = skills->get(i)->getSkillName();
		if (skillName.contains("force_sensitive") && (includeNoviceMasterBoxes || skillName.indexOf("0") != -1)) {
			forceSensitiveSkillCount++;
		}
	}

	return forceSensitiveSkillCount;
}

bool SkillManager::villageKnightPrereqsMet(CreatureObject* creature, const String& skillToDrop) {
	const SkillList* skillList = creature->getSkillList();


	for (int i = 0; i < skillList->size(); ++i) {
		Skill* skill = skillList->get(i);

		String skillName = skill->getSkillName();
		if (skillName.contains("jedi_") &&
			(skillName.contains("_master_master"))) {
			return true;

		}
	}


	return false;
}
