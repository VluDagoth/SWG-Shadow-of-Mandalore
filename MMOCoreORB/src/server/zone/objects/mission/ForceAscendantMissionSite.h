#pragma once

#include "ForceAscendantMissionPlacement.h"
#include "ForceAscendantFieldMissionConfig.h"
#include "VluJediMasterAssault.h"
#include "server/zone/Zone.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/managers/collision/CollisionManager.h"

// Shared offer/activation validation. No reservations, object creation or
// persistent state mutations; never call with the scenario registry mutex held.
namespace ForceAscendantMissionSite {
// These stay ordinary creature lairs, never facility/group-slot scenarios.
inline bool eliteKrayt(const String& contract) {
    return contract=="vlu_krayt_adolescent_hunt_neutral_large" ||
        contract=="vlu_krayt_ancient_hunt_neutral_large";
}

inline bool jantaOutdoor(const String& contract) {
    const auto* entry=ForceAscendantRegularScenario::find(contract);
    return entry != nullptr && String(entry->original)=="additive_janta_war_council" &&
        entry->layout==ForceAscendantFactionScenario::REGULAR_OUTDOOR &&
        entry->style==ForceAscendantFactionScenario::STANDARD;
}

// Outdoor Jedi actors/props are individually grounded by their spawn helpers.
// They need clear, permitted terrain, not the level foundation of a bunker.
inline bool requiresLevelGround(const String& contract) {
    // Janta War Council uses the same individually grounded outdoor spawn path.
    // Keep the level-foundation rule for all other non-Jedi facilities.
    if (jantaOutdoor(contract)) return false;
    if (auto entry=ForceAscendantFactionScenario::find(contract))
        return !ForceAscendantFactionScenario::jedi(*entry);
    if (auto entry=ForceAscendantRegularScenario::find(contract)) {
        const String original=entry->original;
        if (ForceAscendantFactionScenario::outdoor(*entry) &&
                (original=="global_light_jedi_master_neutral_none" ||
                 original=="global_dark_jedi_master_neutral_none")) return false;
    }
    return true;
}

inline bool scenario(const String& contract) {
    if (VluJediMasterAssault::find(contract.toCharArray())) return true;
    if (ForceAscendantFieldMission::kind(contract)!=0 || ForceAscendantRegularScenario::demolition(contract)) return true;
    const String name=ForceAscendantMissionTiers::baseName(contract);
    for (const char* candidate : {
        "force_ascendant_rebel_weapons_depot_imperial_destroy",
        "force_ascendant_imperial_supply_depot_rebel_destroy",
        "force_ascendant_rebel_grounded_freighter_imperial_destroy",
        "force_ascendant_imperial_atat_rebel_destroy",
        "force_ascendant_rebel_command_bunker_imperial_destroy",
        "force_ascendant_imperial_command_bunker_rebel_destroy",
        "force_ascendant_rebel_elite_operations_bunker_imperial_destroy",
        "force_ascendant_imperial_elite_operations_bunker_rebel_destroy",
        "global_hutt_expeditionary_force_high_value_neutral_none",
        "global_black_sun_high_value_neutral_none",
        "global_death_watch_high_value_neutral_none",
        "force_ascendant_jawa_sandcrawler_neutral_destroy",
        "force_ascendant_jawa_warband_sandcrawler_neutral_destroy"})
        if (name==candidate) return true;
    return false;
}

inline float clearance(const String& contract,float configured) {
    if (auto entry=VluJediMasterAssault::find(contract.toCharArray())) return VluJediMasterAssault::clearance(*entry);
    if (auto entry=ForceAscendantFactionScenario::find(contract)) return ForceAscendantFactionScenario::clearance(*entry);
    if (contract=="global_hutt_expeditionary_force_high_value_neutral_none") return 60.f;
    if (contract=="global_death_watch_high_value_neutral_none") return 40.f;
    return ForceAscendantMissionPlacement::clearance(
        ForceAscendantFieldMission::kind(contract)==ForceAscendantFieldMission::RESEARCH,configured);
}

inline bool exit(Zone* zone,int kind,float x,float y,float& exitX,float& exitY,bool levelGround=true) {
    const float radius=kind==ForceAscendantFieldMission::RESEARCH ? 180.f :
        ForceAscendantFieldMission::isTrackedOperation(kind) ? 130.f : 65.f;
    return ForceAscendantMissionPlacement::findExit(x,y,radius,[&](float nx,float ny) {
        const float height=zone->getHeight(nx,ny);
        const Vector3 point(nx,ny,height);
        if (!zone->isWithinBoundaries(point) ||
            !zone->getPlanetManager()->isSpawningPermittedAt(nx,ny,8.f) ||
            CollisionManager::checkSphereCollision(point,8.f,zone)) return false;
        if (levelGround) {
            for (int dx=-6;dx<=6;dx+=6)
                for (int dy=-6;dy<=6;dy+=6)
                    if (fabs(zone->getHeight(nx+dx,ny+dy)-height)>2.f) return false;
        }
        return true;
    },exitX,exitY);
}

inline bool valid(Zone* zone,int kind,float size,float x,float y,float& exitX,float& exitY,bool levelGround=true) {
    if (zone==nullptr || !zone->isWithinBoundaries(Vector3(x,y,0))) return false;
    const Vector3 point(x,y,zone->getHeight(x,y));
    if (!zone->getPlanetManager()->isSpawningPermittedAt(x,y,size) ||
            CollisionManager::checkSphereCollision(point,size+25.f,zone)) return false;
    // New composite sites need a level whole footprint, not only a clear center.
    // Scope this added gate to this catalogue; accepted older scenarios stay exact.
    if (levelGround && ForceAscendantFieldMission::isTrackedOperation(kind)) {
        // The large bunker's underground rooms do not require flat surface
        // terrain above them. Cover its entrance; cover the whole outdoor camp.
        const float groundRadius=size==55.f ? 45.f : 20.f;
        for (float dx=-groundRadius; dx<=groundRadius; dx+=8.f)
            for (float dy=-groundRadius; dy<=groundRadius; dy+=8.f) {
                if (dx*dx+dy*dy>groundRadius*groundRadius) continue;
                if (fabs(zone->getHeight(x+dx,y+dy)-point.getZ())>1.f) return false;
            }
    }
    return kind==0 || exit(zone,kind,x,y,exitX,exitY,levelGround);
}

// Demolition remains native kind NONE, but its placement is never kind-zero unsafe.
inline bool valid(Zone* zone,const String& contract,float size,float x,float y,float& exitX,float& exitY) {
    const int kind=ForceAscendantFieldMission::kind(contract);
    if (!valid(zone,kind,size,x,y,exitX,exitY,requiresLevelGround(contract))) return false;
    return !(ForceAscendantRegularScenario::demolition(contract) || VluJediMasterAssault::find(contract.toCharArray())) || exit(zone,ForceAscendantFieldMission::FACTION_OPERATION,x,y,exitX,exitY);
}
inline bool exit(Zone* zone,const String& contract,float x,float y,float& exitX,float& exitY) {
    const int kind=(ForceAscendantRegularScenario::demolition(contract) || VluJediMasterAssault::find(contract.toCharArray())) ? ForceAscendantFieldMission::FACTION_OPERATION : ForceAscendantFieldMission::kind(contract);
    return exit(zone,kind,x,y,exitX,exitY,requiresLevelGround(contract));
}
}
