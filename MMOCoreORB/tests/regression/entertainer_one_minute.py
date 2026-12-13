#!/usr/bin/env python3
"""Run the real payout/calculation methods with isolated patron/buff fixtures.

This does not start a server or open databases. It tests timing, eligibility,
strength and replacement decisions; it does not simulate server locks/networking.
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'src/server/zone/objects/player/sessions/EntertainingSessionImplementation.cpp'


def block(source, marker):
    start = source.index(marker)
    opening = source.index('{', start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


FIXTURE = r'''
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <map>
#include <string>
using uint32 = uint32_t;
namespace Math { template<class T> T max(T a,T b){return std::max(a,b);}
template<class T> T min(T a,T b){return std::min(a,b);} }
template<class T> struct ManagedReference {
 T value; ManagedReference(T p=nullptr):value(p){} T get()const{return value;}
 T operator->()const{return value;} operator T()const{return value;}
};
template<class T,class U> T cast(U* p){return static_cast<T>(p);}
template<class T> uint32 hashName(const T& s){return std::hash<std::string>{}(s);}
#define STRING_HASHCODE(s) hashName(s)
namespace PerformanceType { enum {DANCE=1,MUSIC=2}; }
namespace PerformanceBuffType { enum {DANCE_MIND=1,MUSIC_FOCUS=2,MUSIC_WILLPOWER=3,MUSIC_COMBINED=4}; }
namespace FactionStatus { enum {OVERT=2}; }
struct Exception {};
struct Locker { template<class T> Locker(T){} };
struct BuildingObject {
 bool registered=true; uint32 faction=1;
 bool isPlayerRegisteredWithin(uint64_t)const{return registered;}
 uint32 getFaction()const{return faction;}
};
struct PlayerObject { uint64_t target=2; uint64_t getPerformanceBuffTarget()const{return target;} };
struct CreatureObject;
struct PerformanceBuff {
 uint32 crc; float strength; int duration,type;
 PerformanceBuff(CreatureObject*,uint32 c,float s,int d,int t):crc(c),strength(s),duration(d),type(t){}
 float getBuffStrength()const{return strength;}
};
struct CreatureObject {
 std::map<std::string,int> mods;
 std::map<uint32,PerformanceBuff*> buffs;
 PlayerObject player; bool playerValid=true,isPlayer=true,grouped=true;
 uint64_t id=2,group=1; uint32 faction=0; int status=0;
 BuildingObject* building=nullptr; int adds=0,messages=0;
 int getSkillMod(const char* s){return mods[s];}
 BuildingObject* getRootParent(){return building;}
 uint64_t getObjectID()const{return id;}
 uint32 getFaction()const{return faction;}
 int getFactionStatus()const{return status;}
 bool isPlayerCreature()const{return isPlayer;}
 PlayerObject* getPlayerObject(){return playerValid?&player:nullptr;}
 bool isGrouped()const{return grouped;}
 uint64_t getGroupID()const{return group;}
 void sendSystemMessage(const char*){++messages;}
 PerformanceBuff* getBuff(uint32 c){auto p=buffs.find(c);return p==buffs.end()?nullptr:p->second;}
 void addBuff(PerformanceBuff* p){auto old=getBuff(p->crc);delete old;buffs[p->crc]=p;++adds;}
 ~CreatureObject(){for(auto& b:buffs)delete b.second;}
};
static int clockSeconds=1000;
static int simulatedTime(int){return clockSeconds;}
#define time simulatedTime
struct EntertainingSessionImplementation {
 ManagedReference<CreatureObject*> entertainer;
 bool denied=false,allowed=true; int started=940,healingXp=0,strength=0;
 bool isInDenyServiceList(CreatureObject*){return denied;}
 bool canGiveEntertainBuff(){return allowed;}
 int getEntertainerBuffStartTime(CreatureObject*,int){return started;}
 int getEntertainerBuffStrength(CreatureObject*,int){return strength;}
 void setEntertainerBuffStrength(CreatureObject*,int,float s){strength=s;}
 void activateEntertainerBuff(CreatureObject*,int);
 void addEntertainerBuffStrength(CreatureObject*,int,float);
};
'''

CASES = r'''
int main(){
 const auto mind=STRING_HASHCODE("performance_enhance_dance_mind");
 const auto music=STRING_HASHCODE("performance_enhance_music_focus");
 int cases=0;
 for(int kind:{PerformanceType::DANCE,PerformanceType::MUSIC}){
  CreatureObject ent,patron; ent.mods["healing_dance_mind"]=125;ent.mods["healing_music_mind"]=160;
  EntertainingSessionImplementation s; s.entertainer=&ent;
  s.started=941;s.activateEntertainerBuff(&patron,kind);
  assert(patron.buffs.empty()&&patron.messages==1);++cases;
  s.started=0;s.activateEntertainerBuff(&patron,kind);assert(patron.buffs.empty());++cases;
  s.started=940;s.activateEntertainerBuff(&patron,kind);
  const float full=kind==PerformanceType::DANCE?1.25f:1.60f;
  assert(patron.buffs.size()==2);
  assert(patron.getBuff(mind)->type==PerformanceBuffType::DANCE_MIND);
  assert(patron.getBuff(music)->type==PerformanceBuffType::MUSIC_COMBINED);
  for(auto& b:patron.buffs){assert(b.second->duration==86400);assert(std::abs(b.second->strength-full)<0.0001f);}
  assert(s.strength==0&&s.healingXp==0);++cases; // payout independent of slow/no flourish buildup
  s.activateEntertainerBuff(&patron,kind);assert(patron.buffs.size()==2);++cases;
  ent.mods["healing_dance_mind"]=200;ent.mods["healing_music_mind"]=200;
  s.activateEntertainerBuff(&patron,kind);assert(patron.getBuff(mind)->strength==2.0f);++cases;
  ent.mods["healing_dance_mind"]=10;ent.mods["healing_music_mind"]=10;
  s.activateEntertainerBuff(&patron,kind);assert(patron.getBuff(mind)->strength==2.0f&&patron.getBuff(music)->strength==2.0f);++cases;
 }
 for(int guard=0;guard<7;++guard){
  CreatureObject ent,patron;ent.mods["healing_dance_mind"]=125;
  EntertainingSessionImplementation s;s.entertainer=&ent;
  if(guard==0)s.denied=true;
  if(guard==1)s.allowed=false;
  if(guard==2){ent.grouped=false;ent.player.target=99;}
  if(guard==3)ent.playerValid=false;
  if(guard==4)patron.isPlayer=false;
  if(guard==5)s.entertainer=nullptr;
  s.activateEntertainerBuff(&patron,guard==6?99:PerformanceType::DANCE);
  assert(patron.buffs.empty());++cases;
 }
 {
  CreatureObject ent,patron;ent.mods["healing_dance_mind"]=145;ent.mods["private_spec_entertainer"]=10;
  ent.mods["private_faction_buff_mind"]=20;BuildingObject building;ent.building=&building;
  EntertainingSessionImplementation s;s.entertainer=&ent;
  assert(getFullEntertainerBuffStrength(&ent,PerformanceType::DANCE)==155);++cases;
  ent.faction=1;ent.status=FactionStatus::OVERT;
  assert(getFullEntertainerBuffStrength(&ent,PerformanceType::DANCE)==175);++cases;
  building.registered=false;assert(getFullEntertainerBuffStrength(&ent,PerformanceType::DANCE)==155);++cases;
  for(int i=0;i<100;++i)s.addEntertainerBuffStrength(&patron,PerformanceType::DANCE,10);
  assert(s.strength==155&&s.healingXp==155);++cases;
  ent.mods["healing_dance_mind"]=100;s.addEntertainerBuffStrength(&patron,PerformanceType::DANCE,10);
  assert(s.strength==110&&s.healingXp==155);++cases;
 }
 {
  CreatureObject ent,patron;ent.mods["healing_dance_mind"]=125;ent.mods["healing_music_mind"]=160;
  EntertainingSessionImplementation s;s.entertainer=&ent;
  s.activateEntertainerBuff(&patron,PerformanceType::DANCE);
  s.activateEntertainerBuff(&patron,PerformanceType::MUSIC);
  assert(patron.buffs.size()==2&&std::abs(patron.getBuff(mind)->strength-1.6f)<0.0001f);++cases;
  delete patron.buffs[music];patron.buffs.erase(music);
  s.activateEntertainerBuff(&patron,PerformanceType::DANCE);
  assert(patron.buffs.size()==2&&std::abs(patron.getBuff(mind)->strength-1.6f)<0.0001f);
  assert(patron.getBuff(music)->strength==1.25f);++cases; // stronger Mind must not prevent filling music slot
 }
 std::cout<<"PASS: "<<cases<<" entertainer payout regression cases\n";
}
'''


def main():
    source = SOURCE.read_text()
    code = FIXTURE + block(source, 'namespace {')
    for method in ('addEntertainerBuffStrength', 'activateEntertainerBuff'):
        code += '\n' + block(source, 'void EntertainingSessionImplementation::' + method + '(')
    code += CASES
    with tempfile.TemporaryDirectory(prefix='vlu-entertainer-regression-') as directory:
        cpp = Path(directory) / 'test.cpp'
        binary = Path(directory) / 'test'
        cpp.write_text(code)
        subprocess.run(['g++', '-std=c++14', '-Wall', '-Wextra', '-Werror', str(cpp), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
