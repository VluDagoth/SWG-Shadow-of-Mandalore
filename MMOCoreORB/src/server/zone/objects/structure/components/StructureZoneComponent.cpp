/*
 * StructureZoneComponent.cpp
 *
 *  Created on: Apr 15, 2012
 *      Author: TragD
 */

#include "StructureZoneComponent.h"
#include "PlanetaryHeadquartersLayout.h"

void StructureZoneComponent::notifyInsertToZone(SceneObject* sceneObject, Zone* zone) const {
	ZoneComponent::notifyInsertToZone(sceneObject, zone);

	if (sceneObject->isBuildingObject()) {
		ManagedReference<BuildingObject*> building = cast<BuildingObject*>(sceneObject);
		VluPlanetaryHeadquarters::migrateControl(building);

		if (building->hasTemplateChildCreatures())
			building->spawnChildCreaturesFromTemplate();
	}
}

void StructureZoneComponent::notifyRemoveFromZone(SceneObject* sceneObject) const {
	ZoneComponent::notifyRemoveFromZone(sceneObject);

	//moved to StructureManager::destroyStructure
}
