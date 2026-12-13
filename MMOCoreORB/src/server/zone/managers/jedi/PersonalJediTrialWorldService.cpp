#include "PersonalJediTrialWorldService.h"
#include "PersonalJediSiegeLayout.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "conf/ConfigManager.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/creature/CreatureTemplateManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialBalance.h"
#include "server/zone/managers/jedi/PersonalJediTrialReflectionAppearance.h"
#include "server/zone/managers/jedi/PersonalJediTrialNotice.h"
#include "server/zone/managers/jedi/PersonalJediTrialWaypoint.h"
#include "server/zone/managers/jedi/PersonalJediTrialPlacement.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/managers/stringid/StringIdManager.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/scene/variables/ContainerPermissions.h"
#include "server/zone/objects/area/ActiveArea.h"
#include "terrain/manager/TerrainManager.h"

namespace PersonalJediTrials {
namespace {

using namespace PersonalJediTrialState;

constexpr float SITE_EXTENT = 64.f;
// The selected bunker has an armory roughly 77m from its root. This extent
// covers the configured portal footprint and exit approach while remaining
// below half the registry's 250m personal-site separation.
constexpr float ASCENSION_SITE_EXTENT = 120.f;
constexpr float SHRINE_RANGE = 8.f;
constexpr uint64_t ATTEMPT_DURATION_MS = 30ULL * 60ULL * 1000ULL;
constexpr uint64_t WAVE_PUBLICATION_RETRY_MS = 25;
constexpr size_t MAX_TRACKED_OBJECTS_PER_ATTEMPT = 320;
constexpr uint32_t SHRINE_CRC = STRING_HASHCODE("object/tangible/jedi/force_shrine_stone.iff");
constexpr uint32_t BEACON_CRC = STRING_HASHCODE(
		"object/tangible/item/quest/force_sensitive/fs_sculpture_1.iff");
constexpr uint32_t ASCENSION_BUILDING_CRC = STRING_HASHCODE(
		"object/building/general/bunker_rebel_01.iff");
constexpr int ASCENSION_GUARDIAN_CELLS[3] = {5, 6, 9};
constexpr const char* ASCENSION_GUARDIAN_CELL_NAMES[3] = {
		"storage1", "storage2", "hallway3"};
constexpr float ASCENSION_GUARDIAN_X[3] = {18.f, -12.f, 13.f};
constexpr float ASCENSION_GUARDIAN_Z[3] = {-6.f, -6.f, -10.f};
constexpr float ASCENSION_GUARDIAN_Y[3] = {12.f, 12.f, 42.f};
constexpr const char* ASCENSION_GUARDIAN_TEMPLATES[3] = {
		"custom_knight_trial_ascension_guardian_technique",
		"custom_knight_trial_ascension_guardian_control",
		"custom_knight_trial_ascension_guardian_endurance"};
constexpr int ASCENSION_CHAMBER_CELL = 17;
constexpr const char* ASCENSION_CHAMBER_CELL_NAME = "armory";
constexpr float ASCENSION_CHAMBER_X = 6.f;
constexpr float ASCENSION_CHAMBER_Z = -10.f;
constexpr float ASCENSION_CHAMBER_Y = 77.f;
constexpr uint32_t LOST_DIALOGUE_CRC = STRING_HASHCODE("custom_knight_trial_lost_dialogue");
constexpr uint32_t SIEGE_WALL_CRC = STRING_HASHCODE(
		"object/static/structure/military/military_wall_weak_rebl_16_style_01.iff");
constexpr uint32_t SIEGE_COMMAND_CRC = STRING_HASHCODE(
		"object/tangible/camp/camp_control_panel.iff");
constexpr uint32_t LOST_CAMP_TENT_CRC = STRING_HASHCODE(
		"object/tangible/camp/camp_tent_s1.iff");
constexpr uint32_t LOST_CAMP_FIRE_CRC = STRING_HASHCODE(
		"object/tangible/camp/campfire_logs_smoldering.iff");
constexpr uint32_t LOST_CAMP_CRATE_CRC = STRING_HASHCODE(
		"object/tangible/camp/camp_crate_s1.iff");
constexpr uint32_t LOST_RUIN_PILLAR_CRC = STRING_HASHCODE(
		"object/static/structure/dantooine/dant_jedi_temple_pillar_fallen.iff");
constexpr uint32_t LOST_RUIN_ALTAR_CRC = STRING_HASHCODE(
		"object/static/structure/dantooine/dant_jedi_temple_altar.iff");
constexpr const char* CLEANUP_KEY = "worldCleanup";
constexpr const char* NOTICE_KEY = PersonalJediTrialNotice::ACKNOWLEDGED_KEY;
constexpr const char* TRIAL_WAYPOINT_NAME = "@custom_knight_frs:trial_waypoint";
constexpr const char* PRESENTATION_KEY = "shrinePresentation";
constexpr const char* LIGHT_ENCLAVE_WAYPOINT = "@custom_knight_frs:light_enclave_waypoint";
constexpr const char* DARK_ENCLAVE_WAYPOINT = "@custom_knight_frs:dark_enclave_waypoint";

class TrialNoticeCallback : public SuiCallback {
public:
	const PersonalJediTrialNotice::Notice notice;
	TrialNoticeCallback(ZoneServer* server, const PersonalJediTrialNotice::Notice& expected)
			: SuiCallback(server), notice(expected) {}
	void run(CreatureObject* player, SuiBox* box, uint32 eventIndex,
			Vector<UnicodeString>* args) override {
		WorldService::instance().acknowledgeTrialNotice(player, notice, eventIndex);
	}
};

class TrialRestartCallback : public SuiCallback {
public:
	const uint64_t ownerID, generation;
	const Trial trial;
	ManagedWeakReference<SceneObject*> shrine;
	TrialRestartCallback(CreatureObject* owner, SceneObject* source, const Snapshot& state) :
			SuiCallback(owner->getZoneServer()), ownerID(state.ownerID),
			generation(state.generation), trial(state.currentTrial), shrine(source) {}
	void run(CreatureObject* player, SuiBox*, uint32 eventIndex,
			Vector<UnicodeString>*) override {
		if (player == nullptr || player->getObjectID() != ownerID || eventIndex != 0) return;
		ManagedReference<SceneObject*> source = shrine.get();
		if (!WorldService::instance().restartAttemptAtShrine(player, source, generation, trial))
			player->sendSystemMessage("This restart request is no longer current. Meditate at the shrine again.");
	}
};

bool reportSiegePublicationFailure(uint64_t generation, const char* stage,
		const char* templateName = "", float x = 0.f, float y = 0.f,
		bool hasCoordinates = false) noexcept {
	try {
		if (hasCoordinates) {
			Logger::console.error() << "Personal Jedi Trial siege publication failed: stage="
					<< stage << " generation=" << generation << " template=" << templateName
					<< " x=" << x << " y=" << y;
		} else {
			Logger::console.error() << "Personal Jedi Trial siege publication failed: stage="
					<< stage << " generation=" << generation << " template=" << templateName;
		}
	} catch (...) {
	}
	return false;
}

void reportTrialPublicationFailure(uint64_t ownerID, uint64_t generation,
		Trial trial, Phase phase, const char* stage, bool invalidated) noexcept {
	try {
		Logger::console.error() << "Personal Jedi Trial publication failed: owner=" << ownerID
				<< " generation=" << generation << " trial=" << static_cast<int>(trial)
				<< " phase=" << static_cast<int>(phase) << " stage=" << stage
				<< " stateInvalidated=" << invalidated;
	} catch (...) {
	}
}

void sendSiegePublicationRetry(CreatureObject* player) noexcept {
	try {
		player->sendSystemMessage("The siege defenses could not be prepared. After the site clears, meditate at a Force Shrine, then follow the new Personal Jedi Trial waypoint.");
	} catch (...) {
	}
}

const char* trialPositionFailure(Zone* zone, float x, float y, float clearance) {
	if (zone == nullptr || zone->getPlanetManager() == nullptr) return "zone-unavailable";
	if (!std::isfinite(x) || !std::isfinite(y)) return "invalid-coordinate";
	const float z = zone->getHeight(x, y);
	if (!std::isfinite(z)) return "terrain-height";
	if (!zone->isWithinBoundaries(Vector3(x, y, z))) return "planet-boundary";
	auto planet = zone->getPlanetManager();
	if (!planet->isSpawningPermittedAt(x, y, clearance)) {
		SortedVector<ActiveArea*> areas;
		zone->getInRangeActiveAreas(x, y, &areas, true);
		zone->getInRangeActiveAreas(x, y, clearance + 64.f, &areas, true);
		for (int index = 0; index < areas.size(); ++index) {
			if (areas.get(index)->isMunicipalZone()) return "municipal-zone";
			if (areas.get(index)->isNoSpawnArea()) return "no-spawn-area";
			if (areas.get(index)->isRegion()) return "region";
		}
		if (planet->isInObjectsNoBuildZone(x, y, clearance)) return "object-no-build-zone";
		if (planet->isInWater(x, y)) return "water";
		if (planet->isInRangeWithPoi(x, y, 150)) return "point-of-interest";
		if (planet->getTerrainManager()->getHighestHeightDifference(x-10, y-10, x+10, y+10) > 15.0)
			return "terrain-slope";
		return "spawn-permission-changed";
	}
	if (CollisionManager::checkSphereCollision(Vector3(x, y, z), clearance, zone))
		return "world-collision";
	return nullptr;
}

bool reportTrialPlacementFailure(CreatureObject* player, uint64_t generation,
		Phase phase, const char* stage, float x, float y) noexcept {
	try {
	Logger::console.error() << "Personal Jedi Trial placement failed: owner="
			<< (player == nullptr ? 0 : player->getObjectID()) << " generation=" << generation
			<< " phase=" << static_cast<int>(phase) << " stage=" << stage
			<< " planet=" << (player == nullptr || player->getZoneUnsafe() == nullptr ?
					String("unavailable") : player->getZoneUnsafe()->getZoneName())
			<< " x=" << x << " y=" << y;
	} catch (...) {}
	return false;
}
} // namespace

namespace Reflection {

bool capture(CreatureObject* player, Appearance& appearance) {
	if (player == nullptr)
		return false;
	Locker playerLocker(player);
	appearance.bodyClientCRC = player->getClientObjectCRC();
	player->getCustomizationString(appearance.bodyCustomization);
	appearance.alternateAppearance = player->getAlternateAppearance();
	appearance.height = player->getHeight();
	if (appearance.bodyClientCRC == 0 || !std::isfinite(appearance.height) ||
			appearance.height <= 0.f)
		return false;

	WeaponObject* saber = player->getWeapon();
	if (saber != nullptr && saber->isJediWeapon()) {
		Locker saberLocker(saber, player);
		appearance.hasSaber = true;
		appearance.saberClientCRC = saber->getClientObjectCRC();
		saber->getCustomizationString(appearance.saberCustomization);
		appearance.saberBladeColor = saber->getBladeColor();
	}

	auto captureWearable = [&](TangibleObject* item) {
		if (item == nullptr || item == saber || item->getContainmentType() != 4 ||
				item->getClientObjectCRC() == 0)
			return;
		Locker itemLocker(item, player);
		WearableAppearance wearable;
		wearable.clientCRC = item->getClientObjectCRC();
		item->getCustomizationString(wearable.customization);
		appearance.wearables.push_back(wearable);
	};
	TangibleObject* hair = player->getSlottedObject("hair").castTo<TangibleObject*>();
	captureWearable(hair);
	const auto* sourceWearables = player->getWearablesDeltaVector();
	constexpr int MAX_REFLECTION_WEARABLES = 32;
	for (int index = 0; index < sourceWearables->size() &&
			appearance.wearables.size() < MAX_REFLECTION_WEARABLES; ++index) {
		ManagedReference<TangibleObject*> item = sourceWearables->get(index);
		if (item == hair || item == saber || item == nullptr ||
				(!item->isWearableObject() && !item->isWearableContainerObject()))
			continue;
		captureWearable(item);
	}
	return true;
}

bool apply(AiAgent* reflection, const Appearance& appearance,
		const ObjectIDProvider& nextObjectID) {
	if (reflection == nullptr || appearance.bodyClientCRC == 0)
		return false;
	reflection->setClientObjectCRC(appearance.bodyClientCRC);
	reflection->setCustomizationString(appearance.bodyCustomization);
	reflection->setAlternateAppearance(appearance.alternateAppearance, false);
	reflection->setHeight(appearance.height, false);

	WeaponObject* reflectionWeapon = reflection->getWeapon();
	auto* targetWearables = reflection->getWearablesDeltaVector();
	for (int index = targetWearables->size() - 1; index >= 0; --index) {
		ManagedReference<TangibleObject*> item = targetWearables->get(index);
		if (item != reflectionWeapon)
			reflection->removeWearableObject(item, false);
	}
	if (appearance.hasSaber) {
		if (reflectionWeapon == nullptr || appearance.saberClientCRC == 0)
			return false;
		Locker weaponLocker(reflectionWeapon, reflection);
		reflectionWeapon->setClientObjectCRC(appearance.saberClientCRC);
		reflectionWeapon->setCustomizationString(appearance.saberCustomization);
		reflectionWeapon->setBladeColor(appearance.saberBladeColor);
	}
	bool weaponListed = false;
	for (int index = 0; index < targetWearables->size(); ++index)
		weaponListed = weaponListed || targetWearables->get(index) == reflectionWeapon;
	if (reflectionWeapon != nullptr && !weaponListed)
		reflection->addWearableObject(reflectionWeapon, false);

	for (const auto& source : appearance.wearables) {
		if (!nextObjectID)
			return false;
		Reference<TangibleObject*> proxy = new TangibleObject();
		const uint64_t objectID = nextObjectID();
		if (objectID == 0)
			return false;
		proxy->_setObjectID(objectID);
		proxy->setClientObjectCRC(source.clientCRC);
		proxy->setCustomizationString(source.customization);
		proxy->setContainmentType(4);
		reflection->addWearableObject(proxy, false);
	}
	return true;
}

} // namespace Reflection

namespace {

uint8_t ascensionGuardianBit(int cellNumber) {
	for (uint8_t index = 0; index < 3; ++index)
		if (ASCENSION_GUARDIAN_CELLS[index] == cellNumber)
			return uint8_t(1) << index;
	return 0;
}


struct CombatPhaseDefinition {
	Trial trial;
	Phase phase;
	uint32_t totalActors;
	uint32_t activeLimit;
	Role role;
	EventType event;
	float radius;
};

const CombatPhaseDefinition* combatDefinition(const Snapshot& snapshot) {
	static const CombatPhaseDefinition definitions[] = {
		{Trial::BLADE, Phase::BLADE_TECHNIQUE, 9, 3,
			Role::WAVE_OBJECTIVE, EventType::BLADE_TECHNIQUE_OBJECTIVE, 12.f},
		{Trial::BLADE, Phase::BLADE_CONTROL, 9, 3,
			Role::WAVE_OBJECTIVE, EventType::BLADE_CONTROL_OBJECTIVE, 14.f},
		{Trial::BLADE, Phase::BLADE_ENDURANCE, 16, 4,
			Role::WAVE_OBJECTIVE, EventType::BLADE_ENDURANCE_OBJECTIVE, 16.f},
		{Trial::BLADE, Phase::BLADE_BATTLEMASTER, 1, 1,
			Role::BLADE_BATTLEMASTER, EventType::BLADE_BOSS_DIED, 10.f},
		{Trial::HUNTER, Phase::HUNTER_MIXED, 9, 3,
			Role::WAVE_OBJECTIVE, EventType::HUNTER_MIXED_OBJECTIVE, 12.f},
		{Trial::HUNTER, Phase::HUNTER_DROIDS, 9, 3,
			Role::WAVE_OBJECTIVE, EventType::HUNTER_DROIDS_OBJECTIVE, 14.f},
		{Trial::HUNTER, Phase::HUNTER_HEAVY, 6, 2,
			Role::WAVE_OBJECTIVE, EventType::HUNTER_HEAVY_OBJECTIVE, 16.f},
		{Trial::LOST_JEDI, Phase::LOST_BRANCH, 9, 3,
			Role::WAVE_OBJECTIVE, EventType::LOST_BRANCH_RESOLVED, 14.f},
		{Trial::LOST_JEDI, Phase::LOST_GUARDIAN, 1, 1,
			Role::LOST_GUARDIAN, EventType::LOST_GUARDIAN_DIED, 10.f},
		{Trial::SIEGE, Phase::SIEGE_ASSAULT, 12, 4,
			Role::WAVE_OBJECTIVE, EventType::SIEGE_ASSAULT_OBJECTIVE, 18.f},
		{Trial::SIEGE, Phase::SIEGE_HEAVY, 12, 3,
			Role::WAVE_OBJECTIVE, EventType::SIEGE_HEAVY_OBJECTIVE, 20.f},
		{Trial::SIEGE, Phase::SIEGE_BREACH, 8, 4,
			Role::WAVE_OBJECTIVE, EventType::SIEGE_BREACH_OBJECTIVE, 16.f},
		{Trial::SIEGE, Phase::SIEGE_COMMANDER, 1, 1,
			Role::SIEGE_COMMANDER, EventType::SIEGE_COMMANDER_DIED, 12.f}
	};
	for (const auto& definition : definitions)
		if (definition.trial == snapshot.currentTrial && definition.phase == snapshot.phase)
			return &definition;
	static const CombatPhaseDefinition hunterEliteDefinitions[] = {
		{Trial::HUNTER, Phase::HUNTER_ELITE, 1, 1,
			Role::HUNTER_ELITE, EventType::HUNTER_ELITE_DIED, 10.f},
		{Trial::HUNTER, Phase::HUNTER_ELITE, 1, 1,
			Role::HUNTER_ELITE, EventType::HUNTER_ELITE_DIED, 10.f},
		{Trial::HUNTER, Phase::HUNTER_ELITE, 1, 1,
			Role::HUNTER_ELITE, EventType::HUNTER_ELITE_DIED, 10.f}
	};
	if (snapshot.currentTrial == Trial::HUNTER && snapshot.phase == Phase::HUNTER_ELITE &&
			snapshot.hunterProfile >= 1 && snapshot.hunterProfile <= 3)
		return &hunterEliteDefinitions[snapshot.hunterProfile - 1];
	return nullptr;
}

const char* combatMobile(const Snapshot& snapshot, uint32_t index) {
	switch (snapshot.phase) {
	case Phase::BLADE_TECHNIQUE:
		return index % 3 == 0 ? "custom_knight_trial_blade_technique_striker" :
				"custom_knight_trial_blade_technique_duelist";
	case Phase::BLADE_CONTROL:
		return index % 3 == 0 ? "custom_knight_trial_blade_control_marksman" :
				"custom_knight_trial_blade_control_disruptor";
	case Phase::BLADE_ENDURANCE:
		return index % 2 == 0 ? "custom_knight_trial_blade_endurance_assault" :
				"custom_knight_trial_blade_endurance_guard";
	case Phase::BLADE_BATTLEMASTER:
		return "custom_knight_trial_blade_battlemaster";
	case Phase::HUNTER_MIXED:
		return index % 3 == 0 ? "custom_knight_trial_hunter_melee" :
				"custom_knight_trial_hunter_ranged";
	case Phase::HUNTER_DROIDS:
		return index % 3 == 0 ? "custom_knight_trial_hunter_tracker" :
				"custom_knight_trial_hunter_control_droid";
	case Phase::HUNTER_HEAVY:
		return "custom_knight_trial_hunter_heavy";
	case Phase::HUNTER_ELITE:
		if (snapshot.hunterProfile == 1)
			return "custom_knight_trial_hunter_elite_saber";
		if (snapshot.hunterProfile == 2)
			return "custom_knight_trial_hunter_elite_force";
		if (snapshot.hunterProfile == 3)
			return "custom_knight_trial_hunter_elite_defense";
		return nullptr;
	case Phase::LOST_BRANCH:
		if (snapshot.lostBranch == 1) {
			// The living dialogue actor is intentionally replaced before combat.
			// Exactly one hostile actor retains that story identity; the rest are
			// followers rather than anonymous copies of the missing Jedi.
			if (index == 0)
				return "custom_knight_trial_lost_story_jedi";
			return index % 3 == 0 ? "custom_knight_trial_lost_aggressor" :
					"custom_knight_trial_lost_reclaimer";
		}
		if (snapshot.lostBranch == 2)
			return index % 2 == 0 ? "custom_knight_trial_lost_reclaimer" :
					"custom_knight_trial_lost_corruption";
		if (snapshot.lostBranch == 3)
			return "custom_knight_trial_lost_corruption";
		return nullptr;
	case Phase::LOST_GUARDIAN:
		return "custom_knight_trial_lost_guardian";
	case Phase::SIEGE_ASSAULT:
		return "custom_knight_trial_siege_assault";
	case Phase::SIEGE_HEAVY:
		return index % 3 == 0 ? "custom_knight_trial_siege_walker" :
				"custom_knight_trial_siege_heavy";
	case Phase::SIEGE_BREACH:
		return index % 4 == 3 ? "custom_knight_trial_siege_commander_guard" :
				"custom_knight_trial_siege_breacher";
	case Phase::SIEGE_COMMANDER:
		return "custom_knight_trial_siege_commander";
	default:
		return nullptr;
	}
}

const char* tuningPrefix(Phase phase) {
	switch (phase) {
	case Phase::BLADE_TECHNIQUE: return "Core3.Jedi.PersonalTrials.BladeTechnique";
	case Phase::BLADE_CONTROL: return "Core3.Jedi.PersonalTrials.BladeControl";
	case Phase::BLADE_ENDURANCE: return "Core3.Jedi.PersonalTrials.BladeEndurance";
	case Phase::BLADE_BATTLEMASTER: return "Core3.Jedi.PersonalTrials.BladeBattlemaster";
	case Phase::HUNTER_MIXED: return "Core3.Jedi.PersonalTrials.HunterMixed";
	case Phase::HUNTER_DROIDS: return "Core3.Jedi.PersonalTrials.HunterDroids";
	case Phase::HUNTER_HEAVY: return "Core3.Jedi.PersonalTrials.HunterHeavy";
	case Phase::HUNTER_ELITE: return "Core3.Jedi.PersonalTrials.HunterElite";
	case Phase::LOST_BRANCH: return "Core3.Jedi.PersonalTrials.LostBranch";
	case Phase::LOST_GUARDIAN: return "Core3.Jedi.PersonalTrials.LostGuardian";
	case Phase::SIEGE_ASSAULT: return "Core3.Jedi.PersonalTrials.SiegeAssault";
	case Phase::SIEGE_HEAVY: return "Core3.Jedi.PersonalTrials.SiegeHeavy";
	case Phase::SIEGE_BREACH: return "Core3.Jedi.PersonalTrials.SiegeBreach";
	case Phase::SIEGE_COMMANDER: return "Core3.Jedi.PersonalTrials.SiegeCommander";
	default: return nullptr;
	}
}

bool resolvePhaseTuning(const CombatPhaseDefinition& definition,
		uint32_t& totalActors, uint32_t& activeLimit) {
	const char* prefix = tuningPrefix(definition.phase);
	if (prefix == nullptr)
		return false;
	const std::string totalKey = std::string(prefix) + "Actors";
	const std::string activeKey = std::string(prefix) + "Active";
	const int configuredTotal = ConfigManager::instance()->getInt(
			String(totalKey.c_str()), definition.totalActors);
	const int configuredActive = ConfigManager::instance()->getInt(
			String(activeKey.c_str()), definition.activeLimit);
	if (configuredTotal < 1 || configuredTotal > 64 || configuredActive < 1 ||
			configuredActive > configuredTotal || configuredActive > 8)
		return false;
	totalActors = static_cast<uint32_t>(configuredTotal);
	activeLimit = static_cast<uint32_t>(configuredActive);
	return true;
}

bool timedPhase(Phase phase, EventType& event, uint64_t& delayMs) {
	switch (phase) {
	case Phase::HUNTER_WARNING:
		event = EventType::HUNTER_WARNING_FINISHED;
		delayMs = 4000;
		return true;
	case Phase::HUNTER_PAUSE:
		event = EventType::HUNTER_PAUSE_FINISHED;
		delayMs = 3000;
		return true;
	default:
		return false;
	}
}

struct InteractivePhaseDefinition {
	EventType event;
	const char* name;
	const char* menuComponent;
	float offsetX;
	float offsetY;
};

bool interactivePhase(Phase phase, InteractivePhaseDefinition& definition) {
	PersonalJediTrialWaypoint::Target target;
	if (!PersonalJediTrialWaypoint::lostJediTarget(phase, 0.f, 0.f, target))
		return false;
	switch (phase) {
	case Phase::LOST_CAMP:
		definition = {EventType::LOST_CAMP_CLUE, "@custom_knight_frs:trial_object_camp_records",
				"PersonalJediTrialObjectiveMenuComponent", target.x, target.y};
		return true;
	case Phase::LOST_RUIN:
		definition = {EventType::LOST_RUIN_CLUE, "@custom_knight_frs:trial_object_inscription",
				"PersonalJediTrialObjectiveMenuComponent", target.x, target.y};
		return true;
	case Phase::LOST_DIALOGUE:
		definition = {EventType::LOST_DIALOGUE_CHOICE, "@custom_knight_frs:trial_object_missing_jedi",
				"PersonalJediTrialDialogueMenuComponent", target.x, target.y};
		return true;
	default:
		return false;
	}
}

bool exactWorldPlacement(SceneObject* object, Zone* zone, float x, float z, float y) {
	if (object == nullptr || zone == nullptr || object->getZoneUnsafe() != zone ||
			object->getParentID() != 0)
		return false;
	return std::fabs(object->getPositionX() - x) < 0.25f &&
			std::fabs(object->getPositionZ() - z) < 1.0f &&
			std::fabs(object->getPositionY() - y) < 0.25f;
}

WorldCode startResult(StartCode code) {
	switch (code) {
	case StartCode::STARTED: return WorldCode::STARTED;
	case StartCode::DISABLED: return WorldCode::DISABLED;
	case StartCode::INVALID_PLAYER: return WorldCode::INVALID_PLAYER;
	case StartCode::INELIGIBLE: return WorldCode::INELIGIBLE;
	case StartCode::ALIGNMENT_CONFLICT: return WorldCode::ALIGNMENT_CONFLICT;
	case StartCode::ACTIVE_ATTEMPT: return WorldCode::ACTIVE_ATTEMPT;
	case StartCode::CLEANUP_PENDING: return WorldCode::CLEANUP_PENDING;
	case StartCode::CORRUPT_STATE: return WorldCode::CORRUPT_STATE;
	case StartCode::ALL_TRIALS_COMPLETE: return WorldCode::INELIGIBLE;
	}
	return WorldCode::CORRUPT_STATE;
}

void destroyPhysicalObject(SceneObject* object) {
	if (object == nullptr)
		return;
	Locker objectLocker(object);
	if (object->isAiAgent()) {
		AiAgent* agent = cast<AiAgent*>(object);
		agent->setRespawnTimer(0);
		agent->setDespawnOnNoPlayerInRange(false);
	}
	if (object->getZoneUnsafe() != nullptr || object->getParentID() != 0)
		object->destroyObjectFromWorld(true);
	object->destroyObjectFromDatabase(true);
}

bool parseUnsigned(const std::string& value, uint64_t& result) {
	if (value.empty())
		return false;
	uint64_t parsed = 0;
	for (const char digit : value) {
		if (digit < '0' || digit > '9')
			return false;
		const uint64_t next = static_cast<uint64_t>(digit - '0');
		if (parsed > (std::numeric_limits<uint64_t>::max() - next) / 10)
			return false;
		parsed = parsed * 10 + next;
	}
	result = parsed;
	return true;
}

bool decodeCleanupRecord(const std::string& encoded, uint64_t& ownerID,
		uint64_t& generation, uint64_t& waypointID) {
	const size_t first = encoded.find(';');
	const size_t second = first == std::string::npos ? first : encoded.find(';', first + 1);
	const size_t third = second == std::string::npos ? second : encoded.find(';', second + 1);
	if (first == std::string::npos || second == std::string::npos ||
			third == std::string::npos || encoded.find(';', third + 1) != std::string::npos ||
			encoded.substr(0, first) != "1")
		return false;
	return parseUnsigned(encoded.substr(first + 1, second - first - 1), ownerID) &&
			parseUnsigned(encoded.substr(second + 1, third - second - 1), generation) &&
			parseUnsigned(encoded.substr(third + 1), waypointID) && ownerID != 0 && generation != 0;
}

bool decodePresentationRecord(const std::string& encoded, uint64_t& ownerID,
		int& council, uint64_t& waypointID) {
	const size_t first = encoded.find(';');
	const size_t second = first == std::string::npos ? first : encoded.find(';', first + 1);
	const size_t third = second == std::string::npos ? second : encoded.find(';', second + 1);
	if (first == std::string::npos || second == std::string::npos ||
			third == std::string::npos || encoded.find(';', third + 1) != std::string::npos ||
			encoded.substr(0, first) != "1")
		return false;
	uint64_t parsedCouncil = 0;
	return parseUnsigned(encoded.substr(first + 1, second - first - 1), ownerID) &&
			parseUnsigned(encoded.substr(second + 1, third - second - 1), parsedCouncil) &&
			parseUnsigned(encoded.substr(third + 1), waypointID) && ownerID != 0 &&
			(parsedCouncil == 1 || parsedCouncil == 2) && waypointID != 0 &&
			(council = static_cast<int>(parsedCouncil), true);
}

String encodePresentationRecord(uint64_t ownerID, int council, uint64_t waypointID) {
	return String("1;") + String::valueOf(ownerID) + ";" +
			String::valueOf(council) + ";" + String::valueOf(waypointID);
}

class SiteLeaseGuard {
	EncounterSiteLease::Key key;
	bool retained = false;

public:
	SiteLeaseGuard(uint64_t ownerID, uint64_t generation) :
			key(EncounterSiteLease::Key::personalTrial(ownerID, generation)) {}
	~SiteLeaseGuard() noexcept {
		if (!retained) {
			try {
				EncounterSiteLease::Registry::instance().release(key);
			} catch (...) {
			}
		}
	}
	void commit() { retained = true; }
};

} // namespace

std::string encodeShrinePresentationMarker(const ShrinePresentationMarker& marker) {
	if (marker.ownerID == 0 || (marker.council != 1 && marker.council != 2) ||
			marker.waypointID == 0)
		return {};
	return encodePresentationRecord(marker.ownerID, marker.council,
			marker.waypointID).toCharArray();
}

bool decodeShrinePresentationMarker(const std::string& encoded,
		ShrinePresentationMarker& marker) {
	ShrinePresentationMarker parsed;
	if (!decodePresentationRecord(encoded, parsed.ownerID, parsed.council,
			parsed.waypointID))
		return false;
	marker = parsed;
	return true;
}

bool PhaseWavePlan::configure(Phase plannedPhase, uint32_t expected,
		uint32_t active) {
	reset();
	if (plannedPhase == Phase::NONE || expected == 0 || active == 0 || active > expected)
		return false;
	phase = plannedPhase;
	expectedActors = expected;
	activeLimit = active;
	actorIDs.reserve(expected);
	activeActors.reserve(active);
	return true;
}

bool PhaseWavePlan::addActor(uint64_t actorID) {
	if (phase == Phase::NONE || actorID == 0 || actorIDs.size() >= expectedActors ||
			std::find(actorIDs.begin(), actorIDs.end(), actorID) != actorIDs.end())
		return false;
	actorIDs.push_back(actorID);
	return true;
}

bool PhaseWavePlan::sealed() const {
	return phase != Phase::NONE && expectedActors != 0 &&
			actorIDs.size() == expectedActors;
}

std::vector<uint64_t> PhaseWavePlan::beginNextWave() {
	std::vector<uint64_t> wave;
	if (!sealed() || !activeActors.empty() || nextActor >= actorIDs.size())
		return wave;
	const size_t end = std::min(actorIDs.size(), nextActor + activeLimit);
	wave.reserve(end - nextActor);
	for (; nextActor < end; ++nextActor) {
		activeActors.insert(actorIDs[nextActor]);
		wave.push_back(actorIDs[nextActor]);
	}
	++wavesStarted;
	return wave;
}

bool PhaseWavePlan::resolveActive(uint64_t actorID) {
	return activeActors.erase(actorID) == 1;
}

void PhaseWavePlan::reset() {
	phase = Phase::NONE;
	expectedActors = 0;
	activeLimit = 0;
	wavesStarted = 0;
	nextActor = 0;
	actorIDs.clear();
	activeActors.clear();
}

bool buildCombatPhasePlan(const Snapshot& snapshot, CombatPhasePlan& plan) {
	const CombatPhaseDefinition* definition = combatDefinition(snapshot);
	uint32_t totalActors = 0;
	uint32_t activeLimit = 0;
	if (definition == nullptr ||
			!resolvePhaseTuning(*definition, totalActors, activeLimit))
		return false;
	const uint32_t waveCount = (totalActors + activeLimit - 1) / activeLimit;
	const float lastWaveRadius = definition->radius + 6.f * (waveCount - 1);
	if (!std::isfinite(lastWaveRadius) || lastWaveRadius + 2.f > SITE_EXTENT)
		return false;
	CombatPhasePlan candidate;
	candidate.phase = snapshot.phase;
	candidate.totalActors = totalActors;
	candidate.activeLimit = activeLimit;
	candidate.role = definition->role;
	candidate.event = definition->event;
	candidate.radius = definition->radius;
	candidate.actorTemplates.reserve(totalActors);
	for (uint32_t index = 0; index < totalActors; ++index) {
		const char* mobile = combatMobile(snapshot, index);
		if (mobile == nullptr)
			return false;
		candidate.actorTemplates.emplace_back(mobile);
	}
	plan = std::move(candidate);
	return true;
}

bool allowsAscensionContainer(const AscensionContainerAccess& access) {
	const bool ascensionPhase = access.sessionPhase == Phase::ASCENSION_GUARDIANS ||
			access.sessionPhase == Phase::ASCENSION_CHAMBER ||
			access.sessionPhase == Phase::ASCENSION_ARTIFACT ||
			access.sessionPhase == Phase::ASCENSION_REFLECTION;
	if (access.ownerID == 0 || access.requesterID != access.ownerID ||
			access.snapshotOwnerID != access.ownerID || access.sessionGeneration == 0 ||
			access.snapshotGeneration != access.sessionGeneration ||
			access.snapshotTrial != Trial::ASCENSION ||
			access.snapshotPhase != access.sessionPhase ||
			access.snapshotGuardianMask != access.sessionGuardianMask ||
			access.buildingID == 0 || access.containerID == 0 ||
			access.cancelRequested || !ascensionPhase)
		return false;
	if (access.containerID == access.buildingID)
		return true;
	if (access.containerParentID != access.buildingID)
		return false;
	if (access.containerID != access.chamberCellID)
		return true;
	return access.sessionGuardianMask == 7 &&
			(access.sessionPhase == Phase::ASCENSION_CHAMBER ||
			 access.sessionPhase == Phase::ASCENSION_ARTIFACT ||
			 access.sessionPhase == Phase::ASCENSION_REFLECTION);
}

float personalTrialSiteExtent(Trial trial) {
	return trial == Trial::ASCENSION ? ASCENSION_SITE_EXTENT : SITE_EXTENT;
}

const char* ascensionReflectionTemplate(Alignment ownerAlignment) {
	return ownerAlignment == Alignment::LIGHT ?
			"custom_knight_trial_ascension_reflection_dark" :
			ownerAlignment == Alignment::DARK ?
			"custom_knight_trial_ascension_reflection_light" : nullptr;
}

WorldService& WorldService::instance() {
	static auto* service = new WorldService();
	return *service;
}

bool WorldService::isTrialZoneAllowed(Trial trial, const String& zoneName) {
	return trial != Trial::LOST_JEDI || zoneName == "dathomir";
}

WorldService::PublicationGuard::PublicationGuard(WorldService& worldService,
		uint64_t owner, uint64_t attemptGeneration, bool adopt) : service(&worldService),
		ownerID(owner), generation(attemptGeneration) {
	active = adopt || service->beginPublication(ownerID, generation);
}

WorldService::PublicationGuard::~PublicationGuard() noexcept {
	try {
		if (active && !committed)
			service->cancelPublication(ownerID, generation);
		if (active)
			service->endPublication(ownerID, generation, committed, committedPhase);
	} catch (...) {
		// Never replace an engine exception while unwinding. The session remains
		// cancellation-marked and owned by its watchdog/login recovery record.
	}
}

void WorldService::cancelPublication(uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> guard(mutex);
	auto found = sessions.find(ownerID);
	if (found != sessions.end() && found->second.generation == generation) {
		found->second.cancelRequested = true;
		found->second.successful = false;
	}
}

bool WorldService::beginPublication(uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> guard(mutex);
	auto found = sessions.find(ownerID);
	if (found == sessions.end() || found->second.generation != generation ||
			found->second.publishing || found->second.cancelRequested)
		return false;
	found->second.publishing = true;
	return true;
}

void WorldService::endPublication(uint64_t ownerID, uint64_t generation, bool committed,
		Phase committedPhase) {
	bool queueCleanup = false;
	uint32_t committedWaveNumber = 0;
	ManagedReference<CreatureObject*> noticeOwner;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return;
		found->second.publishing = false;
		if (found->second.cancelRequested && found->second.cleanupAuthorized &&
				!found->second.cleanupTaskQueued) {
			found->second.cleanupTaskQueued = true;
			queueCleanup = true;
		}
		if (committed && !found->second.cancelRequested) {
			noticeOwner = found->second.owner.get();
			committedWaveNumber = found->second.wavePlan.waveNumber();
		}
	}
	if (noticeOwner != nullptr) {
		try {
			Snapshot snapshot;
			if (Manager::readSnapshot(noticeOwner, snapshot) && snapshot.ownerID == ownerID &&
					snapshot.generation == generation && snapshot.phase == committedPhase) {
				try {
					updateLostJediWaypoint(noticeOwner, generation, committedPhase);
				} catch (...) {
				}
				try {
					queueTrialNotice(noticeOwner, PersonalJediTrialNotice::fromSnapshot(snapshot));
				} catch (...) {
				}
				if (snapshot.currentTrial == Trial::SIEGE &&
						committedPhase == Phase::SIEGE_ASSAULT && committedWaveNumber == 1) {
					try {
						noticeOwner->sendSystemMessage("@custom_knight_frs:trial_siege_objective");
					} catch (...) {
					}
				}
			}
		} catch (...) {
		}
	}
	if (queueCleanup) {
		try {
			Core::getTaskManager()->scheduleTask([ownerID, generation] {
				WorldService::instance().cleanup(ownerID, generation);
			}, "PersonalJediTrialPhysicalCleanup", 1);
		} catch (...) {
			{
				std::lock_guard<std::mutex> guard(mutex);
				auto found = sessions.find(ownerID);
				if (found != sessions.end() && found->second.generation == generation)
					found->second.cleanupTaskQueued = false;
			}
			// Publication guards are used only by the shrine/start path and the
			// deferred phase publisher, never inside combat callbacks. With exposure
			// already closed, synchronous cleanup is the allocation-failure fallback.
			cleanup(ownerID, generation);
		}
	}
}

