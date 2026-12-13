#pragma once

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include <cmath>

namespace JediDiscipline {
void onForceHit(CreatureObject* attacker, CreatureObject* target, uint32 command);
enum class Side { Uncommitted, Light, Dark };

inline Side alignment(CreatureObject* jedi) {
	if (!jedi || !jedi->isPlayerCreature()) return Side::Uncommitted;
	if (jedi->hasSkill("jedi_light_side_journeyman_novice")) return Side::Light;
	if (jedi->hasSkill("jedi_dark_side_journeyman_novice")) return Side::Dark;
	return Side::Uncommitted;
}

inline int tier(CreatureObject* jedi, Side side) {
	if (side == Side::Uncommitted || alignment(jedi) != side) return 0;
	const String prefix = side == Side::Light ? "jedi_light_side_" : "jedi_dark_side_";
	if (jedi->hasSkill(prefix + "master_master")) return 3;
	return jedi->hasSkill(prefix + "journeyman_master") ? 2 : 1;
}

inline bool trained(CreatureObject* jedi, const String& branch) {
	return jedi && jedi->isPlayerCreature() &&
		(jedi->hasSkill("jedi_light_side_"+branch) || jedi->hasSkill("jedi_dark_side_"+branch));
}

inline bool facing(SceneObject* observer, SceneObject* target) {
	const float dx = target->getPositionX() - observer->getPositionX();
	const float dy = target->getPositionY() - observer->getPositionY();
	const float angle = observer->getDirectionAngle();
	return dx * std::sin(angle) + dy * std::cos(angle) >= 0;
}

inline float healingPrice(Side side, bool capped) {
	if (side == Side::Dark) return 1.25f;
	if (side == Side::Light && capped) return 0.75f;
	return 1.f;
}

inline bool mindTricked(CreatureObject* attacker, CreatureObject* defender) {
	if (!attacker || !defender || !attacker->isPlayerCreature() || !defender->isPlayerCreature()) return false;
	return !attacker->checkCooldownRecovery("jediMindTrick:" + String::valueOf(defender->getObjectID()));
}
}
