#include "gtest/gtest.h"
#include <algorithm>
#include <vector>
#include <map>
#include <set>
#include <limits>
#include "engine/engine.h"
#include "server/zone/objects/mission/ForceAscendantFactionLayout.h"
#include "server/zone/objects/mission/ForceAscendantFieldMissionConfig.h"
#include "server/zone/objects/mission/DestroyMissionObjective.h"
#include "conf/ConfigManager.h"
#include "templates/manager/TemplateManager.h"
#include "templates/SharedObjectTemplate.h"
#include "templates/SharedTangibleObjectTemplate.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "templates/appearance/PortalLayout.h"
#include "server/zone/objects/mission/ForceAscendantMissionPlacement.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/managers/creature/CreatureTemplateManager.h"
#include "templates/params/creature/CreatureFlag.h"
#include "templates/params/OptionBitmask.h"

using namespace ForceAscendantFieldMission;

TEST(ForceAscendantFieldMissionTest, FactionCatalogueIsExactAndDoesNotConvertWorldLairs) {
    using namespace ForceAscendantFactionScenario;
    std::set<std::string> names, originals, labels;
    int jediCount=0;
    for (const auto& entry : ForceAscendantFactionScenario::entries) {
        EXPECT_TRUE(names.insert(entry.contract).second);
        EXPECT_TRUE(originals.insert(entry.original).second);
        EXPECT_TRUE(labels.insert(entry.label).second);
        EXPECT_EQ(FACTION_OPERATION,kind(entry.contract));
        EXPECT_EQ(ForceAscendantFieldMission::NONE,kind(entry.original));
        EXPECT_FALSE(ForceAscendantMissionSite::scenario(entry.original));
        EXPECT_EQ(nullptr,find(String(entry.contract)+"_other"));
        EXPECT_EQ(String(entry.original),original(entry.contract));
        EXPECT_EQ(String(entry.contract),replacement(entry.original));
        ManagedReference<DestroyMissionObjective*> objective=new DestroyMissionObjective(static_cast<MissionObject*>(nullptr));
        Locker locker(objective);
        objective->setLairTemplateToSpawn(entry.contract);
        EXPECT_TRUE(objective->isForceAscendantDestroyScenario());
        objective->tickForceAscendantFieldMission(999);
        EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
        EXPECT_GE(entry.count,3); EXPECT_LE(entry.count,15);
        if (jedi(entry)) { ++jediCount; EXPECT_EQ(3,entry.count); }
    }
    EXPECT_EQ(55u,names.size()); EXPECT_EQ(4,jediCount);
    EXPECT_EQ(String("global_hutt_expeditionary_force_high_value_neutral_none"),replacement("global_hutt_expeditionary_force_high_value_neutral_none"));
}

TEST(ForceAscendantFieldMissionTest, FactionLayoutsHaveBoundedSlotsAndKeepBeastsOutside) {
    using namespace ForceAscendantFactionScenario;
    for (const auto& entry : ForceAscendantFactionScenario::entries) {
        if (jedi(entry)) continue;
        const int n=exteriorCount(entry), inside=entry.count-n;
        ASSERT_GE(n,3); ASSERT_LE(n,7); ASSERT_GT(inside,0);
        ASSERT_LE(inside,entry.layout==SMALL ? 7 : 8);
        for (int i=0;i<entry.count;++i) {
            String mobile=entry.roster[i];
            if (mobile.beginsWith("tamed_") || mobile=="imperial_probe_drone") { EXPECT_LT(i,n); }
            if (i<n) { auto p=exterior(entry,i); EXPECT_EQ(0,p.cell); continue; }
            auto p=ForceAscendantFactionScenario::room(entry,i-n,inside);
            EXPECT_GT(p.cell,0); EXPECT_TRUE(std::isfinite(p.x+p.y+p.z));
            std::cout << "FACTION_FLOOR " << entry.layout << " " << p.cell << " " << p.x << " " << p.z << " " << p.y << std::endl;
        }
        for (int i=0;i<3;++i) {
            auto p=targetPoint(entry,i);
            std::cout << "FACTION_FLOOR " << entry.layout << " " << p.cell << " " << p.x << " " << p.z << " " << p.y << std::endl;
        }
    }
}

TEST(ForceAscendantFieldMissionTest, FactionRosterLoadsAttackableMobilesAndBothMasterBoosts) {
    ConfigManager::instance()->loadConfigData();
    auto objects=TemplateManager::instance();
    if (objects->loadedTemplatesCount==0) objects->loadLuaTemplates();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    for (const auto& entry : ForceAscendantFactionScenario::entries) {
        auto lair=manager->getLairTemplate(String(entry.contract).hashCode());
        ASSERT_NE(nullptr,lair);
        for (int difficulty=0;difficulty<5;++difficulty) {
            auto preview=objects->getTemplate(lair->getMissionBuilding(difficulty).hashCode());
            ASSERT_NE(nullptr,preview) << entry.contract;
            EXPECT_TRUE(preview->isSharedTangibleObjectTemplate()) << entry.contract;
        }
        for (int i=0;i<entry.count;++i) {
            auto npc=manager->getTemplate(String(entry.roster[i]));
            ASSERT_NE(nullptr,npc) << entry.roster[i];
            EXPECT_NE(0u,npc->getPvpBitmask() & CreatureFlag::ATTACKABLE) << entry.roster[i];
            EXPECT_GT(npc->getTemplates().size(),0) << entry.roster[i];
            for (int j=0;j<npc->getTemplates().size();++j) {
                auto object=objects->getTemplate(npc->getTemplates().get(j).hashCode());
                ASSERT_NE(nullptr,object);
                std::cout << "FACTION_NPC_ASSET " << object->getClientTemplateFileName().toCharArray() << std::endl;
            }
        }
    }
    for (const char* side : {"light","dark"}) {
        auto master=manager->getTemplate(String("force_ascendant_mission_")+side+"_jedi_master");
        auto donor=manager->getTemplate(String(side)+"_jedi_master");
        auto knight=manager->getTemplate(String(side)+"_jedi_knight");
        ASSERT_NE(nullptr,master); ASSERT_NE(nullptr,donor); ASSERT_NE(nullptr,knight);
        EXPECT_EQ(350,master->getLevel()); EXPECT_GT(master->getLevel(),knight->getLevel());
        EXPECT_EQ(417300,master->getBaseHAM()); EXPECT_EQ(509600,master->getBaseHAMmax());
        EXPECT_FLOAT_EQ(17280,master->getDamageMin()); EXPECT_FLOAT_EQ(31776,master->getDamageMax());
        EXPECT_GT(master->getDamageMin(),knight->getDamageMin()); EXPECT_GT(master->getDamageMax(),knight->getDamageMax());
        EXPECT_EQ(donor->getConversationTemplate(),master->getConversationTemplate());
        EXPECT_EQ(donor->getWeapons().size(),master->getWeapons().size());
        ASSERT_EQ(donor->getTemplates().size(),master->getTemplates().size());
        for (int j=0;j<master->getTemplates().size();++j) EXPECT_EQ(donor->getTemplates().get(j),master->getTemplates().get(j));
    }
}

