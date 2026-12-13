#include "JediCrystalSearchCommand.h"
#include "JediDiscipline.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/objects/tangible/component/lightsaber/JediCrystal.h"
#include "server/zone/objects/region/Region.h"
#include "server/zone/objects/waypoint/WaypointObject.h"
#include "terrain/manager/TerrainManager.h"
#include <ctime>

namespace {
constexpr const char* state = "JediCrystalSearch";
bool wild(Zone* zone,float x,float y) {
	if (!zone || x<=zone->getMinX()+20 || x>=zone->getMaxX()-20 ||
			y<=zone->getMinY()+20 || y>=zone->getMaxY()-20 || !zone->getPlanetManager() ||
			zone->getPlanetManager()->getRegionAt(x,y)) return false;
	auto terrain=zone->getPlanetManager()->getTerrainManager();
	float water=0, z=zone->getHeight(x,y);
	if (!terrain || !std::isfinite(z) || (terrain->getWaterHeight(x,y,water) && water>=z)) return false;
	SortedVector<ManagedReference<ActiveArea*>> areas;
	zone->getInRangeActiveAreas(x,y,&areas,true);
	for (int i=0;i<areas.size();++i) {
		auto area=areas.get(i);
		if (area && area->isRegion() && static_cast<Region*>(area.get())->getCityRegion().get()) return false;
	}
	return true;
}

void clearMarker(PlayerObject* ghost,const String& prefix) {
	auto value=ghost->getScreenPlayData(state,prefix+"Waypoint");
	if (!value.isEmpty()) {
		const uint64 id=UnsignedLong::valueOf(value);
		if (ghost->hasWaypoint(id)) ghost->removeWaypoint(id);
		ghost->setScreenPlayData(state,prefix+"Waypoint","");
	}
}

bool marker(CreatureObject* jedi,const String& prefix,bool ore) {
	auto ghost=jedi->getPlayerObject();
	auto zone=jedi->getZone();
	const bool first=ghost->getScreenPlayData(state,prefix+"X").isEmpty();
	const int initialX=first ? int(System::random(10000))-5000 : Integer::valueOf(ghost->getScreenPlayData(state,prefix+"X"));
	const int initialY=first ? int(System::random(10000))-5000 : Integer::valueOf(ghost->getScreenPlayData(state,prefix+"Y"));
	for (int trial=0;trial<80;++trial) {
		int x=initialX+int(System::random(500))-250, y=initialY+int(System::random(500))-250;
		if (!wild(zone,x,y)) continue;
		auto wp=ghost->addWaypoint(zone->getZoneName(),x,y);
		if (!wp) return false;
		wp->setCustomObjectName(ore ? "Resonant ore vein" : "Crystal resonance",true);
		clearMarker(ghost,prefix);
		ghost->setScreenPlayData(state,prefix+"Waypoint",String::valueOf(wp->getObjectID()));
		ghost->setScreenPlayData(state,prefix+"X",String::valueOf(x));
		ghost->setScreenPlayData(state,prefix+"Y",String::valueOf(y));
		return true;
	}
	return false;
}

bool atSite(CreatureObject* jedi,const String& prefix) {
	auto ghost=jedi->getPlayerObject();
	if (!jedi->getZone() || jedi->getParentID() ||
			jedi->getZone()->getZoneName()!=ghost->getScreenPlayData(state,prefix+"Planet")) return false;
	auto x=ghost->getScreenPlayData(state,prefix+"X"),y=ghost->getScreenPlayData(state,prefix+"Y");
	if (x.isEmpty() || y.isEmpty()) return false;
	return std::hypot(jedi->getPositionX()-Integer::valueOf(x),jedi->getPositionY()-Integer::valueOf(y))<=12 &&
			wild(jedi->getZone(),jedi->getPositionX(),jedi->getPositionY());
}

bool deliver(CreatureObject* jedi,bool ore) {
	auto ghost=jedi->getPlayerObject();
	auto inventory=jedi->getSlottedObject("inventory");
	if (!inventory || inventory->isContainerFullRecursive()) {
		jedi->sendSystemMessage("Make room in your inventory and return to the marked site.");
		return false;
	}
	bool twin=!ore && jedi->hasSkill("jedi_light_side_master_novice") && System::random(4)==0;
	const String path=String(JediCrystal::directory)+(ore ? "resonant_ore.iff" : twin ? "attuned_twin_crystal.iff" : "attuned_crystal.iff");
	auto item=jedi->getZoneServer()->createObject(path.hashCode(),1);
	if (!item) return false;
	Locker lock(item);
	item->setForceNoTrade(true);
	if (!ore) {
		auto crystal=cast<LightsaberCrystalComponent*>(item.get());
		if (!crystal) { item->destroyObjectFromDatabase(true); return false; }
		const int rare[]={6,10,8,11};
		const int color=System::random(99)<85 ? (System::random(1) ? 2 : 4) : rare[System::random(3)];
		crystal->setColor(color);
		crystal->updateCrystal(color);
		crystal->generateCrystalStats();

	}
	if (!inventory->transferObject(item,-1,true)) {
		item->destroyObjectFromDatabase(true);
		return false;
	}
	if (!ore) {
		auto crystal=cast<LightsaberCrystalComponent*>(item.get());
		crystal->tuneCrystal(jedi);
		if (crystal->getOwnerID()!=jedi->getObjectID()) {
			item->destroyObjectFromWorld(true);
			item->destroyObjectFromDatabase(true);
			return false;
		}
	}
	const String prefix=ore ? "ore" : "crystal";
	clearMarker(ghost,prefix);
	ghost->setScreenPlayData(state,prefix+"Planet","");
	ghost->setScreenPlayData(state,prefix+"X","");
	ghost->setScreenPlayData(state,prefix+"Y","");
	ghost->setScreenPlayData(state,prefix+"Stage","");
	ghost->setScreenPlayData(state,prefix+"Ready",String::valueOf(static_cast<int64>(std::time(nullptr)+(ore ? 1800 : 86400))));
	if (!ore) jedi->getZoneServer()->getPlayerManager()->awardExperience(jedi,"jedi_general",10000,true,1.f,false);
	jedi->sendSystemMessage(ore ? "You recover a measure of resonant ore." : "The crystal comes free, already attuned to you.");
	return true;
}
}

