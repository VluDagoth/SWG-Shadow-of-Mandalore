#ifndef PERSONALJEDITRIALREFLECTIONAPPEARANCE_H_
#define PERSONALJEDITRIALREFLECTIONAPPEARANCE_H_

#include <functional>
#include <vector>

#include "engine/engine.h"

namespace server {
namespace zone {
namespace objects {
namespace creature {
class CreatureObject;
namespace ai {
class AiAgent;
}
}
}
}
}

namespace PersonalJediTrials {
namespace Reflection {

struct WearableAppearance {
	uint32_t clientCRC = 0;
	String customization;
};

struct Appearance {
	uint32_t bodyClientCRC = 0;
	String bodyCustomization;
	String alternateAppearance;
	float height = 1.f;
	std::vector<WearableAppearance> wearables;
	bool hasSaber = false;
	uint32_t saberClientCRC = 0;
	String saberCustomization;
	int saberBladeColor = 0;
};

using ObjectIDProvider = std::function<uint64_t()>;

bool capture(CreatureObject* player, Appearance& appearance);
bool apply(ai::AiAgent* reflection, const Appearance& appearance,
		const ObjectIDProvider& nextObjectID);

} // namespace Reflection
} // namespace PersonalJediTrials

#endif // PERSONALJEDITRIALREFLECTIONAPPEARANCE_H_
