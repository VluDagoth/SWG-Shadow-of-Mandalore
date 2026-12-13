"""Compile the production completion function against isolated engine doubles.

No game services/database required. The function under test is extracted verbatim;
this checks routing, not a reimplementation of the completion condition.
Run: python3 tests/test_fs_crafting_completion.py
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / 'src/server/zone/objects/player/sessions/crafting/CraftingSessionImplementation.cpp').read_text()
start = source.index('void CraftingSessionImplementation::createPrototype(')
end = source.index('void CraftingSessionImplementation::startCreationTasks(', start)
method = source[start:end]
fixture = r'''
#include <cassert>
#include <cmath>
#include <string>
#include <iostream>
using String = std::string;
template<class T> using ManagedReference = T;
template<class T> using Reference = T;
template<class T> struct Handle { T value; T get() { return value; } };
struct Locker { template<class T> Locker(T) {} };
namespace IngredientSlot { enum {NOSCHEMATIC, PROTOTYPENOTFOUND, WEIRDFAILEDMESSAGE}; }
struct CreatureObject;
struct PlayerManager {
 int total = 0, calls = 0; String kind;
 void awardExperience(CreatureObject*, String t, int n, bool) { total += n; kind = t; ++calls; }
};
struct ZoneServer { PlayerManager pm; PlayerManager* getPlayerManager() { return &pm; } };
struct CreatureObject { ZoneServer zs; ZoneServer* getZoneServer() { return &zs; } };
struct DraftSchematic {
 String xpType = "crafting_clothing_general";
 String getXpType() { return xpType; } int getXpAmount() { return 100; }
};
struct ManufactureSchematic {
 bool assembled = true, completed = false; DraftSchematic draft;
 bool isAssembled() { return assembled; } bool isCompleted() { return completed; }
 void setCompleted() { completed = true; }
 DraftSchematic* getDraftSchematic() { return &draft; }
};
struct JediManager {
 int calls = 0; CreatureObject* last = nullptr;
 static JediManager* instance() { static JediManager j; return &j; }
 void notifyCustomCraftCompleted(CreatureObject* c) { ++calls; last = c; }
};
struct CraftingSessionImplementation {
 Handle<CreatureObject*> crafter;
 Handle<ManufactureSchematic*> manufactureSchematic;
 bool valid = true, practice = false;
 int tasks = 0, errors = 0;
 bool checkPrototype() { return valid; }
 void sendSlotMessage(int, int) { ++errors; }
 void closeCraftingWindow(int, bool) {}
 void startCreationTasks(int, bool p) { ++tasks; practice = p; }
 void cancelSession() {}
 void createPrototype(int, bool);
};
'''
tests = r'''
int main() {
 int cases = 0;
 for (const auto& type : {"crafting_clothing_general", "crafting_clothing_armor", "crafting_general", "crafting_weapons_general"}) {
  for (bool create : {false, true}) {
   CreatureObject p; ManufactureSchematic s; s.draft.xpType = type;
   CraftingSessionImplementation session{{&p}, {&s}};
   auto j = JediManager::instance(); j->calls = 0;
   session.createPrototype(1, create);
   assert(j->calls == 1 && j->last == &p && s.completed);
   assert(session.tasks == 1 && session.practice == !create);
   assert(p.zs.pm.calls == 1 && p.zs.pm.kind == type);
   assert(p.zs.pm.total == (create ? 100 : 105));
   session.createPrototype(1, create); // replay of completed request
   assert(j->calls == 1 && session.tasks == 1 && p.zs.pm.calls == 1);
   ++cases;
  }
 }
 for (int failure = 0; failure < 4; ++failure) {
  CreatureObject p; ManufactureSchematic s;
  CraftingSessionImplementation session{{&p}, {&s}};
  if (failure == 0) session.manufactureSchematic.value = nullptr;
  if (failure == 1) session.valid = false;
  if (failure == 2) s.assembled = false;
  if (failure == 3) s.completed = true;
  auto j = JediManager::instance(); j->calls = 0;
  session.createPrototype(1, false);
  assert(j->calls == 0 && p.zs.pm.calls == 0 && session.tasks == 0);
  ++cases;
 }
 std::cout << "PASS: " << cases << " production C++ craft routing cases (including tailoring/practice/replay/failures)\n";
}
'''
with tempfile.TemporaryDirectory(prefix='vlu-fs-craft-test-') as tmp:
    path = Path(tmp)
    (path / 'fixture.cpp').write_text(fixture + method + tests)
    subprocess.run(['c++', '-std=c++14', '-Wall', '-Wextra', '-Werror', str(path / 'fixture.cpp'), '-o', str(path / 'fixture')], check=True)
    subprocess.run([str(path / 'fixture')], check=True)

# Physical quest observers remain exclusive to actual item delivery, not practice.
task = (root / 'src/server/zone/objects/player/sessions/crafting/events/CreateObjectTask.h').read_text()
assert 'PROTOTYPECREATED' not in method.replace('// Do not emit PROTOTYPECREATED here: physical-item quests observe it.', '')
assert task.index('prototype == nullptr || practice') < task.index('ObserverEventType::PROTOTYPECREATED')
assert source.count('notifyCustomCraftCompleted(crafter)') == 1
print('PASS: physical-item quest observer and single FS completion call boundary')
