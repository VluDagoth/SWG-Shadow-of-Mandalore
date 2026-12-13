/*
 * MissionTargetMap.h
 *
 *  Created on: Aug 22, 2010
 *      Author: dannuic
 */

#ifndef MISSIONTARGETMAP_H_
#define MISSIONTARGETMAP_H_

#include "server/zone/Zone.h"
#include "server/zone/objects/scene/SceneObject.h"

class MissionTargetMap : public Object {
	SynchronizedSortedVector<Reference<SceneObject*> > missions;

public:
	MissionTargetMap() {
		missions.setNoDuplicateInsertPlan();
	}

	/*int put(SceneObject* mission) {
		return missions.put(mission);
	}*/

	bool add(SceneObject* mission) {
		return missions.put(mission);
	}

	bool remove(SceneObject* mission) {
		return missions.drop(mission);
	}

	int size() {
		return missions.size();
	}

	SceneObject* getRandomTarget(SceneObject* origin, int diff) {
		SceneObject* result = nullptr;
		Zone* zone = origin->getZone();

		float distance = 16000.f;
		Coordinate coord(origin->getPositionX(), origin->getPositionZ(), origin->getPositionY());
		coord.randomizePosition(1000 * pow((float)4, diff - 1));

		if (coord.getPositionX() > zone->getMaxX())
			coord.setPositionX(zone->getMaxX());
		if (coord.getPositionX() < zone->getMinX())
			coord.setPositionX(zone->getMinX());
		if (coord.getPositionY() > zone->getMaxY())
			coord.setPositionY(zone->getMaxY());
		if (coord.getPositionY() < zone->getMinY())
			coord.setPositionY(zone->getMinY());

		//rlock();

		try {
			for (int i = 0; i < missions.size(); ++i) {
				SceneObject* vectorObject = missions.get(i);
				if (vectorObject == nullptr)
					continue;

				float objDistance = vectorObject->getDistanceTo(&coord);

				if (objDistance < distance) {
					result = vectorObject;
					distance = objDistance;
				}
			}
		} catch (...) {
			throw;
		}

		//runlock();

		return result;
	}

	SceneObject* getRandomTargetInRange(SceneObject* origin, float maximumDistance) {
		if (origin == nullptr || origin->getZone() == nullptr || maximumDistance <= 0.f)
			return nullptr;

		SceneObject* result = nullptr;
		int eligibleTargets = 0;

		for (int i = 0; i < missions.size(); ++i) {
			SceneObject* candidate = missions.get(i);
			if (candidate == nullptr || candidate->getZone() != origin->getZone())
				continue;

			float deltaX = candidate->getWorldPositionX() - origin->getWorldPositionX();
			float deltaY = candidate->getWorldPositionY() - origin->getWorldPositionY();
			float distance = sqrt(deltaX * deltaX + deltaY * deltaY);

			if (distance > maximumDistance)
				continue;

			++eligibleTargets;
			if (System::random(eligibleTargets - 1) == 0)
				result = candidate;
		}

		return result;
	}
};

#endif /* MISSIONTARGETMAP_H_ */