bool WorldService::updateLostJediWaypoint(CreatureObject* player,
		uint64_t generation, Phase committedPhase) {
	if (player == nullptr) return false;
	Snapshot labelSnapshot;
	if (!Manager::readSnapshot(player, labelSnapshot) || labelSnapshot.generation != generation)
		return false;
	ManagedReference<WaypointObject*> waypoint;
	float siteX = 0;
	float siteY = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.waypoint == nullptr)
			return false;
		waypoint = found->second.waypoint;
		siteX = found->second.x;
		siteY = found->second.y;
	}
	PersonalJediTrialWaypoint::Target target;
	if (!PersonalJediTrialWaypoint::trialTarget(labelSnapshot.currentTrial,
			committedPhase, siteX, siteY, target))
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) return false;
	Locker ghostLocker(ghost, player);
	Snapshot current;
	const String encoded = ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot");
	if (encoded.isEmpty() || !decode(encoded.toCharArray(), current) ||
			current.ownerID != player->getObjectID() || current.generation != generation ||
			current.currentTrial != labelSnapshot.currentTrial || current.phase != committedPhase ||
			!ghost->hasWaypoint(waypoint->getObjectID()))
		return false;
	Locker waypointLocker(waypoint, ghost);
	waypoint->setPosition(target.x, 0, target.y);
	waypoint->setCustomObjectName(UnicodeString(target.name), false);
	waypoint->setActive(true);
	ghost->updateWaypoint(waypoint->getObjectID());
	return true;
}

bool WorldService::publicationCurrent(CreatureObject* player, uint64_t generation,
		Phase expectedPhase) const {
	if (player == nullptr)
		return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				!found->second.publishing || found->second.cancelRequested)
			return false;
	}
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation || snapshot.phase != expectedPhase)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = sessions.find(player->getObjectID());
	return found != sessions.end() && found->second.generation == generation &&
			found->second.publishing && !found->second.cancelRequested;
}

bool WorldService::trackCreatedObject(uint64_t ownerID, uint64_t generation,
		SceneObject* object) {
	if (object == nullptr)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = sessions.find(ownerID);
	if (found == sessions.end() || found->second.generation != generation ||
			!found->second.publishing || found->second.cancelRequested)
		return false;
	found->second.objects.emplace_back(object);
	return true;
}