TEST(ForceAscendantFieldMissionTest, RegularCatalogueKeepsNativeDemolitionAndOutdoorContractsExact) {
    using namespace ForceAscendantRegularScenario;
    std::map<std::string,int> families;
    std::set<std::string> contracts;
    int ordinary=0, janta=0, demolitions=0, outdoors=0;
    for (const auto& entry : ForceAscendantRegularScenario::entries) {
        ASSERT_TRUE(contracts.insert(entry.contract).second) << entry.contract;
        ++families[entry.original];
        const bool demo=entry.style==DEMOLITION;
        EXPECT_EQ(demo ? ForceAscendantFieldMission::NONE : ForceAscendantFieldMission::REGULAR_OPERATION,kind(entry.contract)) << entry.contract;
        EXPECT_TRUE(ForceAscendantMissionSite::scenario(entry.contract)) << entry.contract;
        EXPECT_EQ(&entry,ForceAscendantRegularScenario::find(entry.contract));
        EXPECT_EQ(nullptr,ForceAscendantRegularScenario::find(String(entry.contract)+"_other"));
        ManagedReference<DestroyMissionObjective*> objective=new DestroyMissionObjective(static_cast<MissionObject*>(nullptr));
        Locker locker(objective);
        objective->setLairTemplateToSpawn(entry.contract);
        EXPECT_TRUE(objective->isForceAscendantDestroyScenario()) << entry.contract;
        EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
        EXPECT_GE(entry.count,9); EXPECT_LE(entry.count,15);
        int leaderCount=0;
        for (int i=0;i<entry.count;++i) {
            ASSERT_FALSE(String(entry.roster[i]).isEmpty()) << entry.contract << " role " << i;
            if (String(entry.roster[i]).endsWith("_5")) ++leaderCount;
        }
        EXPECT_EQ(1,leaderCount) << entry.contract;
        EXPECT_TRUE(String(entry.roster[entry.count-1]).endsWith("_5")) << entry.contract;
        if (demo) { ++demolitions; EXPECT_TRUE(ForceAscendantRegularScenario::demolition(entry.contract)); }
        if (ForceAscendantFactionScenario::outdoor(entry)) {
            ++outdoors;
            EXPECT_FALSE(ForceAscendantFactionScenario::jedi(entry));
            for (int i=0;i<3;++i) {
                auto point=ForceAscendantFactionScenario::targetPoint(entry,i);
                EXPECT_EQ(0,point.cell) << entry.contract;
                EXPECT_TRUE(std::isfinite(point.x+point.y+point.z));
            }
        }
        if (String(entry.original)=="additive_janta_war_council") ++janta;
        else ++ordinary;
    }
    EXPECT_EQ(303u,contracts.size());
    EXPECT_EQ(300,ordinary); EXPECT_EQ(3,janta);
    EXPECT_EQ(101u,families.size());
    EXPECT_EQ(3,families["additive_janta_war_council"]);
    for (const auto& family : families) EXPECT_EQ(3,family.second) << family.first;
    EXPECT_GT(demolitions,0); EXPECT_GT(outdoors,0);
    const auto* geo=ForceAscendantRegularScenario::replacement("yavin4_geonosian_warrior_strike_team_neutral_none");
    ASSERT_NE(nullptr,geo); EXPECT_TRUE(String(geo->contract).endsWith("_hard"));
    EXPECT_EQ(ForceAscendantFactionScenario::IMPERIAL_LARGE,geo->layout); EXPECT_EQ(ForceAscendantFactionScenario::EQUIPMENT,geo->objective);
    for (const char* name : {"dantooine_janta_hunter_neutral_none", "dantooine_janta_scout_neutral_none", "dantooine_janta_shaman_camp_neutral_medium_theater"})
        EXPECT_EQ(nullptr,ForceAscendantRegularScenario::find(name));
}

TEST(ForceAscendantFieldMissionTest, RegularRostersAndJantaPreviewsLoadRealAttackableTemplates) {
    ConfigManager::instance()->loadConfigData();
    auto objects=TemplateManager::instance();
    if (objects->loadedTemplatesCount==0) objects->loadLuaTemplates();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    std::set<std::string> mobiles;
    for (const auto& entry : ForceAscendantRegularScenario::entries) {
        auto lair=manager->getLairTemplate(String(entry.contract).hashCode());
        ASSERT_NE(nullptr,lair) << entry.contract;
        EXPECT_EQ(entry.count,lair->getSpawnLimit()) << entry.contract;
        for (int index=0;index<entry.count;++index) {
            String name=String(entry.roster[index]);
            mobiles.insert(name);
            EXPECT_TRUE(lair->getMobiles()->contains(name)) << entry.contract << " " << name.toCharArray();
        }
    }
    EXPECT_EQ(1515u,mobiles.size());
    for (const auto& name : mobiles) {
        auto npc=manager->getTemplate(String(name));
        ASSERT_NE(nullptr,npc) << name;
        EXPECT_NE(0u,npc->getPvpBitmask() & CreatureFlag::ATTACKABLE) << name;
        EXPECT_NE(0u,npc->getOptionsBitmask() & OptionBitmask::AIENABLED) << name;
        EXPECT_EQ(0u,npc->getConversationTemplate()) << name;
        const bool missionMaster=String(name).endsWith("_hard_5") && (String(name).beginsWith("fa_regular_global_light_jedi_master") || String(name).beginsWith("fa_regular_global_dark_jedi_master"));
        if (!missionMaster) { EXPECT_EQ(npc->getLevel()*80,npc->getBaseXp()) << name; }
        ASSERT_GT(npc->getTemplates().size(),0) << name;
        for (int skin=0;skin<npc->getTemplates().size();++skin) {
            auto object=objects->getTemplate(npc->getTemplates().get(skin).hashCode());
            ASSERT_NE(nullptr,object) << name;
            EXPECT_FALSE(object->getClientTemplateFileName().isEmpty()) << name;
        }
    }
    for (const char* side : {"light","dark"}) {
        auto master=manager->getTemplate(String("fa_regular_global_")+side+"_jedi_master_neutral_none_hard_5");
        ASSERT_NE(nullptr,master);
        EXPECT_EQ(350,master->getLevel());
        EXPECT_EQ(417300,master->getBaseHAM()); EXPECT_EQ(509600,master->getBaseHAMmax());
        EXPECT_FLOAT_EQ(17280,master->getDamageMin()); EXPECT_FLOAT_EQ(31776,master->getDamageMax());
    }
}

