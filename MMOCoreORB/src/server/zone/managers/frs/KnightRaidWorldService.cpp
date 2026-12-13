#include "KnightRaidWorldService.h"

#include <algorithm>
#include <cmath>

#include "conf/ConfigManager.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/creature/CreatureTemplateManager.h"
#include "server/zone/managers/encounter/EncounterSiteLease.h"
#include "server/zone/managers/frs/EarnedFrsEventRegistry.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/frs/KnightRaidManager.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/region/CityRegion.h"
#include "server/zone/objects/region/Region.h"
#include "server/zone/objects/tangible/TangibleObject.h"

namespace KnightRaids {
namespace {

constexpr float RAID_EXTENT = 18.f;
constexpr const char* RAID_TEMPLATES[] = {
	"custom_knight_raid_imperial_trooper",
	"custom_knight_raid_imperial_purge_jedi",
	"custom_knight_raid_rebel_trooper",
	"custom_knight_raid_rebel_jedi",
	"custom_knight_raid_signature_vader",
	"custom_knight_raid_signature_luke"
};

bool sameContext(const KnightRaidParents::SpawnContext& a,
		const KnightRaidParents::SpawnContext& b) {
	return a.buildingID == b.buildingID && a.generation == b.generation &&
			a.cellID == b.cellID && a.zone == b.zone && a.x == b.x &&
			a.z == b.z && a.y == b.y;
}

} // namespace

WorldService::WorldService() : coordinator(*this) {}

WorldService& WorldService::instance() {
	static WorldService service;
	return service;
}

uint64_t WorldService::now() {
	Time value;
	return value.getMiliTime();
}

uint64_t WorldService::secondsConfig(const char* key, int fallback) {
	return static_cast<uint64_t>(std::max(1,
			ConfigManager::instance()->getInt(key, fallback))) * 1000ULL;
}

bool WorldService::administrativeOwner(CreatureObject* player) {
	if (player == nullptr)
		return true;
	PlayerObject* ghost = player->getPlayerObject();
	return player->isInvulnerable() || (ghost != nullptr && ghost->hasGodMode());
}

bool WorldService::clientCityAt(CreatureObject* player, float x, float y) {
	Zone* zone = player == nullptr ? nullptr : player->getZoneUnsafe();
	PlanetManager* planet = zone == nullptr ? nullptr : zone->getPlanetManager();
	if (planet == nullptr || !std::isfinite(x) || !std::isfinite(y))
		return true;
	ZoneServer* server = player->getZoneServer();
	if (server == nullptr || !server->isServerOnline())
		return true;
	try {
		// Match the deployed Vlu query: registered-city lookup alone misses
		// unregistered and overlapping active player-city regions.
		SortedVector<ManagedReference<ActiveArea*> > areas;
		zone->getInRangeActiveAreas(x, y, &areas, true);
		for (int i = 0; i < areas.size(); ++i) {
			ActiveArea* area = areas.get(i);
			if (area == nullptr || !area->isRegion())
				continue;
			auto city = static_cast<Region*>(area)->getCityRegion().get();
			if (city != nullptr)
				return true;
		}
		const int total = planet->getRegionCount();
		if (total < 0)
			return true;
		for (int i = 0; i < total; ++i) {
			CityRegion* region = planet->getRegion(i);
			if (region == nullptr)
				return true;
			if (region->getCityRank() == CityRegion::RANK_CLIENT &&
					region->containsPoint(x, y))
				return true;
		}
	} catch (...) {
		return true;
	}
	return false;
}

LocationDecision WorldService::resolveLocation(CreatureObject* player) const {
	LocationEvidence evidence;
	LocationDecision candidate;
	evidence.online = player != nullptr && player->isOnline() && player->getZoneUnsafe() != nullptr;
	evidence.alive = player != nullptr && !player->isDead() &&
			!player->isIncapacitated() && !administrativeOwner(player);
	evidence.overtKnight = Manager::eligibleForRaid(player);
	Zone* zone = player == nullptr ? nullptr : player->getZoneUnsafe();
	PlanetManager* planet = zone == nullptr ? nullptr : zone->getPlanetManager();
	evidence.zoneResolved = zone != nullptr && planet != nullptr;
	const float worldX = player == nullptr ? 0 : player->getWorldPositionX();
	const float worldY = player == nullptr ? 0 : player->getWorldPositionY();
	evidence.worldPositionResolved = std::isfinite(worldX) && std::isfinite(worldY);
	evidence.regionQueryResolved = evidence.zoneResolved && evidence.worldPositionResolved;
	evidence.overlapsClientCity = !evidence.regionQueryResolved ||
			clientCityAt(player, worldX, worldY);
	if (!evidence.online || !evidence.alive || !evidence.overtKnight ||
			!evidence.zoneResolved || !evidence.worldPositionResolved ||
			evidence.overlapsClientCity)
		return evaluateLocation(evidence);

	ManagedReference<CellObject*> cell = player->getParent().get().castTo<CellObject*>();
	if (player->getParentID() != 0) {
		BuildingObject* building = cell == nullptr ? nullptr :
				cell->getParent().get().castTo<BuildingObject*>();
		evidence.rootParentResolved = cell != nullptr && building != nullptr;
		evidence.insideBuilding = true;
		evidence.currentCellResolved = cell != nullptr;
		if (building != nullptr) {
			evidence.buildingID = building->getObjectID();
			evidence.buildingOwnerID = building->getOwnerObjectID();
			evidence.missionScenarioMarker = building->isMissionScenarioStructure();
			evidence.parentEncounterGeneration = building->getObjectID();
			KnightRaidParents::SpawnContext context;
			evidence.currentCellApproved = KnightRaidParents::Registry::instance().context(
					building->getObjectID(), building->getObjectID(), cell->getObjectID(),
					player->getPositionX(), player->getPositionZ(), player->getPositionY(),
					context);
			evidence.parentEncounterRegistered = evidence.currentCellApproved;
			LocationDecision result = evaluateLocation(evidence);
			if (result.code == LocationCode::ALLOWED)
				result.spawn = context;
			return result;
		}
		return evaluateLocation(evidence);
	}

	evidence.rootParentResolved = true;
	for (int i = 0; i < 12 && !evidence.outdoorSpawnPermitted; ++i) {
		const float angle = 6.283185307179586f * static_cast<float>(i) / 12.f;
		const float x = worldX + std::cos(angle) * RAID_EXTENT;
		const float y = worldY + std::sin(angle) * RAID_EXTENT;
		if (clientCityAt(player, x, y) ||
				!zone->isWithinBoundaries(Vector3(x, y, 0)) ||
				!planet->isSpawningPermittedAt(x, y, 2.f))
			continue;
		const float z = zone->getHeight(x, y);
		if (!std::isfinite(z) || CollisionManager::checkSphereCollision(
				Vector3(x, y, z), 2.f, zone))
			continue;
		evidence.outdoorSpawnPermitted = true;
		candidate.spawn.zone = zone->getZoneName().toCharArray();
		candidate.spawn.x = x; candidate.spawn.z = z; candidate.spawn.y = y;
		candidate.spawn.exitX = worldX;
		candidate.spawn.exitZ = player->getWorldPositionZ();
		candidate.spawn.exitY = worldY;
	}
	LocationDecision result = evaluateLocation(evidence);
	if (result.code == LocationCode::ALLOWED)
		result.spawn = candidate.spawn;
	return result;
}
bool WorldService::activeLocationValid(CreatureObject* player,
		const KnightRaidParents::SpawnContext& spawn) const {
	Zone* zone = player == nullptr ? nullptr : player->getZoneUnsafe();
	if (player == nullptr || !player->isOnline() || zone == nullptr ||
			zone->getZoneName() != spawn.zone.c_str() ||
			clientCityAt(player, player->getWorldPositionX(), player->getWorldPositionY()))
		return false;
	if (spawn.validOutdoor()) {
		if (player->getParentID() != 0)
			return false;
		const float dx = player->getWorldPositionX() - spawn.x;
		const float dy = player->getWorldPositionY() - spawn.y;
		const float leash = RAID_EXTENT + 32.f;
		return dx * dx + dy * dy <= leash * leash;
	}
	if (!spawn.validParent() || player->getParentID() == 0)
		return false;
	ManagedReference<CellObject*> cell = player->getParent().get().castTo<CellObject*>();
	ManagedReference<BuildingObject*> building = cell == nullptr ? nullptr :
			cell->getParent().get().castTo<BuildingObject*>();
	if (cell == nullptr || building == nullptr ||
			building->getObjectID() != spawn.buildingID ||
			building->getOwnerObjectID() != 0 ||
			!building->isMissionScenarioStructure())
		return false;
	KnightRaidParents::SpawnContext current;
	return KnightRaidParents::Registry::instance().context(spawn.buildingID,
			spawn.generation, cell->getObjectID(), player->getPositionX(),
			player->getPositionZ(), player->getPositionY(), current);
}

void WorldService::scheduleOwner(uint64_t ownerID, uint64_t delayMs) {
	uint64_t epoch = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found == owners.end() || found->second.taskPending)
			return;
		found->second.taskPending = true;
		epoch = ++found->second.scheduleEpoch;
	}
	try {
		Core::getTaskManager()->scheduleTask([ownerID, epoch] {
			WorldService::instance().processOwner(ownerID, epoch);
		}, "KnightRaidOwnerScheduler", std::max<uint64_t>(1, delayMs));
	} catch (...) {
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found != owners.end() && found->second.scheduleEpoch == epoch)
			found->second.taskPending = false;
	}
}

