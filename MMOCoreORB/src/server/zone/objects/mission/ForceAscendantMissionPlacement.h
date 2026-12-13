#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "server/zone/managers/encounter/EncounterSiteLease.h"

namespace ForceAscendantMissionPlacement {
// New outdoor destroy missions offer far enough away that the bounded
// activation adjustment cannot place the actual encounter inside 750 metres.
constexpr float MINIMUM_ENCOUNTER_DISTANCE = 750.f;
constexpr float MINIMUM_OFFER_DISTANCE = 900.f;
constexpr float MINIMUM_SEPARATION = 250.f;
constexpr int EXIT_CANDIDATES = 16;
constexpr float APPROACH_RADIUS = 128.f;
constexpr float MAX_RELOCATION = 1500.f;
constexpr int SEARCH_DIRECTIONS = 16;
constexpr int OFFER_CHECK_BUDGET = 512;
constexpr uint64_t RETRY_MS = 15000;

// A mounted character's parent is its speeder/creature, not a building cell.
// Permit only world-root mounts in the owner's zone; do not admit interiors,
// nested containers or unresolved parents. Used for both ENTER and retry paths.
template<class Owner>
bool outdoorApproachOwner(Owner* owner) {
    if (owner == nullptr) return false;
    if (owner->getParentID() == 0) return true;
    auto parent = owner->getParent().get();
    return parent != nullptr && (parent->isVehicleObject() || parent->isMount()) &&
        parent->getParentID() == 0 && parent->getZone() == owner->getZone();
}

// Same compass convention as the active direction radial. Zero means Any;
// North is explicitly 360, not zero. Eight choices divide the compass into
// 45-degree sectors. Direction is a constraint, not a search preference.
inline bool selectedDirection(float choice) {
    return std::isfinite(choice) && choice>=45.f && choice<=360.f && std::fmod(choice,45.f)==0.f;
}
inline float directionHeading(float choice) { return (choice+90.f)*(3.141592653589793f/180.f); }
inline bool inDirection(float x,float y,float originX,float originY,float choice) {
    if (choice==0.f) return true;
    if (!selectedDirection(choice)) return false;
    const float dx=x-originX,dy=y-originY;
    const float distance=std::hypot(dx,dy);
    if (!std::isfinite(distance) || distance<0.001f) return false;
    const float heading=directionHeading(choice);
    const float projection=dx*std::cos(heading)+dy*std::sin(heading);
    return projection>=distance*(0.9238795325f-0.000001f); // cos(22.5 degrees)
}

inline bool within(float x, float y, float cx, float cy, float radius) {
    const float dx=x-cx, dy=y-cy;
    return std::isfinite(dx) && std::isfinite(dy) && dx*dx+dy*dy <= radius*radius;
}

inline bool meetsEncounterDistance(float x, float y, float originX, float originY) {
    return std::hypot(x-originX,y-originY) >= MINIMUM_ENCOUNTER_DISTANCE;
}

// Preserve missions issued before the new placement floor. Those waypoints
// began at 500-700 metres and must not fail when their owner approaches them.
inline bool usesNewEncounterDistance(float offerX, float offerY, float originX, float originY) {
    return std::hypot(offerX-originX,offerY-originY) >= MINIMUM_OFFER_DISTANCE-0.01f;
}

// Visit distance bands nearest first, trying the preferred heading then both
// sides. Bounded sampling is not a proof that every square meter was searched.
template<class Validator>
bool searchRings(float x, float y, float heading, const std::vector<float>& radii,
                 Validator valid, float& outX, float& outY, int directions=SEARCH_DIRECTIONS) {
    for (float radius : radii) {
        const int count=radius==0 ? 1 : directions;
        for (int i=0;i<count;++i) {
            const int offset=i==0 ? 0 : ((i+1)/2)*(i%2 ? 1 : -1);
            const float angle=heading+offset*(6.283185307179586f/directions);
            const float nx=x+std::cos(angle)*radius, ny=y+std::sin(angle)*radius;
            if (!valid(nx,ny)) continue;
            outX=nx; outY=ny; return true;
        }
    }
    return false;
}

// Registered Janta outdoor and elite Krayt lair catalogues opt in. Sample between the old
// 22.5-degree spokes and extend the bounded search to 2.4km so a selected page
// has room for distinct sites. The caller still enforces direction and budget.
template<class Validator>
bool searchOffers(float x,float y,float heading,bool denseOutdoor,Validator valid,float& outX,float& outY) {
    if (denseOutdoor)
        return searchRings(x,y,heading,{900,1150,1400,1650,1900,2150,2400},valid,outX,outY,48);
    return searchRings(x,y,heading,{900,1050,1250,1500,2000},valid,outX,outY);
}

// Search locally first, then within an immutable accepted-site anchor. Caller
// validates the selected direction, terrain and collision at every candidate.
template<class Validator>
bool searchLairSite(float x,float y,float anchorX,float anchorY,float heading,
                     Validator valid,float& outX,float& outY) {
    auto bounded=[&](float nx,float ny) {
        return within(nx,ny,anchorX,anchorY,MAX_RELOCATION) && valid(nx,ny);
    };
    return searchRings(x,y,heading,{0,35,75,110,150},bounded,outX,outY) ||
        searchRings(anchorX,anchorY,heading,{0,150,300,500,750,1000,1250,1500},bounded,outX,outY);
}

// Compatibility entry point for existing elite-Krayt policy consumers.
template<class Validator>
bool searchKraytSite(float x,float y,float anchorX,float anchorY,float heading,
                     Validator valid,float& outX,float& outY) {
    return searchLairSite(x,y,anchorX,anchorY,heading,valid,outX,outY);
}

// A terminal page may ask for 24 identical contracts. Reuse its environmental
// results and distribute offered sites; never reserve actual world/group slots.
class OfferSearch {
    struct Check { float x,y,size; int kind; bool levelGround,valid; };
    std::vector<Check> checks;
    std::vector<std::pair<float,float>> offered;
public:
    int remaining=OFFER_CHECK_BUDGET;
    bool exhausted=false;
    template<class Validator>
    bool validate(float x,float y,float size,int kind,Validator valid,bool levelGround=true) {
        for (const auto& point : offered)
            if (within(x,y,point.first,point.second,MINIMUM_SEPARATION-0.01f)) return false;
        for (const auto& check : checks)
            if (check.x==x && check.y==y && check.size==size && check.kind==kind &&
                check.levelGround==levelGround) return check.valid;
        if (remaining==0) { exhausted=true; return false; }
        --remaining;
        bool result=valid();
        checks.push_back({x,y,size,kind,levelGround,result});
        return result;
    }
    void accept(float x,float y) { offered.emplace_back(x,y); }
};

// Physical clearance is not a mission-spacing reservation. The research
// bunker has a small above-ground entrance; its old 200m setting included
// the remote handoff and unnecessarily rejected surrounding terrain objects.
inline float clearance(bool research, float configured) {
    return research ? 80.f : configured;
}

// Caller holds the shared native scenario mutex. No scene pointers, database
// state or locks on another player's objective are retained here.
class Reservations {
public:
    bool available(uint64_t owner, const std::string& zone, float x, float y) const {
		return EncounterSiteLease::Registry::instance().available(
			EncounterSiteLease::Key::mission(owner), zone, x, y);
    }
    bool reserve(uint64_t owner, const std::string& zone, float x, float y) {
		return EncounterSiteLease::Registry::instance().acquire(
			EncounterSiteLease::Key::mission(owner), zone, x, y);
    }
    void release(uint64_t owner) {
		EncounterSiteLease::Registry::instance().release(
			EncounterSiteLease::Key::mission(owner));
    }
};

// Keep the accepted south-side exit first, then try bounded alternatives.
// Validation includes real terrain, water/POI/building checks and collision;
// this search never manufactures a fallback when every point is invalid.
template<class Validator>
bool findExit(float x, float y, float radius, Validator valid, float& outX, float& outY) {
    for (int i=0;i<EXIT_CANDIDATES;++i) {
        const float angle=i*(6.283185307179586f/EXIT_CANDIDATES);
        const float nx=x+std::sin(angle)*radius, ny=y-std::cos(angle)*radius;
        if (!valid(nx,ny)) continue;
        outX=nx; outY=ny;
        return true;
    }
    return false;
}
}
