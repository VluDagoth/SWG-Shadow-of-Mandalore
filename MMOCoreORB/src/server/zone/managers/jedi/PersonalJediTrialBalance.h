#ifndef PERSONALJEDITRIALBALANCE_H_
#define PERSONALJEDITRIALBALANCE_H_

#include <limits>

#include "templates/params/creature/CreatureAttribute.h"

namespace PersonalJediTrials {
namespace Balance {

struct HealthValues {
	int base;
	int current;
	int maximum;
};

inline int tripleHealthValue(int value) {
	if (value <= 0)
		return value;
	if (value > std::numeric_limits<int>::max() / 3)
		return std::numeric_limits<int>::max();
	return value * 3;
}

inline HealthValues scaledHealthValues(int base, int current, int maximum) {
	return {tripleHealthValue(base), tripleHealthValue(current),
			tripleHealthValue(maximum)};
}

template<typename Creature>
inline void applyTripleHealth(Creature* actor) {
	if (actor == nullptr)
		return;
	const int attribute = CreatureAttribute::HEALTH;
	const HealthValues values = scaledHealthValues(actor->getBaseHAM(attribute),
			actor->getHAM(attribute), actor->getMaxHAM(attribute));
	actor->setBaseHAM(attribute, values.base, false);
	actor->setMaxHAM(attribute, values.maximum, false);
	actor->setHAM(attribute, values.current, false);
}

} // namespace Balance
} // namespace PersonalJediTrials

#endif // PERSONALJEDITRIALBALANCE_H_
