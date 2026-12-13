#pragma once
#include "ForceAscendantFactionScenario.h"

// Interior coordinates copied from the player-accepted native depot and command
// bunker spawn blocks. No extrapolated side-wall/stair points.
namespace ForceAscendantFactionScenario {
// Classic selectable mission objective; never substitute decorative camp props.
static constexpr const char* bunkerObjectiveTemplate = "object/tangible/lair/base/objective_data_terminal.iff";

struct Point { int cell; float x,z,y; };
static const Point smallRooms[] = {
    {3,-.75f,.3f,1.5f},{3,.75f,.3f,1.5f},{3,-.75f,.3f,0},
    {3,.75f,.3f,0},{3,-.75f,.3f,-1.5f},{3,.75f,.3f,-1.5f},{3,0,.3f,-3}
};
static const Point rebelRooms[] = {
    {2,-5,.125f,0},{4,3,-6,12},{5,18,-6,12},{6,-12,-6,12},
    {8,3,-10,40},{9,13,-10,42},{11,-7,-10,42},{17,6,-10,77}
};
static const Point imperialRooms[] = {
    {2,-3,.25f,0},{3,3,.25f,-4},{5,-6,-6.75f,-4},{5,-6,-6.75f,-8},
    {6,-4,-6.767f,-15},{7,5,-6.75f,-6},{9,-7,-13.75f,-5},{9,2,-13.75f,-16}
};
static const Point outside[] = {
    {0,-1,0,-.55f},{0,1,0,-.55f},{0,-1,0,.55f},
    {0,1,0,.55f},{0,0,0,-1},{0,-1.15f,0,0},{0,1.15f,0,0}
};
inline Point exterior(const Entry& e,int index) {
    Point p=outside[index];
    float radius=e.layout==SMALL ? 18.f : 22.f;
    p.x*=radius; p.y*=radius;
    return p;
}
inline Point room(const Entry& e,int index,int count) {
    const Point* rooms=e.layout==SMALL ? smallRooms : e.layout==REBEL_LARGE ? rebelRooms : imperialRooms;
    const int available=e.layout==SMALL ? 7 : 8;
    return rooms[index==count-1 ? available-1 : index];
}
inline int exteriorCount(const Entry& e) {
    if (jedi(e)) return e.count;
    int beasts=0;
    for (int i=0;i<e.count;++i) {
        String name=e.roster[i];
        if (name.beginsWith("tamed_") || name=="imperial_probe_drone") ++beasts;
    }
    return Math::max(beasts,Math::max(3,e.count-(e.layout==SMALL ? 7 : 8)));
}
inline Point targetPoint(const Entry& e,int index) {
    if (outdoor(e)) { static const Point outdoorTargets[]={{0,-12,0,8},{0,12,0,8},{0,0,0,18}}; return outdoorTargets[index]; }
    if (e.layout==DARK_RITUAL) {
        static const Point ritual[]={{0,-12,0,12},{0,12,0,12},{0,0,0,-15}};
        return ritual[index];
    }
    if (e.layout==SMALL) {
        Point p=smallRooms[index==0 ? 0 : index==1 ? 3 : 6];
        p.z=.125265f; // Actual mainhall FLR; static objectives do not snap like NPCs.
        if (index==1) p.x=.5f; // Keep the terminal clear of the adjacent room mesh.
        return p;
    }
    return (e.layout==REBEL_LARGE ? rebelRooms : imperialRooms)[index==0 ? 1 : index==1 ? 4 : 7];
}
}
