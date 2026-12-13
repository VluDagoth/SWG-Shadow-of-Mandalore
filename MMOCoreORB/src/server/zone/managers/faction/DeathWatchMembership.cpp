#include "DeathWatchMembership.h"
#include "server/zone/packets/tangible/TangibleObjectDeltaMessage3.h"
#include "server/zone/packets/player/PlayerObjectDeltaMessage3.h"
#include "server/zone/CloseObjectsVector.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/buffs/RangerVisibility.h"
#include "server/zone/packets/player/VluAlliedDisplayMessage.h"
#include <atomic>

namespace DeathWatchMembership {
namespace {
bool isMemberOf(CreatureObject* creature, const String& faction) {
	if (creature == nullptr)
		return false;
	// A member's controlled companions follow the same PvE alliance. Never
	// interpret another player's Death Watch-looking pet as a faction NPC.
	ManagedReference<CreatureObject*> controller = creature;
	if (creature->isPet() || creature->isVehicleObject())
		controller = creature->getLinkedCreature().get();
	if (controller == nullptr || !controller->isPlayerCreature())
		return false;
	PlayerObject* ghost = controller->getPlayerObject();
	return ghost != nullptr && ghost->getScreenPlayData("VluFactionMembership", faction) == "1";
}

bool isBlackSunNpc(CreatureObject* creature) {
	if (creature == nullptr || creature->isPlayerCreature() || creature->isPet() || creature->isVehicleObject())
		return false;
	AiAgent* npc = creature->asAiAgent();
	return npc != nullptr && npc->getFactionString() == "black_sun";
}
}

bool isMember(CreatureObject* creature) {
	// This public predicate remains Death Watch-only for bunker access.
	return isMemberOf(creature, "death_watch");
}

bool isNpc(CreatureObject* creature) {
	if (creature == nullptr || creature->isPlayerCreature() || creature->isPet() || creature->isVehicleObject())
		return false;
	AiAgent* npc = creature->asAiAgent();
	if (npc == nullptr)
		return false;
	const String faction = npc->getFactionString();
	if (faction == "death_watch")
		return true;
	// The shared social group is also reused by Black Sun, wildlife and
	// unrelated dungeon droids. Only known neutral bunker staff qualify.
	if (!faction.isEmpty() || npc->getSocialGroup() != "death_watch")
		return false;
	const auto npcTemplate = npc->getCreatureTemplate();
	if (npcTemplate == nullptr)
		return false;
	const String name = npcTemplate->getTemplateName();
	return name == "vlu_death_watch_recruiter" || name == "rageon_vart" ||
		name == "technician" || name == "klin_nif" || name == "fenri_dalso" ||
		name == "mand_bunker_technician" || name == "mand_bunker_foreman" ||
		name == "mand_bunker_crazed_miner" || name == "mand_bunker_crazed_miner_converse";
}

// An independent declaration never occupies the Rebel/Imperial faction slot.
static uint8 declaredSide(CreatureObject* creature) {
	auto ghost = creature->getPlayerObject();
	if (ghost == nullptr)
		return 0;
	const String side = ghost->getScreenPlayData("VluFactionMembership", "declaredSide");
	if ((side == "death_watch" || side == "black_sun") &&
			ghost->getScreenPlayData("VluFactionMembership", side) == "1")
		return side == "death_watch" ? 1 : 2;
	return 0;
}

bool canReadInsignia(CreatureObject* target, CreatureObject* viewer) {
	return target && viewer && target->isPlayerCreature() && viewer->isPlayerCreature() &&
			target->getZoneUnsafe() && target->getZoneUnsafe() == viewer->getZoneUnsafe() &&
			target->getParentID() == viewer->getParentID() && target->isInRange(viewer, 12) &&
			!target->isInvisible() && !RangerVisibility::hiddenFrom(target, viewer) && declaredSide(target);
}

bool overtRivals(CreatureObject* first, CreatureObject* second) {
	if (first == nullptr || second == nullptr || first == second ||
			!first->isPlayerCreature() || !second->isPlayerCreature() ||
			(first->getGroupID() && first->getGroupID() == second->getGroupID()))
		return false;
	const auto side = declaredSide(first);
	return side != 0 && declaredSide(second) == (side == 1 ? 2 : 1);
}

bool areAllies(CreatureObject* first, CreatureObject* second) {
	return (isNpc(first) && isMember(second)) || (isNpc(second) && isMember(first)) ||
		(isBlackSunNpc(first) && isMemberOf(second, "black_sun")) ||
		(isBlackSunNpc(second) && isMemberOf(first, "black_sun"));
}

bool hasBunkerAccess(SceneObject* cell, CreatureObject* player) {
	return cell != nullptr && player != nullptr && player->isPlayerCreature() &&
		cell->isCellObject() && cell->getParentID() == 5996314 &&
		isBunkerGate(cell->getObjectID()) && isMember(player);
}

std::uint32_t emblemFaction(CreatureObject* npc, CreatureObject* viewer) {
	// Wire-only NPC display identity. Never change a player's GCW faction,
	// stored NPC faction, reputation, PvP flags, name, or selected title.
	if (viewer == nullptr || !viewer->isPlayerCreature())
		return 0;
	if (isNpc(npc) && isMember(viewer))
		return String("death_watch").hashCode();
	if (isBlackSunNpc(npc) && isMemberOf(viewer, "black_sun"))
		return String("black_sun").hashCode();
	return 0;
}

void refresh(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() || player->getZoneUnsafe() == nullptr)
		return;
	auto vec = static_cast<CloseObjectsVector*>(player->getCloseObjects());
	if (vec == nullptr)
		return;
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost != nullptr)
		ghost->updateInRangeBuildingPermissions();
	SortedVector<QuadTreeEntry*> nearby;
	vec->safeCopyReceiversTo(nearby, CloseObjectsVector::CREOTYPE);
	for (int i = 0; i < nearby.size(); ++i) {
		SceneObject* scene = static_cast<SceneObject*>(nearby.get(i));
		CreatureObject* npc = scene->asCreatureObject();
		if (isNpc(npc) || isBlackSunNpc(npc))
			npc->sendPvpStatusTo(player);
		else if (npc != nullptr && npc->isPlayerCreature()) {
			if (!npc->isInvisible() && !RangerVisibility::hiddenFrom(npc, player))
				npc->sendPvpStatusTo(player);
			if (!player->isInvisible() && !RangerVisibility::hiddenFrom(player, npc))
				player->sendPvpStatusTo(npc);
		}
	}
}

