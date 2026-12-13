#include "server/zone/objects/mission/DestroyMissionObjective.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/ForceAscendantFieldMissionConfig.h"
#include "server/zone/objects/mission/ForceAscendantFactionLayout.h"
#include "server/zone/objects/mission/ForceAscendantRegularScenario.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/frs/KnightRaidWorldService.h"
#include "server/zone/packets/scene/PlayClientEffectLocMessage.h"
#include "templates/params/creature/CreatureFlag.h"
#include "templates/params/OptionBitmask.h"

void DestroyMissionObjectiveImplementation::spawnFactionOperation(Zone* zone,float x,float z,float y) {
    using namespace ForceAscendantFactionScenario;
    auto entry=find(lairTemplate);
    if (entry==nullptr) entry=ForceAscendantRegularScenario::find(lairTemplate);
    auto owner=getPlayerOwner();
    if (!entry || !zone || !owner || !mission.get()) { fail(); return; }
    ++fieldEpoch;
    fieldPhase=ForceAscendantFieldMission::DEFENDERS;
    fieldTicks=0;
    fieldAnchorX=x;
    fieldAnchorY=y;
    const uint64 epoch=fieldEpoch;
    auto contract=mission.get();
    auto current=[&] { return fieldEpoch==epoch && fieldPhase==ForceAscendantFieldMission::DEFENDERS &&
        mission.get()==contract && getPlayerOwner()==owner; };
    bool ok=true;
    if (!jedi(*entry) && !outdoor(*entry)) {
        const char* path=entry->layout==SMALL ? "object/building/military/pirate_warehouse.iff" :
            entry->layout==REBEL_LARGE ? "object/building/general/bunker_rebel_01.iff" :
            "object/building/general/bunker_imperial_01.iff";
        scenarioBuilding=zone->getZoneServer()->createObject(String(path).hashCode(),0).castTo<BuildingObject*>();
        if (!scenarioBuilding) { fail(); return; }
        ManagedReference<BuildingObject*> building=scenarioBuilding;
        Locker buildingLocker(building,_this.getReferenceUnsafeStaticCast());
        if (!current()) return;
        building->initializePosition(x,z,y);
        building->setCustomObjectName(entry->label,false);
        building->setMissionScenarioStructure(true);
        building->setPublicStructure(true);
        building->createCellObjects();
        ok=zone->transferObject(building,-1,true);
        if (!current()) return;
    } else {
        // These props have no player-camp/healing/ownership scripts attached.
        auto prop=[&](const char* path,float dx,float dy,float heading=0.f) {
            if (!current()) { ok=false; return; }
            ManagedReference<SceneObject*> object=createFieldScene(zone,path,x+dx,zone->getHeight(x+dx,y+dy),y+dy);
            if (!object) { ok=false; return; }
            Locker objectLocker(object,_this.getReferenceUnsafeStaticCast());
            if (!current()) { ok=false; return; }
            object->updateDirection(heading);
        };
        const bool sanctuary=entry->layout==LIGHT_SANCTUARY || entry->layout==DARK_RITUAL || entry->layout==REGULAR_RUINS;
        if (sanctuary) {
            prop("object/static/structure/dantooine/dant_jedi_temple_altar.iff",0,25);
            for (float sx : {-22.f,22.f}) for (float sy : {-18.f,18.f})
                prop("object/static/structure/dantooine/dant_jedi_temple_pillar.iff",sx,sy);
            prop("object/static/structure/dantooine/dant_jedi_temple_pillar_fallen.iff",-28,3);
            prop("object/static/structure/dantooine/dant_jedi_wall_1.iff",0,35);
        } else {
            const char* tent=entry->layout==LIGHT_REFUGE ? "object/tangible/camp/camp_tent_s3.iff" : "object/tangible/camp/camp_tent_s6.iff";
            prop(tent,-22,12); prop(tent,22,12,M_PI);
            prop("object/static/structure/general/camp_cot_s01.iff",-24,-9);
            prop("object/static/structure/general/camp_cot_s01.iff",24,-9);
            prop("object/tangible/camp/camp_crate_s1.iff",-22,-4);
            prop("object/tangible/camp/camp_crate_s1.iff",22,-4);
        }
    }
    if (!current()) return;
    if (!ok) { fail(); return; }
    int outsideCount=exteriorCount(*entry);
    for (int i=0;i<entry->count;++i) {
        Point point;
        if (outdoor(*entry)) { static const float ring[][2]={{-30.f,-18.f},{0.f,-32.f},{30.f,-18.f},{-34.f,0.f},{34.f,0.f},{-26.f,22.f},{0.f,14.f},{26.f,22.f},{-14.f,-8.f},{14.f,-8.f},{-12.f,10.f},{12.f,10.f},{-8.f,20.f},{8.f,20.f},{0.f,4.f}}; point={0,ring[i][0],0,ring[i][1]}; }
        else if (jedi(*entry)) point={0,i==0 ? -8.f : i==1 ? 8.f : 0.f,0,i==2 ? 8.f : -1.f};
        else if (i<outsideCount) point=exterior(*entry,i);
        else point=ForceAscendantFactionScenario::room(*entry,i-outsideCount,entry->count-outsideCount);
        ManagedReference<CreatureObject*> mobile=createFieldMobile(zone,entry->roster[i],point.cell ? point.x : x+point.x,
            point.z,point.cell ? point.y : y+point.y,point.cell,true);
        if (!current()) return;
        if (!mobile) { fail(); return; }
        if (i==entry->count-1) fieldOfficer=mobile;
    }
    if (entry->objective==EQUIPMENT) {
        // The first two objectives are available during the defender fight.
        // The final objective is created by the guarded defender-death tick.
        for (int i=0;i<2;++i) {
            Point point=targetPoint(*entry,i);
            const float targetX=point.cell ? point.x : x+point.x;
            const float targetY=point.cell ? point.y : y+point.y;
            const float targetZ=point.cell ? point.z : zone->getHeight(targetX,targetY);
            ManagedReference<SceneObject*> object=createFieldScene(zone,bunkerObjectiveTemplate,targetX,targetZ,targetY,point.cell);
            if (!current()) return;
            if (!object || !object->isTangibleObject()) { fail(); return; }
            Locker targetLocker(object,_this.getReferenceUnsafeStaticCast());
            if (!current()) return;
            auto target=object->asTangibleObject();
            factionTargets.add(object);
            target->setObjectMenuComponent("TangibleObjectMenuComponent");
            target->setOptionBit(OptionBitmask::INTERESTING);
            target->setCustomObjectName(i==0 ? "[Mission Target 1/3] Power Relay" : "[Mission Target 2/3] Communications Processor",true);
            target->setMaxCondition(1500); target->setConditionDamage(0);
            target->clearOptionBit(OptionBitmask::INVULNERABLE);
            target->setPvpStatusBitmask(CreatureFlag::ATTACKABLE);
        }
    }
    if (entry->objective==RITUAL) {
        for (int i=0;i<3;++i) {
            auto point=targetPoint(*entry,i);
            ManagedReference<SceneObject*> object=createFieldScene(zone,"object/tangible/jedi/power_shrine_red.iff",x+point.x,
                zone->getHeight(x+point.x,y+point.y),y+point.y);
            if (!current()) return;
            if (!object || !object->isTangibleObject()) { fail(); return; }
            factionTargets.add(object);
            Locker targetLocker(object,_this.getReferenceUnsafeStaticCast());
            if (!current()) return;
            auto target=object->asTangibleObject();
            target->setCustomObjectName("Sith Ritual Healing Shrine",true);
            target->setMaxCondition(25000); target->setConditionDamage(0);
            target->clearOptionBit(OptionBitmask::INVULNERABLE);
            target->setPvpStatusBitmask(CreatureFlag::ATTACKABLE);
        }
    }
	if (scenarioBuilding != nullptr) {
		std::vector<uint64_t> raidCells;
		for (int i = 1; i <= scenarioBuilding->getTotalCellNumber(); ++i)
			if (scenarioBuilding->getCell(i) != nullptr)
				raidCells.push_back(scenarioBuilding->getCell(i)->getObjectID());
		if (!KnightRaids::WorldService::instance().registerMissionParent(
				scenarioBuilding, raidCells, fieldExitX, fieldExitZ, fieldExitY)) {
			fail(); return;
		}
	}
    scenarioSpawnReserved=false;
    owner->sendSystemMessage(String(entry->label)+": "+
        (entry->objective==RITUAL ? "Destroy all three healing shrines and defeat all three Masters." :
         entry->objective==EQUIPMENT ? "Destroy the first two marked equipment units and defeat every defender. The final target appears when the last defender dies." :
         entry->objective==SECURE ? (outdoor(*entry) ? "Defeat every defender, then hold the ancestral marker at the outdoor site for 20 seconds." : "Defeat every defender, then hold the command marker for 20 seconds.") :
         "Defeat every defender and the ranking target. No demolition charge is required."));
    ManagedReference<DestroyMissionObjective*> self=_this.getReferenceUnsafeStaticCast();
    Core::getTaskManager()->scheduleTask([self,epoch] { self->tickForceAscendantFieldMission(epoch); },"ForceAscendantFieldMission",1000);
}

