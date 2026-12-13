#pragma once
#include <array>
#include <string>

// Exact new contracts only. Existing Master/elite bunker contracts stay intact.
namespace VluJediMasterAssault {
constexpr int MASTER_COUNT=15;
constexpr int DEFENDER_COUNT=16;
constexpr int CREDIT_REWARD=500000;
struct Point { int cell; float x,z,y; };
struct Definition {
    const char* contract;
    const char* key;
    const char* label;
    const char* master;
    bool dark;
    std::array<const char*,3> bosses;
};
static const Definition definitions[]={
    {"vlu_jedi_master_assault_light_imperial_destroy","light_assault",
     "Jedi Master Assault (Light)","force_ascendant_mission_light_jedi_master",false,
     {{"vlu_master_assault_light_boss_seran","vlu_master_assault_light_boss_talia","vlu_master_assault_light_boss_daren"}}},
    {"vlu_jedi_master_assault_dark_rebel_destroy","dark_assault",
     "Jedi Master Assault (Dark)","force_ascendant_mission_dark_jedi_master",true,
     {{"vlu_master_assault_dark_boss_varek","vlu_master_assault_dark_boss_nira","vlu_master_assault_dark_boss_kael"}}},
};
inline const Definition* find(const std::string& name) {
    for (const auto& entry:definitions) if (name==entry.contract) return &entry;
    return nullptr;
}
inline const char* featured(bool dark,int slot) {
    return slot==2 ? definitions[dark ? 1:0].contract : "";
}
inline bool isBoss(const std::string& name) {
    for (const auto& entry:definitions) for (const auto boss:entry.bosses)
        if (name==boss) return true;
    return false;
}
// Player-accepted large-bunker floor points, with added positions floor-tested
// against the same POB/FLOR cells. Last position is the named boss, near the
// existing wall terminal; all coordinates are cell-local x/height/y.
static const std::array<Point,DEFENDER_COUNT> lightPoints={{
    {2,-5,.125f,0},{4,3,-6,12},{5,18,-6,12},{6,-12,-6,12},
    {8,3,-10,40},{9,13,-10,42},{11,-7,-10,42},{13,-16,-10,56},
    {14,22,-10,56},{14,22,-10,68},{17,6,-10,77},{17,0,-10,74},
    {17,6,-10,72},{18,3,-10,56},{17,-4,-10,77},{17,2,-10,78.5f},
}};
static const std::array<Point,DEFENDER_COUNT> darkPoints={{
    {2,-3,.25f,0},{3,3,.25f,-4},{5,-6,-6.75f,-4},{5,-6,-6.75f,-8},
    {5,-3,-6.75f,-4},{6,-4,-6.767f,-15},{6,3,-6.767f,-15},{6,-1,-6.767f,-15},
    {7,5,-6.75f,-6},{7,5,-6.75f,-2},{9,-7,-13.75f,-5},{9,-2,-13.75f,-5},
    {9,-7,-13.75f,-13},{9,-2,-13.75f,-13},{9,2,-13.75f,-16},{9,1,-13.75f,-13.5f},
}};
inline const std::array<Point,DEFENDER_COUNT>& points(const Definition& entry) {
    return entry.dark ? darkPoints : lightPoints;
}
inline const char* mobile(const Definition& entry,int index,int bossChoice) {
    if (index<0 || index>=DEFENDER_COUNT || bossChoice<0 || bossChoice>=3) return "";
    return index<MASTER_COUNT ? entry.master : entry.bosses[bossChoice];
}
inline float clearance(const Definition& entry) { return entry.dark ? 50.f : 100.f; }
}