TEST(ForceAscendantFieldMissionTest, OrdinaryForceDerivativesCannotInheritMasterLoot) {
    ConfigManager::instance()->loadConfigData();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    auto signature=[](auto npc) {
        std::vector<std::string> result;
        auto collections=npc->getLootGroups();
        for (int i=0;i<collections->count();++i) {
            auto groups=collections->get(i)->getLootGroups();
            for (int j=0;j<groups->count();++j) {
                auto group=groups->get(j);
                result.push_back(std::string(group->getLootGroupName().toCharArray())+":"+std::to_string(group->getLootChance()));
            }
        }
        std::sort(result.begin(),result.end());
        return result;
    };
    auto ordinary=manager->getTemplate(String("mercenary_aggro"));
    ASSERT_NE(nullptr,ordinary);
    const auto expected=signature(ordinary);
    ASSERT_FALSE(expected.empty());
    for (const char* side : {"light","dark"}) for (const char* tier : {"low","medium","hard"}) {
        const int roles=String(tier)=="hard" ? 4 : 5;
        for (int role=1;role<=roles;++role) {
            String name=String("fa_regular_global_")+side+"_jedi_master_neutral_none_"+tier+"_"+String::valueOf(role);
            auto npc=manager->getTemplate(name);
            ASSERT_NE(nullptr,npc) << name.toCharArray();
            EXPECT_EQ(expected,signature(npc)) << name.toCharArray();
            EXPECT_EQ(npc->getLevel()*80,npc->getBaseXp()) << name.toCharArray();
            if (String(tier)=="low") {
                EXPECT_GE(npc->getChanceHit(),.5f) << name.toCharArray();
                EXPECT_LE(npc->getChanceHit(),.75f) << name.toCharArray();
                EXPECT_LE(npc->getArmor(),1) << name.toCharArray();
                for (float resist : {npc->getKinetic(),npc->getEnergy(),npc->getElectricity(),npc->getStun(),npc->getBlast(),npc->getHeat(),npc->getCold(),npc->getAcid()})
                    EXPECT_LE(resist,20.f) << name.toCharArray();
            } else {
                const int stats[][4]={{50,65,1,25},{60,75,1,30},{65,85,1,30},{70,100,1,35},{80,120,2,40},
                                      {120,500,2,45},{160,800,2,50},{200,1200,2,60},{250,1600,2,70}};
                const int index=(String(tier)=="medium" ? 0 : 5)+(role-1);
                EXPECT_FLOAT_EQ(stats[index][1]/100.f,npc->getChanceHit()) << name.toCharArray();
                EXPECT_EQ(stats[index][2],npc->getArmor()) << name.toCharArray();
                for (float resist : {npc->getKinetic(),npc->getEnergy(),npc->getElectricity(),npc->getStun(),npc->getBlast(),npc->getHeat(),npc->getCold(),npc->getAcid()})
                    EXPECT_FLOAT_EQ(stats[index][3],resist) << name.toCharArray();
            }
        }
    }
    for (const char* side : {"light","dark"}) {
        auto master=manager->getTemplate(String("fa_regular_global_")+side+"_jedi_master_neutral_none_hard_5");
        ASSERT_NE(nullptr,master);
        EXPECT_EQ(27849,master->getBaseXp()); EXPECT_FLOAT_EQ(27.25f,master->getChanceHit()); EXPECT_EQ(3,master->getArmor());
        for (float resist : {master->getKinetic(),master->getEnergy(),master->getElectricity(),master->getStun(),master->getBlast(),master->getHeat(),master->getCold(),master->getAcid()})
            EXPECT_FLOAT_EQ(90.f,resist);
        EXPECT_FLOAT_EQ(-1.f,master->getLightSaber());
    }
}

TEST(ForceAscendantFieldMissionTest, AdditiveJantaUseAuthoredTierCombatProfiles) {
    ConfigManager::instance()->loadConfigData();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    const char* tiers[]={"low","medium","hard"};
    const int levels[][5]={{20,25,30,38,48},{50,60,65,70,80},{120,155,190,235,300}};
    const int chance[][5]={{50,55,60,65,75},{65,75,85,100,120},{500,800,1200,1600,2000}};
    const int armor[][5]={{0,0,1,1,1},{1,1,1,1,2},{2,2,2,2,2}};
    const int resist[][5]={{0,5,10,15,20},{25,30,30,35,40},{45,50,60,70,75}};
    for (int tier=0;tier<3;++tier) for (int role=0;role<5;++role) {
        String name=String("fa_janta_war_council_")+tiers[tier]+"_"+String::valueOf(role+1);
        auto npc=manager->getTemplate(name);
        ASSERT_NE(nullptr,npc) << name.toCharArray();
        EXPECT_EQ(levels[tier][role],npc->getLevel()) << name.toCharArray();
        EXPECT_EQ(levels[tier][role]*80,npc->getBaseXp()) << name.toCharArray();
        EXPECT_FLOAT_EQ(chance[tier][role]/100.f,npc->getChanceHit()) << name.toCharArray();
        EXPECT_EQ(armor[tier][role],npc->getArmor()) << name.toCharArray();
        for (float value : {npc->getKinetic(),npc->getEnergy(),npc->getElectricity(),npc->getStun(),npc->getBlast(),npc->getHeat(),npc->getCold(),npc->getAcid()})
            EXPECT_FLOAT_EQ(resist[tier][role],value) << name.toCharArray();
    }
}

TEST(ForceAscendantFieldMissionTest, AdditiveSpecialTiersUseTheirRealTierRosters) {
    ConfigManager::instance()->loadConfigData();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    const char* families[]={"hutt","black_sun","death_watch"};
    const char* contracts[][3]={{"global_hutt_expeditionary_force_high_value_neutral_none_low","global_hutt_expeditionary_force_high_value_neutral_none_medium","global_hutt_expeditionary_force_high_value_neutral_none_hard"},{"global_black_sun_high_value_neutral_none_low","global_black_sun_high_value_neutral_none_medium","global_black_sun_high_value_neutral_none_hard"},{"global_death_watch_high_value_neutral_none_low","global_death_watch_high_value_neutral_none_medium","global_death_watch_high_value_neutral_none_hard"}};
    const int levels[][5]={{20,25,30,38,48},{50,60,65,70,80},{120,155,190,235,300}};
    const int chance[][5]={{50,55,60,65,75},{65,75,85,100,120},{500,800,1200,1600,2000}};
    const int armor[][5]={{0,0,1,1,1},{1,1,1,1,2},{2,2,2,2,2}};
    const int resist[][5]={{0,5,10,15,20},{25,30,30,35,40},{45,50,60,70,75}};
    for (int family=0;family<3;++family) for (int tierIndex=0;tierIndex<3;++tierIndex) {
        auto tier=ForceAscendantMissionTiers::find(contracts[family][tierIndex]);
        ASSERT_NE(nullptr,tier);
        EXPECT_TRUE(String(tier->roster).beginsWith(String("fa_tier_")+families[family]+"_"));
        EXPECT_TRUE(ForceAscendantMissionSite::scenario(tier->name));
        EXPECT_EQ(ForceAscendantFieldMission::NONE,ForceAscendantFieldMission::kind(tier->name));
        for (int role=0;role<5;++role) {
            String name=ForceAscendantMissionTiers::mobile(*tier,role,role==4);
            auto npc=manager->getTemplate(name);
            ASSERT_NE(nullptr,npc) << name.toCharArray();
            EXPECT_EQ(levels[tierIndex][role],npc->getLevel()) << name.toCharArray();
            EXPECT_EQ(levels[tierIndex][role]*80,npc->getBaseXp()) << name.toCharArray();
            EXPECT_FLOAT_EQ(chance[tierIndex][role]/100.f,npc->getChanceHit()) << name.toCharArray();
            EXPECT_EQ(armor[tierIndex][role],npc->getArmor()) << name.toCharArray();
            for (float value : {npc->getKinetic(),npc->getEnergy(),npc->getElectricity(),npc->getStun(),npc->getBlast(),npc->getHeat(),npc->getCold(),npc->getAcid()})
                EXPECT_FLOAT_EQ(resist[tierIndex][role],value) << name.toCharArray();
            EXPECT_NE(0u,npc->getPvpBitmask() & CreatureFlag::ATTACKABLE) << name.toCharArray();
        }
    }
}
namespace {
class PlacementImplementationProbe : public DestroyMissionObjectiveImplementation {
public:
    PlacementImplementationProbe() : DestroyMissionObjectiveImplementation(static_cast<MissionObject*>(nullptr)) {}
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
    void seed() {
        placementEpoch=17; placementRetryPending=true; activated=false;
        placementAnchorSet=true; placementAnchorX=123; placementAnchorY=-456;
    }
    bool pending() const { return placementRetryPending; }
    uint64 epoch() const { return placementEpoch; }
    bool anchored() const { return placementAnchorSet && placementAnchorX==123 && placementAnchorY==-456; }
};
class PlacementProbe : public DestroyMissionObjective {
public:
    PlacementImplementationProbe* implementation;
    PlacementProbe() : DestroyMissionObjective(DummyConstructorParameter::instance()) {
        implementation=new PlacementImplementationProbe();
        _setImplementation(implementation);
        implementation->attach(this);
    }
};
}