std::uint8_t sharedPlayerMemberships(CreatureObject* target, CreatureObject* viewer) {
	if (target == nullptr || viewer == nullptr || !target->isPlayerCreature() || !viewer->isPlayerCreature())
		return 0;
	// Opposing declarations take precedence over the private allied-color overlay.
	if (overtRivals(target, viewer)) return 0;
	std::uint8_t result = 0;
	if (isMember(target) && isMember(viewer)) result |= 1;
	if (isMemberOf(target, "black_sun") && isMemberOf(viewer, "black_sun")) result |= 2;
	return result;
}

void sendPlayerDisplay(CreatureObject* target, CreatureObject* viewer) {
	if (target == nullptr || viewer == nullptr || !target->isPlayerCreature() || !viewer->isPlayerCreature())
		return;
	if (target != viewer && (target->isInvisible() || RangerVisibility::hiddenFrom(target, viewer)))
		return;
	static std::atomic<std::uint32_t> sequence{0};
	std::uint32_t revision = ++sequence;
	if (revision == 0) revision = ++sequence;
	const String storedMode = target == viewer ? String() : target->getLuaStringData("jediDisguiseMode");
	const int mode = storedMode.isEmpty() || target->checkCooldownRecovery("jediDisguiseActive") ||
		!target->hasSkill("jedi_dark_side_journeyman_novice") ? 0 : Integer::valueOf(storedMode);
	if (storedMode=="3" && target->getPlayerObject()) {
		auto name = new TangibleObjectDeltaMessage3(target,0x4352454F);
		name->updateCustomName(mode==3 ? UnicodeString(target->getLuaStringData("jediDisguiseAlias")) : target->getCustomObjectName());
		name->close();
		viewer->sendMessage(name);
		auto title = new PlayerObjectDeltaMessage3(target->getPlayerObject());
		title->setCurrentTitle(mode==3 ? String() : target->getPlayerObject()->getTitle());
		title->close();
		viewer->sendMessage(title);
	}
	viewer->sendMessage(new VluAlliedDisplayMessage(viewer->getObjectID(), target->getObjectID(),
		revision, sharedPlayerMemberships(target, viewer), mode==1 || mode==2 ? mode : 0));
}

void refreshPlayerDisplays(CreatureObject* viewer) {
	if (viewer == nullptr || !viewer->isPlayerCreature() || viewer->getZoneUnsafe() == nullptr)
		return;
	if (!isMember(viewer) && !isMemberOf(viewer, "black_sun"))
		return; // Explicit leave refresh sends revocations; leases also expire.
	auto vec = static_cast<CloseObjectsVector*>(viewer->getCloseObjects());
	if (vec == nullptr) return;
	SortedVector<QuadTreeEntry*> nearby;
	vec->safeCopyReceiversTo(nearby, CloseObjectsVector::PLAYERTYPE);
	for (int i=0; i<nearby.size(); ++i) {
		SceneObject* scene = static_cast<SceneObject*>(nearby.get(i));
		sendPlayerDisplay(scene->asCreatureObject(), viewer);
	}
}
}
