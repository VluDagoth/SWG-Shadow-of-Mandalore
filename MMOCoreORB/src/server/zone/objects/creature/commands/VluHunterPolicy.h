#pragma once
#include <algorithm>
#include <cstdint>
namespace VluHunterPolicy {
enum { PURSUER=1, ENFORCER=2, EXECUTIONER=3 };
inline int rank(std::int64_t rep) {
    return rep<0 || rep>10000 ? 0 : rep>=5000 ? 5 : rep>=2500 ? 4 : rep>=1000 ? 3 : rep>=250 ? 2 : 1;
}
inline int slots(int rank) { return rank<1 || rank>5 ? 0 : rank>=4 ? 4 : rank>=2 ? 3 : 2; }
inline int analysis(int value,std::int64_t last,std::int64_t now,bool sameTarget) {
    if (!sameTarget || last<=0 || now<last || now-last>30) return 0;
    return std::max(0,std::min(100,value)-static_cast<int>(std::max<std::int64_t>(0,now-last-10))*5);
}
inline int requiredRank(int technique) {
    return technique==7 ? 5 : technique==6 ? 3 : technique==2 || technique==3 ? 2 : 1;
}
inline int shield(int damage,int remaining) {
    return damage<=0 ? 0 : std::min(std::max(0,remaining),damage/2);
}
inline float penetration(float resistance,int analysis,bool executioner) {
    // Partial armor penetration, not immunity removal or flat damage inflation.
    if (resistance<=0 || resistance>=100) return resistance;
    const float fraction=.10f+.15f*std::max(0,std::min(100,analysis))/100.f+(executioner ? .05f : 0.f);
    return resistance*(1.f-fraction);
}
inline bool execution(int health,int maximum,int points) {
    return maximum>0 && health>0 && static_cast<double>(health)/maximum<=.35 && points==100;
}
inline int reputation(int current,int earned) {
    return current<0 || current>10000 || earned<0 || earned>100 ? -1 : std::min(10000,current+earned);
}
}