TEST(ForceAscendantFieldMissionTest, PlacementStaleNativeCallbackCannotClearCurrentPendingRetry) {
    ManagedReference<PlacementProbe*> probe=new PlacementProbe();
    probe->implementation->seed();
    probe->retryPlacement(16);
    EXPECT_TRUE(probe->implementation->pending());
    EXPECT_EQ(17,probe->implementation->epoch());
    probe->retryPlacement(17); // Current task, but deactivated/no owner: stop.
    EXPECT_FALSE(probe->implementation->pending());
    probe->schedulePlacementRetry();
    EXPECT_FALSE(probe->implementation->pending());
}

TEST(ForceAscendantFieldMissionTest, PlacementTransientInitializationPreservesOriginalAnchor) {
    ManagedReference<PlacementProbe*> probe=new PlacementProbe();
    probe->implementation->seed();
    probe->initializeTransientMembers();
    EXPECT_TRUE(probe->implementation->anchored());
    EXPECT_EQ(0,probe->implementation->epoch());
    EXPECT_FALSE(probe->implementation->pending());
}

TEST(ForceAscendantFieldMissionTest, PlacementTriesNearRingsBeforeFarAndPreferredHeadingFirst) {
    float x=0,y=0; int checks=0;
    EXPECT_TRUE(ForceAscendantMissionPlacement::searchRings(10,20,0,{500,600,750},[&](float nx,float ny) {
        ++checks;
        return nx>609 && std::abs(ny-20)<0.01;
    },x,y));
    EXPECT_EQ(17,checks);
    EXPECT_NEAR(610,x,0.01); EXPECT_NEAR(20,y,0.01);
}

TEST(ForceAscendantFieldMissionTest, PlacementFailsClosedWithBoundedChecksAndUnchangedOutput) {
    float x=42,y=43; int checks=0;
    EXPECT_FALSE(ForceAscendantMissionPlacement::searchRings(0,0,0,{500,600,750,1000,1250,1500,2000},
        [&](float,float) { ++checks; return false; },x,y));
    EXPECT_EQ(112,checks); EXPECT_EQ(42,x); EXPECT_EQ(43,y);
}

TEST(ForceAscendantFieldMissionTest, PlacementOffersCacheValidationRespectFootprintsAndDoNotOverlap) {
    ForceAscendantMissionPlacement::OfferSearch offers;
    int calls=0;
    auto valid=[&]() { ++calls; return true; };
    EXPECT_TRUE(offers.validate(500,0,40,0,valid));
    EXPECT_TRUE(offers.validate(500,0,40,0,valid));
    EXPECT_EQ(1,calls);
    EXPECT_TRUE(offers.validate(500,0,80,0,valid));
    EXPECT_TRUE(offers.validate(500,0,80,RESEARCH,valid));
    EXPECT_EQ(3,calls);
    offers.accept(500,0);
    EXPECT_FALSE(offers.validate(749,0,40,0,valid));
    EXPECT_TRUE(offers.validate(750,0,40,0,valid));
    EXPECT_EQ(4,calls);
    ForceAscendantMissionPlacement::Reservations actual;
    EXPECT_TRUE(actual.reserve(1,"tatooine",500,0)); // Offers consume no world slots.
}

TEST(ForceAscendantFieldMissionTest, PlacementOfferWorkBudgetCannotBeExceeded) {
    ForceAscendantMissionPlacement::OfferSearch offers;
    int calls=0;
    for (int i=0;i<1000;++i)
        EXPECT_FALSE(offers.validate(i,0,40,0,[&]() { ++calls; return false; }));
    EXPECT_EQ(512,calls); EXPECT_EQ(0,offers.remaining); EXPECT_TRUE(offers.exhausted);
}

TEST(ForceAscendantFieldMissionTest, PlacementAnchorCapsLocalSearchAfterRepeatedRelocation) {
    using namespace ForceAscendantMissionPlacement;
    float x=0,y=0;
    EXPECT_FALSE(searchRings(1500,0,0,{150},[&](float nx,float ny) {
        return nx>1500 && within(nx,ny,0,0,MAX_RELOCATION);
    },x,y));
    EXPECT_TRUE(within(1500,0,0,0,MAX_RELOCATION));
    EXPECT_FALSE(within(1501,0,0,0,MAX_RELOCATION));
    EXPECT_FALSE(within(std::numeric_limits<float>::infinity(),0,0,0,MAX_RELOCATION));
}

