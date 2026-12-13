/*
 * PerformanceBuffImplementation.cpp
 *
 *  Created on: 04/03/2011
 *      Author: Itac
 */

#include "server/zone/objects/creature/buffs/PerformanceBuff.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/creature/buffs/PerformanceBuffType.h"

namespace {
	int getPerformanceBuffAmount(float strength) {
		// Buff strength is accumulated as a percentage and converted to a ratio
		// before the PerformanceBuff is created. Keep the former 25,000-point
		// result at 125 strength while allowing profession, city and wearable
		// skill-mod contributions to affect the actual HAM granted.
		return Math::max(0, (int)round(strength * 20000.0f));
	}
}

void PerformanceBuffImplementation::activate(bool applyModifiers) {
	const int performanceBuffAmount = getPerformanceBuffAmount(strength);

	if(type == PerformanceBuffType::DANCE_MIND) {
		setAttributeModifier(CreatureAttribute::MIND, performanceBuffAmount);
		creature.get()->sendSystemMessage("@healing:performance_enhance_dance_mind_d");

	}
	else if(type == PerformanceBuffType::MUSIC_FOCUS) {
		setAttributeModifier(CreatureAttribute::FOCUS, performanceBuffAmount);
		creature.get()->sendSystemMessage("@healing:performance_enhance_music_focus_d");

	}
	else if(type == PerformanceBuffType::MUSIC_WILLPOWER) {
		setAttributeModifier(CreatureAttribute::WILLPOWER, performanceBuffAmount);
		creature.get()->sendSystemMessage("@healing:performance_enhance_music_willpower_d");
	}
	else if(type == PerformanceBuffType::MUSIC_COMBINED) {
		setAttributeModifier(CreatureAttribute::FOCUS, performanceBuffAmount);
		setAttributeModifier(CreatureAttribute::WILLPOWER, performanceBuffAmount);
		creature.get()->sendSystemMessage("@healing:performance_enhance_music_focus_d");
		creature.get()->sendSystemMessage("@healing:performance_enhance_music_willpower_d");
	}

	BuffImplementation::activate(true);

}

void PerformanceBuffImplementation::deactivate(bool removeModifiers) {
	BuffImplementation::deactivate(true);
}