bool WorldService::persistCleanupRecord(CreatureObject* player, uint64_t generation,
		uint64_t waypointID) {
	if (player == nullptr || generation == 0)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	const String encoded = "1;" + String::valueOf(player->getObjectID()) + ";" +
			String::valueOf(generation) + ";" + String::valueOf(waypointID);
	ghost->setScreenPlayData(Manager::dataNamespace(), CLEANUP_KEY, encoded);
	return ghost->getScreenPlayData(Manager::dataNamespace(), CLEANUP_KEY) == encoded;
}

bool WorldService::readCleanupRecord(CreatureObject* player, uint64_t& generation,
		uint64_t& waypointID) const {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	const String encoded = ghost->getScreenPlayData(Manager::dataNamespace(), CLEANUP_KEY);
	uint64_t ownerID = 0;
	return !encoded.isEmpty() && decodeCleanupRecord(encoded.toCharArray(), ownerID,
			generation, waypointID) && ownerID == player->getObjectID();
}

void WorldService::clearCleanupRecord(CreatureObject* player, uint64_t generation) {
	uint64_t recordedGeneration = 0;
	uint64_t waypointID = 0;
	if (!readCleanupRecord(player, recordedGeneration, waypointID) ||
			recordedGeneration != generation)
		return;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return;
	Locker ghostLocker(ghost, player);
	ghost->deleteScreenPlayData(Manager::dataNamespace(), CLEANUP_KEY);
}

bool WorldService::removeOwnedWaypoint(CreatureObject* player, uint64_t waypointID) {
	if (player == nullptr || waypointID == 0 || player->getPlayerObject() == nullptr)
		return waypointID == 0;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	if (!ghost->hasWaypoint(waypointID))
		return true;
	// The cleanup record is written only with the just-created waypoint's immutable
	// object ID and is fenced by the owner and attempt generation. A waypoint name
	// is player-editable and localized when created, so it cannot authorize cleanup.
	ghost->removeWaypoint(waypointID, true, true);
	return !ghost->hasWaypoint(waypointID);
}

bool WorldService::cleanupRecordPresent(CreatureObject* player) const {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	return !ghost->getScreenPlayData(Manager::dataNamespace(), CLEANUP_KEY).isEmpty();
}

bool WorldService::logicalCleanupAcknowledged(CreatureObject* player,
		uint64_t generation) {
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation || snapshot.phase != Phase::NONE)
		return false;
	if (snapshot.retry == RetryState::CLEANUP_PENDING)
		return Manager::instance().completeWorldCleanup(player, generation);
	return snapshot.retry == RetryState::READY || snapshot.retry == RetryState::NONE;
}

bool WorldService::validShrine(CreatureObject* player, SceneObject* shrine) const {
	if (player == nullptr || shrine == nullptr || !player->isPlayerCreature() ||
			player->getPlayerObject() == nullptr || player->isDead() ||
			player->isIncapacitated() || player->getZoneUnsafe() == nullptr ||
			shrine->getZoneUnsafe() != player->getZoneUnsafe() ||
			shrine->getParentID() != player->getParentID() ||
			shrine->getServerObjectCRC() != SHRINE_CRC ||
			!shrine->isInRange(player, SHRINE_RANGE))
		return false;
	return true;
}

bool WorldService::mayStartTrial(CreatureObject* player, SceneObject* shrine) const {
	if (!validShrine(player, shrine) || !Manager::configuredEnabled())
		return false;
	if (cleanupRecordPresent(player))
		return false;
	Alignment alignment;
	if (!Manager::eligibleAlignment(player, alignment))
		return false;
	Snapshot snapshot;
	if (Manager::readSnapshot(player, snapshot)) {
		if (snapshot.completedPrefix >= 5)
			return false;
		if (!isTrialZoneAllowed(snapshot.currentTrial,
				player->getZoneUnsafe()->getZoneName()))
			return false;
	}
	std::lock_guard<std::mutex> guard(mutex);
	return sessions.find(player->getObjectID()) == sessions.end();
}

bool WorldService::usesPersonalTrialShrine(CreatureObject* player, SceneObject* shrine) const {
	if (!validShrine(player, shrine) ||
			(!Manager::configuredEnabled() && !Manager::isEnabledFor(player)))
		return false;
	Alignment alignment;
	if (Manager::eligibleAlignment(player, alignment))
		return true;
	Snapshot snapshot;
	return Manager::readSnapshot(player, snapshot) &&
			(snapshot.completedPrefix < 5 ||
			 (snapshot.completedPrefix == 5 && snapshot.phase == Phase::NONE &&
			  snapshot.finalState != FinalState::NONE));
}

FinalTransitionCode WorldService::prepareFinalTransition(CreatureObject* player,
		SceneObject* shrine, std::string& opaqueConfirmation, int* displayCouncil) {
	if (displayCouncil != nullptr) *displayCouncil = 0;
	opaqueConfirmation.clear();
	if (!validShrine(player, shrine) ||
			player->getPosture() != CreaturePosture::CROUCHED)
		return FinalTransitionCode::INELIGIBLE;
	if (cleanupRecordPresent(player)) {
		// The cleanup marker is an ownership/generation fence for a trial
		// attempt. It is not evidence that this player has begun a final Knight
		// transition. Route incomplete trials through the ordinary start path so
		// its existing CLEANUP_PENDING result keeps cleanup fail-closed while the
		// Shrine reports the correct retry state.
		Snapshot snapshot;
		if (!Manager::readSnapshot(player, snapshot) ||
				snapshot.ownerID != player->getObjectID())
			return FinalTransitionCode::CORRUPT_STATE;
		if (snapshot.completedPrefix < 5)
			return FinalTransitionCode::INELIGIBLE;
		return FinalTransitionCode::PROJECTION_PENDING;
	}
	const FinalTransitionCode result = Manager::instance().prepareFinalTransition(
			player, shrine, opaqueConfirmation);
	if (result == FinalTransitionCode::READY && displayCouncil != nullptr) {
		Snapshot snapshot;
		if (!Manager::readSnapshot(player, snapshot) || snapshot.alignment == Alignment::NONE)
			return FinalTransitionCode::CORRUPT_STATE;
		*displayCouncil = snapshot.alignment == Alignment::LIGHT ? 1 :
			(snapshot.alignment == Alignment::DARK ? 2 : 0);
		if (*displayCouncil == 0) return FinalTransitionCode::CORRUPT_STATE;
	}
	return result;
}

FinalTransitionCode WorldService::confirmFinalTransition(CreatureObject* player,
		SceneObject* shrine, const std::string& opaqueConfirmation) {
	if (!validShrine(player, shrine) ||
			player->getPosture() != CreaturePosture::CROUCHED)
		return FinalTransitionCode::STALE_CONFIRMATION;
	return Manager::instance().confirmFinalTransition(
			player, shrine, opaqueConfirmation);
}

ShrinePresentationResult WorldService::presentFinalTransition(
		CreatureObject* player, SceneObject* shrine) {
	ShrinePresentationResult result;
	if (!validShrine(player, shrine) || player->getPosture() != CreaturePosture::CROUCHED)
		return result;
	Snapshot trial;
	if (!Manager::readSnapshot(player, trial) || trial.ownerID != player->getObjectID() ||
			trial.completedPrefix != 5 || trial.phase != Phase::NONE ||
			trial.finalState != FinalState::DONE)
		return result;
	const int council = EarnedFrsState::authoritativeCouncil(player);
	if ((council != 1 && council != 2) || EarnedFrsState::authoritativeRank(player) < 0 ||
			(council == 1 && trial.alignment != Alignment::LIGHT) ||
			(council == 2 && trial.alignment != Alignment::DARK))
		return result;
	result.council = council;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	ZoneServer* zoneServer = player->getZoneServer();
	if (ghost == nullptr || zoneServer == nullptr)
		return result;
	Locker ghostLocker(ghost, player);
	const String stored = ghost->getScreenPlayData(Manager::dataNamespace(), PRESENTATION_KEY);
	bool firstPresentation = stored.isEmpty();
	ShrinePresentationMarker marker;
	if (!firstPresentation && (!decodeShrinePresentationMarker(stored.toCharArray(), marker) ||
			marker.ownerID != player->getObjectID() || marker.council != council))
		return result;
	// The marker binds the waypoint ID to this owning ghost. A player rename is
	// presentation state, not authority, and must not cause duplicate recovery.
	if (!firstPresentation && ghost->hasWaypoint(marker.waypointID)) {
		result.code = ShrinePresentationCode::ALREADY_PRESENT;
		return result;
	}

	ManagedReference<WaypointObject*> waypoint =
			zoneServer->createObject(0xc456e788, 1).castTo<WaypointObject*>();
	if (waypoint == nullptr)
		return result;
	{
		Locker waypointLocker(waypoint);
		waypoint->setPlanetCRC(String("yavin4").hashCode());
		waypoint->setPosition(council == 1 ? -5575.f : 5079.f, 0,
				council == 1 ? 4905.f : 305.f);
		const char* waypointKey = council == 1 ? LIGHT_ENCLAVE_WAYPOINT :
				DARK_ENCLAVE_WAYPOINT;
		waypoint->setCustomObjectName(
				StringIdManager::instance()->getStringId(String(waypointKey).hashCode()), false);
		waypoint->setActive(true);
	}
	ghost->addWaypoint(waypoint, true, true);
	const std::string encoded = encodeShrinePresentationMarker(
			{player->getObjectID(), council, waypoint->getObjectID()});
	ghost->setScreenPlayData(Manager::dataNamespace(), PRESENTATION_KEY, encoded.c_str());
	if (ghost->getScreenPlayData(Manager::dataNamespace(), PRESENTATION_KEY) != encoded.c_str()) {
		ghost->removeWaypoint(waypoint->getObjectID(), true, true);
		return result;
	}
	result.code = firstPresentation ? ShrinePresentationCode::FIRST_PRESENTATION :
			ShrinePresentationCode::GUIDANCE_RECOVERED;
	try {
		queueTrialNotice(player, PersonalJediTrialNotice::fromSnapshot(trial, true));
	} catch (...) {
	}
	return result;
}

int WorldService::recoverPendingEarnedFrsRobeAtShrine(CreatureObject* player, SceneObject* shrine) {
	if (!validShrine(player, shrine) || player->getPosture() != CreaturePosture::CROUCHED)
		return -1;
	if (!EarnedFrsState::ensureMigrated(player, false))
		return -2;
	const EarnedFrsState::RobeRecoveryRoute route = EarnedFrsState::robeRecoveryRoute(player);
	if (route == EarnedFrsState::RobeRecoveryRoute::LEGACY_FALLBACK)
		return -3;
	if (route != EarnedFrsState::RobeRecoveryRoute::EARNED_JOURNAL)
		return -2;
	if (EarnedFrsState::hasLegacyRecognizedIdentity(player) &&
			!EarnedFrsState::ensureLegacyRankZeroRobeEntitlement(player))
		return -2;
	return static_cast<int>(ObjectManager::instance()->deliverPendingEarnedFrsRobe(player).code);
}

bool validateTrialLayout(Zone* zone, Trial trial, float siteX, float siteY) {
	// A margin around the center does not sample water, POIs or terrain height
	// at future offsets. Check the actual configured waves before issuing a marker.
	Snapshot preview;
	preview.currentTrial = trial;
	preview.hunterProfile = 1;
	preview.lostBranch = 1;
	if (trial == Trial::SIEGE) {
		for (unsigned index = 0; index < 9; ++index) {
			const auto point = PersonalJediSiegeLayout::friendly(index);
			if (!PersonalJediSiegeLayout::clearOfWalls(point, 2.f) ||
					trialPositionFailure(zone, siteX + point.x, siteY + point.y, 2.f)) return false;
		}
		// Check the future walls' entire conservative footprint before publishing
		// the marker. Later route checks account for these same wall locations.
		for (const auto& wall : PersonalJediSiegeLayout::WALLS) {
			for (float dx : {-10.f, -5.f, 0.f, 5.f, 10.f})
				for (float dy : {-10.f, -5.f, 0.f, 5.f, 10.f})
					if (trialPositionFailure(zone, siteX + wall.center.x + dx,
							siteY + wall.center.y + dy, 2.f)) return false;
		}
		if (trialPositionFailure(zone, siteX, siteY, 2.f)) return false;
	}
	for (unsigned value = 1; value <= static_cast<unsigned>(Phase::ASCENSION_REFLECTION); ++value) {
		preview.phase = static_cast<Phase>(value);
		if (combatDefinition(preview) == nullptr) continue;
		CombatPhasePlan plan;
		if (!buildCombatPhasePlan(preview, plan)) return false;
		for (unsigned first = 0, wave = 0; first < plan.totalActors;
				first += plan.activeLimit, ++wave) {
			const unsigned count = std::min(plan.activeLimit, plan.totalActors - first);
			if (trial == Trial::SIEGE) {
				std::vector<PersonalJediTrialPlacement::Point> points;
				if (!PersonalJediSiegeLayout::chooseWave(
						preview.phase == Phase::SIEGE_COMMANDER ? 3 : count,
						32.f + 6.f * wave, preview.phase == Phase::SIEGE_HEAVY ? 4.f : 2.f,
						[&](PersonalJediTrialPlacement::Point p, float clearance) {
							return trialPositionFailure(zone, siteX + p.x, siteY + p.y, clearance) == nullptr;
						}, points)) return false;
				continue;
			}
			for (unsigned index = 0; index < count; ++index) {
				const float angle = PersonalJediTrialPlacement::PI2 * index / count;
				const float radius = plan.radius + 6.f * wave;
				if (trialPositionFailure(zone, siteX + std::cos(angle) * radius,
						siteY + std::sin(angle) * radius, 2.f) != nullptr) return false;
			}
		}
	}
	if (trial == Trial::LOST_JEDI) {
		for (Phase phase : {Phase::LOST_CAMP, Phase::LOST_RUIN, Phase::LOST_DIALOGUE}) {
			PersonalJediTrialWaypoint::Target target;
			if (!PersonalJediTrialWaypoint::lostJediTarget(phase, siteX, siteY, target)) return false;
			// Check an approach corridor and a generous interaction area, not just
			// the objective's origin. This is server collision/terrain validation,
			// not a guarantee about every client-only decorative flora instance.
			for (unsigned step = 1; step <= 10; ++step)
				if (trialPositionFailure(zone, siteX + (target.x - siteX) * step / 10.f,
						siteY + (target.y - siteY) * step / 10.f, 4.f) != nullptr) return false;
			if (trialPositionFailure(zone, target.x, target.y, 6.f) != nullptr) return false;
			const std::vector<PersonalJediTrialPlacement::Point> offsets = phase == Phase::LOST_CAMP ?
					std::vector<PersonalJediTrialPlacement::Point>{{-5.f, 3.f}, {3.f, 2.f}, {-2.f, -4.f}} :
					std::vector<PersonalJediTrialPlacement::Point>{{-6.f, 1.f}, {6.f, -2.f}, {0.f, 5.f}};
			for (const auto& offset : offsets)
				if (trialPositionFailure(zone, target.x + offset.x, target.y + offset.y, 2.f) != nullptr)
					return false;
		}
	}
	return true;
}

bool WorldService::reserveSite(CreatureObject* player, uint64_t generation,
		Trial trial, Session& session) {
	Zone* zone = player == nullptr ? nullptr : player->getZoneUnsafe();
	if (zone == nullptr || player->getParentID() != 0)
		return false;
	PlanetManager* planetManager = zone->getPlanetManager();
	if (planetManager == nullptr)
		return false;
	const float originX = player->getWorldPositionX();
	const float originY = player->getWorldPositionY();
	const std::string zoneName = zone->getZoneName().toCharArray();
	const float siteExtent = personalTrialSiteExtent(trial);
	const EncounterSiteLease::Key key =
			EncounterSiteLease::Key::personalTrial(player->getObjectID(), generation);
	for (float radius : {300.f, 400.f, 500.f}) {
		for (int index = 0; index < 16; ++index) {
			const auto offset = PersonalJediTrialPlacement::siteOffset(generation, index, radius);
			const float x = originX + offset.x;
			const float y = originY + offset.y;
			// Acquire before checking the world: a world spawn that finishes just
			// before this acquisition is then visible to every layout check; one
			// still publishing excludes us until it finishes. Later spawns cannot
			// intrude while this reservation belongs to the trial session.
			EncounterSiteLease::ScopedLease reservation(
					EncounterSiteLease::Registry::instance(), key, zoneName, x, y, siteExtent);
			if (!reservation) continue;
			if (!std::isfinite(x) || !std::isfinite(y) ||
					!zone->isWithinBoundaries(Vector3(x, y, 0)) ||
					!planetManager->isSpawningPermittedAt(x, y, siteExtent))
				continue;
			const float z = zone->getHeight(x, y);
			if (!std::isfinite(z) || CollisionManager::checkSphereCollision(
					Vector3(x, y, z), siteExtent, zone))
				continue;
			const float exitX = x;
			const float exitY = y - 48.f;
			const float exitZ = zone->getHeight(exitX, exitY);
			if (!std::isfinite(exitZ) ||
					!zone->isWithinBoundaries(Vector3(exitX, exitY, exitZ)) ||
					!planetManager->isSpawningPermittedAt(exitX, exitY, 2.f) ||
					CollisionManager::checkSphereCollision(
						Vector3(exitX, exitY, exitZ), 2.f, zone))
				continue;
			if (!validateTrialLayout(zone, trial, x, y)) continue;
			session.ownerID = player->getObjectID();
			session.generation = generation;
			session.zoneName = zoneName;
			session.x = x;
			session.z = z;
			session.y = y;
			session.exitX = exitX;
			session.exitZ = exitZ;
			session.exitY = exitY;
			session.extent = siteExtent;
			session.owner = player;
			reservation.retain();
			return true;
		}
	}
	return false;
}

bool WorldService::createApproachBeacon(CreatureObject* player, uint64_t ownerID,
		uint64_t generation, Trial trial) {
	const Phase approachPhase = trial == Trial::BLADE ? Phase::BLADE_APPROACH :
			trial == Trial::HUNTER ? Phase::HUNTER_APPROACH :
			trial == Trial::LOST_JEDI ? Phase::LOST_SEARCH :
			trial == Trial::SIEGE ? Phase::SIEGE_DEPLOYMENT :
			trial == Trial::ASCENSION ? Phase::ASCENSION_APPROACH : Phase::NONE;
	const EventType approachEvent = trial == Trial::BLADE ?
			EventType::BLADE_APPROACH_REACHED : trial == Trial::HUNTER ?
			EventType::HUNTER_APPROACH_REACHED : trial == Trial::LOST_JEDI ?
			EventType::LOST_SEARCH_CLUE : trial == Trial::SIEGE ?
			EventType::SIEGE_DEPLOYED : EventType::ASCENSION_APPROACH_REACHED;
	if (approachPhase == Phase::NONE || !publicationCurrent(player, generation, approachPhase))
		return false;
	Zone* zone = player == nullptr ? nullptr : player->getZoneUnsafe();
	ZoneServer* zoneServer = zone == nullptr ? nullptr : zone->getZoneServer();
	if (zoneServer == nullptr)
		return false;
	Session session;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return false;
		session = found->second;
	}
	ManagedReference<SceneObject*> beacon = zoneServer->createObject(BEACON_CRC, 0);
	if (beacon == nullptr)
		return false;
	if (!trackCreatedObject(ownerID, generation, beacon)) {
		destroyPhysicalObject(beacon);
		return false;
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.beacon = beacon;
	}
	{
		Locker beaconLocker(beacon);
		const char* name = trial == Trial::BLADE ? "@custom_knight_frs:trial_device_blade" :
				trial == Trial::HUNTER ? "@custom_knight_frs:trial_device_hunter" :
				trial == Trial::LOST_JEDI ? "@custom_knight_frs:trial_device_lost" :
				trial == Trial::SIEGE ? "@custom_knight_frs:trial_device_siege" :
				"@custom_knight_frs:trial_device_ascension";
		beacon->setCustomObjectName(
				StringIdManager::instance()->getStringId(String(name).hashCode()), true);
		beacon->setObjectMenuComponent(trial == Trial::BLADE || trial == Trial::HUNTER ?
				"PersonalJediTrialBeaconMenuComponent" :
				"PersonalJediTrialObjectiveMenuComponent");
	}
	ActorSpec spec;
	spec.team = Team::OBJECTIVE;
	spec.role = Role::PHASE_TRIGGER;
	spec.templateCRC = BEACON_CRC;
	spec.allowedEvents = eventMask(approachEvent);
	if (!Manager::instance().registerActor(player, beacon, spec))
		return false;
	if (!publicationCurrent(player, generation, approachPhase))
		return false;
	{
		Locker beaconLocker(beacon);
		beacon->initializePosition(session.x, session.z, session.y);
		if (!zone->transferObject(beacon, -1, true))
			return false;
	}
	if (!exactWorldPlacement(beacon, zone, session.x, session.z, session.y))
		return false;
	if (!publicationCurrent(player, generation, approachPhase))
		return false;
	PlayerObject* ghost = player->getPlayerObject();
	ManagedReference<WaypointObject*> waypoint = ghost == nullptr ? nullptr :
			zoneServer->createObject(0xc456e788, 1).castTo<WaypointObject*>();
	if (waypoint == nullptr)
		return false;
	if (!trackCreatedObject(ownerID, generation, waypoint)) {
		destroyPhysicalObject(waypoint);
		return false;
	}
	{
		Locker waypointLocker(waypoint);
		waypoint->setPlanetCRC(String(session.zoneName.c_str()).hashCode());
		waypoint->setPosition(session.x, 0, session.y);
		PersonalJediTrialWaypoint::Target label;
		if (!PersonalJediTrialWaypoint::trialTarget(trial, approachPhase,
				session.x, session.y, label)) return false;
		waypoint->setCustomObjectName(UnicodeString(label.name), false);
		waypoint->setActive(true);
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.waypoint = waypoint;
	}
	if (!persistCleanupRecord(player, generation, waypoint->getObjectID()))
		return false;
	if (!publicationCurrent(player, generation, approachPhase))
		return false;
	ghost->addWaypoint(waypoint, false, true);
	if (!publicationCurrent(player, generation, approachPhase)) {
		removeOwnedWaypoint(player, waypoint->getObjectID());
		return false;
	}
	return true;
}

