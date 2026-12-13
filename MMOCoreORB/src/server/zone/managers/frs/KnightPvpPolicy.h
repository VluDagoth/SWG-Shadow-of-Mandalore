#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace server {
namespace zone {
namespace objects {
namespace creature {
class CreatureObject;
}
namespace tangible {
class TangibleObject;
}
}
}
}

namespace KnightPvpPolicy {

enum class Mode {
	FORCED_OVERT_PVP,
	VOLUNTARY_OVERT_PVE
};

enum class ControllerKind {
	NPC,
	PLAYER,
	PLAYER_PROXY,
	UNKNOWN_PLAYER_PROXY
};

// Persisted with DamageOverTime. Keep values stable and treat unknown values as
// LEGACY_UNKNOWN so future/corrupt records cannot acquire player authorization.
enum class DelayedSourceKind : std::uint8_t {
	LEGACY_UNKNOWN = 0,
	ENVIRONMENT = 1,
	NPC = 2,
	PLAYER_CONTROLLED = 3,
	UNKNOWN_PLAYER_PROXY = 4
};

struct DelayedDamageSource {
	DelayedSourceKind kind;
	std::uint64_t controllerID;
	bool protectedKnight;
};

enum class DelayedDamageExecutionResult : std::uint8_t {
	APPLIED,
	BLOCKED,
	CONTENDED
};

struct Participant {
	ControllerKind controllerKind;
	bool protectedKnight;
	std::uint64_t controllerID;
};

enum class FactionStatusAction {
	PRESERVE,
	FORCE_OVERT,
	CLEAR_LEGACY_FORCED_OVERT
};

inline const char* configKey() {
	return "Core3.Jedi.KnightPvpPolicy";
}

inline const char* forcedMigrationMarker() {
	return "FORCED_OVERT_PVP_V1";
}

inline const char* voluntaryMigrationMarker() {
	return "VOLUNTARY_OVERT_PVE_V1";
}

inline Mode parseMode(const std::string& value) {
	if (value == "VOLUNTARY_OVERT_PVE")
		return Mode::VOLUNTARY_OVERT_PVE;

	// Unknown, absent, and legacy configurations retain the portable behavior.
	return Mode::FORCED_OVERT_PVP;
}

inline bool isPlayerControlled(const Participant& participant) {
	return participant.controllerKind != ControllerKind::NPC;
}

// Zero means unknown/not grouped, never a shared identity. These exclusions
// outrank open Knight PvP, retaliation, faction hostility and duel consent.
inline bool blocksFriendlyPlayers(std::uint64_t targetAccount, std::uint64_t attackerAccount,
		std::uint64_t targetGroup, std::uint64_t attackerGroup) {
	return (targetAccount != 0 && targetAccount == attackerAccount) ||
			(targetGroup != 0 && targetGroup == attackerGroup);
}

inline bool blocksAttack(Mode mode, const Participant& target, const Participant& attacker,
		bool mutuallyAcceptedOwnerDuel) {
	if (mode == Mode::FORCED_OVERT_PVP)
		return false;

	if (!isPlayerControlled(target) || !isPlayerControlled(attacker))
		return false;

	// A broken or cyclic proxy owner link must never become an accidental PvP bypass.
	if (target.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY ||
			attacker.controllerKind == ControllerKind::UNKNOWN_PLAYER_PROXY)
		return true;

	if (!target.protectedKnight && !attacker.protectedKnight)
		return false;

	return !mutuallyAcceptedOwnerDuel;
}

inline bool hasRecognizedKnightState(bool hasRank03, bool hasRank04, bool hasFrsMaster,
		int councilType, int frsRank, bool hasMatchingCouncilNovice) {
	if (hasRank03)
		return true;

	if (!hasMatchingCouncilNovice || (councilType != 1 && councilType != 2))
		return false;

	return (frsRank >= 8 && hasFrsMaster) || (frsRank >= 4 && hasRank04);
}

inline FactionStatusAction factionStatusAction(Mode mode, const std::string& migrationMarker,
		bool currentlyOvert) {
	if (mode == Mode::FORCED_OVERT_PVP)
		return FactionStatusAction::FORCE_OVERT;

	if (migrationMarker != voluntaryMigrationMarker() && currentlyOvert)
		return FactionStatusAction::CLEAR_LEGACY_FORCED_OVERT;

	return FactionStatusAction::PRESERVE;
}

inline const char* migrationMarkerFor(Mode mode) {
	return mode == Mode::VOLUNTARY_OVERT_PVE ? voluntaryMigrationMarker() : forcedMigrationMarker();
}

Mode configuredMode();

bool isProtectedKnight(server::zone::objects::creature::CreatureObject* player);

bool blocksAttack(server::zone::objects::creature::CreatureObject* target,
		server::zone::objects::creature::CreatureObject* attacker);

// Covers only structural combat proxies (installations such as GCW turrets and
// minefields). Generic caller supplies the creature participant; the decision
// is symmetric for creature-to-defense and defense-to-creature authorization.
bool blocksAttack(server::zone::objects::creature::CreatureObject* creature,
		server::zone::objects::tangible::TangibleObject* defense);

// Manual turret fire has an additional live player participant. The caller
// must supply the controller only after revalidating its active SUI session.
bool blocksManualTangibleAttack(
		server::zone::objects::creature::CreatureObject* target,
		server::zone::objects::tangible::TangibleObject* defense,
		server::zone::objects::creature::CreatureObject* liveController);

// Captured when a DOT is created/refreshed, then revalidated immediately before
// each delayed mutation. A missing live controller cannot be replaced with the
// victim to manufacture consent.
DelayedDamageSource captureDelayedDamageSource(
		server::zone::objects::creature::CreatureObject* source);
bool blocksDelayedDamage(
		server::zone::objects::creature::CreatureObject* target,
		DelayedSourceKind sourceKind, std::uint64_t controllerID,
		bool sourceWasProtectedKnight);
DelayedDamageExecutionResult runAuthorizedDelayedDamage(
		server::zone::objects::creature::CreatureObject* target,
		server::zone::objects::creature::CreatureObject* attributionSource,
		DelayedSourceKind sourceKind, std::uint64_t controllerID,
		bool sourceWasProtectedKnight, const std::function<void()>& mutation);

// Shared by FRS login now and by the guarded Knight-completion transaction later.
// The caller supplies the already-validated Light/Rebel or Dark/Imperial faction.
void reconcileFactionAndOvert(server::zone::objects::creature::CreatureObject* player,
		unsigned int councilFaction);

} // namespace KnightPvpPolicy
