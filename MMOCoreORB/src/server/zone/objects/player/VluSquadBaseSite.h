#ifndef VLUSQUADBASESITE_H_
#define VLUSQUADBASESITE_H_

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/structure/StructureObject.h"
#include "server/zone/objects/region/CityRegion.h"
#include <cmath>

namespace VluSquadBaseSite {
inline bool overlaps(float dx, float dy, float radius) {
	return !std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(radius) || radius < 0 ||
		double(dx) * dx + double(dy) * dy <= double(radius + 20) * (radius + 20);
}
inline bool valid(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() || !player->hasSkill("outdoors_squadleader_novice") ||
		player->isDead() || player->isIncapacitated() || !player->isStanding() || player->isInCombat() ||
		player->isRidingMount() || player->isSwimming() || player->isInWater() || player->getParentID() != 0 ||
		player->getCityRegion().get() != nullptr || player->getCurrentCamp() != nullptr ||
		player->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
		player->getActiveSession(SessionFacadeType::CRAFTING) != nullptr ||
		player->getActiveSession(SessionFacadeType::SLICING) != nullptr) return false;
	auto ghost = player->getPlayerObject();
	auto zone = player->getZone();
	if (ghost == nullptr || !ghost->isOnline() || zone == nullptr || zone->getPlanetManager() == nullptr) return false;
	if (ghost->getZoneServer() == nullptr) return false;
	for (int i = 0; i < ghost->getTotalOwnedStructureCount(); ++i) {
		auto owned = ghost->getZoneServer()->getObject(ghost->getOwnedStructure(i));
		if (owned != nullptr && owned->isCampStructure()) return false;
	}
	// Use the Scout/Ranger camping policy, not NPC spawning restrictions or
	// bounding circles of regions elsewhere on the planet.
	if (!zone->getPlanetManager()->isCampingPermittedAt(player->getPositionX(), player->getPositionY(), 20)) return false;
	if (!std::isfinite(player->getPositionX()) || !std::isfinite(player->getPositionY()) ||
		std::abs(player->getPositionX()) > 16384 || std::abs(player->getPositionY()) > 16384) return false;
	SortedVector<ManagedReference<QuadTreeEntry*> > nearby;
	zone->getInRangeObjects(player->getPositionX(), player->getPositionY(), 512, &nearby, true, false);
	for (int i = 0; i < nearby.size(); ++i) {
		auto object = cast<SceneObject*>(nearby.get(i).get());
		if (object == nullptr || object == player) continue;
		const float distance = object->getDistanceTo(player);
		if (!object->isCampStructure() && object->isStructureObject() && distance <= 100) return false;
		auto definition = object->getObjectTemplate();
		if (definition == nullptr) continue;
		if (object->isCampStructure() && distance <= definition->getNoBuildRadius() + 20) return false;
		if (distance <= definition->getNoBuildRadius() + 20) {
			for (auto event : {ObserverEventType::OBJECTDESTRUCTION, ObserverEventType::CREATUREDESPAWNED}) {
				if (object->getObserverCount(event) == 0) continue;
				auto observers = object->getObservers(event);
				for (int j = 0; j < observers.size(); ++j)
					if (observers.get(j)->isObserverType(ObserverType::LAIR)) return false;
			}
		}
	}
	return true;
}
}
#endif
