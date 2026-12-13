#pragma once
#include <algorithm>
#include <cstdint>

// Pure policy shared by commands, pet progression, journal and regression tests.
// No pet template, identity, level, original HAM or trained command is rewritten.
namespace VluBeastmasterPolicy {
enum Role { UNTRAINED=0, GUARDIAN=1, RAVAGER=2, STALKER=3, VENOMOUS=4, SUPPORT=5 };
inline bool validRole(int role) { return role >= GUARDIAN && role <= SUPPORT; }
inline int bondLevel(int points) {
    if (points >= 2500) return 5;
    if (points >= 1200) return 4;
    if (points >= 500) return 3;
    if (points >= 150) return 2;
    return 1;
}
inline int addBond(int old, int award) {
    return std::min(2500, std::max(0, std::min(2500, old)) + std::max(0, std::min(25, award)));
}
inline int commandSlots(int points) { return 1 + (bondLevel(points) >= 3) + (bondLevel(points) >= 5); }
enum Training { ACCURACY=1, SPEED=2, RESOLVE=3, RECOVERY=4, SPECIALIST=5, EFFICIENCY=6 };
enum Doctrine { BALANCED=0, ALPHA=1, PACK=2 };
inline int trainingBudget(int points) { return commandSlots(points); }
inline bool validTraining(const int* ranks,int points) {
    int sum=0;
    for(int i=0;i<6;++i) { if(ranks[i]<0 || ranks[i]>3) return false; sum+=ranks[i]; }
    return sum<=trainingBudget(points);
}
inline bool doctrineEligible(int mode,int count,int used,int capacity,int largest,int countCap) {
    if(used<1 || capacity<1 || used>capacity || count<1 || count>countCap) return false;
    return mode==ALPHA ? count==1 : mode==PACK && count>=2 && count<=3 && largest<=35;
}
inline float rendResistance(float value,int stacks,bool pvp) {
    // Shared target cap; retain explicit immunity and vulnerabilities.
    return value>0.f && value<100.f ? value*(1.f-std::max(0,std::min(3,stacks))*(pvp?.02f:.03f)) : value;
}
inline int commandCost(int base,int efficiency) {
    return std::max(1,base*(100-10*std::max(0,std::min(3,efficiency)))/100);
}
inline int interception(int incoming, int petHealth, int remaining) {
    // Never kill the guardian or create damage through an invalid/negative pool.
    if (incoming<=0 || petHealth<=1 || remaining<=0) return 0;
    return std::max(0, std::min({incoming / 4, 2500, remaining, petHealth - 1}));
}
inline int recovery(int missing, int maximum, bool apex) {
    return std::max(0, std::min({missing, maximum / (apex ? 4 : 5), 30000}));
}
inline bool eligibleProgress(bool ownerPresent, bool legal, bool wild, int targetLevel,
                             int petLevel, bool alive, bool cooldownReady) {
    return ownerPresent && legal && wild && alive && cooldownReady &&
        targetLevel >= std::max(10, petLevel / 2);
}
}
