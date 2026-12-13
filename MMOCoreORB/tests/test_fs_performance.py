"""Compile unmodified production reward methods against explicit engine doubles."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / 'src/server/zone/objects/player/sessions/EntertainingSessionImplementation.cpp').read_text()
method = source[source.index('void EntertainingSessionImplementation::awardEntertainerExperience()'):source.index('Vector<uint64> EntertainingSessionImplementation::getAudience()')]
bridge = (root / 'src/server/zone/managers/jedi/JediManager.cpp').read_text()
bridge = bridge[bridge.index('void JediManager::notifyCustomPerformance('):bridge.index('void JediManager::notifyCustomMissionCompleted(')]
fixture = r'''
#include <cassert>
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>
#include <iostream>
using String=std::string;
template<class T> using ManagedReference=T;
template<class T> using Reference=T;
template<class T> struct Handle { T value; T get() { return value; } };
struct Locker { template<class T> Locker(T,T) {} };
namespace Math { template<class T> T min(T a,T b) { return std::min(a,b); } template<class T> T max(T a,T b) { return std::max(a,b); } }
struct ArrayIndexOutOfBoundsException { String getMessage() { return "bounds"; } };
struct CreatureObject;
struct PlayerObject { int account=1; int getAccountID() { return account; } };
struct PlayerManager {
 std::vector<String> kinds; std::vector<int> amounts; bool capped=false;
 void awardExperience(CreatureObject*,String kind,int n,bool) { if(!capped) { kinds.push_back(kind); amounts.push_back(n); } }
};
struct ZoneServer { PlayerManager pm; PlayerManager* getPlayerManager() { return &pm; } };
struct GroupObject { std::vector<CreatureObject*> members; int getGroupSize() { return members.size(); } CreatureObject* getGroupMember(int i) { return members.at(i); } };
struct CreatureObject {
 bool player=true; PlayerObject ghost; bool ghostless=false; ZoneServer zs; GroupObject* group=nullptr;
 bool isPlayerCreature() { return player; } ZoneServer* getZoneServer() { return &zs; }
 PlayerObject* getPlayerObject() { return ghostless?nullptr:&ghost; }
 GroupObject* getGroup() { return group; } bool isEntertaining() { return true; }
 bool isInRange(CreatureObject*,float) { return true; } bool hasSkill(String) { return true; }
};
struct LuaFunction {
 int calls=0,amount=0; String type; std::vector<CreatureObject*> actors;
 LuaFunction& operator<<(CreatureObject* p) { actors.push_back(p); return *this; }
 LuaFunction& operator<<(const String& t) { type=t; return *this; }
 LuaFunction& operator<<(int n) { amount=n; return *this; }
 void callFunction() { ++calls; }
};
struct Lua { LuaFunction fn; String method;
 LuaFunction* createFunction(String table,String name,int results) { assert(table=="CustomJediUnlock" && results==0); method=name; fn.actors.clear(); return &fn; }
};
struct DirectorManager { Lua lua; static DirectorManager* instance() { static DirectorManager d; return &d; } Lua* getLuaInstance() { return &lua; } };
struct JediManager {
 static JediManager* instance() { static JediManager j; return &j; }
 void notifyCustomPerformance(CreatureObject*,const String&,int);
 void notifyCustomSupport(CreatureObject*,CreatureObject*,const String&,int);
};
struct Instrument { int getInstrumentType() { return 1; } };
struct Performance { int getBaseXp() { return 20; } int getFlourishXpMod() { return 6; } };
struct PerformanceManager { Performance p; bool valid=true; Performance* getDance(String) { return valid?&p:nullptr; } Performance* getSong(String,int) { return valid?&p:nullptr; } };
struct SkillManager { PerformanceManager pm; static SkillManager* instance() { static SkillManager s; return &s; } PerformanceManager* getPerformanceManager() { return &pm; } };
struct EntertainingSessionImplementation {
 Handle<CreatureObject*> entertainer; bool dancing=true,playingMusic=false,hasInstrument=true;
 String performanceName="test"; Instrument instrument;
 int flourishXp=60,oldFlourishXp=0,applauseCount=0,healingXp=0,flourishCount=1;
 Instrument* getInstrument(CreatureObject*) { return hasInstrument?&instrument:nullptr; }
 bool isDancing() { return dancing; } bool isPlayingMusic() { return playingMusic; }
 int getBandAudienceSize() { return 0; } void warning(String) {}
 void awardEntertainerExperience();
};
'''
tests = r'''
int main() {
 auto& lua=DirectorManager::instance()->lua; int cases=0;
 for(bool music:{false,true}) {
  for(bool capped:{false,true}) {
   CreatureObject p; p.zs.pm.capped=capped;
   EntertainingSessionImplementation s{}; s.entertainer.value=&p; s.dancing=!music; s.playingMusic=music;
   s.healingXp=25; lua.fn.calls=0;
   s.awardEntertainerExperience();
   assert(lua.fn.calls==1 && lua.method=="onPerformanceExperience");
   assert(lua.fn.type==(music?"music":"dance") && lua.fn.amount==80 && lua.fn.actors.at(0)==&p);
   if(!capped) assert(p.zs.pm.kinds.size()==2 && p.zs.pm.kinds[1]=="entertainer_healing");
   assert(s.flourishXp==0 && s.healingXp==0);
   ++cases;
  }
 }
 for(int invalid=0;invalid<5;++invalid) {
  CreatureObject p; EntertainingSessionImplementation s{}; s.entertainer.value=&p;
  if(invalid==0) p.player=false;
  if(invalid==1) s.flourishXp=0;
  if(invalid==2) {s.dancing=false;s.playingMusic=true;s.hasInstrument=false;}
  if(invalid==3) {s.dancing=false;s.playingMusic=false;}
  if(invalid==4) SkillManager::instance()->pm.valid=false;
  lua.fn.calls=0; s.healingXp=50; s.awardEntertainerExperience();
  assert(lua.fn.calls==0); SkillManager::instance()->pm.valid=true; ++cases;
 }
 CreatureObject p,target; target.ghost.account=2; auto j=JediManager::instance();
 lua.fn.calls=0;
 j->notifyCustomPerformance(nullptr,"dance",80);
 j->notifyCustomPerformance(&p,"entertainer_healing",80);
 j->notifyCustomPerformance(&p,"music",0);
 j->notifyCustomPerformance(&p,"music",-1);
 assert(lua.fn.calls==0); ++cases;
 j->notifyCustomSupport(&p,&target,"entertainer",100);
 j->notifyCustomSupport(&p,&target,"entertainer",100);
 assert(lua.fn.calls==2 && lua.method=="onSupportAction" && lua.fn.type=="entertainer" && lua.fn.amount==100);
 ++cases;
 j->notifyCustomSupport(&p,&p,"entertainer",100);
 j->notifyCustomSupport(&p,nullptr,"entertainer",100);
 j->notifyCustomSupport(&p,&target,"entertainer",0);
 target.ghost.account=1; j->notifyCustomSupport(&p,&target,"entertainer",100);
 target.ghost.account=2; target.player=false; j->notifyCustomSupport(&p,&target,"entertainer",100);
 target.player=true; target.ghostless=true; j->notifyCustomSupport(&p,&target,"entertainer",100);
 assert(lua.fn.calls==2); ++cases;
 std::cout<<"PASS: "<<cases<<" production C++ performance/support routing cases\n";
}
'''
with tempfile.TemporaryDirectory(prefix='vlu-fs-performance-') as tmp:
    path=Path(tmp)
    (path/'fixture.cpp').write_text(fixture+bridge+method+tests)
    subprocess.run(['c++','-std=c++14','-Wall','-Wextra','-Werror',str(path/'fixture.cpp'),'-o',str(path/'fixture')],check=True)
    subprocess.run([str(path/'fixture')],check=True)
