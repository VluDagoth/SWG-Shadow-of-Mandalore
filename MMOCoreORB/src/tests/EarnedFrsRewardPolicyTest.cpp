#ifdef EARNED_FRS_REWARD_POLICY_STANDALONE_TEST
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include "server/zone/managers/frs/EarnedFrsRewardPolicy.h"
using namespace EarnedFrsRewardPolicy;
namespace {
int checks = 0;
void check(const char* name, bool value) { if (!value) { std::cerr << "FAILED: " << name << "\n"; std::abort(); } ++checks; std::cout << "PASS: " << name << "\n"; }
Participation player(uint64_t id, uint64_t damage) { Participation p; p.actorID=id; p.currentFightDamage=damage; p.ownerHasCurrentAction=true; p.sameZoneAndCell=true; p.nearbyAliveOnline=true; p.eligibleEarnedMember=true; p.opposingCouncil=true; return p; }
EventIdentity event(uint64_t id=1) { EventIdentity e; e.serverIssuedID=id; return e; }
uint64_t sum(const std::vector<Award>& awards) { uint64_t value=0; for (const Award& a:awards) value+=a.xp; return value; }
uint32_t award(const std::vector<Award>& awards,uint64_t id) { for(const Award& a:awards) if(a.recipientID==id) return a.xp; return 0; }
}
int main() {
 const uint64_t M=std::numeric_limits<uint64_t>::max(); Config c;
 check("ordinary below minimum",npcBudget(c,TargetClass::ORDINARY_OPPOSING,49)==0);
 check("ordinary baseline",npcBudget(c,TargetClass::ORDINARY_OPPOSING,50)==500);
 check("force baseline",npcBudget(c,TargetClass::FORCE_COMBATANT,300)==3000);
 check("elite role",npcBudget(c,TargetClass::VERIFIED_ELITE_ENCOUNTER,300)==4500);
 check("boss role",npcBudget(c,TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER,300)==6000);
 const uint32_t officerAwards[]={100,110,125,150,250,400,600,800,1000,1125,1250,1500,1750,2000,2500,3000};
 bool ascendingBelow=true,additiveAbove=true;
 for(size_t i=0;i<sizeof(officerAwards)/sizeof(officerAwards[0]);++i){
  ascendingBelow=ascendingBelow&&npcBudget(c,TargetClass::ORDINARY_OPPOSING,29,officerAwards[i])==officerAwards[i]&&(i==0||officerAwards[i]>officerAwards[i-1]);
  additiveAbove=additiveAbove&&npcBudget(c,TargetClass::ORDINARY_OPPOSING,50,officerAwards[i])==500+officerAwards[i];
 }
 check("all officer ranks below minimum strictly ascend",ascendingBelow);
 check("all officer ranks add above minimum",additiveAbove);
 check("elite base multiplies before officer bonus",npcBudget(c,TargetClass::VERIFIED_ELITE_ENCOUNTER,50,1000)==1750);
 check("high general ordinary total",npcBudget(c,TargetClass::ORDINARY_OPPOSING,300,2500)==5500);
 check("surface marshal ordinary total caps",npcBudget(c,TargetClass::ORDINARY_OPPOSING,300,3000)==6000);
 check("officer total cap bound",npcBudget(c,TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER,300,3000)==6000);
 check("event budgets",eventBudget(c,EventKind::GCW_VICTORY)==5000&&eventBudget(c,EventKind::RAID_NORMAL)==3000&&eventBudget(c,EventKind::RAID_SIGNATURE)==12000&&eventBudget(c,EventKind::NPC_DEATH)==0);
 Config bad=c;bad.maxCombatLevel=1;check("bad config",npcBudget(bad,TargetClass::ORDINARY_OPPOSING,300)==0);
 Config huge=c;huge.xpPerCombatLevel=std::numeric_limits<uint32_t>::max();check("large coefficient clamps",npcBudget(huge,TargetClass::ORDINARY_OPPOSING,300)==6000);
 check("invalid target",npcBudget(c,static_cast<TargetClass>(99),300,2500)==0);check("invalid event budget",eventBudget(c,static_cast<EventKind>(99))==0);
 std::vector<Participation> x={player(1,M),player(2,M),player(3,M)};check("three max damage bounded",sum(apportion(c,event(),std::numeric_limits<uint32_t>::max(),x))<=std::numeric_limits<uint32_t>::max());
 x.clear();for(uint64_t id=1;id<=256;++id){Participation p=player(id,M);p.effectiveSupport=M;p.supportEvidenceVerified=true;x.push_back(p);}
 Config allRecipients=c;allRecipients.minimumMeaningfulContributionBasisPoints=0;auto all=apportion(allRecipients,event(2),std::numeric_limits<uint32_t>::max(),x);check("256 max with support bounded",all.size()==256&&sum(all)>0&&sum(all)<=std::numeric_limits<uint32_t>::max());
 Participation pet=player(9,M);pet.isCreaturePet=true;pet.petOwnerID=1;x={player(1,M),pet,player(2,M)};auto two=apportion(c,event(3),12000,x);check("owner pet exact two to one",award(two,1)==8000&&award(two,2)==4000);
 Participation healer=player(3,0);healer.effectiveSupport=M;healer.supportEvidenceVerified=true;x={player(1,M),healer};check("verified zero damage healer",award(apportion(c,event(4),12000,x),3)>0);healer.supportEvidenceVerified=false;x={player(1,M),healer};check("unverified support zero",award(apportion(c,event(5),12000,x),3)==0);
 Participation remote=player(4,0);remote.effectiveSupport=M;remote.supportEvidenceVerified=true;remote.nearbyAliveOnline=false;x={player(1,1000),remote};check("remote support no dilution",award(apportion(c,event(6),1000,x),1)==1000);
 Participation remoteOwner=player(1,100);remoteOwner.nearbyAliveOnline=false;Participation nearbyPet=player(9,900);nearbyPet.isCreaturePet=true;nearbyPet.petOwnerID=1;x={remoteOwner,nearbyPet,player(2,1000)};auto remotePet=apportion(c,event(61),1000,x);check("remote owner nearby pet denied",award(remotePet,1)==0&&award(remotePet,2)==500);
 pet=player(9,500);pet.isCreaturePet=true;pet.petOwnerID=1;pet.ownerHasCurrentAction=false;x={pet};check("pet only afk denied",apportion(c,event(7),1000,x).empty());x={player(1,100),pet};x[0].ownerHasCurrentAction=false;check("owner action false denied",apportion(c,event(8),1000,x).empty());
 Participation admin=player(2,900);admin.administrativeAssistance=true;x={player(1,100),admin};check("admin finish denied",apportion(c,event(9),1000,x).empty());x={player(1,500),player(1,500)};check("duplicate actor denied",apportion(c,event(10),1000,x).empty());Participation zero=player(0,1);check("zero actor denied",apportion(c,event(11),1000,{zero}).empty());Participation conflict=player(1,1);conflict.petOwnerID=2;check("nonpet owner denied",apportion(c,event(12),1000,{conflict}).empty());conflict.isCreaturePet=true;conflict.petOwnerID=1;check("pet self owner denied",apportion(c,event(13),1000,{conflict}).empty());x.assign(257,player(1,1));for(size_t i=0;i<x.size();++i)x[i].actorID=i+1;check("record limit denied",apportion(c,event(14),1000,x).empty());
 x={player(1,1),player(2,9999)};x[1].sameZoneAndCell=false;x[1].nearbyAliveOnline=false;x[1].eligibleEarnedMember=false;x[1].opposingCouncil=false;check("token below two percent",apportion(c,event(15),1000,x).empty());x={player(1,200),player(2,9800)};x[1].sameZoneAndCell=false;x[1].nearbyAliveOnline=false;x[1].eligibleEarnedMember=false;x[1].opposingCouncil=false;check("two percent boundary",award(apportion(c,event(16),1000,x),1)>0);
 c.forceTemplateOverrides={"fa_tier_research_high_5","force_ascendant_imperial_bunker_dark_jedi_knight","imperial_colonel_force"};c.bossTemplateOverrides={"force_ascendant_world_boss_fang"};
 c.officerColonelTemplates={"imperial_colonel","rebel_colonel","imperial_colonel_force"};c.officerHighColonelTemplates={"high_colonel"};c.officerHighGeneralTemplates={"imperial_high_general","rebel_high_general"};c.officerSurfaceMarshalTemplates={"imperial_surface_marshall","rebel_surface_marshall"};
 TargetEvidence exactForce;exactForce.templateName="fa_tier_research_high_5";auto forceProfile=classifyTarget(c,exactForce);check("exact force override eligible",forceProfile.eligible&&forceProfile.forceCouncilTarget&&forceProfile.targetClass==TargetClass::FORCE_COMBATANT);
 TargetEvidence bunker; bunker.templateName="force_ascendant_imperial_bunker_dark_jedi_knight"; bunker.faction=c.imperialFaction;auto bunkerProfile=classifyTarget(c,bunker);check("bunker force override survives faction",bunkerProfile.eligible&&bunkerProfile.forceCouncilTarget);
 TargetEvidence neutralBoss;neutralBoss.templateName="force_ascendant_world_boss_fang";auto neutralBossProfile=classifyTarget(c,neutralBoss);check("neutral boss budget override is not eligibility",!neutralBossProfile.eligible&&neutralBossProfile.targetClass==TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER);
 TargetEvidence forceBoss;forceBoss.templateName="force_ascendant_world_boss_fang";forceBoss.socialGroup="force";auto forceBossProfile=classifyTarget(c,forceBoss);check("force boss keeps force eligibility and boss budget",forceBossProfile.eligible&&forceBossProfile.forceCouncilTarget&&forceBossProfile.targetClass==TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER);
 TargetEvidence imperialColonel;imperialColonel.templateName="imperial_colonel";imperialColonel.faction=c.imperialFaction;auto imperialColonelProfile=classifyTarget(c,imperialColonel);check("CL23 imperial colonel bonus",imperialColonelProfile.eligible&&imperialColonelProfile.officerBonus==1000&&npcBudget(c,imperialColonelProfile.targetClass,23,imperialColonelProfile.officerBonus)==1000);
 TargetEvidence rebelColonel;rebelColonel.templateName="rebel_colonel";rebelColonel.faction=c.rebelFaction;auto rebelColonelProfile=classifyTarget(c,rebelColonel);check("CL24 rebel colonel bonus",rebelColonelProfile.eligible&&rebelColonelProfile.officerBonus==1000&&npcBudget(c,rebelColonelProfile.targetClass,24,rebelColonelProfile.officerBonus)==1000);
 TargetEvidence imperialGeneral;imperialGeneral.templateName="imperial_high_general";imperialGeneral.faction=c.imperialFaction;auto imperialGeneralProfile=classifyTarget(c,imperialGeneral);check("CL29 imperial high general bonus",imperialGeneralProfile.eligible&&imperialGeneralProfile.officerBonus==2500&&npcBudget(c,imperialGeneralProfile.targetClass,29,imperialGeneralProfile.officerBonus)==2500);
 TargetEvidence rebelGeneral;rebelGeneral.templateName="rebel_high_general";rebelGeneral.faction=c.rebelFaction;auto rebelGeneralProfile=classifyTarget(c,rebelGeneral);check("CL29 rebel high general bonus",rebelGeneralProfile.eligible&&rebelGeneralProfile.officerBonus==2500&&npcBudget(c,rebelGeneralProfile.targetClass,29,rebelGeneralProfile.officerBonus)==2500);
 TargetEvidence forceOfficer;forceOfficer.templateName="imperial_colonel_force";forceOfficer.socialGroup="force";forceOfficer.faction=c.imperialFaction;auto forceOfficerProfile=classifyTarget(c,forceOfficer);check("force tagged officer uses actual faction rank",forceOfficerProfile.eligible&&forceOfficerProfile.forceCouncilTarget&&forceOfficerProfile.officerBonus==1000);
 TargetEvidence neutralOfficer;neutralOfficer.templateName="imperial_colonel";check("officer name without actual faction gets no bonus",classifyTarget(c,neutralOfficer).officerBonus==0);
 TargetEvidence lowNonOfficer;lowNonOfficer.templateName="imperial_private";lowNonOfficer.faction=c.imperialFaction;auto lowNonOfficerProfile=classifyTarget(c,lowNonOfficer);check("nonofficer below minimum remains zero",lowNonOfficerProfile.eligible&&lowNonOfficerProfile.officerBonus==0&&npcBudget(c,lowNonOfficerProfile.targetClass,29)==0);
 TargetEvidence arbitraryFaction;arbitraryFaction.faction=1;check("arbitrary faction is not eligible",!classifyTarget(c,arbitraryFaction).eligible);
 EventIdentity invalid=event(17);invalid.kind=static_cast<EventKind>(99);check("invalid identity",apportion(c,invalid,1000,{player(1,1)}).empty());check("delivery key",!DeliveryKey().valid()&&DeliveryKey{event(18),1}.valid());
 std::cout<<"earned-frs-reward-policy: "<<checks<<" named checks passed\n";
}
#endif
