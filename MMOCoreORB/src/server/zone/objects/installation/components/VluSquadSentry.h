#ifndef VLUSQUADSENTRY_H_
#define VLUSQUADSENTRY_H_
#include "server/zone/objects/player/VluSquadBaseSupport.h"
namespace VluSquadSentry {
inline bool isSentry(TangibleObject* turret) {
	return turret != nullptr && turret->getServerObjectCRC() == STRING_HASHCODE("object/installation/turret/vlu_squad_sentry.iff");
}
inline uint64 shotBudget(const String& active, const String& expires, const String& remaining, uint64 now) {
	if (active != "1" || VluSquadBaseSupport::decimal(expires) <= now) return 0;
	const uint64 shots = VluSquadBaseSupport::decimal(remaining);
	return shots <= 30 ? shots : 0;
}
inline bool spendShot(TangibleObject* turret) {
	if (turret == nullptr) return false;
	if (!isSentry(turret)) return true;
	if (turret->getZone() == nullptr || turret->getZoneServer() == nullptr || turret->isBroken()) return false;
	const uint64 shots = shotBudget(turret->getLuaStringData("vlu_squad_active"),
		turret->getLuaStringData("vlu_squad_expires"), turret->getLuaStringData("vlu_squad_shots"), System::getTime());
	if (shots == 0) return false;
	auto core = turret->getZoneServer()->getObject(VluSquadBaseSupport::decimal(turret->getLuaStringData("vlu_squad_core")));
	if (core == nullptr || !core->isTangibleObject() || core->getZone() != turret->getZone() ||
		core->asTangibleObject()->isBroken() ||
		core->getServerObjectCRC() != STRING_HASHCODE("object/tangible/furniture/all/vlu_squad_base_core.iff") ||
		core->asTangibleObject()->getLuaStringData("vlu_squad_base") != turret->getLuaStringData("vlu_squad_base")) return false;
	// TurretFireTask holds the turret lock; missed/blocked shots are still spent.
	turret->setLuaStringData("vlu_squad_shots", String::valueOf(shots - 1));
	return true;
}
}
#endif
