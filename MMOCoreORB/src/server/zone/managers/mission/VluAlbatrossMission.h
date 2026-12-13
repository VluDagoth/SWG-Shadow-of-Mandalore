#ifndef VLU_ALBATROSS_MISSION_H
#define VLU_ALBATROSS_MISSION_H

#include <cstring>

namespace VluAlbatrossMission {
constexpr const char* LAIR = "vlu_naboo_peko_peko_albatross_eyrie";
constexpr const char* LABEL = "Peko Peko Albatross Eyrie";

inline bool matches(const char* name) {
	return name != nullptr && std::strcmp(name, LAIR) == 0;
}

// System::random(100) is inclusive. Preserve the stock 5/101 roll everywhere
// else; this explicitly selected high-level boss contract always gets its boss.
inline bool passesBossRoll(const char* name, int roll) {
	return matches(name) || roll <= 4;
}
}

#endif
