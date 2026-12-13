#ifndef PETCALLFACTIONPOLICY_H_
#define PETCALLFACTIONPOLICY_H_

#include "engine/engine.h"

namespace PetCallFactionPolicy {

inline bool isNpcAllegiance(uint32 faction) {
	return faction == STRING_HASHCODE("death_watch") ||
		faction == STRING_HASHCODE("black_sun");
}

// Called only after control-device ownership has been checked. NPC allegiance
// is not a player declaration. Ordinary companions also inherit their owner's
// faction at spawn; consult their original template on subsequent calls so that
// storing, changing sides or going on leave does not reintroduce the restriction.
inline bool requiresDeclaration(uint32 currentFaction, const String& templateFaction, bool factionPet) {
	if (currentFaction == 0 || isNpcAllegiance(currentFaction))
		return false;

	if (!factionPet && (templateFaction == "death_watch" || templateFaction == "black_sun"))
		return false;

	// Real recruiter pets assigned to Imperial/Rebel service keep their normal
	// allegiance and on-leave checks, even if their model came from an NPC group.
	return true;
}

}

#endif
