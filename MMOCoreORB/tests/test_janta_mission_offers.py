"""Production placement policy with synthetic terrain, not live player acceptance."""
from pathlib import Path
import os
import runpy
import subprocess
import tempfile

fixture = runpy.run_path(str(Path(__file__).with_name('test_jedi_mission_terrain.py')))
root, mission = fixture['root'], fixture['mission']
tests = r'''
int main() {
    using namespace ForceAscendantMissionPlacement;
    using namespace ForceAscendantMissionSite;
    const String contract="force_ascendant_janta_war_council_neutral_hard";
    assert(jantaOutdoor(contract));
    int total=0;
    for (float choice : {45.f,90.f,135.f,180.f,225.f,270.f,315.f,360.f}) {
        OfferSearch page;
        Zone z; z.slope=.08f; // The old flat-foundation rule rejects this ground.
        std::vector<std::pair<float,float>> sites;
        for (int i=0;i<24;++i) {
            float x=0,y=0;
            const bool found=searchOffers(137,-492,directionHeading(choice),true,
                [&](float nx,float ny) {
                    if (!inDirection(nx,ny,137,-492,choice)) return false;
                    return page.validate(nx,ny,35,ForceAscendantFieldMission::REGULAR_OPERATION,[&] {
                        float ex=0,ey=0;
                        return valid(&z,contract,35,nx,ny,ex,ey);
                    },requiresLevelGround(contract));
                },x,y);
            assert(found);
            assert(inDirection(x,y,137,-492,choice));
            const float distance=std::hypot(x-137,y+492);
            assert(distance>=899.99f && distance<=2400.01f);
            assert(meetsEncounterDistance(x,y,137,-492));
            for (auto old:sites) assert(std::hypot(x-old.first,y-old.second)>=249.99f);
            sites.emplace_back(x,y);page.accept(x,y);++total;
        }
        assert(page.remaining>=0 && !page.exhausted);
        // All in-sector terrain blocked: no wrong-direction or unsafe fallback.
        OfferSearch blocked;int checks=0;
        for(int i=0;i<24;++i) {
            float x=123,y=456;
            assert(!searchOffers(137,-492,directionHeading(choice),true,[&](float nx,float ny) {
                if(!inDirection(nx,ny,137,-492,choice))return false;
                return blocked.validate(nx,ny,35,7,[&]{++checks;return false;},false);
            },x,y));
            assert(x==123 && y==456);
        }
        assert(checks<=49 && checks>0 && blocked.remaining==OFFER_CHECK_BUDGET-checks);
    }
    // Valid space between old spokes must be considered, not skipped forever.
    float x=0,y=0;
    auto gap=[](float nx,float ny) {
        return inDirection(nx,ny,0,0,360) && nx>90 && nx<140 && ny>850 && ny<1000;
    };
    assert(!searchOffers(0,0,directionHeading(360),false,gap,x,y));
    assert(searchOffers(0,0,directionHeading(360),true,gap,x,y));
    // Every non-Janta catalogue preserves the exact previous candidate trace.
    std::vector<std::pair<float,float>> oldTrace,newTrace;
    searchRings(5,-7,.7f,{900,1050,1250,1500,2000},[&](float nx,float ny){oldTrace.emplace_back(nx,ny);return false;},x,y);
    searchOffers(5,-7,.7f,false,[&](float nx,float ny){newTrace.emplace_back(nx,ny);return false;},x,y);
    assert(oldTrace==newTrace);
    // Mixed pages cannot reuse an outdoor slope decision for a level facility.
    OfferSearch mixed;int calls=0;
    assert(mixed.validate(100,200,35,7,[&]{++calls;return true;},false));
    assert(!mixed.validate(100,200,35,7,[&]{++calls;return false;},true));
    assert(mixed.validate(100,200,35,7,[&]{assert(false);return false;},false));
    assert(calls==2);
    OfferSearch capped;
    for(int i=0;i<OFFER_CHECK_BUDGET;++i)
        assert(!capped.validate(float(i),0,35,7,[]{return false;},false));
    assert(!capped.validate(9999,0,35,7,[]{assert(false);return true;},false));
    assert(capped.remaining==0 && capped.exhausted);
    std::cout<<"PASS: "<<total<<" Janta offers in 8 directions; gaps, separation, cache policy, bounded work, blocked terrain and unchanged other searches\n";
}
'''
body = fixture['body']
if os.environ.get('VLU_JANTA_NEGATIVE_CONTROL'):
    body = body.replace('if (jantaOutdoor(contract)) return false;',
                        'if (jantaOutdoor(contract)) return true;')
with tempfile.TemporaryDirectory(prefix='vlu-janta-offers-') as tmp:
    cpp, binary = Path(tmp)/'test.cpp', Path(tmp)/'test'
    cpp.write_text(fixture['prefix']+body+tests)
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',
                    '-fsanitize=address,undefined','-fno-omit-frame-pointer',
                    '-I',str(mission),'-I',str(root/'src'),str(cpp),
                    str(root/'src/server/zone/managers/encounter/EncounterSiteLease.cpp'),
                    '-pthread','-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
