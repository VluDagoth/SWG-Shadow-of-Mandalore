#include "gtest/gtest.h"
#include "server/zone/objects/tangible/components/generic/VluSchematicTraining.h"
#include <set>
#include <string>
namespace {
std::string path(const VluSchematicTraining::Requirement& row) {
 return std::string("object/draft_schematic/weapon/lightsaber/")+row.draft+".iff";
}
bool allowed(const VluSchematicTraining::Requirement& row,std::set<std::string> skills,
 std::set<std::string> abilities={},bool modern=true) {
 return VluSchematicTraining::allows(row.oldSkill,path(row).c_str(),modern,
  [&](const char* s){return skills.count(s)!=0;},[&](const char* s){return abilities.count(s)!=0;});
}
}
TEST(VluSchematicTraining, AllTwelveLightAndDarkRequirements) {
 ASSERT_EQ(12U,sizeof(VluSchematicTraining::requirements)/sizeof(VluSchematicTraining::Requirement));
 for(const auto& row:VluSchematicTraining::requirements) {
  EXPECT_EQ(&row,VluSchematicTraining::find(row.oldSkill,path(row).c_str()));
  EXPECT_TRUE(allowed(row,{row.light},{row.certification}));
  EXPECT_TRUE(allowed(row,{row.dark},{row.certification}));
  EXPECT_FALSE(allowed(row,{}));
  EXPECT_FALSE(allowed(row,{row.oldSkill},{row.certification}));
  EXPECT_FALSE(allowed(row,{"jedi_padawan_saber_04"},{row.certification}));
  EXPECT_FALSE(allowed(row,{"jedi_light_side_master_novice"},{row.certification}));
 }
}
TEST(VluSchematicTraining, FifthGenerationCannotBypassEarnedEntitlement) {
 for(const auto& row:VluSchematicTraining::requirements) {
  if(*row.certification=='\0')continue;
  EXPECT_FALSE(allowed(row,{row.light}));
  EXPECT_FALSE(allowed(row,{row.dark},{"force_rank_light_master"}));
  EXPECT_FALSE(allowed(row,{}, {row.certification}));
  EXPECT_TRUE(allowed(row,{row.light},{row.certification}));
 }
}
TEST(VluSchematicTraining, LegacyAndUnrelatedRequirementsPreserved) {
 for(const auto& row:VluSchematicTraining::requirements) {
  EXPECT_TRUE(allowed(row,{row.oldSkill},{},false));
  EXPECT_FALSE(allowed(row,{row.light},{row.certification},false));
  EXPECT_EQ(nullptr,VluSchematicTraining::find(row.oldSkill,(path(row)+".other").c_str()));
 }
 auto none=[](const char*){return false;};
 EXPECT_TRUE(VluSchematicTraining::allows("","",true,none,none));
 EXPECT_FALSE(VluSchematicTraining::allows("crafting_tailor_master","",true,none,none));
 EXPECT_TRUE(VluSchematicTraining::allows("crafting_tailor_master","",true,
  [](const char* s){return std::strcmp(s,"crafting_tailor_master")==0;},none));
}
