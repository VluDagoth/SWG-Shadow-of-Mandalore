#ifndef VLUANNIHILATORPOLICY_H_
#define VLUANNIHILATORPOLICY_H_

#include <string>

namespace VluAnnihilatorPolicy {
inline bool matches(const std::string& path) {
	return path == "object/weapon/ranged/heavy/vlu_laser_eraser.iff";
}

inline int armorPiercing(const std::string& path, int current) {
	return matches(path) ? 3 : current; // SharedWeaponObjectTemplate::HEAVY
}

inline std::string displayName(const std::string& path, const std::string& current) {
	if (!matches(path))
		return current;
	if (current == "Vlu's Laser Eraser")
		return "The Annihilator";
	if (current == "Vlu's Laser Eraser (System Generated)")
		return "The Annihilator (System Generated)";
	return current; // Empty/localized names and player-chosen names are preserved.
}
}
#endif
