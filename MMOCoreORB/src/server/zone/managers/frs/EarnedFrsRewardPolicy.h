#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace EarnedFrsRewardPolicy {

enum class TargetClass : uint8_t {
	ORDINARY_OPPOSING, FORCE_COMBATANT, VERIFIED_ELITE_ENCOUNTER,
	VERIFIED_BOSS_OR_RARE_ENCOUNTER
};
enum class EventKind : uint8_t { NPC_DEATH, GCW_VICTORY, RAID_NORMAL, RAID_SIGNATURE };

struct Config {
	uint32_t minimumCombatLevel = 50;
	uint32_t xpPerCombatLevel = 10;
	uint32_t maxCombatLevel = 300;
	uint32_t eliteMultiplierPermille = 1500;
	uint32_t bossMultiplierPermille = 2000;
	uint32_t maxNpcBudget = 6000;
	uint32_t officerSgtMajorAward = 100;
	uint32_t officerWarrantOneAward = 110;
	uint32_t officerWarrantTwoAward = 125;
	uint32_t officerSecondLieutenantAward = 150;
	uint32_t officerFirstLieutenantAward = 250;
	uint32_t officerCaptainAward = 400;
	uint32_t officerMajorAward = 600;
	uint32_t officerLieutenantColonelAward = 800;
	uint32_t officerColonelAward = 1000;
	uint32_t officerHighColonelAward = 1125;
	uint32_t officerBrigadierGeneralAward = 1250;
	uint32_t officerMajorGeneralAward = 1500;
	uint32_t officerLieutenantGeneralAward = 1750;
	uint32_t officerGeneralAward = 2000;
	uint32_t officerHighGeneralAward = 2500;
	uint32_t officerSurfaceMarshalAward = 3000;
	uint32_t gcwVictoryBudget = 5000;
	uint32_t normalRaidBudget = 3000;
	uint32_t signatureRaidBudget = 12000;
	uint32_t minimumMeaningfulContributionBasisPoints = 200;
	uint32_t maximumSupportBasisPoints = 2000;
	uint32_t rebelFaction = 0x16148850;
	uint32_t imperialFaction = 0xDB4ACC54;
	std::vector<std::string> forceSocialGroups = {"force", "dark_jedi", "sith_shadow"};
	std::vector<std::string> forceTemplateOverrides;
	std::vector<std::string> eliteTemplateOverrides;
	std::vector<std::string> bossTemplateOverrides;
	std::vector<std::string> officerSgtMajorTemplates;
	std::vector<std::string> officerWarrantOneTemplates;
	std::vector<std::string> officerWarrantTwoTemplates;
	std::vector<std::string> officerSecondLieutenantTemplates;
	std::vector<std::string> officerFirstLieutenantTemplates;
	std::vector<std::string> officerCaptainTemplates;
	std::vector<std::string> officerMajorTemplates;
	std::vector<std::string> officerLieutenantColonelTemplates;
	std::vector<std::string> officerColonelTemplates;
	std::vector<std::string> officerHighColonelTemplates;
	std::vector<std::string> officerBrigadierGeneralTemplates;
	std::vector<std::string> officerMajorGeneralTemplates;
	std::vector<std::string> officerLieutenantGeneralTemplates;
	std::vector<std::string> officerGeneralTemplates;
	std::vector<std::string> officerHighGeneralTemplates;
	std::vector<std::string> officerSurfaceMarshalTemplates;
};

// At most 256 unique current-fight actor records. Nonpet petOwnerID is invalid.
struct Participation {
	uint64_t actorID = 0;
	uint64_t petOwnerID = 0;
	uint64_t currentFightDamage = 0;
	uint64_t effectiveSupport = 0;
	bool isCreaturePet = false;
	bool ownerHasCurrentAction = false;
	bool supportEvidenceVerified = false;
	bool sameZoneAndCell = false;
	bool nearbyAliveOnline = false;
	bool eligibleEarnedMember = false;
	bool opposingCouncil = false;
	bool administrativeAssistance = false;
};
struct EventIdentity { EventKind kind = EventKind::NPC_DEATH; uint64_t serverIssuedID = 0; bool valid() const; };
struct DeliveryKey { EventIdentity event; uint64_t recipientID = 0; bool valid() const { return event.valid() && recipientID != 0; } };
// Server template/faction/social-group evidence only. This keeps the reviewed
// eligibility roster out of PlayerManager's death plumbing and deliberately
// does not infer elite/rare status from a visible name.
struct TargetEvidence {
	std::string templateName;
	std::string socialGroup;
	uint32_t faction = 0;
};
struct TargetProfile {
	TargetClass targetClass = TargetClass::ORDINARY_OPPOSING;
	bool eligible = false;
	bool forceCouncilTarget = false;
	uint32_t officerBonus = 0;
	bool missionJediMaster = false;
};
TargetProfile classifyTarget(const Config&, const TargetEvidence&);
struct Award { uint64_t recipientID = 0; uint32_t xp = 0; DeliveryKey delivery; };
uint32_t npcBudget(const Config&, TargetClass, uint32_t, uint32_t officerBonus = 0);
uint32_t npcBudget(const Config&, const TargetProfile&, uint32_t);
uint32_t eventBudget(const Config&, EventKind);
// Caller supplies trusted native evidence. DeliveryKey has no dedupe implementation.
std::vector<Award> apportion(const Config&, const EventIdentity&, uint32_t, const std::vector<Participation>&);
} // namespace EarnedFrsRewardPolicy
