/* Copyright <SWGEmu>. See file COPYING for copying conditions. */
#ifndef VLUMELEELOOTPOLICY_H_
#define VLUMELEELOOTPOLICY_H_

#include "server/zone/managers/loot/LootStatBounds.h"
#include "server/zone/objects/tangible/component/Component.h"

namespace VluMeleeLootPolicy {
constexpr float FLOOR = VluLootStatBounds::MEATLUMP_DAMAGE_FLOOR * 0.8f;
constexpr float CEILING = VluLootStatBounds::MEATLUMP_DAMAGE_CAP * 0.8f;
constexpr int ROLL_SPAN = static_cast<int>(CEILING - FLOOR);

// Exact ingredient identities, not displayed names. This covers custom loot
// aliases (including the Kimogila Claw) without touching armor or saber parts.
inline bool eligibleTemplate(const String& path) {
	static const char* names[] = {
		"sword_core", "sword_core_advanced", "sword_core_quest",
		"reinforcement_core", "reinforcement_core_advanced",
		"geonosian_sword_core", "geonosian_reinforcement_core",
		"acklay_bone_reinforcement_core", "wampa_bone_reinforcement_core",
		"rancor_tooth", "rancor_tooth_quest", "wampa_jaw", "spider_spine",
		"vibro_unit", "vibro_unit_advanced", "vibro_unit_nightsister", "vibro_unit_quest",
		"vibro_unit_enhancement_min_damage", "vibro_unit_enhancement_max_damage",
		"melee_core_enhancement", "core/weapon_core_melee_base",
		"new_weapon/enhancement_melee_base", "new_weapon/enhancement_melee_slot_one_base",
		"new_weapon/enhancement_melee_slot_two_base", "new_weapon_comp_reinforcement_core_base",
		// These two feed Geonosian melee cores and also some ranged recipes.
		"geonosian_solidifying_agent", "geonosian_power_cube_yellow"
	};
	for (const char* name : names)
		if (path == String("object/tangible/component/weapon/") + name + ".iff") return true;
	return false;
}

inline bool eligible(Component* item, const String& lootId, const String& path) {
	if (item == nullptr || lootId == "meatlump_vibro_motor" || !eligibleTemplate(path)) return false;
	return (item->hasKey("maxdamage") && std::isfinite(item->getAttributeValue("maxdamage")) && item->getAttributeValue("maxdamage") > 0) ||
		(item->hasKey("mindamage") && std::isfinite(item->getAttributeValue("mindamage")) && item->getAttributeValue("mindamage") > 0);
}

// Loot creation only, AFTER Component::updateCraftingValues applies its existing
// 5x/15x multipliers. Never run on load, clone, experimentation or ordinary
// resource crafting; existing saved rolls and slicing remain untouched.
inline bool apply(Component* item, const String& lootId, const String& path, int roll) {
	if (!eligible(item, lootId, path)) return false;
	const float target = FLOOR + std::max(0, std::min(roll, ROLL_SPAN));
	float minimum = item->hasKey("mindamage") ? item->getAttributeValue("mindamage") : 0;
	float maximum = item->hasKey("maxdamage") ? item->getAttributeValue("maxdamage") : 0;
	if (!std::isfinite(minimum) || minimum < 0) minimum = 0;
	if (!std::isfinite(maximum) || maximum < 0) maximum = 0;
	if (maximum > 0) {
		if (minimum > maximum) std::swap(minimum, maximum);
		if (item->hasKey("mindamage")) item->changeAttributeValue("mindamage", minimum / maximum * target);
		item->changeAttributeValue("maxdamage", target);
	} else {
		// Preserve min-only ingredient semantics; do not invent a max property.
		item->changeAttributeValue("mindamage", target);
	}
	return true;
}
}
#endif
