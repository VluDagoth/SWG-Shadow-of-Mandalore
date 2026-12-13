#pragma once
#include "engine/engine.h"

namespace JediCrystal {
constexpr const char* directory = "object/tangible/component/weapon/lightsaber/";
inline int kind(uint32 crc) {
	static const uint32 variants[] = {
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/attuned_crystal.iff"),
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/attuned_twin_crystal.iff"),
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/synthetic_red.iff"),
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/synthetic_superior.iff"),
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/synthetic_twin.iff"),
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/synthetic_ultimate.iff"),
		STRING_HASHCODE("object/tangible/component/weapon/lightsaber/synthetic_superior_twin.iff")};
	for (int i=0;i<7;++i) if (crc==variants[i]) return i+1;
	return 0;
}
inline const char* skill(int kind) {
	switch (kind) {
	case 3: return "jedi_dark_side_journeyman_novice";
	case 4: return "jedi_dark_side_journeyman_master";
	case 5: return "jedi_dark_side_master_novice";
	case 6: case 7: return "jedi_dark_side_master_master";
	default: return "";
	}
}
template<class Crystal> bool hasStats(Crystal* crystal) {
	return crystal && (crystal->getColor()==31 || kind(crystal->getServerObjectCRC())!=0);
}
}