bool WorldService::offerRestart(CreatureObject* player, SceneObject* shrine) {
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.phase == Phase::NONE || snapshot.completedPrefix >= 5) return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(snapshot.ownerID);
		if (found == sessions.end() || found->second.generation != snapshot.generation ||
				found->second.cancelRequested) return false;
	}
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) return false;
	Locker ghostLocker(ghost, player);
	ghost->removeSuiBoxType(SuiWindowType::PERSONAL_JEDI_TRIAL_RESTART);
	ManagedReference<SuiMessageBox*> box = new SuiMessageBox(player, SuiWindowType::PERSONAL_JEDI_TRIAL_RESTART);
	box->setPromptTitle("Restart Current Knight Trial?");
	box->setPromptText("Your current Knight Trial is still in progress. End this attempt so you can request a different site? Only this unfinished attempt will be cancelled. All completed trials remain saved. After the site clears, meditate again for a new named waypoint.");
	box->setOkButton(true, "End This Attempt");
	box->setCancelButton(true, "Keep Current Attempt");
	box->setCallback(new TrialRestartCallback(player, shrine, snapshot));
	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
	return true;
}

bool WorldService::restartAttemptAtShrine(CreatureObject* player, SceneObject* shrine,
		uint64_t generation, Trial trial) {
	if (!validShrine(player, shrine) || !Manager::configuredEnabled() ||
			player->getPosture() != CreaturePosture::CROUCHED) return false;
	Locker playerLocker(player);
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation || snapshot.currentTrial != trial ||
			snapshot.phase == Phase::NONE || snapshot.completedPrefix >= 5) return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(snapshot.ownerID);
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested) return false;
		found->second.cancelledByOwner = true;
	}
	if (!Manager::instance().notifyWorldFailure(player, generation, FailureReason::ABANDONED)) return false;
	scheduleCleanup(snapshot.ownerID, generation, false);
	return true;
}

WorldCode WorldService::startNextTrial(CreatureObject* player, SceneObject* shrine) {
	if (!validShrine(player, shrine))
		return WorldCode::INVALID_SHRINE;
	if (!Manager::configuredEnabled())
		return WorldCode::DISABLED;
	if (offerRestart(player, shrine)) return WorldCode::RESTART_CONFIRMATION;
	if (cleanupRecordPresent(player))
		return WorldCode::CLEANUP_PENDING;
	Snapshot before;
	if (Manager::readSnapshot(player, before)) {
		if (before.completedPrefix >= 5)
			return WorldCode::INELIGIBLE;
		if (!isTrialZoneAllowed(before.currentTrial,
				player->getZoneUnsafe()->getZoneName()))
			return WorldCode::WRONG_PLANET;
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		if (sessions.find(player->getObjectID()) != sessions.end())
			return WorldCode::CLEANUP_PENDING;
	}
	Time now;
	std::string opaqueGeneration;
	const StartCode started = Manager::instance().startAttempt(
			player, now.getMiliTime() + ATTEMPT_DURATION_MS, opaqueGeneration);
	if (started != StartCode::STARTED)
		return startResult(started);
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) ||
			(snapshot.currentTrial != Trial::BLADE && snapshot.currentTrial != Trial::HUNTER &&
			 snapshot.currentTrial != Trial::LOST_JEDI && snapshot.currentTrial != Trial::SIEGE &&
			 snapshot.currentTrial != Trial::ASCENSION) ||
			(snapshot.phase != Phase::BLADE_APPROACH && snapshot.phase != Phase::HUNTER_APPROACH &&
			 snapshot.phase != Phase::LOST_SEARCH && snapshot.phase != Phase::SIEGE_DEPLOYMENT &&
			 snapshot.phase != Phase::ASCENSION_APPROACH))
		return WorldCode::CORRUPT_STATE;
	const uint64_t ownerID = player->getObjectID();
	const uint64_t generation = snapshot.generation;
	if (!persistCleanupRecord(player, generation, 0)) {
		Manager::instance().notifyWorldFailure(player, generation, FailureReason::SPAWN_FAILED);
		Manager::instance().registry().invalidateOwner(ownerID, generation);
		if (Manager::instance().completeWorldCleanup(player, generation))
			clearCleanupRecord(player, generation);
		return WorldCode::SPAWN_FAILED;
	}
	Session session;
	bool siteReserved = false;
	try {
		// One session owns every staged actor and prop for its current trial. Reserving the
		// full bounded trial budget before the first create prevents an allocation
		// failure after an object has been created but before it can be tracked.
		session.objects.reserve(MAX_TRACKED_OBJECTS_PER_ATTEMPT);
		siteReserved = reserveSite(player, generation, snapshot.currentTrial, session);
	} catch (...) {
		Manager::instance().notifyWorldFailure(player, generation,
				FailureReason::SPAWN_FAILED);
		Manager::instance().registry().invalidateOwner(ownerID, generation);
		if (Manager::instance().completeWorldCleanup(player, generation))
			clearCleanupRecord(player, generation);
		return WorldCode::SPAWN_FAILED;
	}
	if (!siteReserved) {
		Manager::instance().notifyWorldFailure(player, generation,
				FailureReason::SPAWN_FAILED);
		Manager::instance().registry().invalidateOwner(ownerID, generation);
		if (Manager::instance().completeWorldCleanup(player, generation))
			clearCleanupRecord(player, generation);
		return WorldCode::NO_SAFE_SITE;
	}
	session.deadline = snapshot.deadline;
	if (snapshot.currentTrial == Trial::ASCENSION)
		session.ascensionPhase = snapshot.phase;
	const float siteX = session.x;
	const float siteY = session.y;
	session.publishing = true;
	SiteLeaseGuard siteLease(ownerID, generation);
	bool inserted = false;
	try {
		std::lock_guard<std::mutex> guard(mutex);
		inserted = sessions.emplace(ownerID, std::move(session)).second;
	} catch (...) {
		Manager::instance().notifyWorldFailure(player, generation,
				FailureReason::SPAWN_FAILED);
		Manager::instance().registry().invalidateOwner(ownerID, generation);
		if (Manager::instance().completeWorldCleanup(player, generation))
			clearCleanupRecord(player, generation);
		return WorldCode::SPAWN_FAILED;
	}
	if (!inserted) {
		Manager::instance().notifyWorldFailure(player, snapshot.generation,
				FailureReason::SPAWN_FAILED);
		Manager::instance().registry().invalidateOwner(player->getObjectID(), snapshot.generation);
		if (Manager::instance().completeWorldCleanup(player, snapshot.generation))
			clearCleanupRecord(player, generation);
		return WorldCode::CLEANUP_PENDING;
	}
	siteLease.commit();
	bool beaconCreated = false;
	{
		PublicationGuard publication(*this, ownerID, generation, true);
		Snapshot current;
		if (!Manager::readSnapshot(player, current) || current.ownerID != ownerID ||
				current.generation != generation || current.currentTrial != snapshot.currentTrial ||
				current.phase != snapshot.phase) {
			Manager::instance().notifyWorldFailure(player, generation,
					FailureReason::SPAWN_FAILED);
			scheduleCleanup(ownerID, generation, false);
			return WorldCode::CLEANUP_PENDING;
		}
		if (publication.acquired()) {
			try {
				beaconCreated = createApproachBeacon(player, ownerID, generation,
						current.currentTrial);
			} catch (...) {
				beaconCreated = false;
			}
			if (beaconCreated)
				publication.commit(current.phase);
		}
	}
	if (!beaconCreated) {
		Manager::instance().notifyWorldFailure(player, snapshot.generation,
				FailureReason::SPAWN_FAILED);
		scheduleCleanup(snapshot.ownerID, snapshot.generation, false);
		return WorldCode::SPAWN_FAILED;
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return WorldCode::CLEANUP_PENDING;
	}
	player->sendSystemMessage(StringIdManager::instance()->getStringId(
			String("@custom_knight_frs:trial_site_coordinates").hashCode()).toString() +
			String::valueOf(siteX) + ", " + String::valueOf(siteY) + ".");
	scheduleWatchdog(ownerID, generation);
	return WorldCode::STARTED;
}

bool WorldService::publishInteractivePhase(CreatureObject* player,
		uint64_t generation, Phase phase) {
	InteractivePhaseDefinition definition;
	if (player == nullptr || !interactivePhase(phase, definition) ||
			!publicationCurrent(player, generation, phase))
		return false;
	Zone* zone = player->getZoneUnsafe();
	ZoneServer* zoneServer = zone == nullptr ? nullptr : zone->getZoneServer();
	PlanetManager* planetManager = zone == nullptr ? nullptr : zone->getPlanetManager();
	if (zoneServer == nullptr || planetManager == nullptr)
		return false;
	float x = 0;
	float y = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		x = found->second.x + definition.offsetX;
		y = found->second.y + definition.offsetY;
	}
	const float z = zone->getHeight(x, y);
	if (const char* failure = trialPositionFailure(zone, x, y, 6.f))
		return reportTrialPlacementFailure(player, generation, phase, failure, x, y);
	struct PropPlacement {
		uint32_t crc;
		float offsetX;
		float offsetY;
		float heading;
	};
	std::vector<PropPlacement> phaseProps;
	phaseProps.reserve(3);
	if (phase == Phase::LOST_CAMP) {
		phaseProps.push_back({LOST_CAMP_TENT_CRC, -5.f, 3.f, 0.4f});
		phaseProps.push_back({LOST_CAMP_FIRE_CRC, 3.f, 2.f, 0.f});
		phaseProps.push_back({LOST_CAMP_CRATE_CRC, -2.f, -4.f, -0.8f});
	} else if (phase == Phase::LOST_RUIN || phase == Phase::LOST_DIALOGUE) {
		phaseProps.push_back({LOST_RUIN_PILLAR_CRC, -6.f, 1.f, 0.7f});
		phaseProps.push_back({LOST_RUIN_PILLAR_CRC, 6.f, -2.f, -0.9f});
		phaseProps.push_back({LOST_RUIN_ALTAR_CRC, 0.f, 5.f, 0.f});
	}
	std::vector<ManagedReference<SceneObject*>> stagedProps;
	stagedProps.reserve(phaseProps.size());
	// Check the whole batch before exposing its intentionally close scenery.
	for (const auto& placement : phaseProps) {
		const float propX = x + placement.offsetX, propY = y + placement.offsetY;
		if (const char* failure = trialPositionFailure(zone, propX, propY, 2.f))
			return reportTrialPlacementFailure(player, generation, phase, failure, propX, propY);
	}
	for (const auto& placement : phaseProps) {
		ManagedReference<SceneObject*> prop = zoneServer->createObject(placement.crc, 0);
		if (prop == nullptr)
			return false;
		if (!trackCreatedObject(player->getObjectID(), generation, prop)) {
			destroyPhysicalObject(prop);
			return false;
		}
		stagedProps.push_back(prop);
	}
	for (size_t index = 0; index < phaseProps.size(); ++index) {
		const auto& placement = phaseProps[index];
		const float propX = x + placement.offsetX;
		const float propY = y + placement.offsetY;
		const float propZ = zone->getHeight(propX, propY);
		if (!publicationCurrent(player, generation, phase)) return false;
		Locker propLocker(stagedProps[index]);
		stagedProps[index]->initializePosition(propX, propZ, propY);
		stagedProps[index]->setDirection(placement.heading);
		if (!zone->transferObject(stagedProps[index], -1, true))
			return false;
	}
	ManagedReference<SceneObject*> objective;
	bool objectiveTracked = false;
	uint32_t objectiveCRC = BEACON_CRC;
	if (phase == Phase::LOST_DIALOGUE) {
		CreatureManager* creatureManager = zone->getCreatureManager();
		CreatureTemplate* creatureTemplate =
				CreatureTemplateManager::instance()->getTemplate(LOST_DIALOGUE_CRC);
		if (creatureManager == nullptr || creatureTemplate == nullptr)
			return false;
		const String serverTemplate = creatureManager->getTemplateToSpawn(LOST_DIALOGUE_CRC);
		if (serverTemplate.isEmpty())
			return false;
		ManagedReference<CreatureObject*> created = creatureManager->createCreature(
				serverTemplate.hashCode(), false, LOST_DIALOGUE_CRC);
		if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
			destroyPhysicalObject(created);
			return false;
		}
		objectiveTracked = created != nullptr;
		ManagedReference<AiAgent*> missingJedi =
				created == nullptr ? nullptr : created->asAiAgent();
		if (missingJedi == nullptr)
			return false;
		{
			Locker missingJediLocker(missingJedi);
			missingJedi->loadTemplateData(creatureTemplate);
			Balance::applyTripleHealth(missingJedi.get());
			missingJedi->setRespawnTimer(0);
			missingJedi->setDespawnOnNoPlayerInRange(false);
			if (missingJedi->getCreatureTemplate() == nullptr ||
					missingJedi->getCreatureTemplate()->getTemplateName().hashCode() !=
							LOST_DIALOGUE_CRC)
				return false;
		}
		objective = missingJedi;
		objectiveCRC = LOST_DIALOGUE_CRC;
	} else {
		objective = zoneServer->createObject(BEACON_CRC, 0);
	}
	if (objective == nullptr)
		return false;
	if (!objectiveTracked && !trackCreatedObject(player->getObjectID(), generation, objective)) {
		destroyPhysicalObject(objective);
		return false;
	}
	{
		Locker objectiveLocker(objective);
		const UnicodeString localizedName = StringIdManager::instance()->getStringId(
				String(definition.name).hashCode());
		if (phase != Phase::LOST_DIALOGUE || !localizedName.isEmpty())
			objective->setCustomObjectName(localizedName, true);
		objective->setObjectMenuComponent(definition.menuComponent);
	}
	ActorSpec spec;
	spec.team = Team::OBJECTIVE;
	spec.role = Role::PHASE_TRIGGER;
	spec.templateCRC = objectiveCRC;
	spec.allowedEvents = eventMask(definition.event);
	if (!Manager::instance().registerActor(player, objective, spec) ||
			!publicationCurrent(player, generation, phase))
		return false;
	if (phase == Phase::LOST_DIALOGUE) {
		ManagedReference<AiAgent*> missingJedi = objective->asAiAgent();
		if (missingJedi == nullptr)
			return false;
		zone->getCreatureManager()->placeCreature(missingJedi, x, z, y, 0, 0);
	} else {
		Locker objectiveLocker(objective);
		objective->initializePosition(x, z, y);
		if (!zone->transferObject(objective, -1, true))
			return false;
	}
	if (!exactWorldPlacement(objective, zone, x, z, y) ||
			!publicationCurrent(player, generation, phase))
		return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.beacon = objective;
	}
	if (phase == Phase::LOST_DIALOGUE) {
		ManagedReference<AiAgent*> missingJedi = objective->asAiAgent();
		if (missingJedi == nullptr)
			return false;
		Locker missingJediLocker(missingJedi);
		missingJedi->activateLoad("");
	}
	player->sendSystemMessage(phase == Phase::LOST_CAMP ?
			"@custom_knight_frs:trial_lost_camp_guidance" :
			phase == Phase::LOST_RUIN ?
			"@custom_knight_frs:trial_lost_ruin_guidance" :
			"@custom_knight_frs:trial_lost_dialogue_prompt");
	return true;
}

bool WorldService::publishTimedPhaseTrigger(CreatureObject* player,
		uint64_t generation, Phase phase) {
	EventType event = EventType::HUNTER_WARNING_FINISHED;
	uint64_t delayMs = 0;
	if (player == nullptr || !timedPhase(phase, event, delayMs) ||
			!publicationCurrent(player, generation, phase))
		return false;
	Zone* zone = player->getZoneUnsafe();
	ZoneServer* zoneServer = zone == nullptr ? nullptr : zone->getZoneServer();
	if (zoneServer == nullptr)
		return false;
	ManagedReference<SceneObject*> trigger = zoneServer->createObject(BEACON_CRC, 0);
	if (trigger == nullptr)
		return false;
	if (!trackCreatedObject(player->getObjectID(), generation, trigger)) {
		destroyPhysicalObject(trigger);
		return false;
	}
	ActorSpec spec;
	spec.team = Team::OBJECTIVE;
	spec.role = Role::PHASE_TRIGGER;
	spec.templateCRC = BEACON_CRC;
	spec.allowedEvents = eventMask(event);
	if (!Manager::instance().registerActor(player, trigger, spec) ||
			!publicationCurrent(player, generation, phase))
		return false;
	player->sendSystemMessage(phase == Phase::HUNTER_WARNING ?
			"@custom_knight_frs:trial_hunter_warning" :
			"@custom_knight_frs:trial_hunter_pause");
	ManagedWeakReference<CreatureObject*> owner = player;
	ManagedReference<SceneObject*> exactTrigger = trigger;
	Core::getTaskManager()->scheduleTask([owner, exactTrigger, generation, phase, event]() mutable {
		ManagedReference<CreatureObject*> currentOwner = owner.get();
		if (currentOwner == nullptr || exactTrigger == nullptr)
			return;
		Snapshot current;
		if (!Manager::readSnapshot(currentOwner, current) ||
				current.generation != generation || current.phase != phase)
			return;
		const ApplyCode result = Manager::instance().notifyRegisteredInteraction(
				currentOwner, exactTrigger, event);
		WorldService::instance().actorEventResolved(exactTrigger, result);
	}, "PersonalJediTrialTimedPhase", delayMs);
	return true;
}