bool DestroyMissionObjectiveImplementation::tickFactionOperation() {
    using namespace ForceAscendantFactionScenario;
    using namespace ForceAscendantFieldMission;
    auto entry=find(lairTemplate);
    if (entry==nullptr) entry=ForceAscendantRegularScenario::find(lairTemplate);
    auto owner=getPlayerOwner();
    if (!entry || !owner) return false;
    const uint64 epoch=fieldEpoch;
    const int phase=fieldPhase;
    auto contract=mission.get();
    auto current=[&] { return fieldEpoch==epoch && fieldPhase==phase && mission.get()==contract && getPlayerOwner()==owner; };
    if (fieldPhase==CLEARING) {
        const bool evacuated=fieldTicks>=LOOT_SECONDS && evacuateFieldBuilding();
        return current() && evacuated;
    }
    bool dead=fieldDefenders.size()==entry->count;
    for (int i=0;i<fieldDefenders.size();++i) {
        auto mobile=fieldDefenders.get(i);
        if (!mobile) { dead=false; continue; }
        Locker mobileLocker(mobile,_this.getReferenceUnsafeStaticCast());
        if (!current()) return false;
        if (!mobile->isDead()) dead=false;
    }
    bool targetsDead=factionTargets.size()==3;
    for (int i=0;i<factionTargets.size();++i) {
        auto object=factionTargets.get(i);
        if (!object || !object->isTangibleObject()) { targetsDead=false; continue; }
        Locker targetLocker(object,_this.getReferenceUnsafeStaticCast());
        if (!current()) return false;
        if (!object->asTangibleObject()->isDestroyed()) { targetsDead=false; continue; }
        // Poll after combat observers return; never remove world objects while
        // damage/defender locks are still held inside OBJECTDESTRUCTION.
        if (object->getZone()) {
            object->playEffect("clienteffect/combat_lightning_rifle_hit.cef","");
            object->destroyObjectFromWorld(true);
            if (!current()) return false;
        }
    }
    if (entry->objective==RITUAL && !targetsDead && fieldTicks%10==0) {
        // Mellichae's destroyable-healing-anchor pattern, bounded to a 5% pulse
        // rather than its full heal. Never revive dead/incapacitated opponents.
        for (int i=0;i<fieldDefenders.size();++i) {
            auto mobile=fieldDefenders.get(i);
            if (!mobile) continue;
            Locker mobileLocker(mobile,_this.getReferenceUnsafeStaticCast());
            if (!current()) return false;
            if (mobile->isDead() || mobile->isIncapacitated() || !mobile->getZone()) continue;
            for (int attribute : {0,3,6})
                mobile->setHAM(attribute,Math::min(mobile->getMaxHAM(attribute),mobile->getHAM(attribute)+mobile->getMaxHAM(attribute)/20));
            mobile->playEffect("clienteffect/healing_healdamage.cef","");
        }
    }
    if (!dead) return false;
    if (fieldPhase==DEFENDERS && (entry->objective==EQUIPMENT || entry->objective==SECURE)) {
        int count=entry->objective==EQUIPMENT ? 3 : 1;
        const int first=entry->objective==EQUIPMENT ? 2 : 0;
        for (int i=first;i<count;++i) {
            Point point=targetPoint(*entry,entry->objective==SECURE ? 2 : i);
            float targetX=point.cell ? point.x : fieldAnchorX+point.x, targetY=point.cell ? point.y : fieldAnchorY+point.y;
            const float targetZ=point.cell ? point.z : owner->getZone()->getHeight(targetX,targetY);
            ManagedReference<SceneObject*> object=createFieldScene(owner->getZone(),outdoor(*entry) ? "object/tangible/lair/base/objective_dantari_monolith.iff" : bunkerObjectiveTemplate,targetX,targetZ,targetY,point.cell);
            if (!current()) return false;
            if (!object || !object->isTangibleObject()) { fail(); return false; }
            Locker targetLocker(object,_this.getReferenceUnsafeStaticCast());
            if (!current()) return false;
            auto target=object->asTangibleObject();
            // These are mission props, not forageable lairs. The native client
            // INTERESTING flag supplies the overhead objective icon.
            target->setObjectMenuComponent("TangibleObjectMenuComponent");
            target->setOptionBit(OptionBitmask::INTERESTING);
            if (entry->objective==EQUIPMENT) {
                factionTargets.add(object);
                target->setCustomObjectName(i==0 ? "[Mission Target 1/3] Power Relay" : i==1 ? "[Mission Target 2/3] Communications Processor" : "[Mission Target 3/3] Intelligence Store",true);
                target->setMaxCondition(1500); target->setConditionDamage(0);
                target->clearOptionBit(OptionBitmask::INVULNERABLE);
                target->setPvpStatusBitmask(CreatureFlag::ATTACKABLE);
            } else {
                fieldTarget=object;
                target->setCustomObjectName(outdoor(*entry) ? "[Ancestral Claim] Hold This Position" : "[Command Point] Hold This Position",true);
                target->setPvpStatusBitmask(0);
            }
        }
        fieldPhase=RECOVERY;fieldTicks=0;
        owner->sendSystemMessage(entry->objective==EQUIPMENT ? "Defenders eliminated. The final marked equipment target is now available. Destroy all remaining mission targets inside." : (outdoor(*entry) ? "Defenders eliminated. Stand near the ancestral marker at the outdoor site for 20 uninterrupted seconds." : "Defenders eliminated. Stand near the command marker for 20 uninterrupted seconds."));
        return false;
    }
    if (entry->objective==SECURE) {
        if (!fieldTarget || !fieldTarget->getZone()) return false;
        ManagedReference<SceneObject*> marker=fieldTarget;
        ManagedReference<GroupObject*> group=owner->getGroup();
        auto eligible=[&](CreatureObject* player) {
            if (!player) return false;
            Locker playerLocker(player,_this.getReferenceUnsafeStaticCast());
            if (!current() || marker!=fieldTarget) return false;
            if (player!=owner && (!group || owner->getGroup()!=group || player->getGroup()!=group)) return false;
            return player->isOnline() && !player->isDead() && !player->isIncapacitated() &&
                player->getZone()==marker->getZone() && player->getParentID()==marker->getParentID() && marker->isInRange(player,6.f);
        };
        bool present=eligible(owner);
        if (!current()) return false;
        Vector<ManagedReference<CreatureObject*> > members;
        if (!present && group) {
            Locker groupLocker(group,_this.getReferenceUnsafeStaticCast());
            if (!current()) return false;
            if (owner->getGroup()==group)
                for (int i=0;i<group->getGroupSize();++i) members.add(group->getGroupMember(i));
        }
        for (int i=0;i<members.size() && !present;++i) present=eligible(members.get(i));
        if (!current()) return false;
        if (!present) { fieldTicks=0; return false; }
        if (fieldTicks<20) return false;
    } else if ((entry->objective==EQUIPMENT || entry->objective==RITUAL) && !targetsDead) return false;
    fieldPhase=CLEARING;fieldTicks=0;
    owner->sendSystemMessage("Operation complete. Loot now: this temporary site will be cleared in 15 seconds. Occupants will be safely extracted.");
    return false;
}
