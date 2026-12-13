#pragma once

#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"

namespace VluPlanetaryHeadquarters {
// Reconcile only the existing control console. Never rebuild childObjects:
// doing that replaces surviving defenses and resurrects destroyed ones.
inline bool migrateControl(BuildingObject* building) {
	const uint32 crc = building->getServerObjectCRC();
	if (crc != STRING_HASHCODE("object/building/faction_perk/hq/hq_s05_imp.iff") &&
			crc != STRING_HASHCODE("object/building/faction_perk/hq/hq_s05_rebel.iff"))
		return false;
	auto layout = building->getObjectTemplate();
	auto children = building->getChildObjects();
	if (layout == nullptr || children == nullptr)
		return false;

	bool changed = false;
	for (int i = 0; i < layout->getChildObjectsSize(); ++i) {
		const ChildObject* placement = layout->getChildObject(i);
		const uint32 terminalCrc = placement->getTemplateFile().hashCode();
		if (terminalCrc != STRING_HASHCODE("object/tangible/terminal/terminal_hq_imperial.iff") &&
				terminalCrc != STRING_HASHCODE("object/tangible/terminal/terminal_hq_rebel.iff"))
			continue;
		// Do nothing against old Content or incomplete cells; no destructive fallback.
		if (placement->getCellId() <= 0 || placement->getCellId() > building->getTotalCellNumber())
			continue;
		CellObject* cell = building->getCell(placement->getCellId());
		if (cell == nullptr)
			continue;
		for (int j = 0; j < children->size(); ++j) {
			SceneObject* child = children->get(j);
			if (child == nullptr || child->getServerObjectCRC() != terminalCrc)
				continue;
			Locker locker(child, building);
			const Vector3& position = placement->getPosition();
			if (child->getParent().get() == cell &&
					child->getPosition().squaredDistanceTo(position) < 0.000001f &&
					Math::cos(child->getDirection()->getRadians() - placement->getDirection().getRadians()) > 0.999999f)
				continue;
			// Normal transfer removes the old world-space entry before cell-local
			// coordinates are assigned. Preserve ID, permissions and child ownership.
			if (child->getParent().get() != cell && !cell->transferObject(child, -1, true)) {
				building->error("Unable to relocate planetary headquarters control console");
				continue;
			}
			child->initializePosition(position.getX(), position.getZ(), position.getY());
			child->setDirection(placement->getDirection());
			if (child->getZone() != nullptr)
				child->updateZoneWithParent(cell, false);
			child->updateToDatabase();
			changed = true;
		}
	}
	return changed;
}
}