void WorldService::recoverOwnerOnLogin(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() || !Manager::configuredEnabled())
		return;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot)) {
		const ManagerCode code = Manager::instance().ensureSchedule(player, now(),
				secondsConfig("Core3.Jedi.KnightRaidInitialDelaySeconds", 21600), snapshot);
		if (code != ManagerCode::UPDATED && code != ManagerCode::DUPLICATE)
			return;
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		owners[player->getObjectID()].owner = player;
	}
	if (snapshot.phase != Phase::BETWEEN &&
			!coordinator.contains(snapshot.ownerID, snapshot.generation)) {
		Snapshot recovered;
		Manager::instance().recoverAfterPhysicalRestartCleanup(player, now(),
				secondsConfig("Core3.Jedi.KnightRaidCooldownSeconds", 86400), recovered);
	}
	deliverPendingReward(player);
	if (Manager::initializedKnight(player) && Manager::readSnapshot(player, snapshot))
		scheduleOwner(player->getObjectID(), snapshot.phase == Phase::BETWEEN &&
				snapshot.nextAppointment > now() ? snapshot.nextAppointment - now() : 1);
}

void WorldService::processOwner(uint64_t ownerID, uint64_t scheduleEpoch) {
	ManagedReference<CreatureObject*> player;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found == owners.end() || found->second.scheduleEpoch != scheduleEpoch ||
				!found->second.taskPending)
			return;
		found->second.taskPending = false;
		player = found->second.owner.get();
	}
	if (player == nullptr || !player->isOnline() || player->getZoneUnsafe() == nullptr)
		return;
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot))
		return;
	const uint64_t current = now();
	if (snapshot.phase == Phase::BETWEEN) {
		if (snapshot.pendingRewardGeneration != 0) {
			deliverPendingReward(player);
			scheduleOwner(ownerID, 5000);
			return;
		}
		if (current < snapshot.nextAppointment) {
			scheduleOwner(ownerID, snapshot.nextAppointment - current);
			return;
		}
		Snapshot warning;
		const ManagerCode code = Manager::instance().beginDueWarning(player, current,
				secondsConfig("Core3.Jedi.KnightRaidWarningLeadSeconds", 60),
				secondsConfig("Core3.Jedi.KnightRaidWarningWindowSeconds", 300), warning);
		if (code != ManagerCode::UPDATED) {
			scheduleOwner(ownerID, 60000);
			return;
		}
		player->sendSystemMessage(warning.kind == Kind::SIGNATURE ?
				"@custom_knight_frs:raid_warning_signature" :
				"@custom_knight_frs:raid_warning_normal");
		scheduleOwner(ownerID, std::max<uint64_t>(1, warning.warningDeadline - current));
		return;
	}
	if (snapshot.phase == Phase::WARNING) {
		if (current < snapshot.warningDeadline) {
			scheduleOwner(ownerID, snapshot.warningDeadline - current);
			return;
		}
		if (current > snapshot.warningExpiry) {
			terminate(player, snapshot.generation, Termination::UNSAFE_WARNING);
			return;
		}
		beginArrival(player, snapshot);
		return;
	}
	if (snapshot.phase == Phase::ACTIVE) {
		monitor(ownerID, snapshot.generation);
		return;
	}
	finishCleanup(player, snapshot.generation);
}

