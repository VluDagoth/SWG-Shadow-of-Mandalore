#pragma once

#include <cstdint>
#include <cstring>

namespace VluStaticGcwSnapshot {
// The police-station model is shared by unrelated landmarks. Change only the
// original Rori Encampment snapshot root, never every copy of that model.
inline const char* replacement(const char* zone, uint64_t objectID, uint64_t parentID, const char* serverTemplate) {
	if (zone != nullptr && serverTemplate != nullptr &&
			std::strcmp(zone, "rori") == 0 && objectID == 2935404 && parentID == 0 &&
			std::strcmp(serverTemplate, "object/building/military/military_base_police_station_imperial_style_01.iff") == 0)
		return "object/building/general/vlu_rori_imperial_encampment.iff";

	return nullptr;
}

inline bool shouldUpgradeRestored(const char* zone, uint64_t objectID, uint64_t snapshotParent,
		const char* snapshotTemplate, bool isBuilding, uint64_t objectParent, const char* objectTemplate) {
	return replacement(zone, objectID, snapshotParent, snapshotTemplate) != nullptr &&
		isBuilding && objectParent == 0 && objectTemplate != nullptr &&
		std::strcmp(objectTemplate, snapshotTemplate) == 0;
}
}