TEST(ForceAscendantFieldMissionTest, PlacementOfferScopeMatchesNativeScenariosAndEffectiveClearance) {
    for (const char* name : {
        "force_ascendant_rebel_weapons_depot_imperial_destroy",
        "force_ascendant_imperial_supply_depot_rebel_destroy",
        "force_ascendant_rebel_grounded_freighter_imperial_destroy",
        "force_ascendant_imperial_atat_rebel_destroy",
        "force_ascendant_rebel_command_bunker_imperial_destroy",
        "force_ascendant_imperial_command_bunker_rebel_destroy",
        "force_ascendant_rebel_elite_operations_bunker_imperial_destroy",
        "force_ascendant_imperial_elite_operations_bunker_rebel_destroy",
        "global_hutt_expeditionary_force_high_value_neutral_none",
        "global_black_sun_high_value_neutral_none",
        "global_death_watch_high_value_neutral_none",
        "force_ascendant_jawa_sandcrawler_neutral_destroy",
        "force_ascendant_jawa_warband_sandcrawler_neutral_destroy",
        "force_ascendant_xwing_contraband_imperial",
        "force_ascendant_lambda_capture_rebel",
        "force_ascendant_valarian_guildhall_neutral",
        "force_ascendant_crime_cantina_neutral",
        "force_ascendant_research_recovery_neutral",
        "force_ascendant_rebel_grounded_freighter_imperial_destroy_high",
        "force_ascendant_imperial_atat_rebel_destroy_medium",
        "dathomir_rancor_ancient_bull_lair_neutral_large",
        "vlu_krayt_adolescent_hunt_neutral_large",
        "vlu_krayt_ancient_hunt_neutral_large", "unknown"}) {
        ManagedReference<DestroyMissionObjective*> objective=new DestroyMissionObjective(static_cast<MissionObject*>(nullptr));
        Locker locker(objective);
        objective->setLairTemplateToSpawn(name);
        EXPECT_EQ(objective->isForceAscendantDestroyScenario(),ForceAscendantMissionSite::scenario(name)) << name;
        EXPECT_FALSE(ForceAscendantMissionSite::scenario(String(name)+"_not_a_tier"));
        objective->retryPlacement(999); // Stale callbacks with no owner/mission do nothing.
        EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
    }
    EXPECT_EQ(60,ForceAscendantMissionSite::clearance("global_hutt_expeditionary_force_high_value_neutral_none",200));
    EXPECT_EQ(40,ForceAscendantMissionSite::clearance("global_death_watch_high_value_neutral_none",200));
    EXPECT_EQ(80,ForceAscendantMissionSite::clearance("force_ascendant_research_recovery_neutral_high",200));
    EXPECT_EQ(55,ForceAscendantMissionSite::clearance("unknown",55));
    EXPECT_FALSE(ForceAscendantMissionSite::scenario("vlu_krayt_adolescent_hunt_neutral_large"));
    EXPECT_FALSE(ForceAscendantMissionSite::scenario("vlu_krayt_ancient_hunt_neutral_large"));
}

TEST(ForceAscendantFieldMissionTest, ResearchContactCannotOfferStockScientistQuest) {
    ConfigManager::instance()->loadConfigData();
    auto objects = TemplateManager::instance();
    if (objects->loadedTemplatesCount == 0) objects->loadLuaTemplates();
    auto manager = CreatureTemplateManager::instance();
    if (manager->size() == 0) manager->loadTemplates();
    auto contact = manager->getTemplate(String("force_ascendant_research_contact"));
    auto scientist = manager->getTemplate(String("scientist"));
    ASSERT_NE(nullptr, contact);
    ASSERT_NE(nullptr, scientist);
    // Native conversation start rejects CRC zero; client offers no Converse
    // or unrelated quest-giver marker. The stock scientist remains untouched.
    EXPECT_EQ(0u, contact->getConversationTemplate());
    EXPECT_EQ(static_cast<uint32>(OptionBitmask::AIENABLED), contact->getOptionsBitmask());
    EXPECT_EQ(String("generic_scientist_mission_giver_convotemplate").hashCode(), scientist->getConversationTemplate());
    EXPECT_NE(0u, scientist->getOptionsBitmask() & OptionBitmask::CONVERSE);
    EXPECT_NE(0u, scientist->getOptionsBitmask() & OptionBitmask::INTERESTING);
    EXPECT_EQ(0u, contact->getPvpBitmask());
    EXPECT_EQ(0u, contact->getCreatureBitmask());
    EXPECT_TRUE(contact->getFaction().isEmpty());
    EXPECT_EQ(scientist->getLevel(), contact->getLevel());
    EXPECT_EQ(scientist->getBaseHAM(), contact->getBaseHAM());
    EXPECT_EQ(scientist->getBaseHAMmax(), contact->getBaseHAMmax());
    EXPECT_EQ(scientist->getDamageMin(), contact->getDamageMin());
    EXPECT_EQ(scientist->getDamageMax(), contact->getDamageMax());
    EXPECT_EQ(0, contact->getWeapons().size());
    ASSERT_EQ(7, contact->getTemplates().size());
    ASSERT_EQ(scientist->getTemplates().size(), contact->getTemplates().size());
    for (int i = 0; i < contact->getTemplates().size(); ++i) {
        const String& path = contact->getTemplates().get(i);
        EXPECT_EQ(scientist->getTemplates().get(i), path);
        auto object = objects->getTemplate(path.hashCode());
        ASSERT_NE(nullptr, object) << path.toCharArray();
        EXPECT_FALSE(object->getClientTemplateFileName().isEmpty());
        std::cout << "CONTACT_ASSET " << object->getClientTemplateFileName().toCharArray() << std::endl;
    }
}

namespace {
const char* tierBases[] = {
    "force_ascendant_xwing_contraband_imperial", "force_ascendant_lambda_capture_rebel",
    "force_ascendant_jawa_sandcrawler_neutral", "force_ascendant_valarian_guildhall_neutral",
    "force_ascendant_crime_cantina_neutral", "force_ascendant_research_recovery_neutral",
    "force_ascendant_rebel_grounded_freighter_imperial_destroy", "force_ascendant_imperial_atat_rebel_destroy"
};
}

TEST(ForceAscendantFieldMissionTest, SixteenTierIdentitiesPreserveLifecycleAndRejectPrefixes) {
    const int kinds[] = {XWING,LAMBDA,ForceAscendantFieldMission::NONE,GUILDHALL,CANTINA,RESEARCH,ForceAscendantFieldMission::NONE,ForceAscendantFieldMission::NONE};
    for (int i=0;i<8;++i) for (const char* suffix : {"medium","high"}) {
        String name=String(tierBases[i])+"_"+suffix;
        auto tier=ForceAscendantMissionTiers::find(name);
        ASSERT_NE(nullptr,tier) << name.toCharArray();
        EXPECT_EQ(kinds[i],kind(name));
        EXPECT_EQ(nullptr,ForceAscendantMissionTiers::find(name+"_other"));
        EXPECT_EQ(nullptr,ForceAscendantMissionTiers::find(tierBases[i]));
        ManagedReference<DestroyMissionObjective*> objective=new DestroyMissionObjective(static_cast<MissionObject*>(nullptr));
        Locker locker(objective);
        objective->setLairTemplateToSpawn(name);
        EXPECT_TRUE(objective->isForceAscendantDestroyScenario()) << name.toCharArray();
        EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
        objective->tickForceAscendantFieldMission(42);
        objective->useForceAscendantFieldMission(nullptr,nullptr);
        EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
    }
}

