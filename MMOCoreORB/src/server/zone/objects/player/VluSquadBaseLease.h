#ifndef VLUSQUADBASELEASE_H_
#define VLUSQUADBASELEASE_H_

#include <cstdint>
#include <string>

namespace VluSquadBaseLease {
inline int duration(uint32_t product) {
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_rally.iff")) return 1800;
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_field.iff")) return 2400;
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_fortified.iff")) return 3000;
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_command.iff")) return 3600;
	return 0;
}
inline bool available(const std::string& lease, uint64_t now) {
	if (lease.empty()) return true;
	if (lease.size() > 12 || lease[0] == '0') return false;
	uint64_t expiry = 0;
	for (char digit : lease) {
		if (digit < '0' || digit > '9') return false;
		expiry = expiry * 10 + unsigned(digit - '0');
	}
	return now >= expiry;
}
}
#endif
