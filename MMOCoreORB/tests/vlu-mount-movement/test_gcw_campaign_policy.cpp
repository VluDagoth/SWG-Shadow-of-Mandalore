#include "server/zone/objects/creature/VluGcwCampaignPolicy.h"
#include <cassert>
#include <iostream>
int main() {
    using namespace VluGcwCampaignPolicy;
    std::string value,next;State state;
    for (uint64_t i=1;i<=20;++i) {
        assert(victory(value,20000,i,next));value=next;
        assert(decode(value,state) && state.points==int(i)*100);
        assert(victory(value,20000,i,next) && next==value);
    }
    assert(victory(value,20000,21,next) && next==value);
    assert(!victory(value,19999,21,next));
    assert(victory(value,20001,1,next));assert(decode(next,state) && state.points==2100 && state.victims.size()==1);
    assert(!victory("corrupt",20001,1,next));assert(!victory("",20001,0,next));
    for (const char* bad : {"1 01 0 0", "1 1 -1 0", "1 1 0 21", "1 1 0 2 7 7", "1 1 0 0 trailing", "1 1 0 0 "}) assert(!decode(bad,state));
    assert(rank(999)==0 && rank(1000)==1 && rank(5000)==2 && rank(15000)==3);
    assert(guildRank(99999)==0 && guildRank(100000)==1 && guildRank(500000)==2 && guildRank(1000000)==3);
    std::cout << "PASS: bounded per-faction campaign policy, daily distinct-account cap, canonical data and ranks\n";
}
