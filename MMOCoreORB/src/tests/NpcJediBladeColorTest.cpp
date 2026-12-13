#include "gtest/gtest.h"
#include "server/zone/objects/creature/ai/NpcJediBladeColor.h"

using namespace NpcJediBladeColor;

namespace {
struct BladeProbe {
    bool jedi=true;
    int stored=8,customized=8,writes=0;
    bool isJediWeapon() { return jedi; }
    void setBladeColor(int value) { stored=value; ++writes; }
    void setCustomizationVariable(const char* path,int value,bool notify) {
        EXPECT_STREQ("/private/index_color_blade",path); EXPECT_TRUE(notify);
        customized=value; ++writes;
    }
};
}

TEST(NpcJediBladeColorTest, AllFactionNpcNamesFollowActualFaction) {
    for (auto name : {"light_jedi_sentinel","light_jedi_padawan_b","fa_tier_yt1300_high_4",
                     "fa_tier_xwing_high_4","renamed_guard","sith_hunter_trooper"}) {
        EXPECT_EQ(Light,identity(name,"rebel","self"));
        EXPECT_EQ(Dark,identity(name,"imperial","self"));
    }
    EXPECT_EQ(Light,identity("dark_jedi_donor","rebel","dark_jedi"));
    EXPECT_EQ(Dark,identity("light_jedi_donor","imperial","light_jedi"));
}

TEST(NpcJediBladeColorTest, NeutralJediAndDarkNamedEncountersRemainRecognized) {
    for (auto name : {"light_jedi_knight","light_jedi_master","force_ascendant_mission_light_jedi_master"})
        EXPECT_EQ(Light,identity(name,"","self"));
    for (auto name : {"dark_jedi_knight","dark_jedi_master","dark_jedi_voice","event_dark_jedi_knight",
                     "force_ascendant_mission_dark_jedi_master","sith_shadow","darth_vader"})
        EXPECT_EQ(Dark,identity(name,"","self"));
    EXPECT_EQ(Dark,identity("unknown","","dark_jedi"));
    EXPECT_EQ(Light,identity("unknown","","light_jedi"));
    EXPECT_EQ(Unrestricted,identity("unknown","","self"));
    EXPECT_EQ(Unrestricted,identity("kli_sithrin","","self"));
    EXPECT_EQ(Unrestricted,identity("nonsith_guard","","self"));
    EXPECT_EQ(Dark,identity("ancient_sith_guard","","self"));
    EXPECT_EQ(Dark,identity("ancient_sith","","self"));
}

TEST(NpcJediBladeColorTest, RenamedNeutralClonesRetainInheritedWeaponAlignment) {
    for (auto group : {"jedi_dark","dark_jedi_weapons_gen2","dark_jedi_weapons_gen3",
                      "dark_jedi_weapons_gen4","dark_jedi_weapons_ranged","darth_vader_weapons"})
        EXPECT_EQ(Dark,weaponGroup(group));
    for (auto group : {"jedi_light","light_jedi_weapons","light_jedi_weapons_gen4","luke_skywalker_weapons"})
        EXPECT_EQ(Light,weaponGroup(group));
    EXPECT_EQ(Unrestricted,weaponGroup("pirate_weapons"));
    EXPECT_EQ(Unrestricted,weaponGroup("unarmed"));
}

TEST(NpcJediBladeColorTest, EveryRollStaysWithinAllowedPalette) {
    for (unsigned i=0;i<10000;++i) {
        EXPECT_TRUE(color(Light,i)==2 || color(Light,i)==3);
        EXPECT_EQ(0,color(Dark,i));
        EXPECT_EQ(-1,color(Unrestricted,i));
    }
    EXPECT_EQ(2,color(Light,0)); EXPECT_EQ(3,color(Light,1));
}

TEST(NpcJediBladeColorTest, ReadyAndDefaultSabersShareColorAndBothRepresentations) {
    for (auto alignment : {Light,Dark}) {
        BladeProbe ready,fallback; int selected=-1,rolls=0;
        auto roll=[&] { ++rolls; return 1u; };
        apply(&ready,alignment,selected,roll); apply(&fallback,alignment,selected,roll);
        EXPECT_EQ(alignment==Light ? 3 : 0,ready.stored);
        EXPECT_EQ(ready.stored,ready.customized); EXPECT_EQ(ready.stored,fallback.stored);
        EXPECT_EQ(fallback.stored,fallback.customized);
        EXPECT_EQ(alignment==Light ? 1 : 0,rolls);
    }
}

TEST(NpcJediBladeColorTest, NonSabersAndUnalignedNpcsAreUntouchedWithoutRandomDraw) {
    BladeProbe rifle,neutral; rifle.jedi=false;
    int selected=-1,rolls=0; auto roll=[&] { ++rolls; return 0u; };
    apply(&rifle,Light,selected,roll);
    apply(static_cast<BladeProbe*>(nullptr),Light,selected,roll);
    apply(&neutral,Unrestricted,selected,roll);
    EXPECT_EQ(0,rifle.writes); EXPECT_EQ(0,neutral.writes);
    EXPECT_EQ(-1,selected); EXPECT_EQ(0,rolls);
}
