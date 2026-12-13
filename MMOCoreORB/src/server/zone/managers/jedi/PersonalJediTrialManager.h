#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>

#include "engine/engine.h"
#include "server/zone/managers/jedi/PersonalJediTrialState.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"

namespace server { namespace zone { namespace objects { namespace creature { namespace commands {
	class QueueCommand;
}}}}}

namespace PersonalJediTrials {

enum class StartCode {
	STARTED,
	DISABLED,
	INVALID_PLAYER,
	INELIGIBLE,
	CORRUPT_STATE,
	ACTIVE_ATTEMPT,
	CLEANUP_PENDING,
	ALL_TRIALS_COMPLETE,
	ALIGNMENT_CONFLICT
};

enum class LifecycleCode {
	NO_RECORD,
	UNCHANGED,
	RECOVERY_PENDING,
	CORRUPT_STATE
};

enum class FinalTransitionCode {
	READY = 0,
	COMPLETE,
	PROJECTION_PENDING,
	DISABLED,
	INVALID_PLAYER,
	INELIGIBLE,
	STALE_CONFIRMATION,
	CORRUPT_STATE
};

// A tri-state result is required because exact registered actors sometimes
// need to bypass ordinary faction/social-group AI rules, while all unrelated
// combat must continue through the legacy path unchanged.
enum class EncounterAccess {
	NOT_REGISTERED,
	ALLOW,
	DENY
};

class ScopedRegisteredDamageOverTime;

struct RegisteredDamageOverTimeOrigin {
	bool captured = false;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	uint64_t actorID = 0;
};

struct ActorSpec {
	PersonalJediTrialState::Team team = PersonalJediTrialState::Team::HOSTILE;
	PersonalJediTrialState::Role role = PersonalJediTrialState::Role::NONE;
	uint32_t templateCRC = 0;
	uint64_t allowedEvents = 0;
	uint64_t cohortID = 0;
};

class Manager {
	friend class ScopedRegisteredDamageOverTime;
	struct RuntimeOwnerState {
		uint64_t generation = 0;
		PersonalJediTrialState::Trial trial = PersonalJediTrialState::Trial::NONE;
		PersonalJediTrialState::Phase phase = PersonalJediTrialState::Phase::NONE;
		bool phaseArmed = false;
		bool ownerParticipated = false;
		uint64_t siegeDeploymentHoldUntil = 0;
	};

	PersonalJediTrialState::ActorRegistry actorRegistry;
	std::mutex ownerMutex;
	std::unordered_map<uint64_t, ManagedWeakReference<CreatureObject*>> liveOwners;
	std::unordered_map<uint64_t, RuntimeOwnerState> runtimeOwners;

	Manager() = default;
	Manager(const Manager&) = delete;
	Manager& operator=(const Manager&) = delete;

	ManagedReference<CreatureObject*> findLiveOwner(uint64_t ownerID);
	void publishRuntimeState(const PersonalJediTrialState::Snapshot& snapshot);
	PersonalJediTrialState::ApplyCode poisonAttempt(CreatureObject* owner,
			SceneObject* actor, uint64_t actorID, uint64_t generation);
	EncounterAccess beginRegisteredDamageOverTime(TangibleObject* defender,
			TangibleObject* attacker, uint64_t& token,
			const RegisteredDamageOverTimeOrigin& origin);
	void endRegisteredDamageOverTime(uint64_t token);
	bool authorizesCurrentDamageOverTime(TangibleObject* defender,
			TangibleObject* attacker) const;

public:
	static Manager& instance();

	static const char* configKey();
	static const char* dataNamespace();
	static bool configuredEnabled();
	static bool isEnabledFor(CreatureObject* player);
	static bool eligibleAlignment(CreatureObject* player,
			PersonalJediTrialState::Alignment& alignment);
	static bool readSnapshot(CreatureObject* player,
			PersonalJediTrialState::Snapshot& snapshot);