bool WorldService::publishSiegePositions(CreatureObject* player,
		uint64_t generation, Phase phase) {
	if (player == nullptr || phase != Phase::SIEGE_ASSAULT ||
			!publicationCurrent(player, generation, phase))
		return false;
	Zone* zone = player->getZoneUnsafe();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	PlanetManager* planetManager = zone == nullptr ? nullptr : zone->getPlanetManager();
	if (creatureManager == nullptr || planetManager == nullptr)
		return reportSiegePublicationFailure(generation, "world-services");
	float siteX = 0;
	float siteY = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || !found->second.siegePositions.empty())
			return false;
		siteX = found->second.x;
		siteY = found->second.y;
	}
	std::vector<ManagedReference<AiAgent*>> staged;
	std::vector<uint32_t> stagedCRCs;
	staged.reserve(9);
	stagedCRCs.reserve(9);
	for (int index = 0; index < 9; ++index) {
		const char* templateName = index < 3 ? "custom_knight_trial_siege_position" :
				"custom_knight_trial_siege_ally";
		const uint32_t mobileCRC = String(templateName).hashCode();
		CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(mobileCRC);
		const String serverTemplate = creatureManager->getTemplateToSpawn(mobileCRC);
		if (creatureTemplate == nullptr || serverTemplate.isEmpty())
			return reportSiegePublicationFailure(generation, "actor-template", templateName);
		ManagedReference<CreatureObject*> created = creatureManager->createCreature(
				serverTemplate.hashCode(), false, mobileCRC);
		if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
			destroyPhysicalObject(created);
			return reportSiegePublicationFailure(generation, "actor-track", templateName);
		}
		ManagedReference<AiAgent*> position = created == nullptr ? nullptr : created->asAiAgent();
		if (position == nullptr)
			return reportSiegePublicationFailure(generation, "actor-create", templateName);
		{
			Locker positionLocker(position);
			position->loadTemplateData(creatureTemplate);
			position->setRespawnTimer(0);
			position->setDespawnOnNoPlayerInRange(false);
			if (position->getCreatureTemplate() == nullptr ||
					position->getCreatureTemplate()->getTemplateName().hashCode() != mobileCRC)
				return reportSiegePublicationFailure(generation, "actor-load", templateName);
		}
		staged.push_back(position);
		stagedCRCs.push_back(mobileCRC);
	}
	for (int index = 0; index < 9; ++index) {
		ActorSpec spec;
		spec.team = Team::FRIENDLY;
		spec.role = index == 0 ? Role::SIEGE_POSITION_1 :
				index == 1 ? Role::SIEGE_POSITION_2 : index == 2 ?
				Role::SIEGE_POSITION_3 : Role::SIEGE_ALLY;
		spec.templateCRC = stagedCRCs[index];
		spec.allowedEvents = index < 3 ? eventMask(EventType::SIEGE_POSITION_LOST) :
				eventMask(EventType::SIEGE_ASSAULT_OBJECTIVE);
		if (!Manager::instance().registerActor(player, staged[index], spec))
			return reportSiegePublicationFailure(generation, "actor-register",
					index < 3 ? "custom_knight_trial_siege_position" :
					"custom_knight_trial_siege_ally");
	}
	for (int index = 0; index < 9; ++index) {
		const float angle = 6.283185307179586f * (index < 3 ? index : index - 3) /
				(index < 3 ? 3.f : 6.f);
		const auto point = PersonalJediSiegeLayout::friendly(index);
		const float x = siteX + point.x;
		const float y = siteY + point.y;
		const float z = zone->getHeight(x, y);
		const char* templateName = index < 3 ? "custom_knight_trial_siege_position" :
				"custom_knight_trial_siege_ally";
		if (const char* failure = trialPositionFailure(zone, x, y, 2.f))
			return reportTrialPlacementFailure(player, generation, phase, failure, x, y);
		creatureManager->placeCreature(staged[index], x, z, y, 0, angle);
		if (!exactWorldPlacement(staged[index], zone, x, z, y))
			return reportSiegePublicationFailure(generation, "actor-placement", templateName, x, y, true);
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.siegePositions.assign(staged.begin(), staged.begin() + 3);
		found->second.supportActors.assign(staged.begin() + 3, staged.end());
	}
	struct PropPlacement {
		uint32_t crc;
		float offsetX;
		float offsetY;
		float heading;
	};
	const auto& walls = PersonalJediSiegeLayout::WALLS;
	const PropPlacement props[] = {
		{SIEGE_WALL_CRC, walls[0].center.x, walls[0].center.y, walls[0].heading},
		{SIEGE_WALL_CRC, walls[1].center.x, walls[1].center.y, walls[1].heading},
		{SIEGE_WALL_CRC, walls[2].center.x, walls[2].center.y, walls[2].heading},
		{SIEGE_COMMAND_CRC, 0.f, 0.f, 0.f}
	};
	ZoneServer* zoneServer = zone->getZoneServer();
	if (zoneServer == nullptr)
		return reportSiegePublicationFailure(generation, "zone-server");
	for (const auto& placement : props) {
		const float x = siteX + placement.offsetX;
		const float y = siteY + placement.offsetY;
		const float z = zone->getHeight(x, y);
		const char* templateName = placement.crc == SIEGE_WALL_CRC ?
				"military_wall_weak_rebl_16_style_01" : "camp_control_panel";
		if (!std::isfinite(z))
			return reportSiegePublicationFailure(generation, "prop-height", templateName, x, y, true);
		if (!zone->isWithinBoundaries(Vector3(x, y, z)))
			return reportSiegePublicationFailure(generation, "prop-boundary", templateName, x, y, true);
		if (!planetManager->isSpawningPermittedAt(x, y, 2.f))
			return reportSiegePublicationFailure(generation, "prop-permission", templateName, x, y, true);
		ManagedReference<SceneObject*> prop = zoneServer->createObject(placement.crc, 0);
		if (prop == nullptr)
			return reportSiegePublicationFailure(generation, "prop-create", templateName, x, y, true);
		if (!trackCreatedObject(player->getObjectID(), generation, prop)) {
			destroyPhysicalObject(prop);
			return reportSiegePublicationFailure(generation, "prop-track", templateName, x, y, true);
		}
		{
			Locker propLocker(prop);
			prop->initializePosition(x, z, y);
			prop->setDirection(placement.heading);
			if (!zone->transferObject(prop, -1, true))
				return reportSiegePublicationFailure(generation, "prop-transfer", templateName, x, y, true);
		}
		if (!exactWorldPlacement(prop, zone, x, z, y))
			return reportSiegePublicationFailure(generation, "prop-placement", templateName, x, y, true);
		if (!publicationCurrent(player, generation, phase))
			return false;
	}
	for (size_t index = 3; index < staged.size(); ++index) {
		if (!publicationCurrent(player, generation, phase))
			return false;
		Locker allyLocker(staged[index]);
		staged[index]->activateLoad("");
	}
	return publicationCurrent(player, generation, phase);
}

bool WorldService::publishSiegeCommanderGuards(CreatureObject* player,
		uint64_t generation, Phase phase) {
	if (player == nullptr || phase != Phase::SIEGE_COMMANDER ||
			!publicationCurrent(player, generation, phase))
		return false;
	Zone* zone = player->getZoneUnsafe();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	PlanetManager* planetManager = zone == nullptr ? nullptr : zone->getPlanetManager();
	if (creatureManager == nullptr || planetManager == nullptr)
		return false;
	float siteX = 0;
	float siteY = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || !found->second.siegeCommanderGuards.empty())
			return false;
		siteX = found->second.x;
		siteY = found->second.y;
	}
	const uint32_t mobileCRC = String("custom_knight_trial_siege_commander_guard").hashCode();
	CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(mobileCRC);
	const String serverTemplate = creatureManager->getTemplateToSpawn(mobileCRC);
	if (creatureTemplate == nullptr || serverTemplate.isEmpty())
		return false;
	std::vector<ManagedReference<AiAgent*>> staged;
	staged.reserve(2);
	for (size_t index = 0; index < 2; ++index) {
		ManagedReference<CreatureObject*> created = creatureManager->createCreature(
				serverTemplate.hashCode(), false, mobileCRC);
		if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
			destroyPhysicalObject(created);
			return false;
		}
		ManagedReference<AiAgent*> guard = created == nullptr ? nullptr : created->asAiAgent();
		if (guard == nullptr)
			return false;
		{
			Locker guardLocker(guard);
			guard->loadTemplateData(creatureTemplate);
			guard->setRespawnTimer(0);
			guard->setDespawnOnNoPlayerInRange(false);
			if (guard->getCreatureTemplate() == nullptr ||
					guard->getCreatureTemplate()->getTemplateName().hashCode() != mobileCRC)
				return false;
		}
		staged.push_back(guard);
	}
	for (auto& guard : staged) {
		ActorSpec spec;
		spec.team = Team::HOSTILE;
		spec.role = Role::SIEGE_COMMANDER_GUARD;
		spec.templateCRC = mobileCRC;
		spec.allowedEvents = eventMask(EventType::SIEGE_COMMANDER_DIED);
		if (!Manager::instance().registerActor(player, guard, spec))
			return false;
	}
	// Guards remain off-world until the commander group has a validated layout.
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.siegeCommanderGuards = staged;
	}
	return publicationCurrent(player, generation, phase);
}

bool WorldService::publishLostAlly(CreatureObject* player,
		uint64_t generation, Phase phase) {
	if (player == nullptr || phase != Phase::LOST_BRANCH ||
			!publicationCurrent(player, generation, phase))
		return false;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.generation != generation ||
			snapshot.currentTrial != Trial::LOST_JEDI || snapshot.phase != phase ||
			snapshot.lostBranch != 2)
		return false;
	Zone* zone = player->getZoneUnsafe();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	PlanetManager* planetManager = zone == nullptr ? nullptr : zone->getPlanetManager();
	if (creatureManager == nullptr || planetManager == nullptr)
		return false;
	float x = 0;
	float y = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || !found->second.supportActors.empty())
			return false;
		x = found->second.x + 6.f;
		y = found->second.y + 6.f;
	}
	const float z = zone->getHeight(x, y);
	if (!std::isfinite(z) || !zone->isWithinBoundaries(Vector3(x, y, z)) ||
			!planetManager->isSpawningPermittedAt(x, y, 2.f) ||
			CollisionManager::checkSphereCollision(Vector3(x, y, z), 2.f, zone))
		return false;
	const uint32_t mobileCRC = String("custom_knight_trial_lost_ally").hashCode();
	CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(mobileCRC);
	const String serverTemplate = creatureManager->getTemplateToSpawn(mobileCRC);
	if (creatureTemplate == nullptr || serverTemplate.isEmpty())
		return false;
	ManagedReference<CreatureObject*> created = creatureManager->createCreature(
			serverTemplate.hashCode(), false, mobileCRC);
	if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
		destroyPhysicalObject(created);
		return false;
	}
	ManagedReference<AiAgent*> ally = created == nullptr ? nullptr : created->asAiAgent();
	if (ally == nullptr)
		return false;
	{
		Locker allyLocker(ally);
		ally->loadTemplateData(creatureTemplate);
		Balance::applyTripleHealth(ally.get());
		ally->setRespawnTimer(0);
		ally->setDespawnOnNoPlayerInRange(false);
		if (ally->getCreatureTemplate() == nullptr ||
				ally->getCreatureTemplate()->getTemplateName().hashCode() != mobileCRC)
			return false;
	}
	ActorSpec spec;
	spec.team = Team::FRIENDLY;
	spec.role = Role::LOST_ALLY;
	spec.templateCRC = mobileCRC;
	spec.allowedEvents = eventMask(EventType::LOST_BRANCH_RESOLVED);
	if (!Manager::instance().registerActor(player, ally, spec) ||
			!publicationCurrent(player, generation, phase))
		return false;
	creatureManager->placeCreature(ally, x, z, y, 0, 0);
	if (!exactWorldPlacement(ally, zone, x, z, y) ||
			!publicationCurrent(player, generation, phase))
		return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.supportActors.push_back(ally);
	}
	{
		Locker allyLocker(ally);
		ally->activateLoad("");
	}
	return publicationCurrent(player, generation, phase);
}

bool WorldService::publishAscensionGuardians(CreatureObject* player,
		uint64_t generation) {
	if (player == nullptr || !publicationCurrent(player, generation,
			Phase::ASCENSION_GUARDIANS))
		return false;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation || snapshot.currentTrial != Trial::ASCENSION ||
			snapshot.phase != Phase::ASCENSION_GUARDIANS || snapshot.guardianMask != 0)
		return false;
	Zone* zone = player->getZoneUnsafe();
	ZoneServer* zoneServer = zone == nullptr ? nullptr : zone->getZoneServer();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	if (zoneServer == nullptr || creatureManager == nullptr)
		return false;
	float siteX = 0;
	float siteZ = 0;
	float siteY = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.ascensionBuilding != nullptr)
			return false;
		siteX = found->second.x;
		siteZ = found->second.z;
		siteY = found->second.y;
	}

	ManagedReference<BuildingObject*> building = zoneServer->createObject(
			ASCENSION_BUILDING_CRC, 0).castTo<BuildingObject*>();
	if (building == nullptr)
		return false;
	if (!trackCreatedObject(player->getObjectID(), generation, building)) {
		destroyPhysicalObject(building);
		return false;
	}
	{
		Locker buildingLocker(building);
		building->initializePosition(siteX, siteZ, siteY);
		building->setCustomObjectName(StringIdManager::instance()->getStringId(
				String("@custom_knight_frs:trial_ascension_bunker").hashCode()), false);
		building->setMissionScenarioStructure(true);
		building->setPublicStructure(true);
		building->setContainerComponent("PersonalJediTrialContainerComponent");
		building->createCellObjects();
	}
	if (building->getTotalCellNumber() != 18)
		return false;
	for (int cellNumber = 1; cellNumber <= 18; ++cellNumber) {
		CellObject* cell = building->getCell(cellNumber);
		if (cell == nullptr)
			return false;
		Locker cellLocker(cell);
		cell->setContainerComponent("PersonalJediTrialContainerComponent");
		cell->setContainerInheritPermissionsFromParent(false);
		cell->setContainerDefaultDenyPermission(ContainerPermissions::WALKIN);
	}
	for (size_t index = 0; index < 3; ++index) {
		CellObject* cell = building->getCell(ASCENSION_GUARDIAN_CELLS[index]);
		if (cell == nullptr || building->getCellName(ASCENSION_GUARDIAN_CELLS[index]) !=
				ASCENSION_GUARDIAN_CELL_NAMES[index])
			return false;
	}
	CellObject* chamber = building->getCell(ASCENSION_CHAMBER_CELL);
	if (chamber == nullptr || building->getCellName(ASCENSION_CHAMBER_CELL) !=
			ASCENSION_CHAMBER_CELL_NAME)
		return false;

	std::vector<ManagedReference<AiAgent*>> guardians;
	guardians.reserve(3);
	for (size_t index = 0; index < 3; ++index) {
		const uint32_t mobileCRC = String(ASCENSION_GUARDIAN_TEMPLATES[index]).hashCode();
		CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(mobileCRC);
		const String serverTemplate = creatureManager->getTemplateToSpawn(mobileCRC);
		if (creatureTemplate == nullptr || serverTemplate.isEmpty())
			return false;
		ManagedReference<CreatureObject*> created = creatureManager->createCreature(
				serverTemplate.hashCode(), false, mobileCRC);
		if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
			destroyPhysicalObject(created);
			return false;
		}
		ManagedReference<AiAgent*> guardian = created == nullptr ? nullptr : created->asAiAgent();
		if (guardian == nullptr)
			return false;
		{
			Locker guardianLocker(guardian);
			guardian->loadTemplateData(creatureTemplate);
			Balance::applyTripleHealth(guardian.get());
			guardian->setRespawnTimer(0);
			guardian->setDespawnOnNoPlayerInRange(false);
			guardian->addSkillMod(SkillModManager::TEMPLATE,
					"private_pve_direct_damage_percent", 70, false);
			if (index == 2) {
				guardian->addSkillMod(SkillModManager::TEMPLATE,
						"melee_defense", 35, false);
				guardian->addSkillMod(SkillModManager::TEMPLATE,
						"ranged_defense", 35, false);
			}
			if (guardian->getCreatureTemplate() == nullptr ||
					guardian->getCreatureTemplate()->getTemplateName().hashCode() != mobileCRC)
				return false;
		}
		ActorSpec spec;
		spec.team = Team::HOSTILE;
		spec.role = index == 0 ? Role::ASCENSION_GUARDIAN_1 :
				index == 1 ? Role::ASCENSION_GUARDIAN_2 : Role::ASCENSION_GUARDIAN_3;
		spec.templateCRC = mobileCRC;
		spec.allowedEvents = eventMask(EventType::ASCENSION_GUARDIAN_DIED);
		if (spec.role == Role::ASCENSION_GUARDIAN_3)
			spec.allowedEvents |= eventMask(EventType::ASCENSION_RESOLVE_LOW_HEALTH);
		if (!Manager::instance().registerActor(player, guardian, spec))
			return false;
		guardians.push_back(guardian);
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.ascensionBuilding = building;
		found->second.ascensionChamberCellID = chamber->getObjectID();
		found->second.ascensionGuardians = guardians;
		found->second.ascensionGuardianActiveMask = 0;
		found->second.ascensionGuardianDefeatedMask = 0;
		found->second.ascensionPhase = Phase::ASCENSION_GUARDIANS;
	}
	for (size_t index = 0; index < guardians.size(); ++index) {
		CellObject* cell = building->getCell(ASCENSION_GUARDIAN_CELLS[index]);
		creatureManager->placeCreature(guardians[index], ASCENSION_GUARDIAN_X[index],
				ASCENSION_GUARDIAN_Z[index], ASCENSION_GUARDIAN_Y[index],
				cell->getObjectID(), 3.141592653589793f);
		if (guardians[index]->getParentID() != cell->getObjectID())
			return false;
	}
	if (!Manager::instance().armCurrentPhase(player) ||
			!publicationCurrent(player, generation, Phase::ASCENSION_GUARDIANS))
		return false;
	{
		Locker buildingLocker(building);
		if (!zone->transferObject(building, -1, true))
			return false;
	}
	if (!exactWorldPlacement(building, zone, siteX, siteZ, siteY) ||
			!publicationCurrent(player, generation, Phase::ASCENSION_GUARDIANS))
		return false;
	for (size_t index = 0; index < guardians.size(); ++index)
		if (guardians[index]->getZoneUnsafe() != zone ||
				guardians[index]->getParentID() !=
						building->getCell(ASCENSION_GUARDIAN_CELLS[index])->getObjectID())
			return false;
	player->sendSystemMessage("@custom_knight_frs:trial_ascension_guardians");
	return true;
}

bool WorldService::publishAscensionChamber(CreatureObject* player,
		uint64_t generation) {
	if (player == nullptr || !publicationCurrent(player, generation,
			Phase::ASCENSION_CHAMBER))
		return false;
	ManagedReference<BuildingObject*> building;
	uint64_t chamberID = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.ascensionGuardianDefeatedMask != 7)
			return false;
		building = found->second.ascensionBuilding;
		chamberID = found->second.ascensionChamberCellID;
	}
	CellObject* chamber = building == nullptr ? nullptr : building->getCell(ASCENSION_CHAMBER_CELL);
	if (chamber == nullptr || chamber->getObjectID() != chamberID ||
			building->getCellName(chamber->getCellNumber()) != ASCENSION_CHAMBER_CELL_NAME)
		return false;
	ActorSpec spec;
	spec.team = Team::OBJECTIVE;
	spec.role = Role::PHASE_TRIGGER;
	spec.templateCRC = chamber->getServerObjectCRC();
	spec.allowedEvents = eventMask(EventType::ASCENSION_CHAMBER_ENTERED);
	if (!Manager::instance().registerActor(player, chamber, spec) ||
			!Manager::instance().armCurrentPhase(player))
		return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.ascensionPhase = Phase::ASCENSION_CHAMBER;
	}
	building->broadcastCellPermissions(chamberID);
	player->sendSystemMessage("@custom_knight_frs:trial_ascension_chamber_open");
	return publicationCurrent(player, generation, Phase::ASCENSION_CHAMBER);
}

bool WorldService::publishAscensionArtifact(CreatureObject* player,
		uint64_t generation) {
	if (player == nullptr || !publicationCurrent(player, generation,
			Phase::ASCENSION_ARTIFACT))
		return false;
	Zone* zone = player->getZoneUnsafe();
	ZoneServer* zoneServer = zone == nullptr ? nullptr : zone->getZoneServer();
	ManagedReference<BuildingObject*> building;
	uint64_t chamberID = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.ascensionGuardianDefeatedMask != 7)
			return false;
		building = found->second.ascensionBuilding;
		chamberID = found->second.ascensionChamberCellID;
	}
	CellObject* chamber = building == nullptr ? nullptr : building->getCell(ASCENSION_CHAMBER_CELL);
	if (zoneServer == nullptr || chamber == nullptr || chamber->getObjectID() != chamberID)
		return false;
	ManagedReference<SceneObject*> artifact = zoneServer->createObject(BEACON_CRC, 0);
	if (artifact == nullptr)
		return false;
	if (!trackCreatedObject(player->getObjectID(), generation, artifact)) {
		destroyPhysicalObject(artifact);
		return false;
	}
	{
		Locker artifactLocker(artifact);
		artifact->setCustomObjectName(StringIdManager::instance()->getStringId(
				String("@custom_knight_frs:trial_object_mirror").hashCode()), true);
		artifact->setObjectMenuComponent("PersonalJediTrialObjectiveMenuComponent");
		artifact->initializePosition(ASCENSION_CHAMBER_X, ASCENSION_CHAMBER_Z,
				ASCENSION_CHAMBER_Y);
	}
	ActorSpec spec;
	spec.team = Team::OBJECTIVE;
	spec.role = Role::ASCENSION_ARTIFACT;
	spec.templateCRC = BEACON_CRC;
	spec.allowedEvents = eventMask(EventType::ASCENSION_ARTIFACT_USED);
	if (!Manager::instance().registerActor(player, artifact, spec) ||
			!Manager::instance().armCurrentPhase(player) ||
			!publicationCurrent(player, generation, Phase::ASCENSION_ARTIFACT))
		return false;
	{
		Locker artifactLocker(artifact);
		Locker chamberLocker(chamber, artifact);
		if (!chamber->transferObject(artifact, -1, true))
			return false;
	}
	if (artifact->getParentID() != chamberID || artifact->getZoneUnsafe() != zone ||
			!publicationCurrent(player, generation, Phase::ASCENSION_ARTIFACT))
		return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.beacon = artifact;
		found->second.ascensionPhase = Phase::ASCENSION_ARTIFACT;
	}
	player->sendSystemMessage("@custom_knight_frs:trial_ascension_mirror_waits");
	return publicationCurrent(player, generation, Phase::ASCENSION_ARTIFACT);
}