void WorldService::beginArrival(CreatureObject* player, const Snapshot& warning) {
	LocationDecision location = resolveLocation(player);
	if (location.code != LocationCode::ALLOWED) {
		terminate(player, warning.generation, Termination::UNSAFE_WARNING);
		return;
	}
	Snapshot active;
	if (Manager::instance().arm(player, warning.generation, now(),
			secondsConfig("Core3.Jedi.KnightRaidActiveSeconds", 900), active) !=
			ManagerCode::UPDATED)
		return;
	const int council = EarnedFrsState::authoritativeCouncil(player);
	if (council != FrsManager::COUNCIL_LIGHT && council != FrsManager::COUNCIL_DARK) {
		terminate(player, active.generation, Termination::SERVER_CANCEL);
		return;
	}
	const int rank = EarnedFrsState::authoritativeRank(player);
	if (rank < 0) {
		terminate(player, active.generation, Termination::SERVER_CANCEL);
		return;
	}
	const Alignment alignment = council == FrsManager::COUNCIL_LIGHT ?
			Alignment::LIGHT : Alignment::DARK;
	RaidPlan plan;
	if (!buildRaidPlan(active.kind, alignment, plan, rank)) {
		terminate(player, active.generation, Termination::SERVER_CANCEL);
		return;
	}
	{
		std::lock_guard<std::mutex> guard(mutex);
		OwnerSession& session = owners[player->getObjectID()];
		session.generation = active.generation;
		session.cleanupRetry.reset(active.generation);
		session.spawn = location.spawn;
		session.owner = player;
	}
	if (coordinator.publish(player->getObjectID(), active.generation,
			location, plan) != CoordinatorCode::STARTED) {
		terminate(player, active.generation, Termination::SERVER_CANCEL);
		return;
	}
	player->sendSystemMessage(active.kind == Kind::SIGNATURE ?
			"@custom_knight_frs:raid_arrival_signature" :
			"@custom_knight_frs:raid_arrival_normal");
	scheduleOwner(player->getObjectID(), 5000);
}