	StartCode startAttempt(CreatureObject* player, uint64_t deadline,
			std::string& opaqueGeneration);
	bool beginCohort(CreatureObject* player, uint64_t cohortID, uint32_t expectedActors);
	bool sealCohort(CreatureObject* player, uint64_t cohortID);
	bool advanceSiegePositions(CreatureObject* player,
			PersonalJediTrialState::Phase previousPhase);
	bool advanceLostAlly(CreatureObject* player);
	bool registerActor(CreatureObject* player, SceneObject* actor, const ActorSpec& spec);
	bool armCurrentPhase(CreatureObject* player);
	RegisteredDamageOverTimeOrigin captureRegisteredDamageOverTimeOrigin(
			TangibleObject* defender, TangibleObject* attacker) const;

	PersonalJediTrialState::ApplyCode notifyRegisteredInteraction(CreatureObject* player,
			SceneObject* actor, PersonalJediTrialState::EventType eventType, uint8_t variant = 0);
	PersonalJediTrialState::ApplyCode notifyActorDestroyed(AiAgent* actor,
			TangibleObject* attacker, bool isCombatAction);
	void recordOwnerCombatDamage(AiAgent* actor, TangibleObject* attacker,
			int64_t actualDamage);
	bool observeActorDeathIntent(AiAgent* actor);
	PersonalJediTrialState::ApplyCode notifyActorHealthThreshold(AiAgent* actor);
	bool shouldSuppressTerminalPosturePublication(AiAgent* actor);
	bool usesTerminalDeathPresentation(AiAgent* actor);
	PersonalJediTrialState::ApplyCode notifyAdministrativeActorIntervention(
			SceneObject* actor);
	bool notifyAdminModeActivated(CreatureObject* player);
	bool notifyOwnerDefeated(CreatureObject* player,
			PersonalJediTrialState::FailureReason reason);
	bool notifyWorldFailure(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::FailureReason reason);
	bool completeWorldCleanup(CreatureObject* player, uint64_t generation);
	FinalTransitionCode prepareFinalTransition(CreatureObject* player,
			SceneObject* shrine, std::string& opaqueConfirmation);
	FinalTransitionCode confirmFinalTransition(CreatureObject* player,
			SceneObject* shrine, const std::string& opaqueConfirmation);
	FinalTransitionCode recoverFinalTransition(CreatureObject* player);

	EncounterAccess evaluateAttack(TangibleObject* defender, TangibleObject* attacker);
	EncounterAccess evaluateSupport(CreatureObject* target, CreatureObject* supporter);
	bool permitsSiegeForceSupport(CreatureObject* target, CreatureObject* supporter);
	bool suppressesSiegeFire(CreatureObject* attacker);
	void holdSiegeDeployment(uint64_t ownerID, uint64_t generation, uint64_t until);
	bool blocksBladeCommand(CreatureObject* player,
			const server::zone::objects::creature::commands::QueueCommand* command);
	static bool isOffensiveForceDamageCommand(
			const server::zone::objects::creature::commands::QueueCommand* command);
	static bool isEncounterActivePhase(PersonalJediTrialState::Trial trial,
			PersonalJediTrialState::Phase phase);

	LifecycleCode playerLoggedIn(CreatureObject* player);
	LifecycleCode playerLoggedOut(CreatureObject* player);

	PersonalJediTrialState::ActorRegistry& registry() { return actorRegistry; }
};

// DamageOverTime ticks execute asynchronously, but destruction is synchronous
// inside inflictDamage. This native-only scope keeps exact actor/attacker
// provenance across that call without trusting a Lua flag or a stale queued tick.
class ScopedRegisteredDamageOverTime {
	EncounterAccess access = EncounterAccess::NOT_REGISTERED;
	uint64_t token = 0;

public:
	ScopedRegisteredDamageOverTime(TangibleObject* defender, TangibleObject* attacker);
	ScopedRegisteredDamageOverTime(TangibleObject* defender, TangibleObject* attacker,
			const RegisteredDamageOverTimeOrigin& origin);
	~ScopedRegisteredDamageOverTime();
	bool mayApply() const { return access != EncounterAccess::DENY; }
};

} // namespace PersonalJediTrials
