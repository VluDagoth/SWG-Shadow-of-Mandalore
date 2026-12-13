#include "KnightRaidCoordinator.h"
#include <algorithm>


#include "engine/engine.h"

namespace KnightRaids {

bool buildRaidPlan(Kind kind, Alignment alignment, RaidPlan& plan,
		int authoritativeRank) {
	if ((kind != Kind::NORMAL && kind != Kind::SIGNATURE) ||
			(alignment != Alignment::LIGHT && alignment != Alignment::DARK))
		return false;
	RaidPlan candidate;
	candidate.kind = kind;
	candidate.ownerAlignment = alignment;
	const bool light = alignment == Alignment::LIGHT;
	const char* soldier = light ? "custom_knight_raid_imperial_trooper" :
			"custom_knight_raid_rebel_trooper";
	const char* elite = light ? "custom_knight_raid_imperial_purge_jedi" :
			"custom_knight_raid_rebel_jedi";
	const int tier = std::max(0, std::min(3, authoritativeRank / 3));
	const int soldiers = kind == Kind::NORMAL ? 3 + tier : 1 + tier;
	for (int i = 0; i < soldiers; ++i)
		candidate.actorTemplates.emplace_back(soldier);
	candidate.actorTemplates.emplace_back(elite);
	if (kind == Kind::SIGNATURE)
		candidate.actorTemplates.emplace_back(light ?
				"custom_knight_raid_signature_vader" :
				"custom_knight_raid_signature_luke");
	plan = std::move(candidate);
	return true;
}


CoordinatorCode Coordinator::publish(uint64_t ownerID, uint64_t generation,
		const LocationDecision& location, const RaidPlan& plan) {
	if (ownerID == 0 || generation == 0 || location.code != LocationCode::ALLOWED ||
			location.siteKind == SiteKind::NONE || plan.actorTemplates.empty() ||
			(location.siteKind == SiteKind::OUTDOOR && !location.spawn.validOutdoor()) ||
			(location.siteKind == SiteKind::MISSION_INTERIOR &&
				(!location.spawn.validParent() || location.spawn.buildingID != location.parentID ||
				 location.spawn.generation != location.parentGeneration)))
		return CoordinatorCode::INVALID;
	auto session = std::make_shared<Session>();
	session->ownerID = ownerID;
	session->generation = generation;
	session->siteKind = location.siteKind;
	session->parentID = location.parentID;
	session->parentGeneration = location.parentGeneration;
	session->actors.reserve(plan.actorTemplates.size());
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto existing = sessions.find(ownerID);
		if (existing != sessions.end())
			return existing->second->generation == generation ?
					CoordinatorCode::DUPLICATE : CoordinatorCode::STALE;
		sessions.emplace(ownerID, session);
	}
	auto publicationCurrent = [&]() {
		std::lock_guard<std::mutex> guard(mutex);
		auto current = sessions.find(ownerID);
		return current != sessions.end() && current->second == session &&
				!session->cancelRequested;
	};
	auto fail = [&]() {
		{
			std::lock_guard<std::mutex> guard(mutex);
			auto current = sessions.find(ownerID);
			if (current != sessions.end() && current->second == session) {
				session->cancelRequested = true;
				session->publishing = false;
			}
		}
		cleanup(ownerID, generation);
		return CoordinatorCode::WORLD_FAILURE;
	};
	try {
		session->siteHeld = session->siteKind == SiteKind::OUTDOOR ?
				world.acquireOutdoorSite(ownerID, generation, location.spawn) :
				world.attachMission(session->parentID, session->parentGeneration,
						ownerID, generation);
		if (!session->siteHeld || !publicationCurrent())
			return fail();
		for (const std::string& templateName : plan.actorTemplates) {
			const uint32_t templateCRC = String(templateName.c_str()).hashCode();
			const uint64_t actorID = world.createDormantActor(templateName,
					ownerID, generation, location.spawn);
			if (actorID == 0)
				return fail();
			bool cancelled = false;
			{
				std::lock_guard<std::mutex> guard(mutex);
				auto current = sessions.find(ownerID);
				if (current == sessions.end() || current->second != session)
					return CoordinatorCode::WORLD_FAILURE;
				session->actors.push_back({actorID, templateCRC, true});
				cancelled = session->cancelRequested;
			}
			if (cancelled)
				return fail();
			if (!world.registerActor(actorID, ownerID, generation, templateCRC)) {
				return fail();
			}
			cancelled = false;
			{
				std::lock_guard<std::mutex> guard(mutex);
				cancelled = session->cancelRequested;
				if (!cancelled)
					actorOwners.emplace(actorID, ownerID);
			}
			if (cancelled)
				return fail();
		}
		for (const Actor& actor : session->actors) {
			if (!publicationCurrent())
				return fail();
			if (!world.exposeActor(actor.id)) {
				return fail();
			}
		}
		bool cancelled = false;
		{
			std::lock_guard<std::mutex> guard(mutex);
			cancelled = session->cancelRequested;
			if (!cancelled)
				session->publishing = false;
		}
		if (cancelled)
			return fail();
		return CoordinatorCode::STARTED;
	} catch (...) {
		return fail();
	}
}