void WorldService::monitor(uint64_t ownerID, uint64_t generation) {
	ManagedReference<CreatureObject*> player;
	KnightRaidParents::SpawnContext spawn;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found == owners.end() || found->second.generation != generation) return;
		player = found->second.owner.get();
		spawn = found->second.spawn;
	}
	if (player == nullptr || player->getZoneUnsafe() == nullptr) {
		coordinator.cleanup(ownerID, generation);
		return;
	}
	Snapshot snapshot;
	if (!Manager::readSnapshot(player, snapshot) || snapshot.phase != Phase::ACTIVE ||
			snapshot.generation != generation)
		return;
	if (!Manager::eligibleForRaid(player) || administrativeOwner(player) ||
			now() >= snapshot.activeDeadline) {
		terminate(player, generation, Termination::ABANDONED);
		return;
	}
	if (!activeLocationValid(player, spawn)) {
		terminate(player, generation, Termination::ABANDONED);
		return;
	}
	scheduleOwner(ownerID, 5000);
}

void WorldService::terminate(CreatureObject* player, uint64_t generation,
		Termination reason) {
	if (player == nullptr) return;
	Snapshot snapshot;
	Manager::instance().requestCleanup(player, generation, reason, snapshot);
	const CoordinatorCode code = coordinator.cleanup(player->getObjectID(), generation);
	if ((code == CoordinatorCode::UPDATED || code == CoordinatorCode::DUPLICATE) &&
			!coordinator.contains(player->getObjectID(), generation))
		finishCleanup(player, generation);
}

void WorldService::finishCleanup(CreatureObject* player, uint64_t generation) {
	if (player == nullptr || coordinator.contains(player->getObjectID(), generation)) return;
	Snapshot snapshot;
	const CleanupReceipt receipt = Manager::instance().acknowledgePhysicalCleanup(
			player, generation, now(),
			secondsConfig("Core3.Jedi.KnightRaidCooldownSeconds", 86400),
			secondsConfig("Core3.Jedi.KnightRaidSafeRetrySeconds", 600), snapshot);
	if (receipt.code != ManagerCode::UPDATED && receipt.code != ManagerCode::DUPLICATE)
		return;
	deliverPendingReward(player);
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(player->getObjectID());
		if (found != owners.end() && found->second.generation == generation) {
			found->second.generation = 0;
			found->second.cleanupRetry.reset();
		}
	}
	if (Manager::readSnapshot(player, snapshot) && snapshot.nextAppointment != 0)
		scheduleOwner(player->getObjectID(), snapshot.nextAppointment > now() ?
				snapshot.nextAppointment - now() : 1);
}

void WorldService::deliverPendingReward(CreatureObject* player) {
	PendingRewardIntent intent;
	if (!Manager::instance().pendingReward(player, intent)) return;
	if (EarnedFrsEvents::deliverRaidReward(player, intent.stableKey,
			intent.generation, intent.budget))
		Manager::instance().acknowledgeReward(player, intent.generation, intent.stableKey);
}

void WorldService::ownerLoggedOut(CreatureObject* player) {
	if (player == nullptr)
		return;
	Snapshot snapshot;
	if (Manager::readSnapshot(player, snapshot) && snapshot.phase == Phase::ACTIVE)
		terminate(player, snapshot.generation, Termination::ACTIVE_LOGOUT);
	std::lock_guard<std::mutex> guard(mutex);
	auto found = owners.find(player->getObjectID());
	if (found != owners.end()) {
		++found->second.scheduleEpoch;
		found->second.taskPending = false;
		found->second.owner = nullptr;
	}
}

