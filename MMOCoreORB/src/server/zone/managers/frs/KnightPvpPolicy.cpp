#include "KnightPvpPolicy.h"
#include "server/zone/managers/faction/VluStronghold.h"

#include "conf/ConfigManager.h"
#include "engine/core/Core.h"
#include "engine/orb/DistributedObjectBroker.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/player/variables/FrsData.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/structure/StructureObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/ZoneServer.h"
#include "templates/faction/Factions.h"

#include <algorithm>
#ifdef COMPILE_CORE3_TESTS
#include <atomic>
#endif
#include <vector>

namespace KnightPvpPolicy {

#ifdef COMPILE_CORE3_TESTS
namespace {
std::atomic<uint64_t> delayedDamageAttemptsForTests{0};
}

void resetDelayedDamageAttemptsForTests() {
	delayedDamageAttemptsForTests.store(0, std::memory_order_release);
}

uint64_t getDelayedDamageAttemptsForTests() {
	return delayedDamageAttemptsForTests.load(std::memory_order_acquire);
}
#endif
namespace {

struct ResolvedController {
	Participant participant;
	ManagedReference<CreatureObject*> player;
};

struct ControllerSnapshot {
	ResolvedController resolved;
	std::vector<ManagedReference<CreatureObject*>> chain;
};

bool hasExactSkill(CreatureObject* player, const String& skillName) {
	const SkillList* skills = player->getSkillList();
	if (skills == nullptr)
		return false;

	ReadLocker readLocker(skills->getLock());

	for (int i = 0; i < skills->size(); ++i) {
		Skill* skill = skills->get(i);
		if (skill != nullptr && skill->getSkillName() == skillName)
			return true;
	}

	return false;
}

ResolvedController unknownProxy() {
	return {{ControllerKind::UNKNOWN_PLAYER_PROXY, false, 0}, nullptr};
}

ResolvedController npc() {
	return {{ControllerKind::NPC, false, 0}, nullptr};
}

ControllerSnapshot captureControllerSnapshot(CreatureObject* actor) {
	if (actor == nullptr)
		return {unknownProxy(), {}};

	ControllerSnapshot snapshot;
	snapshot.chain.emplace_back(actor);

	if (actor->isPlayerCreature()) {
		if (actor->getPlayerObject() == nullptr)
			return {unknownProxy(), snapshot.chain};

		snapshot.resolved = {{ControllerKind::PLAYER, isProtectedKnight(actor),
				actor->getObjectID()}, actor};
		return snapshot;
	}

	if (!actor->isPet() && !actor->isVehicleObject())
		return {npc(), snapshot.chain};

	ManagedReference<CreatureObject*> current = actor;
	CreatureObject* seen[8] = {nullptr};

	for (int depth = 0; depth < 8; ++depth) {
		if (current == nullptr)
			return {unknownProxy(), snapshot.chain};

		for (int i = 0; i < depth; ++i) {
			if (seen[i] == current.get())
				return {unknownProxy(), snapshot.chain};
		}

		seen[depth] = current.get();

		if (current->isPlayerCreature()) {
			if (current->getPlayerObject() == nullptr)
				return {unknownProxy(), snapshot.chain};

			snapshot.resolved = {{ControllerKind::PLAYER_PROXY,
					isProtectedKnight(current), current->getObjectID()}, current};
			return snapshot;
		}

		if (!current->isPet() && !current->isVehicleObject())
			return {unknownProxy(), snapshot.chain};

		ManagedReference<CreatureObject*> linkedOwner = current->getLinkedCreature().get();
		if (linkedOwner == nullptr || linkedOwner.get() == current.get())
			return {unknownProxy(), snapshot.chain};

		current = linkedOwner;
		snapshot.chain.emplace_back(current);
	}

	return {unknownProxy(), snapshot.chain};
}

ResolvedController resolveController(CreatureObject* actor) {
	return captureControllerSnapshot(actor).resolved;
}

bool sameControllerSnapshot(const ControllerSnapshot& first,
		const ControllerSnapshot& second) {
	if (first.resolved.participant.controllerKind !=
			second.resolved.participant.controllerKind ||
			first.resolved.participant.controllerID !=
			second.resolved.participant.controllerID ||
			first.resolved.player.get() != second.resolved.player.get() ||
			first.chain.size() != second.chain.size())
		return false;
	for (size_t i = 0; i < first.chain.size(); ++i)
		if (first.chain[i].get() != second.chain[i].get())
			return false;
	return true;
}

ResolvedController resolveStructuralController(TangibleObject* defense) {
	if (defense == nullptr)
		return unknownProxy();

	ManagedReference<StructureObject*> current =
			dynamic_cast<StructureObject*>(defense);
	if (current == nullptr)
		return npc();

	uint64_t seenOwnerIDs[8] = {0};
	for (int depth = 0; depth < 8; ++depth) {
		const uint64_t ownerID = current->getOwnerObjectID();
		if (ownerID == 0)
			return npc();

		for (int i = 0; i < depth; ++i) {
			if (seenOwnerIDs[i] == ownerID)
				return unknownProxy();
		}
		seenOwnerIDs[depth] = ownerID;

		DistributedObjectBroker* broker =
				dynamic_cast<DistributedObjectBroker*>(Core::getObjectBroker());
		if (broker == nullptr || broker->getObjectManager() == nullptr)
			return unknownProxy();
		Reference<DistributedObject*> distributedOwner = broker->lookUp(ownerID);
		ManagedReference<SceneObject*> owner =
				dynamic_cast<SceneObject*>(distributedOwner.get());
		if (owner == nullptr)
			return unknownProxy();

		if (owner->isCreatureObject()) {
			ManagedReference<CreatureObject*> creature = owner->asCreatureObject();
			if (creature == nullptr || !creature->isPlayerCreature())
				return npc();
			if (creature->getPlayerObject() == nullptr)
				return unknownProxy();
			return {{ControllerKind::PLAYER_PROXY, isProtectedKnight(creature),
					creature->getObjectID()}, creature};
		}

		current = dynamic_cast<StructureObject*>(owner.get());
		if (current == nullptr)
			return unknownProxy();
	}

	return unknownProxy();
}

bool mutuallyAcceptedOwnerDuel(const ResolvedController& target, const ResolvedController& attacker) {
	if (target.player == nullptr || attacker.player == nullptr ||
			target.player.get() == attacker.player.get())
		return false;

	PlayerObject* targetGhost = target.player->getPlayerObject();
	PlayerObject* attackerGhost = attacker.player->getPlayerObject();

	if (targetGhost == nullptr || attackerGhost == nullptr)
		return false;

	return targetGhost->requestedDuelTo(attacker.player.get()) &&
			attackerGhost->requestedDuelTo(target.player.get());
}

bool friendlyControllers(const ResolvedController& target, const ResolvedController& attacker) {
	if (target.player == nullptr || attacker.player == nullptr)
		return false; // Ordinary NPC combat has no player friendship to exclude.
	PlayerObject* targetGhost = target.player->getPlayerObject();
	PlayerObject* attackerGhost = attacker.player->getPlayerObject();
	if (targetGhost == nullptr || attackerGhost == nullptr)
		return false;
	return target.player == attacker.player || blocksFriendlyPlayers(
			targetGhost->getAccountID(), attackerGhost->getAccountID(),
			target.player->getGroupID(), attacker.player->getGroupID());
}

bool blocksTangibleParticipants(Mode mode, const ResolvedController& creature,
		const ResolvedController& defense) {
	if (friendlyControllers(creature, defense))
		return true;
	if (mode == Mode::FORCED_OVERT_PVP ||
			creature.participant.controllerKind == ControllerKind::NPC ||
			defense.participant.controllerKind == ControllerKind::NPC)
		return false;

	if (creature.participant.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY ||
			defense.participant.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY)
		return creature.participant.protectedKnight ||
				defense.participant.protectedKnight;

	if (!creature.participant.protectedKnight &&
			!defense.participant.protectedKnight)
		return false;

	return !mutuallyAcceptedOwnerDuel(creature, defense);
}

bool isPlayerParticipant(const ResolvedController& participant) {
	return participant.participant.controllerKind == ControllerKind::PLAYER ||
			participant.participant.controllerKind == ControllerKind::PLAYER_PROXY;
}

} // namespace

Mode configuredMode() {
	// Standing Vlu policy: a copied configuration must never silently protect
	// Jedi from players or bounty hunters. Voluntary-PvE mode is not available.
	return Mode::FORCED_OVERT_PVP;
}

bool isProtectedKnight(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;

	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;

	FrsData* frsData = ghost->getFrsData();
	const int councilType = frsData == nullptr ? 0 : frsData->getCouncilType();
	const int frsRank = frsData == nullptr ? -1 : frsData->getRank();
	const bool matchingNovice =
			(councilType == 1 && hasExactSkill(player, "force_rank_light_novice")) ||
			(councilType == 2 && hasExactSkill(player, "force_rank_dark_novice"));

	return hasRecognizedKnightState(
			hasExactSkill(player, "force_title_jedi_rank_03"),
			hasExactSkill(player, "force_title_jedi_rank_04"),
			hasExactSkill(player, "force_title_jedi_master"),
			councilType, frsRank, matchingNovice) ||
			EarnedFrsState::hasLegacyRecognizedIdentity(player);
}

bool blocksAttack(CreatureObject* target, CreatureObject* attacker) {
	const auto stronghold=VluStronghold::interaction(target,attacker);
	if(stronghold!=VluStronghold::Access::PASS)return stronghold==VluStronghold::Access::DENY;
	const Mode mode = configuredMode();
	const ResolvedController resolvedTarget = resolveController(target);
	const ResolvedController resolvedAttacker = resolveController(attacker);
	const bool acceptedDuel = mutuallyAcceptedOwnerDuel(resolvedTarget, resolvedAttacker);
	// Friendship is protection, not a veto on reciprocal, current duel consent.
	// Self/unknown controllers cannot supply consent; one-sided requests do not count.
	if (friendlyControllers(resolvedTarget, resolvedAttacker) && !acceptedDuel)
		return true;
	// Pets can themselves be group members; also honor that direct membership
	// even if their owner link is temporarily unavailable.
	if (target != nullptr && attacker != nullptr && attacker->isPet() &&
			target->isPlayerCreature() && target->getGroupID() != 0 &&
			target->getGroupID() == attacker->getGroupID() && !acceptedDuel)
		return true;

	return blocksAttack(mode, resolvedTarget.participant, resolvedAttacker.participant,
			acceptedDuel);
}

bool blocksAttack(CreatureObject* creature, TangibleObject* defense) {
	if(VluStronghold::interaction(creature,defense)==VluStronghold::Access::DENY)return true;
	const Mode mode = configuredMode();
	return blocksTangibleParticipants(mode, resolveController(creature),
			resolveStructuralController(defense));
}

bool blocksManualTangibleAttack(CreatureObject* target, TangibleObject* defense,
		CreatureObject* liveController) {
	if(VluStronghold::interaction(target,defense)==VluStronghold::Access::DENY)return true;
	const Mode mode = configuredMode();
	const ResolvedController resolvedTarget = resolveController(target);
	if (liveController == nullptr)
		return blocksTangibleParticipants(mode, resolvedTarget,
				resolveStructuralController(defense));

	const ResolvedController resolvedOwner = resolveStructuralController(defense);
	const ResolvedController resolvedController = resolveController(liveController);
	if (friendlyControllers(resolvedTarget, resolvedOwner) ||
			friendlyControllers(resolvedTarget, resolvedController))
		return true;
	if (mode == Mode::FORCED_OVERT_PVP)
		return false;

	// Manual fire is a three-participant action. If its target is an NPC, keep
	// ordinary PvE behavior. If no known protected Knight participates, retain
	// general non-Knight PvP behavior even when ownership data is malformed.
	if (resolvedTarget.participant.controllerKind == ControllerKind::NPC)
		return false;

	const bool protectedKnight = resolvedTarget.participant.protectedKnight ||
			resolvedOwner.participant.protectedKnight ||
			resolvedController.participant.protectedKnight;
	if (!protectedKnight)
		return false;

	if (resolvedTarget.participant.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY ||
			resolvedOwner.participant.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY ||
			resolvedController.participant.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY)
		return true;

	// Once a Knight is involved, consent cannot be borrowed: the target must
	// have a mutual duel with every player who supplies authority for the shot.
	if (isPlayerParticipant(resolvedOwner) &&
			!mutuallyAcceptedOwnerDuel(resolvedTarget, resolvedOwner))
		return true;
	if (isPlayerParticipant(resolvedController) &&
			!mutuallyAcceptedOwnerDuel(resolvedTarget, resolvedController))
		return true;

	return false;
}

DelayedDamageSource captureDelayedDamageSource(CreatureObject* source) {
	if (source == nullptr)
		return {DelayedSourceKind::ENVIRONMENT, 0, false};

	const ResolvedController resolved = resolveController(source);
	switch (resolved.participant.controllerKind) {
	case ControllerKind::NPC:
		return {DelayedSourceKind::NPC, 0, false};
	case ControllerKind::PLAYER:
	case ControllerKind::PLAYER_PROXY:
		return {DelayedSourceKind::PLAYER_CONTROLLED,
				resolved.participant.controllerID,
				resolved.participant.protectedKnight};
	case ControllerKind::UNKNOWN_PLAYER_PROXY:
	default:
		return {DelayedSourceKind::UNKNOWN_PLAYER_PROXY, 0, false};
	}
}

bool blocksDelayedDamage(CreatureObject* target, DelayedSourceKind sourceKind,
		std::uint64_t controllerID, bool sourceWasProtectedKnight) {
	const Mode mode = configuredMode();
	const ResolvedController resolvedTarget = resolveController(target);
	if (resolvedTarget.participant.controllerKind == ControllerKind::NPC)
		return false;

	if (sourceKind == DelayedSourceKind::ENVIRONMENT ||
			sourceKind == DelayedSourceKind::NPC)
		return false;
	// Current forced mode still excludes friendly player controllers on every
	// tick. Do not mistake the victim fallback used for attribution for a source.
	if (mode == Mode::FORCED_OVERT_PVP) {
		if (sourceKind != DelayedSourceKind::PLAYER_CONTROLLED || controllerID == 0)
			return false;
		DistributedObjectBroker* broker =
				dynamic_cast<DistributedObjectBroker*>(Core::getObjectBroker());
		if (broker == nullptr || broker->getObjectManager() == nullptr)
			return false;
		Reference<DistributedObject*> source = broker->lookUp(controllerID);
		ManagedReference<CreatureObject*> player = dynamic_cast<CreatureObject*>(source.get());
		if (player == nullptr)
			return false;
		const ResolvedController resolvedSource = resolveController(player);
		const auto stronghold=VluStronghold::interaction(target,player);
		if(stronghold!=VluStronghold::Access::PASS)return stronghold==VluStronghold::Access::DENY;
		// Re-read consent each tick: ending/declining the duel restores protection
		// immediately, including DOTs applied by the duelist's controlled pet.
		return friendlyControllers(resolvedTarget, resolvedSource) &&
				!mutuallyAcceptedOwnerDuel(resolvedTarget, resolvedSource);
	}

	if (sourceKind == DelayedSourceKind::LEGACY_UNKNOWN) {
		// A legacy nonzero source which disappeared cannot be distinguished from
		// player PvP. Refuse it only against player-controlled victims; NPC PvE
		// was returned above. New records never use this classification.
		return isPlayerControlled(resolvedTarget.participant);
	}

	if (sourceKind == DelayedSourceKind::UNKNOWN_PLAYER_PROXY)
		return resolvedTarget.participant.protectedKnight ||
				resolvedTarget.participant.controllerKind ==
						ControllerKind::UNKNOWN_PLAYER_PROXY;

	if (sourceKind != DelayedSourceKind::PLAYER_CONTROLLED || controllerID == 0)
		return isPlayerControlled(resolvedTarget.participant);

	if (resolvedTarget.participant.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY)
		return true;
	if (resolvedTarget.participant.controllerID == controllerID)
		return false;

	ManagedReference<CreatureObject*> sourcePlayer;
	DistributedObjectBroker* broker =
			dynamic_cast<DistributedObjectBroker*>(Core::getObjectBroker());
	if (broker != nullptr && broker->getObjectManager() != nullptr) {
		Reference<DistributedObject*> distributedSource = broker->lookUp(controllerID);
		sourcePlayer = dynamic_cast<CreatureObject*>(distributedSource.get());
	}

	if (sourcePlayer == nullptr || !sourcePlayer->isPlayerCreature() ||
			sourcePlayer->getPlayerObject() == nullptr ||
			sourcePlayer->getObjectID() != controllerID ||
			sourcePlayer->getZoneUnsafe() == nullptr ||
			sourcePlayer->getZoneUnsafe() != target->getZoneUnsafe())
		return sourceWasProtectedKnight || resolvedTarget.participant.protectedKnight;

	ResolvedController resolvedSource = resolveController(sourcePlayer);
	const auto stronghold=VluStronghold::interaction(target,sourcePlayer);
	if(stronghold!=VluStronghold::Access::PASS)return stronghold==VluStronghold::Access::DENY;
	resolvedSource.participant.protectedKnight =
			resolvedSource.participant.protectedKnight || sourceWasProtectedKnight;
	return blocksAttack(mode, resolvedTarget.participant, resolvedSource.participant,
			mutuallyAcceptedOwnerDuel(resolvedTarget, resolvedSource));
}

DelayedDamageExecutionResult runAuthorizedDelayedDamage(CreatureObject* target,
		CreatureObject* attributionSource,
		DelayedSourceKind sourceKind, std::uint64_t controllerID,
		bool sourceWasProtectedKnight, const std::function<void()>& mutation) {
	if (target == nullptr || !mutation)
		return DelayedDamageExecutionResult::BLOCKED;
#ifdef COMPILE_CORE3_TESTS
	delayedDamageAttemptsForTests.fetch_add(1, std::memory_order_acq_rel);
#endif

	// Retain forced-mode lock discipline, but recheck friendship immediately
	// before mutation, so joining a group stops already-scheduled friendly DOTs.
	if (configuredMode() == Mode::FORCED_OVERT_PVP) {
		Locker targetLocker(target);
		Locker sourceLocker(attributionSource, target);
		if (blocksDelayedDamage(target, sourceKind, controllerID, sourceWasProtectedKnight))
			return DelayedDamageExecutionResult::BLOCKED;
		mutation();
		return DelayedDamageExecutionResult::APPLIED;
	}

	const ControllerSnapshot targetSnapshot = captureControllerSnapshot(target);
	const ControllerSnapshot attributionSnapshot =
			captureControllerSnapshot(attributionSource);
	const ResolvedController& targetController = targetSnapshot.resolved;
	ManagedReference<CreatureObject*> sourceController;
	if (sourceKind == DelayedSourceKind::PLAYER_CONTROLLED && controllerID != 0) {
		DistributedObjectBroker* broker =
				dynamic_cast<DistributedObjectBroker*>(Core::getObjectBroker());
		if (broker != nullptr && broker->getObjectManager() != nullptr) {
			Reference<DistributedObject*> distributedSource = broker->lookUp(controllerID);
			sourceController = dynamic_cast<CreatureObject*>(distributedSource.get());
		}
	}

	std::vector<ManagedReference<CreatureObject*>> participants;
	auto addParticipant = [&participants](CreatureObject* participant) {
		if (participant == nullptr)
			return;
		for (const auto& existing : participants)
			if (existing.get() == participant)
				return;
		participants.emplace_back(participant);
	};
	for (const auto& participant : targetSnapshot.chain)
		addParticipant(participant);
	for (const auto& participant : attributionSnapshot.chain)
		addParticipant(participant);
	addParticipant(targetController.player);
	addParticipant(sourceController);
	std::sort(participants.begin(), participants.end(),
			[](const ManagedReference<CreatureObject*>& first,
					const ManagedReference<CreatureObject*>& second) {
				if (first->getObjectID() != second->getObjectID())
					return first->getObjectID() < second->getObjectID();
				return first.get() < second.get();
			});

	std::vector<CreatureObject*> acquired;
	acquired.reserve(participants.size());
	struct LockRelease {
		std::vector<CreatureObject*>& objects;
		~LockRelease() {
			for (auto iter = objects.rbegin(); iter != objects.rend(); ++iter)
				(*iter)->unlock();
		}
	} release{acquired};
	for (const auto& participant : participants) {
		if (participant->isLockedByCurrentThread())
			continue;
		if (!participant->tryWLock()) {
			return DelayedDamageExecutionResult::CONTENDED;
		}
		acquired.push_back(participant);
	}

	const ControllerSnapshot lockedTarget = captureControllerSnapshot(target);
	const ControllerSnapshot lockedAttribution =
			captureControllerSnapshot(attributionSource);
	if (!sameControllerSnapshot(targetSnapshot, lockedTarget) ||
			!sameControllerSnapshot(attributionSnapshot, lockedAttribution))
		return DelayedDamageExecutionResult::CONTENDED;

	if (blocksDelayedDamage(target, sourceKind, controllerID,
			sourceWasProtectedKnight))
		return DelayedDamageExecutionResult::BLOCKED;

	mutation();
	return DelayedDamageExecutionResult::APPLIED;
}

void reconcileFactionAndOvert(CreatureObject* player, unsigned int councilFaction) {
	if (player == nullptr || !player->isPlayerCreature())
		return;

	if (councilFaction != Factions::FACTIONREBEL && councilFaction != Factions::FACTIONIMPERIAL)
		return;

	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return;

	if (player->getFaction() != councilFaction)
		player->setFaction(councilFaction);

	const Mode mode = configuredMode();
	const String marker = ghost->getScreenPlayData("KnightPvpPolicy", "factionOvertVersion");
	const FactionStatusAction action = factionStatusAction(mode, marker.toCharArray(),
			player->getFactionStatus() == FactionStatus::OVERT);

	if (action == FactionStatusAction::FORCE_OVERT && player->getFactionStatus() != FactionStatus::OVERT)
		player->setFactionStatus(FactionStatus::OVERT);
	else if (action == FactionStatusAction::CLEAR_LEGACY_FORCED_OVERT)
		player->setFactionStatus(FactionStatus::COVERT);

	const String nextMarker = migrationMarkerFor(mode);
	if (marker != nextMarker)
		ghost->setScreenPlayData("KnightPvpPolicy", "factionOvertVersion", nextMarker);
}

} // namespace KnightPvpPolicy