bool WorldService::publishAscensionReflection(CreatureObject* player,
		uint64_t generation) {
	if (player == nullptr || !publicationCurrent(player, generation,
			Phase::ASCENSION_REFLECTION))
		return false;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation || snapshot.currentTrial != Trial::ASCENSION ||
			snapshot.phase != Phase::ASCENSION_REFLECTION)
		return false;
	// The final opponent is the path not taken: Light candidates face the
	// Dark reflection, and Dark candidates face the Light reflection.
	const char* mobile = ascensionReflectionTemplate(snapshot.alignment);
	if (mobile == nullptr)
		return false;
	Reflection::Appearance appearance;
	if (!Reflection::capture(player, appearance))
		return false;
	Zone* zone = player->getZoneUnsafe();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	ManagedReference<BuildingObject*> building;
	uint64_t chamberID = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.ascensionGuardianDefeatedMask != 7)
			return false;
		building = found->second.ascensionBuilding;
		chamberID = found->second.ascensionChamberCellID;
	}
	CellObject* chamber = building == nullptr ? nullptr : building->getCell(ASCENSION_CHAMBER_CELL);
	const uint32_t mobileCRC = String(mobile).hashCode();
	CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(mobileCRC);
	if (creatureManager == nullptr || chamber == nullptr || chamber->getObjectID() != chamberID ||
			creatureTemplate == nullptr)
		return false;
	const String serverTemplate = creatureManager->getTemplateToSpawn(mobileCRC);
	if (serverTemplate.isEmpty())
		return false;
	ManagedReference<CreatureObject*> created = creatureManager->createCreature(
			serverTemplate.hashCode(), false, mobileCRC);
	if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
		destroyPhysicalObject(created);
		return false;
	}
	ManagedReference<AiAgent*> reflection = created == nullptr ? nullptr : created->asAiAgent();
	if (reflection == nullptr)
		return false;
	{
		Locker reflectionLocker(reflection);
		reflection->loadTemplateData(creatureTemplate);
		reflection->selectWeapon();
		Balance::applyTripleHealth(reflection.get());
		reflection->setRespawnTimer(0);
		reflection->setDespawnOnNoPlayerInRange(false);
		if (!Reflection::apply(reflection, appearance, []() {
				return ObjectManager::instance()->getNextFreeObjectID();
			}))
			return false;
		if (reflection->getCreatureTemplate() == nullptr ||
				reflection->getCreatureTemplate()->getTemplateName().hashCode() != mobileCRC)
			return false;
	}
	ActorSpec spec;
	spec.team = Team::HOSTILE;
	spec.role = Role::ASCENSION_REFLECTION;
	spec.templateCRC = mobileCRC;
	spec.allowedEvents = eventMask(EventType::ASCENSION_REFLECTION_DIED) |
			eventMask(EventType::ASCENSION_REFLECTION_HEAL);
	if (!Manager::instance().registerActor(player, reflection, spec))
		return false;
	if (!publicationCurrent(player, generation, Phase::ASCENSION_REFLECTION))
		return false;
	creatureManager->placeCreature(reflection, 0.f, ASCENSION_CHAMBER_Z,
			ASCENSION_CHAMBER_Y - 3.f, chamberID, 3.141592653589793f);
	if (reflection->getParentID() != chamberID || reflection->getZoneUnsafe() != zone ||
			!publicationCurrent(player, generation, Phase::ASCENSION_REFLECTION) ||
			!Manager::instance().armCurrentPhase(player))
		return false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return false;
		found->second.phaseActors.clear();
		found->second.phaseActors.push_back(reflection);
		found->second.ascensionPhase = Phase::ASCENSION_REFLECTION;
	}
	if (!publicationCurrent(player, generation, Phase::ASCENSION_REFLECTION))
		return false;
	{
		Locker reflectionLocker(reflection);
		reflection->activateLoad("");
		reflection->setDefender(player);
	}
	player->sendSystemMessage("@custom_knight_frs:trial_ascension_reflection");
	return publicationCurrent(player, generation, Phase::ASCENSION_REFLECTION);
}

void WorldService::strengthenAscensionGuardians(uint64_t ownerID,
		uint64_t generation) {
	std::vector<ManagedReference<AiAgent*>> guardians;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested)
			return;
		guardians = found->second.ascensionGuardians;
	}
	for (auto& guardian : guardians) {
		if (guardian == nullptr || guardian->isDead() || guardian->isIncapacitated())
			continue;
		Locker guardianLocker(guardian);
		guardian->addSkillMod(SkillModManager::TEMPLATE,
				"private_pve_direct_damage_percent", 10, true);
	}
}

void WorldService::handleAscensionCellEntry(CreatureObject* player,
		CellObject* cell) {
	if (player == nullptr || cell == nullptr || player->getParentID() != cell->getObjectID())
		return;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.currentTrial != Trial::ASCENSION)
		return;
	const uint64_t generation = snapshot.generation;
	ManagedReference<AiAgent*> guardian;
	uint8_t bit = 0;
	bool chamberEntry = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.ascensionBuilding == nullptr ||
				cell->getParentID() != found->second.ascensionBuilding->getObjectID())
			return;
		if (snapshot.phase == Phase::ASCENSION_CHAMBER &&
				found->second.ascensionGuardianDefeatedMask == 7 &&
				cell->getObjectID() == found->second.ascensionChamberCellID) {
			chamberEntry = true;
		} else if (snapshot.phase == Phase::ASCENSION_GUARDIANS) {
			bit = ascensionGuardianBit(cell->getCellNumber());
			if (bit == 0 || (found->second.ascensionGuardianDefeatedMask & bit) != 0 ||
					(found->second.ascensionGuardianActiveMask & bit) != 0)
				return;
			const size_t index = bit == 1 ? 0 : bit == 2 ? 1 : 2;
			if (index >= found->second.ascensionGuardians.size())
				return;
			guardian = found->second.ascensionGuardians[index];
			found->second.ascensionGuardianActiveMask |= bit;
		} else {
			return;
		}
	}
	if (chamberEntry) {
		const ApplyCode result = Manager::instance().notifyRegisteredInteraction(
				player, cell, EventType::ASCENSION_CHAMBER_ENTERED);
		if (result == ApplyCode::ADVANCED) {
			{
				std::lock_guard<std::mutex> guard(mutex);
				auto found = sessions.find(player->getObjectID());
				if (found != sessions.end() && found->second.generation == generation)
					found->second.ascensionPhase = Phase::ASCENSION_ARTIFACT;
			}
			actorEventResolved(cell, result);
		}
		return;
	}
	if (guardian != nullptr && (!guardian->isInRange(player, 30.f) ||
			!CollisionManager::checkLineOfSight(player, guardian))) {
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found != sessions.end() && found->second.generation == generation)
			found->second.ascensionGuardianActiveMask &= ~bit;
		return;
	}
	if (guardian == nullptr || guardian->isDead() || guardian->isIncapacitated() ||
			guardian->getParentID() != cell->getObjectID()) {
		Manager::instance().notifyWorldFailure(player, generation,
				FailureReason::SPAWN_FAILED);
		scheduleCleanup(player->getObjectID(), generation, false);
		return;
	}
	Locker guardianLocker(guardian);
	guardian->activateLoad("");
	guardian->setDefender(player);
}

bool WorldService::allowsAscensionEntry(SceneObject* container,
		CreatureObject* creature) const {
	if (container == nullptr || creature == nullptr || !creature->isPlayerCreature() ||
			creature->isDead() || creature->isIncapacitated())
		return false;
	Snapshot snapshot;
	if (!Manager::readSnapshot(creature, snapshot))
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = sessions.find(creature->getObjectID());
	if (found == sessions.end() || found->second.cancelRequested ||
			found->second.ascensionBuilding == nullptr)
		return false;
	const Session& session = found->second;
	const uint64_t buildingID = session.ascensionBuilding->getObjectID();
	if (container->getObjectID() != buildingID && !container->isCellObject())
		return false;
	AscensionContainerAccess access;
	access.ownerID = session.ownerID;
	access.requesterID = creature->getObjectID();
	access.sessionGeneration = session.generation;
	access.snapshotOwnerID = snapshot.ownerID;
	access.snapshotGeneration = snapshot.generation;
	access.buildingID = buildingID;
	access.containerID = container->getObjectID();
	access.containerParentID = container->getParentID();
	access.chamberCellID = session.ascensionChamberCellID;
	access.snapshotTrial = snapshot.currentTrial;
	access.sessionPhase = session.ascensionPhase;
	access.snapshotPhase = snapshot.phase;
	access.sessionGuardianMask = session.ascensionGuardianDefeatedMask;
	access.snapshotGuardianMask = snapshot.guardianMask;
	access.cancelRequested = session.cancelRequested;
	return allowsAscensionContainer(access);
}

void WorldService::ascensionCellEntered(SceneObject* container,
		CreatureObject* creature) {
	if (container == nullptr || creature == nullptr || !container->isCellObject() ||
			!creature->isPlayerCreature())
		return;
	ManagedReference<CellObject*> cell = cast<CellObject*>(container);
	ManagedReference<CreatureObject*> player = creature;
	try {
		Core::getTaskManager()->scheduleTask([player, cell] {
			try {
				WorldService::instance().handleAscensionCellEntry(player, cell);
			} catch (...) {
				if (player != nullptr) {
					Snapshot snapshot;
					if (Manager::readSnapshot(player, snapshot) &&
							snapshot.currentTrial == Trial::ASCENSION) {
						Manager::instance().notifyWorldFailure(player, snapshot.generation,
								FailureReason::SPAWN_FAILED);
						WorldService::instance().scheduleCleanup(player->getObjectID(),
								snapshot.generation, false);
					}
				}
			}
		}, "PersonalJediTrialAscensionCellEntry", 1);
	} catch (...) {
		// The transfer already completed. Leave the room inactive so a later
		// insertion can retry; ordinary container movement must not unwind.
	}
}

bool WorldService::evacuateAscensionBuilding(const Session& session) {
	ManagedReference<BuildingObject*> building = session.ascensionBuilding;
	if (building == nullptr)
		return true;
	Locker buildingLocker(building);
	for (int cellNumber = 1; cellNumber <= building->getTotalCellNumber(); ++cellNumber) {
		CellObject* cell = building->getCell(cellNumber);
		if (cell == nullptr)
			return false;
		for (int index = cell->getContainerObjectsSize() - 1; index >= 0; --index) {
			ManagedReference<SceneObject*> occupant = cell->getContainerObject(index);
			if (occupant == nullptr ||
					(!occupant->isPlayerCreature() && !occupant->isPet()))
				continue;
			Locker occupantLocker(occupant, building);
			occupant->teleport(session.exitX, session.exitZ, session.exitY, 0);
			if (occupant->getParentID() != 0)
				return false;
		}
	}
	return true;
}

bool WorldService::deferSiegeWave(CreatureObject* player, uint64_t generation,
		Phase phase, bool placementRejected) {
	uint64_t delay = 0;
	bool firstRetry = false;
	unsigned attempt = 0, wave = 0;
	const uint64_t now = Time().getMiliTime();
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.wavePlan.plannedPhase() != phase ||
				!found->second.wavePlan.waveCleared()) return false;
		auto& session = found->second;
		if (placementRejected) {
			if (session.siegePlacementRetries >= PersonalJediSiegeLayout::RETRIES) return false;
			firstRetry = session.siegePlacementRetries++ == 0;
			attempt = session.siegePlacementRetries;
			wave = session.wavePlan.waveNumber() + 1;
			delay = PersonalJediSiegeLayout::RETRY_MS;
		} else {
			if (now >= session.siegeWaveReadyAt) return false;
			delay = session.siegeWaveReadyAt - now;
		}
		session.wavePublicationQueued = true;
	}
	if (placementRejected) {
		Logger::console.info() << "Personal Jedi Trial siege approach retry: owner=" << player->getObjectID()
				<< " generation=" << generation << " phase=" << static_cast<int>(phase)
				<< " wave=" << wave << " retry=" << attempt;
	}
	if (firstRetry) {
		Manager::instance().holdSiegeDeployment(player->getObjectID(), generation,
				now + (PersonalJediSiegeLayout::RETRIES + 1) * PersonalJediSiegeLayout::RETRY_MS);
		player->sendSystemMessage("The next siege wave is finding a clear approach. Your completed waves are preserved.");
	}
	scheduleWavePublication(player->getObjectID(), generation, delay);
	return true;
}

bool WorldService::exposeNextWave(CreatureObject* player, uint64_t generation,
		Phase phase) {
	if (!publicationCurrent(player, generation, phase))
		return false;
	Zone* zone = player->getZoneUnsafe();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	PlanetManager* planetManager = zone == nullptr ? nullptr : zone->getPlanetManager();
	if (zone == nullptr || creatureManager == nullptr || planetManager == nullptr)
		return false;
	std::vector<ManagedReference<AiAgent*>> wave;
	std::vector<ManagedReference<AiAgent*>> supportActors;
	std::vector<ManagedReference<AiAgent*>> siegePositions;
	std::vector<ManagedReference<AiAgent*>> siegeCommanderGuards;
	float siteX = 0;
	float siteY = 0;
	float phaseRadius = 0;
	uint32_t waveNumber = 0;
	uint64_t readyAt = 0;
	PhaseWavePlan nextPlan;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested || found->second.wavePlan.plannedPhase() != phase)
			return false;
		nextPlan = found->second.wavePlan;
		readyAt = found->second.siegeWaveReadyAt;
		const std::vector<uint64_t> ids = nextPlan.beginNextWave();
		if (ids.empty())
			return false;
		wave.reserve(ids.size());
		for (uint64_t id : ids) {
			auto actor = std::find_if(found->second.phaseActors.begin(),
					found->second.phaseActors.end(), [id](const ManagedReference<AiAgent*>& candidate) {
						return candidate != nullptr && candidate->getObjectID() == id;
					});
			if (actor == found->second.phaseActors.end())
				return false;
			wave.push_back(*actor);
		}
		siteX = found->second.x;
		siteY = found->second.y;
		phaseRadius = found->second.phaseRadius;
		waveNumber = nextPlan.waveNumber();
		if (phase == Phase::LOST_BRANCH || phase == Phase::LOST_GUARDIAN)
			supportActors = found->second.supportActors;
		if (phase == Phase::SIEGE_ASSAULT || phase == Phase::SIEGE_HEAVY ||
				phase == Phase::SIEGE_BREACH || phase == Phase::SIEGE_COMMANDER)
		{
			siegePositions = found->second.siegePositions;
			supportActors = found->second.supportActors;
			siegeCommanderGuards = found->second.siegeCommanderGuards;
		}
	}
	if (!std::isfinite(phaseRadius) || phaseRadius <= 0)
		return false;
	const bool siegePhase = phase == Phase::SIEGE_ASSAULT || phase == Phase::SIEGE_HEAVY ||
			phase == Phase::SIEGE_BREACH || phase == Phase::SIEGE_COMMANDER;
	if (siegePhase && Time().getMiliTime() < readyAt)
		return deferSiegeWave(player, generation, phase, false);
	std::vector<ManagedReference<AiAgent*>> placing = wave;
	placing.insert(placing.end(), siegeCommanderGuards.begin(), siegeCommanderGuards.end());
	std::vector<PersonalJediTrialPlacement::Point> positions;
	const char* lastRejection = "wave-layout";
	float rejectedX = siteX, rejectedY = siteY;
	const float waveRadius = phaseRadius + 6.f * (waveNumber - 1);
	auto permitted = [&](const PersonalJediTrialPlacement::Point& point, float clearance) {
				const float x = siteX + point.x, y = siteY + point.y;
				const char* failure = trialPositionFailure(zone, x, y, clearance);
				if (failure != nullptr) { lastRejection = failure; rejectedX = x; rejectedY = y; }
				return failure == nullptr;
			};
	const float clearance = phase == Phase::SIEGE_HEAVY ? 4.f : 2.f;
	const bool placed = siegePhase ? PersonalJediSiegeLayout::chooseWave(placing.size(),
			32.f + 6.f * (waveNumber - 1), clearance, permitted, positions) :
			PersonalJediTrialPlacement::chooseWave(wave.size(), waveRadius, SITE_EXTENT,
					[&](const PersonalJediTrialPlacement::Point& point) { return permitted(point, 2.f); }, positions);
	if (!placed) {
		reportTrialPlacementFailure(player, generation, phase, lastRejection, rejectedX, rejectedY);
		if (siegePhase && deferSiegeWave(player, generation, phase, true)) return true;
		return reportTrialPlacementFailure(player, generation, phase,
				lastRejection, rejectedX, rejectedY);
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested) return false;
		// Commit the plan only after every actor is safely placed below. A
		// placement exception remains terminal, never a duplicate-wave retry.
	}
	for (size_t index = 0; index < placing.size(); ++index) {
		if (!publicationCurrent(player, generation, phase))
			return false;
		const float angle = std::atan2(positions[index].y, positions[index].x);
		const float x = siteX + positions[index].x;
		const float y = siteY + positions[index].y;
		const float z = zone->getHeight(x, y);
		const CreatureTemplate* actorTemplate = placing[index]->getCreatureTemplate();
		const char* templateName = actorTemplate == nullptr ? "unknown" :
				actorTemplate->getTemplateName().toCharArray();
		if (const char* failure = trialPositionFailure(zone, x, y, clearance))
			return reportTrialPlacementFailure(player, generation, phase, failure, x, y);
		creatureManager->placeCreature(placing[index], x, z, y, 0,
				angle + 3.141592653589793f);
		if (!exactWorldPlacement(placing[index], zone, x, z, y)) {
			if (siegePhase)
				return reportSiegePublicationFailure(
						generation, "hostile-placement", templateName, x, y, true);
			return reportTrialPlacementFailure(player, generation, phase, "hostile-placement", x, y);
		}
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.cancelRequested) return false;
		found->second.wavePlan = std::move(nextPlan);
		found->second.siegePlacementRetries = 0;
		found->second.siegeWaveReadyAt = 0;
	}
	if (siegePhase) Manager::instance().holdSiegeDeployment(player->getObjectID(), generation, 0);
	for (size_t index = 0; index < wave.size(); ++index) {
		auto& actor = wave[index];
		if (!publicationCurrent(player, generation, phase))
			return false;
		CreatureObject* defender = player;
		if (phase != Phase::SIEGE_COMMANDER && !siegePositions.empty() && index % 4 != 3) {
			for (size_t offset = 0; offset < siegePositions.size(); ++offset) {
				auto& position = siegePositions[(index + offset) % siegePositions.size()];
				if (position != nullptr && !position->isDead() && !position->isIncapacitated()) {
					defender = position;
					break;
				}
			}
		}
		Locker actorLocker(actor);
		actor->activateLoad("");
		actor->setDefender(defender);
	}
	for (size_t index = 0; index < supportActors.size() && !wave.empty(); ++index) {
		auto& ally = supportActors[index];
		if (ally == nullptr || ally->isDead() || ally->isIncapacitated() ||
				!publicationCurrent(player, generation, phase))
			continue;
		Locker allyLocker(ally);
		ally->setDefender(wave[index % wave.size()]);
	}
	for (size_t index = 0; index < siegeCommanderGuards.size() && !wave.empty(); ++index) {
		auto& guard = siegeCommanderGuards[index];
		if (guard == nullptr || guard->isDead() || guard->isIncapacitated() ||
				!publicationCurrent(player, generation, phase))
			continue;
		CreatureObject* defender = player;
		// The announced commander group initially challenges the owner, not an
		// already damaged objective. Subsequent ordinary AI still applies.
		Locker guardLocker(guard);
		guard->activateLoad("");
		guard->setDefender(defender);
	}
	return publicationCurrent(player, generation, phase);
}