void WorldService::ownerDefeated(CreatureObject* player) {
	Snapshot snapshot;
	if (Manager::readSnapshot(player, snapshot) && snapshot.phase == Phase::ACTIVE)
		terminate(player, snapshot.generation, Termination::OWNER_DEFEATED);
}

void WorldService::administrativeIntervention(CreatureObject* target) {
	if (target == nullptr) return;
	ActorRecord record;
	ManagedReference<CreatureObject*> owner;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = actors.find(target->getObjectID());
		if (found == actors.end() || !found->second.registered) return;
		record = found->second;
		auto ownerFound = owners.find(record.ownerID);
		if (ownerFound != owners.end()) owner = ownerFound->second.owner.get();
	}
	coordinator.recordOwnerDamage(target->getObjectID(), record.ownerID, 0, true);
	if (owner != nullptr) terminate(owner, record.generation, Termination::ABANDONED);
}

void WorldService::recordOwnerCombatDamage(CreatureObject* target,
		CreatureObject* attacker, int64_t actualDamage) {
	if (target == nullptr || attacker == nullptr || actualDamage <= 0)
		return;
	ActorRecord record;
	ManagedReference<CreatureObject*> owner;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = actors.find(target->getObjectID());
		if (found == actors.end() || !found->second.registered)
			return;
		record = found->second;
		auto ownerFound = owners.find(record.ownerID);
		if (ownerFound != owners.end()) owner = ownerFound->second.owner.get();
	}
	const bool administrative = owner == nullptr || administrativeOwner(owner) ||
			administrativeOwner(attacker);
	coordinator.recordOwnerDamage(target->getObjectID(), attacker->getObjectID(),
			actualDamage, administrative);
	if (administrative && owner != nullptr)
		terminate(owner, record.generation, Termination::ABANDONED);
}

void WorldService::actorDestroyed(CreatureObject* target, CreatureObject* attacker,
		bool combatAction) {
	if (target == nullptr) return;
	ActorRecord record;
	ManagedReference<CreatureObject*> owner;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = actors.find(target->getObjectID());
		if (found == actors.end() || !found->second.registered) return;
		record = found->second;
		auto ownerFound = owners.find(record.ownerID);
		if (ownerFound != owners.end()) owner = ownerFound->second.owner.get();
	}
	const bool administrative = !combatAction || owner == nullptr ||
			administrativeOwner(owner) || attacker == nullptr ||
			administrativeOwner(attacker);
	const CoordinatorCode code = coordinator.actorDied(target->getObjectID(),
			attacker == nullptr ? 0 : attacker->getObjectID(), administrative);
	if (owner != nullptr && administrative)
		terminate(owner, record.generation, Termination::ABANDONED);
	else if (code == CoordinatorCode::VICTORY && owner != nullptr)
		terminate(owner, record.generation, Termination::VICTORY);
}

bool WorldService::isDedicatedRaidTemplate(CreatureObject* object) {
	AiAgent* ai = object == nullptr ? nullptr : object->asAiAgent();
	if (ai == nullptr || ai->getCreatureTemplate() == nullptr) return false;
	const String& templateName = ai->getCreatureTemplate()->getTemplateName();
	for (const char* name : RAID_TEMPLATES)
		if (templateName == name) return true;
	return false;
}

bool WorldService::isRegisteredActor(uint64_t actorID) const {
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	return found != actors.end() && found->second.registered;
}

InteractionAccess WorldService::interactionAccess(TangibleObject* target,
		TangibleObject* actor) const {
	if (target == nullptr || actor == nullptr) return InteractionAccess::UNHANDLED;
	ActorRecord targetRecord, actorRecord;
	bool targetRaid = false, actorRaid = false;
	CreatureObject* targetCreature = target->asCreatureObject();
	CreatureObject* actorCreature = actor->asCreatureObject();
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto targetFound = actors.find(target->getObjectID());
		auto actorFound = actors.find(actor->getObjectID());
		if (targetFound != actors.end() && targetFound->second.registered) {
			targetRecord = targetFound->second; targetRaid = true;
		}
		if (actorFound != actors.end() && actorFound->second.registered) {
			actorRecord = actorFound->second; actorRaid = true;
		}
	}
	if ((isDedicatedRaidTemplate(targetCreature) && !targetRaid) ||
			(isDedicatedRaidTemplate(actorCreature) && !actorRaid))
		return InteractionAccess::DENY;
	if (targetRaid)
		return actorCreature != nullptr && actorCreature->isPlayerCreature() &&
				actorCreature->getObjectID() == targetRecord.ownerID ?
				InteractionAccess::ALLOW : InteractionAccess::DENY;
	if (actorRaid)
		return targetCreature != nullptr && targetCreature->isPlayerCreature() &&
				targetCreature->getObjectID() == actorRecord.ownerID ?
				InteractionAccess::ALLOW : InteractionAccess::DENY;
	return InteractionAccess::UNHANDLED;
}

