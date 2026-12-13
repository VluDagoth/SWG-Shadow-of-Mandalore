"""Compile actual placement/config headers with deterministic world test doubles.

Run from any directory: python3 tests/test_jedi_mission_terrain.py
Only engine includes are replaced; all catalogue, classification, placement and
exit logic is the production source. This is not a live terrain/navmesh test.
"""
from pathlib import Path
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
mission = root / 'src/server/zone/objects/mission'
prefix = r'''
#include <array>
#include <cassert>
#include <cmath>
#include <string>
#include <iostream>
struct String : std::string {
    using std::string::string;
    String(const std::string& s) : std::string(s) {}
    static String valueOf(int n) { return std::to_string(n); }
    bool endsWith(const String& s) const {
        return size()>=s.size() && compare(size()-s.size(),s.size(),s)==0;
    }
};
#include "ForceAscendantMissionPlacement.h"
#include "ForceAscendantFieldMissionConfig.h"
struct Vector3 {
    float x,y,z;
    Vector3(float a,float b,float c):x(a),y(b),z(c){}
    float getZ() const { return z; }
};
struct PlanetManager {
    bool allowed=true, exitAllowed=true;
    bool isSpawningPermittedAt(float,float,float size) const {
        return allowed && (size!=8.f || exitAllowed);
    }
};
struct Zone {
    PlanetManager planet;
    float slope=0;
    bool bounded=true, collision=false, exitCollision=false;
    float getHeight(float x,float y) const { return slope*(x+y); }
    bool isWithinBoundaries(Vector3) const { return bounded; }
    PlanetManager* getPlanetManager() { return &planet; }
};
struct CollisionManager {
    static bool checkSphereCollision(Vector3,float r,Zone* z) {
        return z->collision || (r==8.f && z->exitCollision);
    }
};
'''
tests = r'''
int main() {
    using namespace ForceAscendantMissionSite;
    int faction=0, regular=0, janta=0, controls=0;
    auto check=[&](const auto& e,bool exempt) {
        String name=e.contract;
        assert(requiresLevelGround(name)==!exempt);
        Zone z;
        float x=0,y=0;
        const float size=clearance(name,55.f);
        assert(valid(&z,name,size,0,0,x,y));
        // Nonlevel footprint AND nonlevel exit: original rejects these sites.
        z.slope=0.5f;
        if (exempt) {
            assert(valid(&z,name,size,0,0,x,y));
            assert(exit(&z,name,0,0,x,y));
            // Separate exit gate must still reject obstacles/restricted areas.
            z.exitCollision=true; assert(!valid(&z,name,size,0,0,x,y));
            z.exitCollision=false; z.planet.exitAllowed=false;
            assert(!valid(&z,name,size,0,0,x,y));
            z.planet.exitAllowed=true;
        } else {
            if (ForceAscendantFieldMission::isTrackedOperation(ForceAscendantFieldMission::kind(name)))
                assert(!valid(&z,name,size,0,0,x,y));
            assert(!exit(&z,name,0,0,x,y));
            ++controls;
        }
        z.slope=0;
        z.collision=true; assert(!valid(&z,name,size,0,0,x,y));
        z.collision=false; z.bounded=false; assert(!valid(&z,name,size,0,0,x,y));
        z.bounded=true; z.planet.allowed=false; assert(!valid(&z,name,size,0,0,x,y));
        assert(!valid(nullptr,name,size,0,0,x,y));
    };
    for (const auto& e:ForceAscendantFactionScenario::entries) {
        bool exempt=ForceAscendantFactionScenario::jedi(e);
        if (exempt) ++faction;
        check(e,exempt);
    }
    for (const auto& e:ForceAscendantRegularScenario::entries) {
        bool exempt=String(e.original)=="global_light_jedi_master_neutral_none" ||
                    String(e.original)=="global_dark_jedi_master_neutral_none";
        if (exempt) ++regular;
        if (String(e.original)=="additive_janta_war_council") {
            assert(jantaOutdoor(e.contract));
            exempt=true; ++janta;
        } else assert(!jantaOutdoor(e.contract));
        check(e,exempt);
    }
    assert(faction==4 && regular==6);
    assert(janta==3);
    assert(!jantaOutdoor("force_ascendant_janta_war_council_neutral_unknown"));
    assert(!jantaOutdoor("dantooine_janta_hunter_neutral_none"));
    assert(requiresLevelGround("global_light_jedi_master_neutral_none"));
    assert(requiresLevelGround("global_dark_jedi_master_neutral_none"));
    assert(requiresLevelGround("unregistered_light_jedi_mission"));
    Zone z; z.slope=0.5f; float x=0,y=0;
    // Old kind-only API remains restrictive for existing callers.
    assert(!valid(&z,ForceAscendantFieldMission::FACTION_OPERATION,55,0,0,x,y));
    assert(!exit(&z,ForceAscendantFieldMission::FACTION_OPERATION,0,0,x,y));
    ForceAscendantMissionPlacement::Reservations reservations;
    assert(reservations.reserve(1,"dathomir",0,0));
    assert(!reservations.reserve(2,"dathomir",249,0));
    assert(reservations.reserve(2,"dathomir",250,0));
    std::cout<<"PASS: 4 faction + 6 regular Jedi + 3 Janta contracts, "<<controls
             <<" unchanged catalogue controls; slope/exit/bounds/permission/collision/spacing gates\n";
}
'''
source = (mission / 'ForceAscendantMissionSite.h').read_text()
if os.environ.get('VLU_TERRAIN_NEGATIVE_CONTROL'):
    # Restore original behavior while retaining the policy symbol for assertions.
    source = source.replace('requiresLevelGround(contract)))', 'true))')
    source = source.replace('exitX,exitY,requiresLevelGround(contract));', 'exitX,exitY,true);')
body = '\n'.join(line for line in source.splitlines()
                 if not line.startswith('#include') and line != '#pragma once')
with tempfile.TemporaryDirectory(prefix='vlu-jedi-terrain-test-') as tmp:
    cpp = Path(tmp) / 'test.cpp'
    binary = Path(tmp) / 'test'
    cpp.write_text(prefix + body + tests)
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',
                    '-fsanitize=address,undefined','-fno-omit-frame-pointer',
                    '-I',str(mission),'-I',str(root/'src'),str(cpp),
                    str(root/'src/server/zone/managers/encounter/EncounterSiteLease.cpp'),
                    '-pthread','-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