bool WorldService::publishCurrentPhase(CreatureObject* player, uint64_t generation) {
	if (player == nullptr)
		return false;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.generation != generation)
		return false;
	auto failPublication = [&] {
		const bool invalidated = Manager::instance().notifyWorldFailure(
				player, generation, FailureReason::SPAWN_FAILED);
		reportTrialPublicationFailure(player->getObjectID(), generation,
				snapshot.currentTrial, snapshot.phase, "returned-failure", invalidated);
		if (invalidated && snapshot.currentTrial == Trial::SIEGE)
			sendSiegePublicationRetry(player);
		scheduleCleanup(player->getObjectID(), generation, false);
		return false;
	};
	if (snapshot.currentTrial == Trial::ASCENSION) {
		PublicationGuard publication(*this, player->getObjectID(), generation);
		if (!publication.acquired())
			return false;
		bool published = false;
		switch (snapshot.phase) {
		case Phase::ASCENSION_GUARDIANS:
			published = publishAscensionGuardians(player, generation);
			break;
		case Phase::ASCENSION_CHAMBER:
			published = publishAscensionChamber(player, generation);
			break;
		case Phase::ASCENSION_ARTIFACT:
			published = publishAscensionArtifact(player, generation);
			break;
		case Phase::ASCENSION_REFLECTION:
			published = publishAscensionReflection(player, generation);
			break;
		default:
			break;
		}
		if (!published)
			return failPublication();
		publication.commit(snapshot.phase);
		return true;
	}
	EventType timedEvent = EventType::HUNTER_WARNING_FINISHED;
	uint64_t timedDelay = 0;
	if (timedPhase(snapshot.phase, timedEvent, timedDelay)) {
		PublicationGuard publication(*this, player->getObjectID(), generation);
		if (!publication.acquired() ||
				!publishTimedPhaseTrigger(player, generation, snapshot.phase))
			return failPublication();
		publication.commit(snapshot.phase);
		return true;
	}
	InteractivePhaseDefinition interactiveDefinition;
	if (interactivePhase(snapshot.phase, interactiveDefinition)) {
		PublicationGuard publication(*this, player->getObjectID(), generation);
		if (!publication.acquired() ||
				!publishInteractivePhase(player, generation, snapshot.phase))
			return failPublication();
		publication.commit(snapshot.phase);
		return true;
	}
	CombatPhasePlan phasePlan;
	if (!buildCombatPhasePlan(snapshot, phasePlan))
		return failPublication();
	Zone* zone = player->getZoneUnsafe();
	CreatureManager* creatureManager = zone == nullptr ? nullptr : zone->getCreatureManager();
	if (zone == nullptr || creatureManager == nullptr)
		return failPublication();
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found == sessions.end() || found->second.generation != generation ||
				found->second.publishing || found->second.cancelRequested ||
				found->second.zoneName != zone->getZoneName().toCharArray())
			return false;
	}
	{
		PublicationGuard publication(*this, player->getObjectID(), generation);
		if (!publication.acquired())
			return false;
		if (snapshot.currentTrial == Trial::LOST_JEDI &&
				snapshot.phase == Phase::LOST_BRANCH && snapshot.lostBranch == 2 &&
				!publishLostAlly(player, generation, snapshot.phase))
			goto publication_failed;
		if (snapshot.currentTrial == Trial::LOST_JEDI &&
				snapshot.phase == Phase::LOST_GUARDIAN && snapshot.lostBranch == 2 &&
				!Manager::instance().advanceLostAlly(player))
			goto publication_failed;
		if (snapshot.currentTrial == Trial::SIEGE) {
			if (snapshot.phase == Phase::SIEGE_ASSAULT) {
				if (!publishSiegePositions(player, generation, snapshot.phase))
					goto publication_failed;
			} else {
				const Phase previousPhase = snapshot.phase == Phase::SIEGE_HEAVY ?
						Phase::SIEGE_ASSAULT : snapshot.phase == Phase::SIEGE_BREACH ?
						Phase::SIEGE_HEAVY : snapshot.phase == Phase::SIEGE_COMMANDER ?
						Phase::SIEGE_BREACH : Phase::NONE;
				if (previousPhase == Phase::NONE ||
						!Manager::instance().advanceSiegePositions(player, previousPhase))
					goto publication_failed;
			}
			if (snapshot.phase == Phase::SIEGE_COMMANDER &&
					!publishSiegeCommanderGuards(player, generation, snapshot.phase))
				goto publication_failed;
		}
		std::vector<ManagedReference<AiAgent*>> staged;
		std::vector<uint32_t> stagedCRCs;
		PhaseWavePlan plan;
		if (!plan.configure(snapshot.phase, phasePlan.totalActors, phasePlan.activeLimit))
			goto publication_failed;
		staged.reserve(phasePlan.totalActors);
		stagedCRCs.reserve(phasePlan.totalActors);
		for (uint32_t index = 0; index < phasePlan.totalActors; ++index) {
			if (!publicationCurrent(player, generation, snapshot.phase))
				goto publication_failed;
			const uint32_t mobileCRC = String(phasePlan.actorTemplates[index].c_str()).hashCode();
			CreatureTemplate* creatureTemplate =
					CreatureTemplateManager::instance()->getTemplate(mobileCRC);
			const String serverTemplate = creatureManager->getTemplateToSpawn(mobileCRC);
			if (creatureTemplate == nullptr || serverTemplate.isEmpty()) {
				if (snapshot.currentTrial == Trial::SIEGE)
					reportSiegePublicationFailure(generation, "hostile-template",
							phasePlan.actorTemplates[index].c_str());
				goto publication_failed;
			}
			ManagedReference<CreatureObject*> created = creatureManager->createCreature(
					serverTemplate.hashCode(), false, mobileCRC);
			if (created != nullptr && !trackCreatedObject(player->getObjectID(), generation, created)) {
				destroyPhysicalObject(created);
				if (snapshot.currentTrial == Trial::SIEGE)
					reportSiegePublicationFailure(generation, "hostile-track",
							phasePlan.actorTemplates[index].c_str());
				goto publication_failed;
			}
			ManagedReference<AiAgent*> actor = created == nullptr ? nullptr : created->asAiAgent();
			if (actor == nullptr) {
				if (snapshot.currentTrial == Trial::SIEGE)
					reportSiegePublicationFailure(generation, "hostile-create",
							phasePlan.actorTemplates[index].c_str());
				goto publication_failed;
			}
			{
				Locker actorLocker(actor);
				actor->loadTemplateData(creatureTemplate);
				if (snapshot.currentTrial != Trial::SIEGE)
					Balance::applyTripleHealth(actor.get());
				actor->setRespawnTimer(0);
				actor->setDespawnOnNoPlayerInRange(false);
				if (phasePlan.role == Role::BLADE_BATTLEMASTER)
					actor->addSkillMod(SkillModManager::TEMPLATE,
							"private_pve_direct_damage_percent", 60, false);
				if (snapshot.phase == Phase::HUNTER_ELITE && snapshot.hunterProfile == 1)
					actor->addSkillMod(SkillModManager::TEMPLATE,
							"private_pve_direct_damage_percent", 20, false);
				if (snapshot.phase == Phase::HUNTER_ELITE && snapshot.hunterProfile == 3) {
					actor->addSkillMod(SkillModManager::TEMPLATE, "melee_defense", 35, false);
					actor->addSkillMod(SkillModManager::TEMPLATE, "ranged_defense", 35, false);
				}
				if (actor->getCreatureTemplate() == nullptr ||
						actor->getCreatureTemplate()->getTemplateName().hashCode() != mobileCRC) {
					if (snapshot.currentTrial == Trial::SIEGE)
						reportSiegePublicationFailure(generation, "hostile-load",
								phasePlan.actorTemplates[index].c_str());
					goto publication_failed;
				}
			}
			if (!plan.addActor(actor->getObjectID()))
				goto publication_failed;
			staged.push_back(actor);
			stagedCRCs.push_back(mobileCRC);
		}
		const uint64_t cohortID = staged.front()->getObjectID();
		if (phasePlan.role == Role::WAVE_OBJECTIVE &&
				!Manager::instance().beginCohort(player, cohortID, phasePlan.totalActors))
			goto publication_failed;
		for (size_t index = 0; index < staged.size(); ++index) {
			auto& actor = staged[index];
			ActorSpec spec;
			spec.team = Team::HOSTILE;
			spec.role = phasePlan.role;
			spec.templateCRC = stagedCRCs[index];
			spec.allowedEvents = eventMask(phasePlan.event);
			if (phasePlan.role == Role::BLADE_BATTLEMASTER)
				spec.allowedEvents |= eventMask(EventType::BLADE_HALF_HEALTH) |
						eventMask(EventType::BLADE_QUARTER_HEALTH);
			spec.cohortID = phasePlan.role == Role::WAVE_OBJECTIVE ? cohortID : 0;
			if (!Manager::instance().registerActor(player, actor, spec)) {
				if (snapshot.currentTrial == Trial::SIEGE)
					reportSiegePublicationFailure(generation, "hostile-register",
							phasePlan.actorTemplates[index].c_str());
				goto publication_failed;
			}
		}
		if (phasePlan.role == Role::WAVE_OBJECTIVE &&
				!Manager::instance().sealCohort(player, cohortID))
			goto publication_failed;
		{
			std::lock_guard<std::mutex> guard(mutex);
			auto found = sessions.find(player->getObjectID());
			if (found == sessions.end() || found->second.generation != generation ||
					found->second.cancelRequested)
				goto publication_failed;
			found->second.phaseActors = staged;
			found->second.wavePlan = std::move(plan);
			found->second.phaseRadius = phasePlan.radius;
			found->second.wavePublicationQueued = false;
			found->second.wavePublicationRetries.reset();
			found->second.siegePlacementRetries = 0;
			found->second.siegeWaveReadyAt = snapshot.phase == Phase::SIEGE_COMMANDER ?
					Time().getMiliTime() + PersonalJediSiegeLayout::WARNING_MS : 0;
		}
		if (snapshot.phase == Phase::SIEGE_COMMANDER) {
			Manager::instance().holdSiegeDeployment(player->getObjectID(), generation,
					Time().getMiliTime() + PersonalJediSiegeLayout::WARNING_MS +
					(PersonalJediSiegeLayout::RETRIES + 1) * PersonalJediSiegeLayout::RETRY_MS);
			player->sendSystemMessage("The siege commander and guards are approaching! Prepare for their arrival in five seconds.");
		}
		if (!Manager::instance().armCurrentPhase(player) ||
				!exposeNextWave(player, generation, snapshot.phase))
			goto publication_failed;
		publication.commit(snapshot.phase);
		return true;
	}

publication_failed:
	return failPublication();
}

WorldCode WorldService::activateApproachBeacon(CreatureObject* player, SceneObject* beacon) {
	return activateObjective(player, beacon, 0);
}

WorldCode WorldService::activateObjective(CreatureObject* player, SceneObject* beacon,
		uint8_t choice) {
	if (player == nullptr || beacon == nullptr || player->isDead() || player->isIncapacitated() ||
			player->getZoneUnsafe() == nullptr || beacon->getZoneUnsafe() != player->getZoneUnsafe() ||
			!beacon->isInRange(player, SHRINE_RANGE))
		return WorldCode::STALE_INTERACTION;
	ActorRecord record;
	if (!Manager::instance().registry().lookup(beacon->getObjectID(), record) ||
			record.ownerID != player->getObjectID())
		return WorldCode::STALE_INTERACTION;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(record.ownerID);
		if (found == sessions.end() || found->second.generation != record.generation ||
				found->second.publishing || found->second.cancelRequested ||
				found->second.beacon.get() != beacon)
			return WorldCode::STALE_INTERACTION;
	}
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.ownerID != record.ownerID ||
			snapshot.generation != record.generation)
		return WorldCode::STALE_INTERACTION;
	EventType event = EventType::BLADE_APPROACH_REACHED;
	bool valid = choice == 0;
	switch (snapshot.phase) {
	case Phase::BLADE_APPROACH: event = EventType::BLADE_APPROACH_REACHED; break;
	case Phase::HUNTER_APPROACH: event = EventType::HUNTER_APPROACH_REACHED; break;
	case Phase::LOST_SEARCH: event = EventType::LOST_SEARCH_CLUE; break;
	case Phase::LOST_CAMP: event = EventType::LOST_CAMP_CLUE; break;
	case Phase::LOST_RUIN: event = EventType::LOST_RUIN_CLUE; break;
	case Phase::LOST_DIALOGUE:
		event = EventType::LOST_DIALOGUE_CHOICE;
		valid = choice >= 1 && choice <= 3;
		break;
	case Phase::SIEGE_DEPLOYMENT: event = EventType::SIEGE_DEPLOYED; break;
	case Phase::ASCENSION_APPROACH: event = EventType::ASCENSION_APPROACH_REACHED; break;
	case Phase::ASCENSION_ARTIFACT: event = EventType::ASCENSION_ARTIFACT_USED; break;
	default: valid = false; break;
	}
	if (!valid)
		return WorldCode::STALE_INTERACTION;
	const ApplyCode result = Manager::instance().notifyRegisteredInteraction(
			player, beacon, event, choice);
	if (result != ApplyCode::ADVANCED) {
		if (result == ApplyCode::ADMIN_INVALIDATED || result == ApplyCode::ATTEMPT_FAILED)
			scheduleCleanup(record.ownerID, record.generation, false);
		return result == ApplyCode::INVALID_STATE ? WorldCode::CORRUPT_STATE :
				WorldCode::STALE_INTERACTION;
	}
	if (snapshot.currentTrial == Trial::BLADE)
		player->sendSystemMessage("@custom_knight_frs:trial_blade_objective");
	else if (snapshot.currentTrial == Trial::HUNTER)
		player->sendSystemMessage("@custom_knight_frs:trial_hunter_objective");
	else if (snapshot.currentTrial == Trial::LOST_JEDI && snapshot.phase == Phase::LOST_SEARCH)
		player->sendSystemMessage("@custom_knight_frs:trial_lost_search_objective");
	else if (snapshot.currentTrial == Trial::LOST_JEDI && snapshot.phase == Phase::LOST_CAMP)
		player->sendSystemMessage("@custom_knight_frs:trial_lost_camp_objective");
	else if (snapshot.currentTrial == Trial::LOST_JEDI && snapshot.phase == Phase::LOST_RUIN)
		player->sendSystemMessage("@custom_knight_frs:trial_lost_ruin_objective");
	else if (snapshot.currentTrial == Trial::LOST_JEDI && snapshot.phase == Phase::LOST_DIALOGUE)
		player->sendSystemMessage(choice == 1 ?
				"@custom_knight_frs:trial_lost_choice_force" : choice == 2 ?
				"@custom_knight_frs:trial_lost_choice_reason" :
				"@custom_knight_frs:trial_lost_choice_mastery");
	else if (snapshot.currentTrial == Trial::ASCENSION &&
			snapshot.phase == Phase::ASCENSION_APPROACH)
		player->sendSystemMessage("@custom_knight_frs:trial_ascension_objective");
	else if (snapshot.currentTrial == Trial::ASCENSION &&
			snapshot.phase == Phase::ASCENSION_ARTIFACT)
		player->sendSystemMessage("@custom_knight_frs:trial_ascension_mirror_answers");
	if (snapshot.currentTrial == Trial::ASCENSION) {
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(record.ownerID);
		if (found != sessions.end() && found->second.generation == record.generation) {
			if (snapshot.phase == Phase::ASCENSION_APPROACH)
				found->second.ascensionPhase = Phase::ASCENSION_GUARDIANS;
			else if (snapshot.phase == Phase::ASCENSION_ARTIFACT)
				found->second.ascensionPhase = Phase::ASCENSION_REFLECTION;
		}
	}
	if (snapshot.currentTrial == Trial::LOST_JEDI && snapshot.phase == Phase::LOST_DIALOGUE)
		destroyPhysicalObject(beacon);
	schedulePhasePublication(record.ownerID, record.generation);
	return WorldCode::ADVANCED;
}

void WorldService::schedulePhasePublication(uint64_t ownerID, uint64_t generation) {
	Core::getTaskManager()->scheduleTask([ownerID, generation] {
		ManagedReference<CreatureObject*> owner;
		{
			std::lock_guard<std::mutex> guard(WorldService::instance().mutex);
			auto found = WorldService::instance().sessions.find(ownerID);
			if (found != WorldService::instance().sessions.end() &&
					found->second.generation == generation)
				owner = found->second.owner.get();
		}
		if (owner != nullptr) {
			Snapshot scheduledSnapshot;
			bool hasScheduledSnapshot = false;
			try {
				hasScheduledSnapshot = Manager::readSnapshot(owner, scheduledSnapshot) &&
						scheduledSnapshot.ownerID == ownerID &&
						scheduledSnapshot.generation == generation;
				WorldService::instance().publishCurrentPhase(owner, generation);
			} catch (...) {
				const bool invalidated = Manager::instance().notifyWorldFailure(
						owner, generation, FailureReason::SPAWN_FAILED);
				reportTrialPublicationFailure(ownerID, generation,
						hasScheduledSnapshot ? scheduledSnapshot.currentTrial : Trial::NONE,
						hasScheduledSnapshot ? scheduledSnapshot.phase : Phase::NONE,
						"thrown-exception", invalidated);
				if (invalidated && hasScheduledSnapshot &&
						scheduledSnapshot.currentTrial == Trial::SIEGE)
					sendSiegePublicationRetry(owner);
				WorldService::instance().scheduleCleanup(ownerID, generation, false);
			}
		} else
			WorldService::instance().scheduleCleanup(ownerID, generation, false);
	}, "PersonalJediTrialPhasePublication", 1);
}

void WorldService::scheduleWavePublication(uint64_t ownerID, uint64_t generation,
		uint64_t delayMs) {
	try {
		Core::getTaskManager()->scheduleTask([ownerID, generation] {
			try {
				ManagedReference<CreatureObject*> owner;
				Phase phase = Phase::NONE;
				{
					std::lock_guard<std::mutex> guard(WorldService::instance().mutex);
					auto found = WorldService::instance().sessions.find(ownerID);
					if (found == WorldService::instance().sessions.end() ||
							found->second.generation != generation ||
							found->second.cancelRequested ||
							!found->second.wavePublicationQueued)
						return;
					owner = found->second.owner.get();
					phase = found->second.wavePlan.plannedPhase();
				}
				if (owner == nullptr || phase == Phase::NONE) {
					WorldService::instance().scheduleCleanup(ownerID, generation, false);
					return;
				}
				PublicationGuard publication(WorldService::instance(), ownerID, generation);
				if (!publication.acquired()) {
					Snapshot current;
					const bool snapshotCurrent = Manager::readSnapshot(owner, current) &&
							current.ownerID == ownerID && current.generation == generation &&
							current.phase == phase;
					bool retry = false;
					bool failed = false;
					{
						std::lock_guard<std::mutex> guard(WorldService::instance().mutex);
						auto found = WorldService::instance().sessions.find(ownerID);
						if (snapshotCurrent && found != WorldService::instance().sessions.end() &&
								found->second.generation == generation &&
								!found->second.cancelRequested &&
								found->second.wavePublicationQueued &&
								found->second.wavePlan.plannedPhase() == phase) {
							if (found->second.wavePublicationRetries.consume()) {
								retry = true;
							} else {
								found->second.wavePublicationQueued = false;
								failed = true;
							}
						}
					}
					if (retry)
						WorldService::instance().scheduleWavePublication(ownerID, generation,
								WAVE_PUBLICATION_RETRY_MS);
					else if (failed) {
						Manager::instance().notifyWorldFailure(owner, generation,
								FailureReason::SPAWN_FAILED);
						WorldService::instance().scheduleCleanup(ownerID, generation, false);
					}
					return;
				}
				{
					std::lock_guard<std::mutex> guard(WorldService::instance().mutex);
					auto found = WorldService::instance().sessions.find(ownerID);
					if (found == WorldService::instance().sessions.end() ||
							found->second.generation != generation ||
							found->second.cancelRequested)
						return;
					found->second.wavePublicationQueued = false;
					found->second.wavePublicationRetries.reset();
				}
				if (!WorldService::instance().exposeNextWave(owner, generation, phase)) {
					Manager::instance().notifyWorldFailure(owner, generation,
							FailureReason::SPAWN_FAILED);
					WorldService::instance().scheduleCleanup(ownerID, generation, false);
					return;
				}
				publication.commit(phase);
			} catch (...) {
				ManagedReference<CreatureObject*> owner;
				{
					std::lock_guard<std::mutex> guard(WorldService::instance().mutex);
					auto found = WorldService::instance().sessions.find(ownerID);
					if (found == WorldService::instance().sessions.end() ||
							found->second.generation != generation)
						return;
					found->second.wavePublicationQueued = false;
					found->second.wavePublicationRetries.reset();
					owner = found->second.owner.get();
				}
				if (owner != nullptr)
					Manager::instance().notifyWorldFailure(owner, generation,
							FailureReason::SPAWN_FAILED);
				WorldService::instance().scheduleCleanup(ownerID, generation, false);
			}
		}, "PersonalJediTrialWavePublication", delayMs);
	} catch (...) {
		ManagedReference<CreatureObject*> owner;
		{
			std::lock_guard<std::mutex> guard(mutex);
			auto found = sessions.find(ownerID);
			if (found == sessions.end() || found->second.generation != generation)
				return;
			found->second.wavePublicationQueued = false;
			found->second.wavePublicationRetries.reset();
			owner = found->second.owner.get();
		}
		if (owner != nullptr)
			Manager::instance().notifyWorldFailure(owner, generation,
					FailureReason::SPAWN_FAILED);
		scheduleCleanup(ownerID, generation, false);
	}
}