InteractionAccess WorldService::supportAccess(TangibleObject* target,
		TangibleObject* actor) const {
	if (target == nullptr || actor == nullptr) return InteractionAccess::UNHANDLED;
	CreatureObject* targetCreature = target->asCreatureObject();
	CreatureObject* actorCreature = actor->asCreatureObject();
	bool targetRaid = false, actorRaid = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto targetFound = actors.find(target->getObjectID());
		auto actorFound = actors.find(actor->getObjectID());
		targetRaid = targetFound != actors.end() && targetFound->second.registered;
		actorRaid = actorFound != actors.end() && actorFound->second.registered;
	}
	if (targetRaid || actorRaid || isDedicatedRaidTemplate(targetCreature) ||
			isDedicatedRaidTemplate(actorCreature))
		return InteractionAccess::DENY;
	return InteractionAccess::UNHANDLED;
}
bool WorldService::registerMissionParent(BuildingObject* building,
		const std::vector<uint64_t>& allowedCells,
		float exitX, float exitZ, float exitY) {
	if (building == nullptr || building->getZoneUnsafe() == nullptr ||
			!building->isMissionScenarioStructure() || building->getOwnerObjectID() != 0)
		return false;
	return KnightRaidParents::Registry::instance().registerParent(
			building->getObjectID(), building->getObjectID(),
			building->getZoneUnsafe()->getZoneName().toCharArray(), allowedCells,
			exitX, exitZ, exitY);
}

bool WorldService::prepareMissionParentCleanup(BuildingObject* building) {
	if (building == nullptr) return true;
	const uint64_t id = building->getObjectID();
	std::vector<KnightRaidParents::RaidIdentity> attached;
	if (!KnightRaidParents::Registry::instance().beginClosing(id, id, attached))
		return true;
	for (const auto& raid : attached) {
		ManagedReference<CreatureObject*> owner;
		{
			std::lock_guard<std::mutex> guard(mutex);
			auto found = owners.find(raid.ownerID);
			if (found != owners.end() && found->second.generation == raid.generation)
				owner = found->second.owner.get();
		}
		if (owner != nullptr) {
			Snapshot snapshot;
			Manager::instance().requestCleanup(owner, raid.generation,
					Termination::SERVER_CANCEL, snapshot);
		}
		coordinator.cleanup(raid.ownerID, raid.generation);
	}
	return KnightRaidParents::Registry::instance().removable(id, id);
}

void WorldService::completeMissionParentCleanup(uint64_t buildingID,
		uint64_t generation) {
	KnightRaidParents::Registry::instance().eraseClosed(buildingID, generation);
}

bool WorldService::acquireOutdoorSite(uint64_t ownerID, uint64_t generation,
		const KnightRaidParents::SpawnContext& context) {
	return context.validOutdoor() && EncounterSiteLease::Registry::instance().acquire(
			EncounterSiteLease::Key::personalRaid(ownerID, generation),
			context.zone, context.x, context.y, RAID_EXTENT);
}

bool WorldService::releaseOutdoorSite(uint64_t ownerID,
		uint64_t generation) noexcept {
	return EncounterSiteLease::Registry::instance().release(
			EncounterSiteLease::Key::personalRaid(ownerID, generation));
}

bool WorldService::attachMission(uint64_t parentID, uint64_t parentGeneration,
		uint64_t ownerID, uint64_t generation) {
	return KnightRaidParents::Registry::instance().attach(parentID,
			parentGeneration, ownerID, generation);
}

bool WorldService::detachMission(uint64_t parentID, uint64_t parentGeneration,
		uint64_t ownerID, uint64_t generation) noexcept {
	return KnightRaidParents::Registry::instance().detach(parentID,
			parentGeneration, ownerID, generation);
}