TEST(ForceAscendantFieldMissionTest, EightyTierMobilesHaveCorrectCombatLevelsAndAllegiance) {
    ConfigManager::instance()->loadConfigData();
    auto objects=TemplateManager::instance();
    if (objects->loadedTemplatesCount==0) objects->loadLuaTemplates();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    const int levels[][5]={{50,60,65,70,80},{120,160,200,250,300}};
    for (int i=0;i<8;++i) for (const char* suffix : {"medium","high"}) {
        auto tier=ForceAscendantMissionTiers::find(String(tierBases[i])+"_"+suffix);
        ASSERT_NE(nullptr,tier);
        int previousHam=0,previousDamage=0;
        for (int role=0;role<5;++role) {
            String name=ForceAscendantMissionTiers::mobile(*tier,role,role==4);
            auto npc=manager->getTemplate(name);
            ASSERT_NE(nullptr,npc) << name.toCharArray();
            EXPECT_EQ(levels[tier->tier-1][role],npc->getLevel()) << name.toCharArray();
            EXPECT_NE(0u,npc->getPvpBitmask() & CreatureFlag::ATTACKABLE) << name.toCharArray();
            EXPECT_EQ(String(i==0 || i==6 ? "rebel" : i==1 || i==7 ? "imperial" : ""),npc->getFaction());
            EXPECT_GT(npc->getBaseHAM(),previousHam);
            EXPECT_GT(npc->getDamageMin(),previousDamage);
            EXPECT_GE(npc->getBaseHAMmax(),npc->getBaseHAM());
            EXPECT_GT(npc->getDamageMax(),npc->getDamageMin());
            EXPECT_GT(npc->getTemplates().size(),0) << name.toCharArray();
            for (int skin=0;skin<npc->getTemplates().size();++skin) {
                const String& path=npc->getTemplates().get(skin);
                auto object=objects->getTemplate(path.hashCode());
                ASSERT_NE(nullptr,object) << path.toCharArray();
                EXPECT_FALSE(object->getClientTemplateFileName().isEmpty()) << path.toCharArray();
                std::cout << "TIER_ASSET " << object->getClientTemplateFileName().toCharArray() << std::endl;
            }
            EXPECT_EQ(0u,npc->getConversationTemplate());
            previousHam=npc->getBaseHAM();previousDamage=npc->getDamageMin();
        }
    }
    EXPECT_EQ(12,manager->getTemplate(String("mercenary_aggro"))->getLevel());
    EXPECT_EQ(265,manager->getTemplate(String("dark_jedi_knight"))->getLevel());
    EXPECT_EQ(300,manager->getTemplate(String("death_watch_s_battle_droid"))->getLevel());
}

TEST(ForceAscendantFieldMissionTest, TierLairsDescribeAllFiveActualRolesAndUnchangedCounts) {
    ConfigManager::instance()->loadConfigData();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    const int ordinary[]={6,6,13,12,8,11,13,13};
    const int shipRoles[]={5,3,2,3,1};
    for (int i=0;i<8;++i) for (const char* suffix : {"medium","high"}) {
        String name=String(tierBases[i])+"_"+suffix;
        auto tier=ForceAscendantMissionTiers::find(name);
        auto lair=manager->getLairTemplate(name.hashCode());
        ASSERT_NE(nullptr,lair) << name.toCharArray();
        EXPECT_EQ(ordinary[i]+1,lair->getSpawnLimit());
        EXPECT_EQ(5,lair->getMobiles()->size());
        int count=0;
        for (int role=0;role<5;++role) {
            String mobile=ForceAscendantMissionTiers::mobile(*tier,role,role==4);
            int expected=i>=6 ? shipRoles[role] : role==4 ? 1 : (ordinary[i]+3-role)/4;
            EXPECT_TRUE(lair->getMobiles()->contains(mobile));
            EXPECT_EQ(expected,lair->getMobiles()->get(mobile)) << name.toCharArray() << " " << mobile.toCharArray();
            count+=expected;
        }
        EXPECT_EQ(ordinary[i]+1,count);
    }
}

TEST(ForceAscendantFieldMissionTest, TierPoolsRemainOnTheirOriginalTerminals) {
    ConfigManager::instance()->loadConfigData();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    const char* groups[]={"factional_imperial_destroy_missions","factional_rebel_destroy_missions","tatooine_destroy_missions"};
    for (int groupIndex=0;groupIndex<3;++groupIndex) {
        auto group=manager->getDestroyMissionGroup(String(groups[groupIndex]).hashCode());
        ASSERT_NE(nullptr,group);
        int preserved=0, additiveSpecial=0;
        for (int j=0;j<group->getSpawnList().size();++j) {
            auto spawn=group->getSpawnList().get(j);
            auto tier=ForceAscendantMissionTiers::find(spawn->getLairTemplateName());
            if (tier==nullptr) continue;
            String roster(tier->roster);
            const bool special=roster.beginsWith("fa_tier_black_sun_") || roster.beginsWith("fa_tier_death_watch_");
            if (special) {
                ASSERT_EQ(2,groupIndex);
                ++additiveSpecial;
                EXPECT_EQ(tier->tier==0 ? 1 : tier->tier==1 ? 50 : 120,spawn->getMinDifficulty());
                EXPECT_EQ(tier->tier==0 ? 49 : tier->tier==1 ? 80 : 300,spawn->getMaxDifficulty());
                EXPECT_TRUE(roster.beginsWith("fa_tier_black_sun_") || roster.beginsWith("fa_tier_death_watch_"));
                continue;
            }
            ++preserved;
            EXPECT_EQ(tier->tier==1 ? 50 : 120,spawn->getMinDifficulty());
            EXPECT_EQ(tier->tier==1 ? 80 : 300,spawn->getMaxDifficulty());
            if (groupIndex==0) { EXPECT_TRUE(roster.beginsWith("fa_tier_xwing_") || roster.beginsWith("fa_tier_yt1300_")); }
            if (groupIndex==1) { EXPECT_TRUE(roster.beginsWith("fa_tier_lambda_") || roster.beginsWith("fa_tier_atat_")); }
            if (groupIndex==2) { EXPECT_TRUE(roster.beginsWith("fa_tier_jawa_") || roster.beginsWith("fa_tier_guildhall_") || roster.beginsWith("fa_tier_cantina_") || roster.beginsWith("fa_tier_research_")); }
            if (groupIndex==2) { EXPECT_FALSE(needsKey(kind(tier->name))); }
        }
        EXPECT_EQ(groupIndex==2 ? 8 : 4,preserved);
        EXPECT_EQ(groupIndex==2 ? 6 : 0,additiveSpecial);
    }
}

TEST(ForceAscendantFieldMissionTest, TierAppearanceChainsMatchActiveDonorsExactly) {
    auto manager=CreatureTemplateManager::instance();
    const char* donors[6][2][5]={
        {{"rebel_trooper","rebel_scout","rebel_commando","force_sensitive_renegade","rebel_colonel"},{"fbase_rebel_rifleman_extreme","rebel_scout","rebel_commando","light_jedi_knight","rebel_high_general"}},
        {{"stormtrooper","stormtrooper_sniper","stormtrooper_commando","death_watch_s_battle_droid","imperial_colonel"},{"fbase_elite_dark_trooper_extreme","stormtrooper_sniper","death_watch_s_battle_droid","dark_jedi_knight","imperial_high_general"}},
        {{"jawa_henchman","jawa_thief","jawa_engineer","death_watch_s_battle_droid","jawa_leader"},{"jawa_avenger","jawa_warlord","death_watch_s_battle_droid","force_sensitive_renegade","jawa_leader"}},
        {{"valarian_swooper","valarian_thug","valarian_swooper_leader","force_sensitive_renegade","valarian_swooper_leader"},{"valarian_swooper","valarian_thug","death_watch_s_battle_droid","dark_jedi_knight","valarian_swooper_leader"}},
        {{"mercenary_aggro","smuggler","black_sun_assassin","force_sensitive_renegade","crimelord"},{"black_sun_thug","black_sun_guard","death_watch_s_battle_droid","dark_jedi_knight","crimelord"}},
        {{"mercenary_aggro","smuggler","death_watch_s_battle_droid","force_sensitive_renegade","mercenary_aggro"},{"mercenary_aggro","death_watch_s_battle_droid","black_sun_assassin","dark_jedi_knight","dark_jedi_knight"}},
    };
    for (int i=0;i<8;++i) for (int tierIndex=0;tierIndex<2;++tierIndex) {
        auto tier=ForceAscendantMissionTiers::find(String(tierBases[i])+(tierIndex==0 ? "_medium" : "_high"));
        ASSERT_NE(nullptr,tier);
        for (int role=0;role<5;++role) {
            // Ship rosters deliberately reuse the already-active faction donors.
            auto original=manager->getTemplate(String(donors[i>=6 ? i-6 : i][tierIndex][role]));
            auto npc=manager->getTemplate(ForceAscendantMissionTiers::mobile(*tier,role,role==4));
            ASSERT_NE(nullptr,original);ASSERT_NE(nullptr,npc);
            ASSERT_EQ(original->getTemplates().size(),npc->getTemplates().size());
            for (int skin=0;skin<original->getTemplates().size();++skin) {
                EXPECT_EQ(original->getTemplates().get(skin),npc->getTemplates().get(skin));
                auto object=TemplateManager::instance()->getTemplate(original->getTemplates().get(skin).hashCode());
                ASSERT_NE(nullptr,object);
                std::cout << "BASE_ASSET " << object->getClientTemplateFileName().toCharArray() << std::endl;
            }
        }
    }
}