void WorldService::scheduleWatchdog(uint64_t ownerID, uint64_t generation,
		uint64_t delayMs) {
	Core::getTaskManager()->scheduleTask([ownerID, generation] {
		try {
			WorldService::instance().monitor(ownerID, generation);
		} catch (...) {
			ManagedReference<CreatureObject*> owner;
			{
				std::lock_guard<std::mutex> guard(WorldService::instance().mutex);
				auto found = WorldService::instance().sessions.find(ownerID);
				if (found != WorldService::instance().sessions.end() &&
						found->second.generation == generation)
					owner = found->second.owner.get();
			}
			if (owner != nullptr)
				Manager::instance().notifyWorldFailure(owner, generation,
						FailureReason::SPAWN_FAILED);
			try {
				WorldService::instance().scheduleCleanup(ownerID, generation, false);
			} catch (...) {
			}
		}
	}, "PersonalJediTrialWorldWatchdog", delayMs);
}

void WorldService::monitor(uint64_t ownerID, uint64_t generation) {
	ManagedReference<CreatureObject*> owner;
	uint64_t deadline = 0;
	std::string zoneName;
	float siteX = 0;
	float siteY = 0;
	float extent = 0;
	bool successful = false;
	bool cancellationPending = false;
	bool cleanupNeeded = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return;
		if (found->second.cancelRequested) {
			cancellationPending = true;
			cleanupNeeded = found->second.cleanupAuthorized;
			successful = found->second.successful;
		} else {
			owner = found->second.owner.get();
			deadline = found->second.deadline;
			zoneName = found->second.zoneName;
			siteX = found->second.x;
			siteY = found->second.y;
			extent = found->second.extent;
		}
	}
	if (cleanupNeeded) {
		scheduleCleanupRetry(ownerID, generation, successful);
		return;
	}
	if (cancellationPending) {
		scheduleWatchdog(ownerID, generation, 1000);
		return;
	}
	if (owner == nullptr) {
		scheduleCleanup(ownerID, generation, false);
		return;
	}
	Snapshot snapshot;
	if (!Manager::readSnapshot(owner, snapshot) || snapshot.ownerID != ownerID ||
			snapshot.generation != generation) {
		Manager::instance().notifyWorldFailure(owner, generation,
				FailureReason::SPAWN_FAILED);
		scheduleCleanup(ownerID, generation, false);
		return;
	}
	if (snapshot.phase == Phase::NONE && snapshot.retry == RetryState::CLEANUP_PENDING &&
			snapshot.failure != FailureReason::NONE) {
		scheduleCleanup(ownerID, generation, false);
		return;
	}
	Time now;
	bool abandoned = deadline == 0 || now.getMiliTime() >= deadline;
	if (!abandoned && Manager::isEncounterActivePhase(
			snapshot.currentTrial, snapshot.phase)) {
		Zone* ownerZone = owner->getZoneUnsafe();
		const float dx = owner->getWorldPositionX() - siteX;
		const float dy = owner->getWorldPositionY() - siteY;
		const float limit = extent + 32.f;
		abandoned = ownerZone == nullptr ||
				zoneName != ownerZone->getZoneName().toCharArray() ||
				dx * dx + dy * dy > limit * limit;
	}
	if (abandoned) {
		Manager::instance().notifyWorldFailure(owner, generation,
				FailureReason::ABANDONED);
		scheduleCleanup(ownerID, generation, false);
		return;
	}
	// Cell insertion supplies the immediate activation attempt. The existing
	// generation-bound watchdog supplies the reliable same-cell movement retry:
	// a player who enters outside LOS/range can approach without leaving/re-entering.
	if (snapshot.currentTrial == Trial::ASCENSION &&
			snapshot.phase == Phase::ASCENSION_GUARDIANS) {
		ManagedReference<CellObject*> cell = owner->getParent().get().castTo<CellObject*>();
		if (cell != nullptr)
			handleAscensionCellEntry(owner, cell);
	}
	scheduleWatchdog(ownerID, generation);
}

void WorldService::queueTrialNotice(CreatureObject* player,
		const PersonalJediTrialNotice::Notice& notice, uint8_t loadingRetries) {
	if (player == nullptr || !notice || notice.ownerID != player->getObjectID()) return;
	ManagedReference<CreatureObject*> owner = player;
	try {
		Core::getTaskManager()->scheduleTask([owner, notice, loadingRetries] {
			try {
				WorldService::instance().deliverTrialNotice(owner, notice, loadingRetries);
			} catch (...) {
			}
		}, "PersonalJediTrialNotice", loadingRetries == 0 ? 1 : 1000);
	} catch (...) {
		// Notices are advisory and must never interfere with trial authority.
	}
}

void WorldService::queueCurrentTrialNotice(CreatureObject* player, uint8_t loadingRetries) {
	try {
		Snapshot snapshot;
		if (!Manager::readSnapshot(player, snapshot)) return;
		bool verifiedKnight = false;
		if (snapshot.finalState == FinalState::DONE && snapshot.completedPrefix == 5 &&
				snapshot.phase == Phase::NONE) {
			const int council = EarnedFrsState::authoritativeCouncil(player);
			verifiedKnight = (council == 1 || council == 2) &&
					EarnedFrsState::authoritativeRank(player) >= 0 &&
					((council == 1 && snapshot.alignment == Alignment::LIGHT) ||
					 (council == 2 && snapshot.alignment == Alignment::DARK));
			if (verifiedKnight) {
				Locker playerLocker(player);
				PlayerObject* ghost = player->getPlayerObject();
				if (ghost == nullptr) return;
				Locker ghostLocker(ghost, player);
				ShrinePresentationMarker marker;
				const String stored = ghost->getScreenPlayData(Manager::dataNamespace(), PRESENTATION_KEY);
				verifiedKnight = decodeShrinePresentationMarker(stored.toCharArray(), marker) &&
						marker.ownerID == player->getObjectID() && marker.council == council;
			}
		}
		queueTrialNotice(player, PersonalJediTrialNotice::fromSnapshot(snapshot, verifiedKnight),
				loadingRetries);
	} catch (...) {
	}
}

void WorldService::deliverTrialNotice(CreatureObject* player,
		const PersonalJediTrialNotice::Notice& expected, uint8_t loadingRetries) {
	if (player == nullptr) return;
	PlayerObject* initialGhost = player->getPlayerObject();
	if (initialGhost == nullptr) return;
	if (initialGhost->isLoading()) {
		if (loadingRetries > 0)
			queueTrialNotice(player, expected, loadingRetries - 1);
		return;
	}
	if (!player->isOnline()) return;
	int council = 0;
	bool verifiedKnight = false;
	if (expected.kind == PersonalJediTrialNotice::Kind::KNIGHT) {
		council = EarnedFrsState::authoritativeCouncil(player);
		verifiedKnight = (council == 1 || council == 2) &&
				EarnedFrsState::authoritativeRank(player) >= 0;
	}
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->isLoading() || !ghost->isOnline()) return;
	Locker ghostLocker(ghost, player);
	Snapshot current;
	const String encoded = ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot");
	if (encoded.isEmpty() || !decode(encoded.toCharArray(), current) ||
			current.ownerID != player->getObjectID()) return;
	if (expected.kind == PersonalJediTrialNotice::Kind::KNIGHT) {
		ShrinePresentationMarker marker;
		const String stored = ghost->getScreenPlayData(Manager::dataNamespace(), PRESENTATION_KEY);
		verifiedKnight = verifiedKnight &&
				((council == 1 && current.alignment == Alignment::LIGHT) ||
				 (council == 2 && current.alignment == Alignment::DARK)) &&
				decodeShrinePresentationMarker(stored.toCharArray(), marker) &&
				marker.ownerID == player->getObjectID() && marker.council == council;
	}
	const String seen = ghost->getScreenPlayData(Manager::dataNamespace(), NOTICE_KEY);
	if (PersonalJediTrialNotice::deliveryAction(expected, current, seen.toCharArray(),
			ghost->isOnline(), ghost->isLoading(), loadingRetries, verifiedKnight) !=
			PersonalJediTrialNotice::DeliveryAction::DELIVER)
		return;
	ManagedReference<SuiBox*> pending = ghost->getSuiBoxFromWindowType(
			SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
	if (pending != nullptr) {
		auto callback = dynamic_cast<TrialNoticeCallback*>(pending->getCallback());
		if (callback != nullptr && callback->notice.key == expected.key)
			return;
		ghost->removeSuiBox(pending->getBoxID(), true);
	}
	// Keep essential next-step guidance in chat even if the client loses a window.
	if (expected.kind == PersonalJediTrialNotice::Kind::COMPLETION)
		player->sendSystemMessage(String(expected.title.c_str()) + ": " + expected.text.c_str());
	ManagedReference<SuiMessageBox*> box;
	try {
		box = new SuiMessageBox(player, SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
		box->setPromptTitle(expected.title.c_str());
		box->setPromptText(expected.text.c_str());
		box->setOkButton(true, "@ok");
		box->setCallback(new TrialNoticeCallback(player->getZoneServer(), expected));
		ghost->addSuiBox(box);
		player->sendMessage(box->generateMessage());
	} catch (...) {
		try {
			if (box != nullptr)
				ghost->removeSuiBox(box->getBoxID());
		} catch (...) {
		}
	}
}

void WorldService::acknowledgeTrialNotice(CreatureObject* player,
		const PersonalJediTrialNotice::Notice& expected, uint32_t eventIndex) {
	if (player == nullptr || eventIndex != 0 || player->getObjectID() != expected.ownerID)
		return;
	bool verifiedKnight = false;
	if (expected.kind == PersonalJediTrialNotice::Kind::KNIGHT) {
		const int council = EarnedFrsState::authoritativeCouncil(player);
		verifiedKnight = (council == 1 || council == 2) &&
				EarnedFrsState::authoritativeRank(player) >= 0;
	}
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->isLoading() || !ghost->isOnline()) return;
	Locker ghostLocker(ghost, player);
	Snapshot current;
	const String encoded = ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot");
	if (!decode(encoded.toCharArray(), current) ||
			!PersonalJediTrialNotice::mayAcknowledge(expected, current,
					player->getObjectID(), eventIndex, verifiedKnight)) return;
	ghost->setScreenPlayData(Manager::dataNamespace(), NOTICE_KEY, expected.key.c_str());
}

void WorldService::actorEventResolved(SceneObject* actor, ApplyCode result) {
	if (actor == nullptr)
		return;
	ActorRecord record;
	if (!Manager::instance().registry().lookup(actor->getObjectID(), record))
		return;
	bool queueWave = false;
	bool strengthenGuardians = false;
	bool reflectionDissipates = false;
	if (result == ApplyCode::UPDATED || result == ApplyCode::ADVANCED ||
			result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE) {
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(record.ownerID);
		if (found != sessions.end() && found->second.generation == record.generation &&
				found->second.wavePlan.plannedPhase() == record.phase) {
			found->second.wavePlan.resolveActive(record.actorID);
			if (result == ApplyCode::UPDATED && found->second.wavePlan.waveCleared() &&
					found->second.wavePlan.hasPendingWave() &&
					!found->second.wavePublicationQueued) {
				found->second.wavePublicationQueued = true;
				queueWave = true;
			}
			if (result != ApplyCode::UPDATED) {
				found->second.phaseActors.clear();
				found->second.wavePlan.reset();
				found->second.phaseRadius = 0;
				found->second.wavePublicationQueued = false;
				found->second.wavePublicationRetries.reset();
			}
		}
		if (found != sessions.end() && found->second.generation == record.generation &&
				record.trial == Trial::ASCENSION) {
			const uint8_t bit = record.role == Role::ASCENSION_GUARDIAN_1 ? 1 :
					record.role == Role::ASCENSION_GUARDIAN_2 ? 2 :
					record.role == Role::ASCENSION_GUARDIAN_3 ? 4 : 0;
			if (bit != 0 && (result == ApplyCode::UPDATED || result == ApplyCode::ADVANCED)) {
				found->second.ascensionGuardianDefeatedMask |= bit;
				strengthenGuardians = true;
			}
			if (record.role == Role::ASCENSION_REFLECTION &&
					(result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE)) {
				found->second.ascensionPhase = Phase::NONE;
				reflectionDissipates = true;
			}
		}
	}
	if (strengthenGuardians)
		strengthenAscensionGuardians(record.ownerID, record.generation);
	if (reflectionDissipates)
		actor->playEffect("clienteffect/pl_force_feedback_block.cef", "");
	if (queueWave)
		scheduleWavePublication(record.ownerID, record.generation);
	else if (result == ApplyCode::ADVANCED)
		schedulePhasePublication(record.ownerID, record.generation);
	else if (result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE)
		scheduleCleanup(record.ownerID, record.generation, true);
	else if (result == ApplyCode::ATTEMPT_FAILED || result == ApplyCode::ADMIN_INVALIDATED)
		scheduleCleanup(record.ownerID, record.generation, false);
}

void WorldService::ownerAttemptFailed(CreatureObject* player) {
	if (player == nullptr)
		return;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found != sessions.end()) {
			ownerID = found->second.ownerID;
			generation = found->second.generation;
		}
	}
	if (ownerID != 0)
		scheduleCleanup(ownerID, generation, false);
}

void WorldService::ownerLoggedOut(CreatureObject* player) {
	ownerAttemptFailed(player);
}

void WorldService::recoverOwnerOnLogin(CreatureObject* player) {
	// A window from the previous connection is not proof of delivery.
	if (player != nullptr) {
		Locker playerLocker(player);
		PlayerObject* ghost = player->getPlayerObject();
		if (ghost != nullptr) {
			Locker ghostLocker(ghost, player);
			ghost->removeSuiBoxType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
			ghost->removeSuiBoxType(SuiWindowType::PERSONAL_JEDI_TRIAL_RESTART);
		}
	}
	uint64_t generation = 0;
	uint64_t waypointID = 0;
	queueCurrentTrialNotice(player, 30);
	if (!readCleanupRecord(player, generation, waypointID))
		return;
	bool liveSession = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(player->getObjectID());
		if (found != sessions.end() && found->second.generation == generation) {
			found->second.owner = player;
			liveSession = true;
		}
	}
	if (liveSession) {
		scheduleCleanup(player->getObjectID(), generation, false);
		return;
	}
	if (!removeOwnedWaypoint(player, waypointID))
		return;
	Manager::instance().registry().invalidateOwner(player->getObjectID(), generation);
	if (!logicalCleanupAcknowledged(player, generation))
		return;
	EncounterSiteLease::Registry::instance().release(
			EncounterSiteLease::Key::personalTrial(player->getObjectID(), generation));
	clearCleanupRecord(player, generation);
}

void WorldService::scheduleCleanup(uint64_t ownerID, uint64_t generation,
		bool successful, uint64_t delayMs) {
	ManagedReference<CreatureObject*> owner;
	bool announceFailure = false;
	bool cancelledByOwner = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return;
		if (!found->second.cancelRequested)
			found->second.successful = successful;
		else if (!successful)
			found->second.successful = false;
		found->second.cancelRequested = true;
		owner = found->second.owner.get();
		cancelledByOwner = found->second.cancelledByOwner;
		announceFailure = !successful && !found->second.failureAnnounced;
	}
	bool logicalStatePrepared = owner == nullptr;
	if (owner != nullptr) {
		Snapshot snapshot;
		logicalStatePrepared = Manager::readSnapshot(owner, snapshot) &&
				snapshot.ownerID == ownerID && snapshot.generation == generation &&
				snapshot.phase == Phase::NONE;
		if (logicalStatePrepared) {
			if (announceFailure) {
				std::lock_guard<std::mutex> guard(mutex);
				auto found = sessions.find(ownerID);
				announceFailure = found != sessions.end() && found->second.generation == generation &&
						!found->second.failureAnnounced;
				if (announceFailure) found->second.failureAnnounced = true;
			}
			if (announceFailure && snapshot.failure != FailureReason::NONE) {
				try {
				Logger::console.error() << "Personal Jedi Trial attempt ended: owner=" << ownerID
						<< " generation=" << generation << " trial=" << static_cast<int>(snapshot.currentTrial)
						<< " reason=" << static_cast<int>(snapshot.failure)
						<< " completed=" << static_cast<int>(snapshot.completedPrefix);
				} catch (...) {}
				const char* reason = cancelledByOwner ? "You cancelled your current Knight Trial attempt." :
						snapshot.failure == FailureReason::SPAWN_FAILED ?
						"The next part of your Knight Trial could not be prepared. This attempt has ended." :
						snapshot.failure == FailureReason::ABANDONED ?
						"Your Knight Trial attempt ended after leaving its boundary or reaching its time limit." :
						snapshot.failure == FailureReason::LOGOUT ?
						"Your unfinished Knight Trial ended when you logged out." :
						snapshot.failure == FailureReason::INCAPACITATED || snapshot.failure == FailureReason::PLAYER_DIED ?
						"Your Knight Trial attempt ended because you were defeated." :
						"Your Knight Trial attempt ended without completion.";
				try {
					owner->sendSystemMessage(String(reason) +
							" Completed trials are saved. Once this site clears, meditate at a Force Shrine for a new attempt and waypoint.");
				} catch (...) {}
			}
			try {
				queueTrialNotice(owner, PersonalJediTrialNotice::fromSnapshot(snapshot));
			} catch (...) {
			}
		}
	}
	bool queueCleanup = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return;
		if (logicalStatePrepared)
			found->second.cleanupAuthorized = true;
		if (found->second.cleanupAuthorized && !found->second.publishing &&
				!found->second.cleanupTaskQueued) {
			found->second.cleanupTaskQueued = true;
			queueCleanup = true;
		}
	}
	if (queueCleanup) {
		try {
			Core::getTaskManager()->scheduleTask([ownerID, generation] {
				WorldService::instance().cleanup(ownerID, generation);
			}, "PersonalJediTrialPhysicalCleanup", delayMs);
		} catch (...) {
			{
				std::lock_guard<std::mutex> guard(mutex);
				auto found = sessions.find(ownerID);
				if (found != sessions.end() && found->second.generation == generation)
					found->second.cleanupTaskQueued = false;
			}
			try {
				scheduleWatchdog(ownerID, generation, 1000);
			} catch (...) {
			}
			throw;
		}
	}
}

void WorldService::scheduleCleanupRetry(uint64_t ownerID, uint64_t generation,
		bool successful) {
	uint32_t attempts = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return;
		attempts = ++found->second.cleanupAttempts;
	}
	const uint32_t boundedAttempts = std::min<uint32_t>(attempts, 7);
	const uint64_t delayMs = std::min<uint64_t>(30000, 250ULL << boundedAttempts);
	scheduleCleanup(ownerID, generation, successful, delayMs);
}

void WorldService::cleanup(uint64_t ownerID, uint64_t generation) {
	Session session;
	bool copyFailed = false;
	bool intendedSuccess = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found == sessions.end() || found->second.generation != generation)
			return;
		found->second.cleanupTaskQueued = false;
		if (found->second.publishing)
			return;
		intendedSuccess = found->second.successful;
		try {
			session = found->second;
		} catch (...) {
			copyFailed = true;
		}
	}
	if (copyFailed) {
		scheduleCleanupRetry(ownerID, generation, intendedSuccess);
		return;
	}
	ManagedReference<CreatureObject*> owner = session.owner.get();
	const uint64_t waypointID = session.waypoint == nullptr ? 0 :
			session.waypoint->getObjectID();
	if (owner != nullptr && !removeOwnedWaypoint(owner, waypointID)) {
		scheduleCleanupRetry(ownerID, generation, session.successful);
		return;
	}
	if (!evacuateAscensionBuilding(session)) {
		scheduleCleanupRetry(ownerID, generation, session.successful);
		return;
	}
	bool removalFailed = false;
	for (auto object = session.objects.rbegin(); object != session.objects.rend(); ++object) {
		if (*object != nullptr && (*object)->getObjectID() == waypointID)
			continue;
		try {
			destroyPhysicalObject(*object);
		} catch (...) {
			removalFailed = true;
		}
	}
	if (removalFailed) {
		scheduleCleanupRetry(ownerID, generation, session.successful);
		return;
	}
	for (auto object = session.objects.rbegin(); object != session.objects.rend(); ++object) {
		if (*object != nullptr && (*object)->getObjectID() == waypointID)
			continue;
		if (*object != nullptr && ((*object)->getZoneUnsafe() != nullptr ||
				(*object)->getParentID() != 0)) {
			scheduleCleanupRetry(ownerID, generation, session.successful);
			return;
		}
	}
	Manager::instance().registry().invalidateOwner(ownerID, generation);
	if (owner != nullptr) {
		if (!logicalCleanupAcknowledged(owner, generation)) {
			scheduleCleanupRetry(ownerID, generation, session.successful);
			return;
		}
		clearCleanupRecord(owner, generation);
	}
	EncounterSiteLease::Registry::instance().release(
			EncounterSiteLease::Key::personalTrial(ownerID, generation));
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = sessions.find(ownerID);
		if (found != sessions.end() && found->second.generation == generation)
			sessions.erase(found);
	}
}

bool WorldService::hasPhysicalSession(uint64_t ownerID, uint64_t generation) const {
	std::lock_guard<std::mutex> guard(mutex);
	auto found = sessions.find(ownerID);
	return found != sessions.end() && found->second.generation == generation;
}

} // namespace PersonalJediTrials