uint64_t WorldService::createDormantActor(const std::string& templateName,
		uint64_t ownerID, uint64_t generation,
		const KnightRaidParents::SpawnContext& context) {
	ManagedReference<CreatureObject*> owner;
	size_t ordinal = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found == owners.end() || found->second.generation != generation ||
				!sameContext(found->second.spawn, context))
			return 0;
		owner = found->second.owner.get();
		for (const auto& entry : actors)
			if (entry.second.ownerID == ownerID && entry.second.generation == generation)
				++ordinal;
	}
	Zone* zone = owner == nullptr ? nullptr : owner->getZoneUnsafe();
	CreatureManager* manager = zone == nullptr ? nullptr : zone->getCreatureManager();
	const uint32_t crc = String(templateName.c_str()).hashCode();
	CreatureTemplate* creatureTemplate = CreatureTemplateManager::instance()->getTemplate(crc);
	if (manager == nullptr || creatureTemplate == nullptr) return 0;
	const String serverTemplate = manager->getTemplateToSpawn(crc);
	if (serverTemplate.isEmpty()) return 0;
	ManagedReference<CreatureObject*> created = manager->createCreature(
			serverTemplate.hashCode(), false, crc);
	if (created == nullptr) return 0;
	ManagedReference<AiAgent*> actor = created == nullptr ? nullptr : created->asAiAgent();
	const uint64_t id = created->getObjectID();
	{
		std::lock_guard<std::mutex> guard(mutex);
		ActorRecord& record = actors[id];
		record.ownerID = ownerID; record.generation = generation;
		record.disposal.actorID = id; record.disposal.ownerID = ownerID;
		record.disposal.generation = generation;
		record.templateCRC = crc; record.context = context;
		record.object = created; record.actor = actor;
	}
	// Return the tracked ID even when initialization fails. Registration rejects
	// the invalid record, so Coordinator owns and retries physical disposal.
	if (actor == nullptr) return id;
	bool templateValid = false;
	try {
		Locker actorLocker(actor);
		actor->loadTemplateData(creatureTemplate);
		actor->setRespawnTimer(0);
		actor->setDespawnOnNoPlayerInRange(false);
		templateValid = actor->getCreatureTemplate() != nullptr &&
				actor->getCreatureTemplate()->getTemplateName() == templateName.c_str();
	} catch (...) {
		return id;
	}
	if (!templateValid) return id;
	KnightRaidParents::SpawnContext actorContext = context;
	if (context.validOutdoor()) {
		const float angle = 6.283185307179586f * static_cast<float>(ordinal % 8) / 8.f;
		const float x = context.x + std::cos(angle) * 3.f;
		const float y = context.y + std::sin(angle) * 3.f;
		const float z = zone->getHeight(x, y);
		PlanetManager* planet = zone->getPlanetManager();
		if (planet != nullptr && std::isfinite(z) && !clientCityAt(owner, x, y) &&
				zone->isWithinBoundaries(Vector3(x, y, z)) &&
				planet->isSpawningPermittedAt(x, y, 2.f) &&
				!CollisionManager::checkSphereCollision(Vector3(x, y, z), 2.f, zone)) {
			actorContext.x = x; actorContext.z = z; actorContext.y = y;
		}
	}
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(id);
	if (found == actors.end() || found->second.ownerID != ownerID ||
			found->second.generation != generation || found->second.object != created)
		return id;
	found->second.context = actorContext;
	found->second.initializationValid = true;
	return id;
}

bool WorldService::registerActor(uint64_t actorID, uint64_t ownerID,
		uint64_t generation, uint32_t templateCRC) {
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	auto owner = owners.find(ownerID);
	if (found == actors.end() || owner == owners.end() ||
			owner->second.generation != generation || found->second.registered ||
			!found->second.initializationValid || found->second.actor == nullptr ||
			found->second.ownerID != ownerID || found->second.generation != generation ||
			found->second.templateCRC != templateCRC)
		return false;
	found->second.ownerID = ownerID; found->second.generation = generation;
	found->second.registered = true;
	return true;
}

