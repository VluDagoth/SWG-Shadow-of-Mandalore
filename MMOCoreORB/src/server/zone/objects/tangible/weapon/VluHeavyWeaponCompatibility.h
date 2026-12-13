#ifndef VLU_HEAVY_WEAPON_COMPATIBILITY_H
#define VLU_HEAVY_WEAPON_COMPATIBILITY_H

#include "server/zone/objects/tangible/weapon/WeaponObject.h"

// Lua inheritance does not populate the legacy server-path DERV checks.
// These audited identities retain their original stats, certificates and art.
// Resolve at use time, so stored copies work without a destructive migration.
namespace VluHeavyWeaponCompatibility {
inline bool flameVariant(uint32 crc) {
	return crc == STRING_HASHCODE("object/weapon/ranged/rifle/rifle_flame_thrower_light.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/som_republic_flamer.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/som_lava_cannon.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_carbonite_rifle.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_pvp.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/vlu_laser_eraser.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/ash_battery_rotary_cannon.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/garrison_zero_repeater.iff");
}

inline bool acidVariant(uint32 crc) {
	return crc == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_cr1_blast_cannon.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_mandalorian.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_pulse_cannon.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/heavy_rebel.iff");
}

inline bool chargedVariant(uint32 crc) {
	return crc == STRING_HASHCODE("object/weapon/ranged/heavy/ep3_loot_corellian.iff") ||
		crc == STRING_HASHCODE("object/weapon/ranged/heavy/ep3_loot_void.iff");
}

inline bool flame(bool player, WeaponObject* weapon) {
	return weapon != nullptr && (weapon->isFlameThrower() ||
		(player && flameVariant(weapon->getServerObjectCRC())));
}

inline bool acid(bool player, WeaponObject* weapon) {
	return weapon != nullptr && (weapon->isHeavyAcidRifle() ||
		(player && acidVariant(weapon->getServerObjectCRC())));
}

// Use the same contextual classification for admission, splash/LOS, defenses
// and powerups. NPC behavior and serialized gameObjectType are unchanged.
inline bool charged(bool player, WeaponObject* weapon) {
	return weapon != nullptr && (weapon->isHeavyWeapon() ||
		(player && chargedVariant(weapon->getServerObjectCRC())));
}
}
#endif
