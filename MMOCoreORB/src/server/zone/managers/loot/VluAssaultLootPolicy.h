#pragma once
#include <array>
#include <string>
#include "server/zone/objects/mission/VluJediMasterAssault.h"

namespace VluAssaultLootPolicy {
static constexpr const char* ingredients[]={
    "ancient_jedaii_holocron_cube","ancient_jedaii_holocron_dode","ancient_jedaii_holocron_triangle"};
// One uniform [0,99] roll:85 empty,10 single,5 double. Independent of normal
// loot and its global multiplier. Second choice is a uniform offset [0,1]
// into the remaining shapes, never a duplicate of the first ingredient.
inline std::array<int,2> select(const std::string& npc,bool dead,bool owned,int roll,int first,int second) {
    if (!dead || owned || !VluJediMasterAssault::isBoss(npc) || roll<0 || roll>99 ||
            first<0 || first>2 || second<0 || second>1 || roll>=15) return {{-1,-1}};
    return {{first,roll<5 ? (first+1+second)%3 : -1}};
}
}