bool WorldService::exposeActor(uint64_t actorID) {
	ActorRecord record;
	ManagedReference<CreatureObject*> owner;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = actors.find(actorID);
		if (found == actors.end() || !found->second.registered || found->second.exposed)
			return false;
		record = found->second;
		auto ownerFound = owners.find(record.ownerID);
		if (ownerFound != owners.end() && ownerFound->second.generation == record.generation)
			owner = ownerFound->second.owner.get();
	}
	Zone* zone = owner == nullptr ? nullptr : owner->getZoneUnsafe();
	CreatureManager* manager = zone == nullptr ? nullptr : zone->getCreatureManager();
	if (manager == nullptr || record.actor == nullptr ||
			zone->getZoneName() != record.context.zone.c_str()) return false;
	if (!activeLocationValid(owner, record.context))
		return false;
	if (record.context.validOutdoor()) {
		PlanetManager* planet = zone->getPlanetManager();
		if (planet == nullptr || clientCityAt(owner, record.context.x, record.context.y) ||
				!zone->isWithinBoundaries(Vector3(record.context.x, record.context.y,
					record.context.z)) ||
				!planet->isSpawningPermittedAt(record.context.x, record.context.y, 2.f) ||
				CollisionManager::checkSphereCollision(Vector3(record.context.x,
					record.context.y, record.context.z), 2.f, zone))
			return false;
	} else if (record.context.validParent()) {
		KnightRaidParents::SpawnContext originalCell;
		if (!KnightRaidParents::Registry::instance().context(record.context.buildingID,
				record.context.generation, record.context.cellID, record.context.x,
				record.context.z, record.context.y, originalCell))
			return false;
	}
	manager->placeCreature(record.actor, record.context.x, record.context.z,
			record.context.y, record.context.cellID, 0);
	if (record.actor->getZoneUnsafe() != zone ||
			record.actor->getParentID() != record.context.cellID) return false;
	{
		Locker actorLocker(record.actor);
		record.actor->activateLoad("");
		record.actor->setDefender(owner);
	}
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	if (found == actors.end() || found->second.ownerID != record.ownerID ||
			found->second.generation != record.generation) return false;
	found->second.exposed = true;
	return true;
}

bool WorldService::destroyActor(uint64_t actorID) noexcept {
	ManagedReference<CreatureObject*> object;
	ManagedReference<AiAgent*> actor;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = actors.find(actorID);
		if (found == actors.end()) return true;
		object = found->second.object;
		actor = found->second.actor;
		ownerID = found->second.ownerID;
		generation = found->second.generation;
	}
	if (object == nullptr) return false;
	try {
		Locker objectLocker(object);
		if (actor != nullptr) actor->setRespawnTimer(0);
		object->destroyObjectFromWorld(true);
		object->destroyObjectFromDatabase(true);
	} catch (...) { return false; }
	if (object->getZoneUnsafe() != nullptr || object->getParentID() != 0)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	return found != actors.end() && found->second.object == object &&
			found->second.disposal.acknowledge(actorID, ownerID, generation, true);
}

bool WorldService::actorRemoved(uint64_t actorID) const noexcept {
	ManagedReference<CreatureObject*> object;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = actors.find(actorID);
		if (found == actors.end()) return true;
		if (found->second.object == nullptr) return false;
		if (!found->second.disposal.matches(actorID, found->second.ownerID,
				found->second.generation)) return false;
		object = found->second.object;
		ownerID = found->second.ownerID;
		generation = found->second.generation;
	}
	if (object->getZoneUnsafe() != nullptr || object->getParentID() != 0) return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	if (found == actors.end()) return true;
	if (!found->second.disposal.matches(actorID, ownerID, generation) ||
			found->second.ownerID != ownerID ||
			found->second.generation != generation || found->second.object != object)
		return false;
	actors.erase(found);
	return true;
}

void WorldService::scheduleCleanupRetry(uint64_t ownerID,
		uint64_t generation) noexcept {
	uint64_t delay = 1000;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found == owners.end() || found->second.generation != generation ||
				!found->second.cleanupRetry.arm(generation, delay))
			return;
	}
	try {
		Core::getTaskManager()->scheduleTask([ownerID, generation] {
			WorldService& service = WorldService::instance();
			{
				std::lock_guard<std::mutex> guard(service.mutex);
				auto found = service.owners.find(ownerID);
				if (found == service.owners.end() || found->second.generation != generation ||
						!found->second.cleanupRetry.consume(generation))
					return;
			}
			const CoordinatorCode code = service.coordinator.cleanup(ownerID, generation);
			if ((code != CoordinatorCode::UPDATED && code != CoordinatorCode::DUPLICATE) ||
					service.coordinator.contains(ownerID, generation)) return;
			ManagedReference<CreatureObject*> owner;
			{
				std::lock_guard<std::mutex> guard(service.mutex);
				auto found = service.owners.find(ownerID);
				if (found != service.owners.end() && found->second.generation == generation)
					owner = found->second.owner.get();
			}
			if (owner != nullptr) service.finishCleanup(owner, generation);
		}, "KnightRaidCleanupRetry", delay);
	} catch (...) {
		std::lock_guard<std::mutex> guard(mutex);
		auto found = owners.find(ownerID);
		if (found != owners.end() && found->second.generation == generation)
			found->second.cleanupRetry.consume(generation);
	}
}

} // namespace KnightRaids
