#ifndef VLU_GCW_CAMPAIGN_POLICY_H
#define VLU_GCW_CAMPAIGN_POLICY_H
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>
namespace VluGcwCampaignPolicy {
struct State { uint64_t day=0; int points=0; std::vector<uint64_t> victims; };
inline std::string encode(const State& state) {
    std::ostringstream out; out << "1 " << state.day << ' ' << state.points << ' ' << state.victims.size();
    for (auto id : state.victims) out << ' ' << id;
    return out.str();
}
inline bool decode(const std::string& text, State& state) {
    if (text.size()>1024) return false;
    std::istringstream in(text); unsigned version=0, count=0;
    State next;
    if (!(in>>version>>next.day>>next.points>>count) || version!=1 || next.day>10000000 ||
        next.points<0 || next.points>2000000000 || count>20) return false;
    for (unsigned i=0;i<count;++i) {
        uint64_t id=0;
        if (!(in>>id) || id==0 || std::find(next.victims.begin(),next.victims.end(),id)!=next.victims.end()) return false;
        next.victims.push_back(id);
    }
    if (encode(next)!=text) return false;
    state=next;return true;
}
inline bool victory(const std::string& old, uint64_t day, uint64_t opponentAccount, std::string& replacement) {
    State state;
    if (opponentAccount==0 || day>10000000 || (!old.empty() && !decode(old,state)) || state.day>day) return false;
    if (state.day<day) {state.day=day;state.victims.clear();}
    if (state.victims.size()>=20 || std::find(state.victims.begin(),state.victims.end(),opponentAccount)!=state.victims.end()) {
        replacement=old;return true;
    }
    state.victims.push_back(opponentAccount);state.points=std::min(2000000000,state.points+100);
    replacement=encode(state);return true;
}
inline int rank(int points) { return points>=15000 ? 3 : points>=5000 ? 2 : points>=1000 ? 1 : 0; }
inline int guildRank(int points) { return points>=1000000 ? 3 : points>=500000 ? 2 : points>=100000 ? 1 : 0; }
}
#endif