TEST(ForceAscendantFieldMissionTest, LoadedDefendersAreAttackable) {
    ConfigManager::instance()->loadConfigData();
    auto objects=TemplateManager::instance();
    if (objects->loadedTemplatesCount==0) objects->loadLuaTemplates();
    auto manager=CreatureTemplateManager::instance();
    if (manager->size()==0) manager->loadTemplates();
    const char* donors[]={"mercenary_aggro","smuggler","crimelord","valarian_swooper",
        "valarian_thug","valarian_swooper_leader","rebel_trooper","rebel_commando",
        "rebel_colonel","stormtrooper","stormtrooper_sniper","imperial_colonel"};
    for (auto name:donors) {
        auto mobile=manager->getTemplate(String(name));
        ASSERT_NE(nullptr,mobile) << name;
        EXPECT_NE(0u,mobile->getPvpBitmask() & CreatureFlag::ATTACKABLE) << name;
    }
    auto civilian=manager->getTemplate(String("mercenary"));
    ASSERT_NE(nullptr,civilian);
    EXPECT_EQ(0u,civilian->getPvpBitmask() & CreatureFlag::ATTACKABLE);
}

TEST(ForceAscendantFieldMissionTest, SitesSeparateAcrossOwnersButNotPlanets) {
    ForceAscendantMissionPlacement::Reservations sites;
    ASSERT_TRUE(sites.reserve(101,"tatooine",0,0));
    EXPECT_FALSE(sites.reserve(102,"tatooine",249.9f,0));
    EXPECT_TRUE(sites.reserve(102,"tatooine",250,0));
    EXPECT_FALSE(sites.reserve(103,"tatooine",250,249));
    EXPECT_TRUE(sites.reserve(103,"naboo",0,0));
    sites.release(101);
    EXPECT_TRUE(sites.reserve(104,"tatooine",0,0));
    sites.release(104);
    sites.release(104); // Idempotent completion/abort cleanup.
    EXPECT_TRUE(sites.reserve(105,"tatooine",0,0));
    EXPECT_FALSE(sites.available(106,"tatooine",NAN,0));
}

TEST(ForceAscendantFieldMissionTest, ExtractionRetriesWithoutChangingAcceptedFirstPoint) {
    float x=0,y=0; int attempts=0;
    EXPECT_TRUE(ForceAscendantMissionPlacement::findExit(100,200,65,[&](float,float) {
        ++attempts;return true;
    },x,y));
    EXPECT_EQ(1,attempts);EXPECT_FLOAT_EQ(100,x);EXPECT_FLOAT_EQ(135,y);
    attempts=0;
    EXPECT_TRUE(ForceAscendantMissionPlacement::findExit(100,200,180,[&](float nx,float ny) {
        EXPECT_NEAR(180,std::hypot(nx-100,ny-200),.001);
        return ++attempts==4;
    },x,y));
    EXPECT_EQ(4,attempts);
}

TEST(ForceAscendantFieldMissionTest, ExtractionExhaustionCannotInventUnsafePoint) {
    float x=123,y=456;int attempts=0;
    EXPECT_FALSE(ForceAscendantMissionPlacement::findExit(0,0,180,[&](float,float) {
        ++attempts;return false;
    },x,y));
    EXPECT_EQ(16,attempts);EXPECT_FLOAT_EQ(123,x);EXPECT_FLOAT_EQ(456,y);
}

TEST(ForceAscendantFieldMissionTest, ResearchClearanceHandlesExistingAcceptedContracts) {
    EXPECT_FLOAT_EQ(80,ForceAscendantMissionPlacement::clearance(true,200));
    EXPECT_FLOAT_EQ(80,ForceAscendantMissionPlacement::clearance(true,80));
    for (float oldSize:{25.f,40.f,60.f,80.f,100.f,200.f})
        EXPECT_FLOAT_EQ(oldSize,ForceAscendantMissionPlacement::clearance(false,oldSize));
}

TEST(ForceAscendantFieldMissionTest, ExactlyFiveNamedOperations) {
    EXPECT_EQ(XWING,kind("force_ascendant_xwing_contraband_imperial"));
    EXPECT_EQ(LAMBDA,kind("force_ascendant_lambda_capture_rebel"));
    EXPECT_EQ(GUILDHALL,kind("force_ascendant_valarian_guildhall_neutral"));
    EXPECT_EQ(CANTINA,kind("force_ascendant_crime_cantina_neutral"));
    EXPECT_EQ(RESEARCH,kind("force_ascendant_research_recovery_neutral"));
    EXPECT_EQ(ForceAscendantFieldMission::NONE,kind("force_ascendant_xwing_contraband_imperial_other"));
    EXPECT_EQ(ForceAscendantFieldMission::NONE,kind("global_black_sun_high_value_neutral_none"));
    EXPECT_EQ(ForceAscendantFieldMission::NONE,kind("global_death_watch_high_value_neutral_none"));
    EXPECT_EQ(ForceAscendantFieldMission::NONE,kind("tatooine_valarian_swooper_neutral_small_theater"));
}

TEST(ForceAscendantFieldMissionTest, ExhaustiveUplinkGate) {
    for (int type=ForceAscendantFieldMission::NONE;type<=RESEARCH;++type)
        for (int phase=INACTIVE;phase<=FINISHED;++phase)
            for (int defenders=-1;defenders<=24;++defenders)
                for (bool key : {false,true}) {
                    bool expected = phase==DEFENDERS && defenders==0 &&
                        (((type==XWING || type==LAMBDA) && key) || type==RESEARCH);
                    EXPECT_EQ(expected,canStartUplink(type,phase,defenders,key));
                }
}