int JediCrystalSearchCommand::doQueueCommand(CreatureObject* jedi,const uint64&,const UnicodeString&) const {
	auto ghost=jedi->getPlayerObject();
	bool ore=name.beginsWith("resonance");
	if (!ghost || !ghost->hasAbility(getCharacterAbility()) || !jedi->getZone() || jedi->isDead() ||
			jedi->isIncapacitated() || jedi->isRidingMount() || !checkStateMask(jedi) || !checkInvalidLocomotions(jedi) ||
			JediDiscipline::alignment(jedi)!=(ore ? JediDiscipline::Side::Dark : JediDiscipline::Side::Light)) return INVALIDSTATE;
	const String prefix=ore ? "ore" : "crystal";
	const auto ready=ghost->getScreenPlayData(state,prefix+"Ready");
	if (!ready.isEmpty() && Long::valueOf(ready)>std::time(nullptr)) {
		jedi->sendSystemMessage(ore ? "The local ore resonance has faded. Survey again in half an hour." : "You can attune another crystal one day after your last extraction.");
		return GENERALERROR;
	}
	String planet=ghost->getScreenPlayData(state,prefix+"Planet");
	if (name=="crystalsense" || name=="resonancesurvey") {
		if (planet.isEmpty()) {
			planet=jedi->getZone()->getZoneName();
			if (!ore) {
				Vector<String> reachable;
				auto galaxy=server->getZoneServer();
				for (int i=0;i<galaxy->getZoneCount();++i) {
					auto world=galaxy->getZone(i);
					if (world && world->getPlanetManager() && world->getPlanetManager()->getRandomStarport())
						reachable.add(world->getZoneName());
				}
				if (reachable.size()==0) return GENERALERROR;
				planet=reachable.get(System::random(reachable.size()-1));
			}
			if (!server->getZoneServer()->getZone(planet)) return GENERALERROR;
			ghost->setScreenPlayData(state,prefix+"Planet",planet);
		}
		if (ore && ghost->getScreenPlayData(state,prefix+"X").isEmpty() && planet==jedi->getZone()->getZoneName() && !marker(jedi,prefix,true))
			return GENERALERROR;
		jedi->sendSystemMessage((ore ? String("Survey a resonant ore vein on ") : String("You sense a crystal on "))+planet+".");
		return SUCCESS;
	}
	if (planet.isEmpty() || planet!=jedi->getZone()->getZoneName()) return INVALIDTARGET;
	if (name=="crystalfind") {
		auto stage=ghost->getScreenPlayData(state,"crystalStage");
		if (!stage.isEmpty() && !atSite(jedi,prefix)) {
			jedi->sendSystemMessage("Follow the current crystal resonance waypoint.");
			return GENERALERROR;
		}
		if (stage=="2" || stage=="3") {
			ghost->setScreenPlayData(state,"crystalStage","3");
			jedi->sendSystemMessage("The crystal lies directly beneath you. Use Crystal Extraction here.");
		} else {
			if (!marker(jedi,prefix,false)) return GENERALERROR;
			ghost->setScreenPlayData(state,"crystalStage",stage.isEmpty() ? "1" : "2");
			jedi->sendSystemMessage("A trace of the crystal appears in your datapad.");
		}
		return SUCCESS;
	}
	if (!atSite(jedi,prefix)) return INVALIDTARGET;
	if (ore) return deliver(jedi,true) ? SUCCESS : GENERALERROR;
	if (ghost->getScreenPlayData(state,"crystalStage")!="3" || jedi->isInCombat() || jedi->getCurrentSpeed()>0) return INVALIDSTATE;
	const auto movement=ghost->getClientLastMovementStamp();
	const String token=String::valueOf(Time().getMiliTime());
	ghost->setScreenPlayData(state,"extracting",token);
	ghost->updateLastJediAttackableTimestamp();
	jedi->sendSystemMessage("You reach into the ground through the Force. Remain still for three minutes.");
	ManagedReference<CreatureObject*> caster=jedi;
	Core::getTaskManager()->scheduleTask([caster,movement,token] {
		Locker lock(caster);
		auto player=caster->getPlayerObject();
		if (!player || player->getScreenPlayData(state,"extracting")!=token) return;
		player->setScreenPlayData(state,"extracting","");
		if (player->isOnline() && player->hasAbility("crystalExtract") && !caster->isDead() &&
				!caster->isIncapacitated() && !caster->isInCombat() && player->getClientLastMovementStamp()==movement &&
				atSite(caster,"crystal")) deliver(caster,false);
		else caster->sendSystemMessage("The crystal slips from your concentration. You can try again at its source.");
	},"JediCrystalExtraction",180000);
	return SUCCESS;
}