CoordinatorCode Coordinator::recordOwnerDamage(uint64_t actorID,
		uint64_t attackerOwnerID, int64_t actualDamage, bool administrative) {
	std::lock_guard<std::mutex> guard(mutex);
	auto owner = actorOwners.find(actorID);
	if (owner == actorOwners.end())
		return CoordinatorCode::STALE;
	auto session = sessions.find(owner->second);
	if (session == sessions.end())
		return CoordinatorCode::STALE;
	if (session->second->cancelRequested)
		return CoordinatorCode::STALE;
	if (administrative) {
		session->second->failed = true;
		return CoordinatorCode::UPDATED;
	}
	if (attackerOwnerID != session->second->ownerID || actualDamage <= 0)
		return CoordinatorCode::INVALID;
	session->second->ownerParticipated = true;
	return CoordinatorCode::UPDATED;
}

CoordinatorCode Coordinator::actorDied(uint64_t actorID,
		uint64_t attackerOwnerID, bool administrative) {
	std::lock_guard<std::mutex> guard(mutex);
	auto owner = actorOwners.find(actorID);
	if (owner == actorOwners.end())
		return CoordinatorCode::STALE;
	auto session = sessions.find(owner->second);
	if (session == sessions.end())
		return CoordinatorCode::STALE;
	Session& value = *session->second;
	if (value.cancelRequested)
		return CoordinatorCode::STALE;
	if (administrative || attackerOwnerID != value.ownerID) {
		value.failed = true;
		return CoordinatorCode::INVALID;
	}
	for (Actor& actor : value.actors) {
		if (actor.id != actorID)
			continue;
		if (!actor.alive)
			return CoordinatorCode::DUPLICATE;
		actor.alive = false;
		break;
	}
	for (const Actor& actor : value.actors)
		if (actor.alive)
			return CoordinatorCode::UPDATED;
	return value.ownerParticipated && !value.failed ? CoordinatorCode::VICTORY :
			CoordinatorCode::INVALID;
}

CoordinatorCode Coordinator::cleanup(uint64_t ownerID, uint64_t generation) {
	std::shared_ptr<Session> session;
	std::vector<uint64_t> actorIDs;
	SiteKind siteKind = SiteKind::NONE;
	uint64_t parentID = 0;
	uint64_t parentGeneration = 0;
	bool siteHeld = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto current = sessions.find(ownerID);
		if (current == sessions.end())
			return CoordinatorCode::DUPLICATE;
		if (current->second->generation != generation)
			return CoordinatorCode::STALE;
		session = current->second;
		session->cancelRequested = true;
		if (session->publishing || session->cleanupInProgress)
			return CoordinatorCode::UPDATED;
		session->cleanupInProgress = true;
		actorIDs.reserve(session->actors.size());
		for (const Actor& actor : session->actors)
			actorIDs.push_back(actor.id);
		siteKind = session->siteKind;
		parentID = session->parentID;
		parentGeneration = session->parentGeneration;
		siteHeld = session->siteHeld;
	}

	for (auto iter = actorIDs.rbegin(); iter != actorIDs.rend(); ++iter) {
		if (!world.actorRemoved(*iter))
			world.destroyActor(*iter);
	}
	bool complete = true;
	for (uint64_t actorID : actorIDs)
		complete = complete && world.actorRemoved(actorID);
	if (complete && siteHeld) {
		complete = siteKind == SiteKind::OUTDOOR ?
				world.releaseOutdoorSite(ownerID, generation) :
				siteKind == SiteKind::MISSION_INTERIOR &&
				world.detachMission(parentID, parentGeneration, ownerID, generation);
	}

	bool queueRetry = false;
	{
		std::lock_guard<std::mutex> guard(mutex);
		auto current = sessions.find(ownerID);
		if (current == sessions.end() || current->second != session)
			return CoordinatorCode::STALE;
		if (complete) {
			session->siteHeld = false;
			for (const Actor& actor : session->actors)
				actorOwners.erase(actor.id);
			sessions.erase(current);
		} else {
			session->cleanupInProgress = false;
			++session->cleanupAttempts;
			queueRetry = true;
		}
	}
	if (queueRetry)
		world.scheduleCleanupRetry(ownerID, generation);
	return complete ? CoordinatorCode::UPDATED : CoordinatorCode::WORLD_FAILURE;
}

bool Coordinator::contains(uint64_t ownerID, uint64_t generation) const {
	std::lock_guard<std::mutex> guard(mutex);
	auto session = sessions.find(ownerID);
	return session != sessions.end() && session->second->generation == generation;
}

} // namespace KnightRaids
