#pragma once
#include <algorithm>
#include <string>
namespace VluRecruiterUpgradePolicy {
inline std::string family(const std::string& kind) {
    for (const char* mode : {"breach","suppression","disruption","venom","breacher"})
        if (kind==std::string("weapon_mode_")+mode) return "weapon";
    for (const char* mode : {"protection","mobility","resolve"})
        if (kind==std::string("armor_mode_")+mode) return "armor";
    for (const char* mode : {"protection","mobility","cooling"})
        if (kind==std::string("walker_mode_")+mode) return "walker";
    for (const char* mode : {"assault","medic","engineer"})
        if (kind==std::string("hireling_mode_")+mode) return "hireling";
    return "";
}
inline std::string mode(const std::string& kind) {
    auto group=family(kind);return group.empty() ? "" : kind.substr(group.size()+6);
}
inline float protection(float value,const std::string& mode) {
    if (value<=0 || value>=100) return value;
    if (mode=="protection") return std::min(90.f,value+2.f);
    if (mode=="mobility") return std::max(0.f,value-5.f);
    return value;
}
inline float walkerSpeed(const std::string& mode) {
    return mode=="mobility" ? 1.25f : mode=="protection" ? .85f : 1.f;
}
inline int cannonCycle(int base,const std::string& mode) {
    return mode=="cooling" ? std::max(1800,base-300) : mode=="protection" ? base+300 : base;
}
}