TEST(ForceAscendantFieldMissionTest, OnlyKillContractsAutoClear) {
    for (int type=ForceAscendantFieldMission::NONE;type<=RESEARCH;++type)
        EXPECT_EQ(type==GUILDHALL || type==CANTINA,killOnly(type));
    EXPECT_EQ(18,LANDING_SECONDS);
    EXPECT_EQ(17,TAKEOFF_SECONDS);
    EXPECT_EQ(15,LOOT_SECONDS);
}

TEST(ForceAscendantFieldMissionTest, InactiveObjectiveRejectsStaleWork) {
    ManagedReference<DestroyMissionObjective*> objective = new DestroyMissionObjective(static_cast<MissionObject*>(nullptr));
    Locker locker(objective);
    objective->setLairTemplateToSpawn("force_ascendant_xwing_contraband_imperial");
    EXPECT_EQ(XWING,objective->getForceAscendantFieldType());
    EXPECT_TRUE(objective->isForceAscendantDestroyScenario());
    EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
    objective->tickForceAscendantFieldMission(42);
    objective->useForceAscendantFieldMission(nullptr,nullptr);
    EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
    EXPECT_TRUE(objective->cleanupForceAscendantFieldMission());
    objective->tickForceAscendantFieldMission(0);
    EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
}

TEST(ForceAscendantFieldMissionTest, ActualRegisteredClientTemplateChains) {
    ConfigManager::instance()->loadConfigData();
    auto manager = TemplateManager::instance();
    if (manager->loadedTemplatesCount == 0) manager->loadLuaTemplates();
    struct Building { const char* path; const char* client; int cells; };
    const Building buildings[] = {
        {"object/building/player/force_ascendant_mission_guildhall.iff", "object/building/player/shared_player_guildhall_generic_style_01.iff",17},
        {"object/building/player/force_ascendant_mission_cantina.iff", "object/building/player/city/shared_cantina_tatooine.iff",2},
        {"object/building/general/force_ascendant_mission_research.iff", "object/building/general/shared_bunker_research_facility_01.iff",22},
    };
    for (const auto& b : buildings) {
        auto object = manager->getTemplate(String(b.path).hashCode());
        ASSERT_NE(nullptr,object) << b.path;
        EXPECT_EQ(512,object->getGameObjectType()) << b.path;
        EXPECT_EQ(String(b.client).hashCode(),object->getClientObjectCRC()) << b.path;
        ASSERT_NE(nullptr,object->getPortalLayout()) << b.path;
        // PortalLayout::getCellTotalNumber explicitly excludes the exterior.
        EXPECT_EQ(b.cells,object->getPortalLayout()->getCellTotalNumber()) << b.path;
    }
    const char* objects[] = {
        "object/static/structure/general/xwing.iff",
        "object/creature/npc/theme_park/lambda_shuttle.iff",
        "object/tangible/furniture/all/frn_all_data_terminal_free_s2.iff",
        "object/tangible/loot/misc/key_electronic_s01.iff",
        "object/tangible/mission/mission_datadisk.iff",
        "object/tangible/container/drum/large_plain_crate_s01.iff",
    };
    for (auto path : objects) ASSERT_NE(nullptr,manager->getTemplate(String(path).hashCode())) << path;
}

TEST(ForceAscendantFieldMissionTest, LegacyDemolitionTemplatesRemainAvailable) {
    ConfigManager::instance()->loadConfigData();
    auto manager = TemplateManager::instance();
    if (manager->loadedTemplatesCount == 0) manager->loadLuaTemplates();
    const char* buildings[] = {
        "object/building/military/pirate_warehouse.iff",
        "object/building/player/force_ascendant_mission_yt1300.iff",
        "object/building/player/force_ascendant_mission_atat.iff",
        "object/building/general/bunker_rebel_01.iff",
        "object/building/general/bunker_imperial_01.iff",
        "object/building/player/force_ascendant_mission_jabbas.iff",
        "object/building/player/force_ascendant_mission_sandcrawler.iff",
    };
    for (auto path : buildings) {
        auto object=manager->getTemplate(String(path).hashCode());
        ASSERT_NE(nullptr,object) << path;
        ASSERT_NE(nullptr,object->getPortalLayout()) << path;
        EXPECT_GT(object->getPortalLayout()->getCellTotalNumber(),0) << path;
    }
}

TEST(ForceAscendantFieldMissionTest, AscensionBunkerCellIndicesMatchRequiredRooms) {
    ConfigManager::instance()->loadConfigData();
    auto manager=TemplateManager::instance();
    if (manager->loadedTemplatesCount==0) manager->loadLuaTemplates();
    auto object=manager->getTemplate(
        String("object/building/general/bunker_rebel_01.iff").hashCode());
    ASSERT_NE(nullptr,object);
    const PortalLayout* layout=object->getPortalLayout();
    ASSERT_NE(nullptr,layout);
    ASSERT_EQ(18,layout->getCellTotalNumber());
    struct RequiredCell { int index; const char* name; };
    const RequiredCell required[]={{5,"storage1"},{6,"storage2"},{9,"hallway3"},{17,"armory"}};
    for (const auto& cell : required) {
        ASSERT_NE(nullptr,layout->getCellProperty(cell.index));
        EXPECT_EQ(cell.name,layout->getCellProperty(cell.index)->getName()) << cell.index;
    }
}

TEST(ForceAscendantFieldMissionTest, BunkerObjectiveUsesSelectableDamageableClassicTemplate) {
    ConfigManager::instance()->loadConfigData();
    auto manager=TemplateManager::instance();
    if (manager->loadedTemplatesCount==0) manager->loadLuaTemplates();
    auto data=dynamic_cast<SharedTangibleObjectTemplate*>(manager->getTemplate(
        String(ForceAscendantFactionScenario::bunkerObjectiveTemplate).hashCode()));
    ASSERT_NE(nullptr,data);
    EXPECT_TRUE(data->getTargetable());
    EXPECT_EQ(String("object/tangible/lair/base/shared_objective_data_terminal.iff"),data->getClientTemplateFileName());
    // The failed donor is visible but explicitly unselectable in the real TRE.
    auto decorative=dynamic_cast<SharedTangibleObjectTemplate*>(manager->getTemplate(
        String("object/tangible/camp/camp_crate_s1.iff").hashCode()));
    ASSERT_NE(nullptr,decorative);
    EXPECT_FALSE(decorative->getTargetable());

    Reference<TangibleObject*> target=new TangibleObject();
    target->_setObjectID(9235001);
    target->loadTemplateData(data);
    target->setMaxCondition(1500,false);
    target->setConditionDamage(0,false);
    target->clearOptionBit(OptionBitmask::INVULNERABLE,false);
    target->setPvpStatusBitmask(CreatureFlag::ATTACKABLE,false);
    target->setOptionBit(OptionBitmask::INTERESTING,false);
    EXPECT_NE(0u,target->getOptionsBitmask() & OptionBitmask::INTERESTING);
    EXPECT_FALSE(target->isDestroyed());
    // Exercise native tangible damage/destruction without a live world or NPC.
    target->inflictDamage(target,0,500,true,false,false);
    EXPECT_EQ(500,target->getConditionDamage());
    EXPECT_FALSE(target->isDestroyed());
    target->inflictDamage(target,0,1000,true,false,false);
    EXPECT_TRUE(target->isDestroyed());
    EXPECT_EQ(1500,target->getConditionDamage());
}
