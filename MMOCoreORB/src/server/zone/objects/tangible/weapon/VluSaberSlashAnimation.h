#ifndef VLUSABERSLASHANIMATION_H_
#define VLUSABERSLASHANIMATION_H_

#include "server/zone/objects/tangible/weapon/WeaponObject.h"

// Animation compatibility only. Do not broaden WeaponObject::isJediWeapon():
// that classifier also controls combat balance and NPC behavior elsewhere.
namespace VluSaberSlashAnimation {
inline bool isCommand(uint32 crc) {
	return crc == STRING_HASHCODE("saberslash1") || crc == STRING_HASHCODE("saberslash2");
}

inline String resolve(bool player, WeaponObject* weapon) {
	if (weapon == nullptr || weapon->getObjectTemplate() == nullptr)
		return "";

	// Preserve the existing crafted-saber animation selection for all callers.
	if (weapon->isJediOneHandedWeapon())
		return "knockdown_1hmelee_1";
	if (weapon->isJediTwoHandedWeapon())
		return "knockdown_2hmelee_1";
	if (weapon->isJediPolearmWeapon())
		return "knockdown_polearm_1";

	if (!player)
		return "";

	// Looted sabers use the non-crafted base. Require both the real ancestry
	// and its exact weapon subtype; a Jedi bit or a similar name is not enough.
	auto objectTemplate = weapon->getObjectTemplate();
	const uint32 type = weapon->getWeaponBitmask();
	if (type == SharedWeaponObjectTemplate::ONEHANDJEDIWEAPON &&
		objectTemplate->isDerivedFrom("object/weapon/melee/sword/base/shared_lightsaber_base.iff"))
		return "knockdown_1hmelee_1";
	if (type == SharedWeaponObjectTemplate::POLEARMJEDIWEAPON &&
		objectTemplate->isDerivedFrom("object/weapon/melee/polearm/base/shared_lance_lightsaber_base.iff"))
		return "knockdown_polearm_1";

	return "";
}
}

#endif
