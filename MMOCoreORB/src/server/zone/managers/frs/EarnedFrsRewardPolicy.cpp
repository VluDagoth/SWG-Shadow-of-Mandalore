#include "EarnedFrsRewardPolicy.h"
#include "server/zone/objects/mission/VluJediMasterAssault.h"
#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <cctype>

namespace EarnedFrsRewardPolicy {
namespace {
using Wide = __uint128_t;
const size_t MAX_RECORDS = 256;
struct Owner { Wide damage = 0; Wide support = 0; bool direct = false; bool action = false; bool eligible = false; };

bool validConfig(const Config& c) {
 return c.minimumCombatLevel > 0 && c.maxCombatLevel >= c.minimumCombatLevel && c.xpPerCombatLevel > 0 && c.eliteMultiplierPermille > 0 && c.bossMultiplierPermille > 0 && c.maxNpcBudget > 0 && c.minimumMeaningfulContributionBasisPoints <= 10000 && c.maximumSupportBasisPoints <= 10000;
}
uint32_t bounded(Wide value, uint32_t limit) { return value > limit ? limit : static_cast<uint32_t>(value); }
bool inExactList(const std::string& value, const std::vector<std::string>& values) {
	return std::find(values.begin(), values.end(), value) != values.end();
}
Wide div(Wide numerator, Wide denominator) { return denominator == 0 ? 0 : numerator / denominator; }
}
TargetProfile classifyTarget(const Config& config, const TargetEvidence& input) {
	TargetProfile profile;
	// Exact mission-only identities, not names, levels, world Masters or Knights.
	profile.missionJediMaster =
		input.templateName == "force_ascendant_mission_light_jedi_master" ||
		input.templateName == "force_ascendant_mission_dark_jedi_master" ||
		input.templateName == "fa_regular_global_light_jedi_master_neutral_none_hard_5" ||
		input.templateName == "fa_regular_global_dark_jedi_master_neutral_none_hard_5" ||
		VluJediMasterAssault::isBoss(input.templateName);
	std::string social = input.socialGroup;
	std::transform(social.begin(), social.end(), social.begin(), [](unsigned char c) { return std::tolower(c); });
	// A role override changes its budget only. FRS source eligibility remains
	// independently proven by actual faction or exact Force evidence.
	if (inExactList(input.templateName, config.bossTemplateOverrides))
		profile.targetClass = TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER;
	else if (inExactList(input.templateName, config.eliteTemplateOverrides))
		profile.targetClass = TargetClass::VERIFIED_ELITE_ENCOUNTER;
	const bool forceTarget = inExactList(social, config.forceSocialGroups) ||
			inExactList(input.templateName, config.forceTemplateOverrides);
	if (forceTarget) {
		profile.eligible = true;
		profile.forceCouncilTarget = true;
		if (profile.targetClass == TargetClass::ORDINARY_OPPOSING)
			profile.targetClass = TargetClass::FORCE_COMBATANT;
	} else if (input.faction == config.rebelFaction ||
			input.faction == config.imperialFaction) {
		// Never promote a display name or donor family to rare status.
		profile.eligible = true;
	}
	if (input.faction == config.rebelFaction || input.faction == config.imperialFaction) {
		const std::pair<const std::vector<std::string>*, uint32_t> officerRanks[] = {
			{&config.officerSgtMajorTemplates, config.officerSgtMajorAward},
			{&config.officerWarrantOneTemplates, config.officerWarrantOneAward},
			{&config.officerWarrantTwoTemplates, config.officerWarrantTwoAward},
			{&config.officerSecondLieutenantTemplates, config.officerSecondLieutenantAward},
			{&config.officerFirstLieutenantTemplates, config.officerFirstLieutenantAward},
			{&config.officerCaptainTemplates, config.officerCaptainAward},
			{&config.officerMajorTemplates, config.officerMajorAward},
			{&config.officerLieutenantColonelTemplates, config.officerLieutenantColonelAward},
			{&config.officerColonelTemplates, config.officerColonelAward},
			{&config.officerHighColonelTemplates, config.officerHighColonelAward},
			{&config.officerBrigadierGeneralTemplates, config.officerBrigadierGeneralAward},
			{&config.officerMajorGeneralTemplates, config.officerMajorGeneralAward},
			{&config.officerLieutenantGeneralTemplates, config.officerLieutenantGeneralAward},
			{&config.officerGeneralTemplates, config.officerGeneralAward},
			{&config.officerHighGeneralTemplates, config.officerHighGeneralAward},
			{&config.officerSurfaceMarshalTemplates, config.officerSurfaceMarshalAward}
		};
		for (const auto& rank : officerRanks) {
			if (inExactList(input.templateName, *rank.first)) {
				profile.officerBonus = rank.second;
				break;
			}
		}
	}
	return profile;
}

bool EventIdentity::valid() const { return serverIssuedID != 0 && static_cast<uint8_t>(kind) <= static_cast<uint8_t>(EventKind::RAID_SIGNATURE); }
uint32_t npcBudget(const Config& c, TargetClass t, uint32_t level, uint32_t officerBonus) {
 if (!validConfig(c) || static_cast<uint8_t>(t) >
   static_cast<uint8_t>(TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER)) return 0;
 Wide base = 0;
 if (level >= c.minimumCombatLevel) {
  base = static_cast<Wide>(std::min(level, c.maxCombatLevel)) * c.xpPerCombatLevel;
  if (t == TargetClass::VERIFIED_ELITE_ENCOUNTER) base = base * c.eliteMultiplierPermille / 1000;
  if (t == TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER) base = base * c.bossMultiplierPermille / 1000;
 }
 return bounded(base + officerBonus, c.maxNpcBudget);
}
uint32_t npcBudget(const Config& c, const TargetProfile& profile, uint32_t level) {
 const uint32_t base = npcBudget(c, profile.targetClass, level, profile.officerBonus);
 // Apply before participation sharing and the existing durable delivery ledger.
 // Wide arithmetic preserves the configured event cap without overflow.
 return profile.missionJediMaster ? bounded(static_cast<Wide>(base) * 3 / 2, c.maxNpcBudget) : base;
}
uint32_t eventBudget(const Config& c, EventKind k) {
 if (!validConfig(c) || static_cast<uint8_t>(k) > static_cast<uint8_t>(EventKind::RAID_SIGNATURE)) return 0;
 switch (k) { case EventKind::GCW_VICTORY: return c.gcwVictoryBudget; case EventKind::RAID_NORMAL: return c.normalRaidBudget; case EventKind::RAID_SIGNATURE: return c.signatureRaidBudget; case EventKind::NPC_DEATH: return 0; }
 return 0;
}
std::vector<Award> apportion(const Config& c, const EventIdentity& event, uint32_t budget, const std::vector<Participation>& input) {
 std::vector<Award> out;
 if (!validConfig(c) || !event.valid() || budget == 0 || input.empty() || input.size() > MAX_RECORDS) return out;
 std::set<uint64_t> actors; std::map<uint64_t, Owner> owners; Wide totalDamage = 0;
 for (const Participation& p : input) {
  if (p.actorID == 0 || !actors.insert(p.actorID).second || p.administrativeAssistance) return out;
  if ((!p.isCreaturePet && p.petOwnerID != 0) || (p.isCreaturePet && (p.petOwnerID == 0 || p.petOwnerID == p.actorID))) return out;
  const uint64_t id = p.isCreaturePet ? p.petOwnerID : p.actorID;
  Owner& owner = owners[id]; owner.damage += p.currentFightDamage; totalDamage += p.currentFightDamage;
  if (!p.isCreaturePet) { owner.direct = true; owner.action = p.ownerHasCurrentAction; owner.eligible = p.sameZoneAndCell && p.nearbyAliveOnline && p.eligibleEarnedMember && p.opposingCouncil; }
 }
 if (totalDamage == 0) return out;
 Wide totalVerifiedSupport = 0;
 for (const Participation& p : input) {
  const uint64_t id = p.isCreaturePet ? p.petOwnerID : p.actorID; Owner& owner = owners[id];
  // Pet flags never authorize support; the validated direct owner snapshot does.
  if (owner.direct && owner.action && owner.eligible && p.supportEvidenceVerified) { owner.support += p.effectiveSupport; totalVerifiedSupport += p.effectiveSupport; }
 }
 const Wide creditedSupport = std::min(totalVerifiedSupport, totalDamage * c.maximumSupportBasisPoints / 10000);
 const Wide denominator = totalDamage + creditedSupport;
 const Wide supportBudget = div(static_cast<Wide>(budget) * creditedSupport, denominator);
 for (const auto& entry : owners) {
  const Owner& owner = entry.second;
  if (!owner.direct || !owner.action || !owner.eligible) continue;
  const Wide damageBps = div(owner.damage * 10000, totalDamage);
  const Wide globalSupportBps = div(creditedSupport * 10000, totalDamage);
  const Wide ownerSupportBps = div(globalSupportBps * owner.support, totalVerifiedSupport);
  if (damageBps + ownerSupportBps < c.minimumMeaningfulContributionBasisPoints) continue;
  const Wide damageXp = div(static_cast<Wide>(budget) * owner.damage, denominator);
  const Wide supportXp = div(supportBudget * owner.support, totalVerifiedSupport);
  const Wide xp = damageXp + supportXp;
  if (xp == 0) continue;
  Award award; award.recipientID = entry.first; award.xp = bounded(xp, budget); award.delivery.event = event; award.delivery.recipientID = entry.first; out.push_back(award);
 }
 return out;
}
} // namespace EarnedFrsRewardPolicy
