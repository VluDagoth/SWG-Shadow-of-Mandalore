#include "EarnedFrsRewardConfig.h"

#include <algorithm>
#include <cmath>
#include <climits>
#include <mutex>
#include <set>

#include "conf/ConfigManager.h"

namespace EarnedFrsRewardConfig {
namespace {

constexpr const char* PREFIX = "Core3.Jedi.EarnedFrsRewards.";
constexpr size_t MAX_SOCIAL_GROUPS = 32;
constexpr size_t MAX_TEMPLATE_OVERRIDES = 256;
constexpr size_t MAX_NAME_LENGTH = 96;

std::string key(const char* suffix) {
	return std::string(PREFIX) + suffix;
}

bool readUnsigned(conf::ConfigManager& manager, const char* suffix,
		uint32_t fallback, uint32_t& output, std::string& error) {
	const double value = manager.getNumber(key(suffix).c_str(), fallback);
	if (!std::isfinite(value) || value < 0 || value > INT_MAX ||
			std::floor(value) != value) {
		error = key(suffix) + " must be an integer from 0 through " +
				std::to_string(INT_MAX);
		return false;
	}
	output = static_cast<uint32_t>(value);
	return true;
}

bool configuredName(const std::string& value) {
	if (value.empty() || value.size() > MAX_NAME_LENGTH ||
			value.front() < 'a' || value.front() > 'z')
		return false;
	for (unsigned char character : value)
		if (!((character >= 'a' && character <= 'z') ||
				(character >= '0' && character <= '9') || character == '_'))
			return false;
	return true;
}

bool readList(conf::ConfigManager& manager, const char* suffix,
		const std::vector<std::string>& fallback, size_t maximum,
		std::vector<std::string>& output, std::string& error) {
	const std::string fullKey = key(suffix);
	output = fallback;
	if (manager.contains(fullKey.c_str())) {
		output.clear();
		try {
			const Vector<String>& configured = manager.getStringVector(fullKey.c_str());
			for (int i = 0; i < configured.size(); ++i)
				output.emplace_back(configured.get(i).toCharArray());
		} catch (...) {
			error = fullKey + " must be a string list";
			return false;
		}
	}
	if (output.size() > maximum) {
		error = fullKey + " exceeds its bounded entry count";
		return false;
	}
	std::set<std::string> unique;
	for (const std::string& entry : output) {
		if (!configuredName(entry) || !unique.insert(entry).second) {
			error = fullKey + " contains a malformed or duplicate exact name";
			return false;
		}
	}
	return true;
}

bool validateArithmetic(const EarnedFrsRewardPolicy::Config& value,
		std::string& error) {
	if (value.minimumCombatLevel == 0 || value.maxCombatLevel < value.minimumCombatLevel) {
		error = key("MaximumCombatLevel") + " must be at least MinimumCombatLevel > 0";
		return false;
	}
	if (value.xpPerCombatLevel == 0 || value.eliteMultiplierPermille == 0 ||
			value.bossMultiplierPermille == 0 || value.maxNpcBudget == 0 ||
			value.gcwVictoryBudget == 0 ||
			value.normalRaidBudget == 0 || value.signatureRaidBudget == 0) {
		error = std::string(PREFIX) + "XP values, budgets, and multipliers must be positive";
		return false;
	}
	const uint32_t officerAwards[] = {
		value.officerSgtMajorAward, value.officerWarrantOneAward,
		value.officerWarrantTwoAward, value.officerSecondLieutenantAward,
		value.officerFirstLieutenantAward, value.officerCaptainAward,
		value.officerMajorAward, value.officerLieutenantColonelAward,
		value.officerColonelAward, value.officerHighColonelAward,
		value.officerBrigadierGeneralAward,
		value.officerMajorGeneralAward, value.officerLieutenantGeneralAward,
		value.officerGeneralAward, value.officerHighGeneralAward,
		value.officerSurfaceMarshalAward
	};
	uint32_t previousAward = 0;
	for (uint32_t award : officerAwards) {
		if (award <= previousAward || award > value.maxNpcBudget) {
			error = std::string(PREFIX) +
					"officer awards must be positive, strictly ascending, and no greater than MaximumNpcBudget";
			return false;
		}
		previousAward = award;
	}
	if (value.minimumMeaningfulContributionBasisPoints > 10000 ||
			value.maximumSupportBasisPoints > 10000 ||
			value.minimumMeaningfulContributionBasisPoints > value.maximumSupportBasisPoints) {
		error = std::string(PREFIX) + "contribution thresholds must be ordered within 0..10000 basis points";
		return false;
	}
	const __uint128_t base = static_cast<__uint128_t>(value.maxCombatLevel) *
			value.xpPerCombatLevel;
	const uint32_t multiplier = std::max(value.eliteMultiplierPermille,
			value.bossMultiplierPermille);
	if (base > INT_MAX || base * multiplier / 1000 > INT_MAX) {
		error = std::string(PREFIX) + "level and multiplier product exceeds the signed XP journal bound";
		return false;
	}
	return true;
}

}

bool loadValidated(conf::ConfigManager& manager,
		EarnedFrsRewardPolicy::Config& output, std::string& error) {
	EarnedFrsRewardPolicy::Config candidate;
	if (!readUnsigned(manager, "MinimumCombatLevel", candidate.minimumCombatLevel,
			candidate.minimumCombatLevel, error) ||
			!readUnsigned(manager, "XpPerCombatLevel", candidate.xpPerCombatLevel,
			candidate.xpPerCombatLevel, error) ||
			!readUnsigned(manager, "MaximumCombatLevel", candidate.maxCombatLevel,
			candidate.maxCombatLevel, error) ||
			!readUnsigned(manager, "EliteMultiplierPermille", candidate.eliteMultiplierPermille,
			candidate.eliteMultiplierPermille, error) ||
			!readUnsigned(manager, "BossMultiplierPermille", candidate.bossMultiplierPermille,
			candidate.bossMultiplierPermille, error) ||
			!readUnsigned(manager, "MaximumNpcBudget", candidate.maxNpcBudget,
			candidate.maxNpcBudget, error) ||
			!readUnsigned(manager, "OfficerSgtMajorAward",
			candidate.officerSgtMajorAward, candidate.officerSgtMajorAward, error) ||
			!readUnsigned(manager, "OfficerWarrantOneAward",
			candidate.officerWarrantOneAward, candidate.officerWarrantOneAward, error) ||
			!readUnsigned(manager, "OfficerWarrantTwoAward",
			candidate.officerWarrantTwoAward, candidate.officerWarrantTwoAward, error) ||
			!readUnsigned(manager, "OfficerSecondLieutenantAward",
			candidate.officerSecondLieutenantAward,
			candidate.officerSecondLieutenantAward, error) ||
			!readUnsigned(manager, "OfficerFirstLieutenantAward",
			candidate.officerFirstLieutenantAward,
			candidate.officerFirstLieutenantAward, error) ||
			!readUnsigned(manager, "OfficerCaptainAward",
			candidate.officerCaptainAward, candidate.officerCaptainAward, error) ||
			!readUnsigned(manager, "OfficerMajorAward",
			candidate.officerMajorAward, candidate.officerMajorAward, error) ||
			!readUnsigned(manager, "OfficerLieutenantColonelAward",
			candidate.officerLieutenantColonelAward,
			candidate.officerLieutenantColonelAward, error) ||
			!readUnsigned(manager, "OfficerColonelAward",
			candidate.officerColonelAward, candidate.officerColonelAward, error) ||
			!readUnsigned(manager, "OfficerHighColonelAward",
			candidate.officerHighColonelAward,
			candidate.officerHighColonelAward, error) ||
			!readUnsigned(manager, "OfficerBrigadierGeneralAward",
			candidate.officerBrigadierGeneralAward,
			candidate.officerBrigadierGeneralAward, error) ||
			!readUnsigned(manager, "OfficerMajorGeneralAward",
			candidate.officerMajorGeneralAward,
			candidate.officerMajorGeneralAward, error) ||
			!readUnsigned(manager, "OfficerLieutenantGeneralAward",
			candidate.officerLieutenantGeneralAward,
			candidate.officerLieutenantGeneralAward, error) ||
			!readUnsigned(manager, "OfficerGeneralAward",
			candidate.officerGeneralAward, candidate.officerGeneralAward, error) ||
			!readUnsigned(manager, "OfficerHighGeneralAward",
			candidate.officerHighGeneralAward,
			candidate.officerHighGeneralAward, error) ||
			!readUnsigned(manager, "OfficerSurfaceMarshalAward",
			candidate.officerSurfaceMarshalAward,
			candidate.officerSurfaceMarshalAward, error) ||
			!readUnsigned(manager, "GcwVictoryBudget", candidate.gcwVictoryBudget,
			candidate.gcwVictoryBudget, error) ||
			!readUnsigned(manager, "NormalRaidBudget", candidate.normalRaidBudget,
			candidate.normalRaidBudget, error) ||
			!readUnsigned(manager, "SignatureRaidBudget", candidate.signatureRaidBudget,
			candidate.signatureRaidBudget, error) ||
			!readUnsigned(manager, "MinimumMeaningfulContributionBasisPoints",
			candidate.minimumMeaningfulContributionBasisPoints,
			candidate.minimumMeaningfulContributionBasisPoints, error) ||
			!readUnsigned(manager, "MaximumSupportBasisPoints",
			candidate.maximumSupportBasisPoints,
			candidate.maximumSupportBasisPoints, error) ||
			!readList(manager, "ForceSocialGroups", candidate.forceSocialGroups,
			MAX_SOCIAL_GROUPS, candidate.forceSocialGroups, error) ||
			!readList(manager, "ForceTemplateOverrides", candidate.forceTemplateOverrides,
			MAX_TEMPLATE_OVERRIDES, candidate.forceTemplateOverrides, error) ||
			!readList(manager, "EliteTemplateOverrides", candidate.eliteTemplateOverrides,
			MAX_TEMPLATE_OVERRIDES, candidate.eliteTemplateOverrides, error) ||
			!readList(manager, "BossTemplateOverrides", candidate.bossTemplateOverrides,
			MAX_TEMPLATE_OVERRIDES, candidate.bossTemplateOverrides, error) ||
			!readList(manager, "OfficerSgtMajorTemplates",
			candidate.officerSgtMajorTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerSgtMajorTemplates, error) ||
			!readList(manager, "OfficerWarrantOneTemplates",
			candidate.officerWarrantOneTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerWarrantOneTemplates, error) ||
			!readList(manager, "OfficerWarrantTwoTemplates",
			candidate.officerWarrantTwoTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerWarrantTwoTemplates, error) ||
			!readList(manager, "OfficerSecondLieutenantTemplates",
			candidate.officerSecondLieutenantTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerSecondLieutenantTemplates, error) ||
			!readList(manager, "OfficerFirstLieutenantTemplates",
			candidate.officerFirstLieutenantTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerFirstLieutenantTemplates, error) ||
			!readList(manager, "OfficerCaptainTemplates",
			candidate.officerCaptainTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerCaptainTemplates, error) ||
			!readList(manager, "OfficerMajorTemplates", candidate.officerMajorTemplates,
			MAX_TEMPLATE_OVERRIDES, candidate.officerMajorTemplates, error) ||
			!readList(manager, "OfficerLieutenantColonelTemplates",
			candidate.officerLieutenantColonelTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerLieutenantColonelTemplates, error) ||
			!readList(manager, "OfficerColonelTemplates",
			candidate.officerColonelTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerColonelTemplates, error) ||
			!readList(manager, "OfficerHighColonelTemplates",
			candidate.officerHighColonelTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerHighColonelTemplates, error) ||
			!readList(manager, "OfficerBrigadierGeneralTemplates",
			candidate.officerBrigadierGeneralTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerBrigadierGeneralTemplates, error) ||
			!readList(manager, "OfficerMajorGeneralTemplates",
			candidate.officerMajorGeneralTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerMajorGeneralTemplates, error) ||
			!readList(manager, "OfficerLieutenantGeneralTemplates",
			candidate.officerLieutenantGeneralTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerLieutenantGeneralTemplates, error) ||
			!readList(manager, "OfficerGeneralTemplates",
			candidate.officerGeneralTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerGeneralTemplates, error) ||
			!readList(manager, "OfficerHighGeneralTemplates",
			candidate.officerHighGeneralTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerHighGeneralTemplates, error) ||
			!readList(manager, "OfficerSurfaceMarshalTemplates",
			candidate.officerSurfaceMarshalTemplates, MAX_TEMPLATE_OVERRIDES,
			candidate.officerSurfaceMarshalTemplates, error) ||
			!validateArithmetic(candidate, error))
		return false;
	std::set<std::string> elite(candidate.eliteTemplateOverrides.begin(),
			candidate.eliteTemplateOverrides.end());
	for (const std::string& boss : candidate.bossTemplateOverrides) {
		if (elite.count(boss) != 0) {
			error = std::string(PREFIX) + "elite and boss exact lists must not overlap";
			return false;
		}
	}
	const std::vector<std::string>* officerRanks[] = {
		&candidate.officerSgtMajorTemplates,
		&candidate.officerWarrantOneTemplates,
		&candidate.officerWarrantTwoTemplates,
		&candidate.officerSecondLieutenantTemplates,
		&candidate.officerFirstLieutenantTemplates,
		&candidate.officerCaptainTemplates,
		&candidate.officerMajorTemplates,
		&candidate.officerLieutenantColonelTemplates,
		&candidate.officerColonelTemplates,
		&candidate.officerHighColonelTemplates,
		&candidate.officerBrigadierGeneralTemplates,
		&candidate.officerMajorGeneralTemplates,
		&candidate.officerLieutenantGeneralTemplates,
		&candidate.officerGeneralTemplates,
		&candidate.officerHighGeneralTemplates,
		&candidate.officerSurfaceMarshalTemplates
	};
	std::set<std::string> officerTemplates;
	for (const std::vector<std::string>* rank : officerRanks) {
		for (const std::string& templateName : *rank) {
			if (!officerTemplates.insert(templateName).second) {
				error = std::string(PREFIX) +
						"officer exact template lists must not overlap";
				return false;
			}
		}
	}
	output = candidate;
	error.clear();
	return true;
}

bool current(EarnedFrsRewardPolicy::Config& output) {
	static std::mutex mutex;
	static int loadedVersion = -1;
	static bool valid = false;
	static EarnedFrsRewardPolicy::Config cached;
	conf::ConfigManager* manager = conf::ConfigManager::instance();
	if (manager == nullptr)
		return false;
	const int version = manager->getConfigVersion();
	std::lock_guard<std::mutex> guard(mutex);
	if (version != loadedVersion) {
		std::string error;
		valid = loadValidated(*manager, cached, error);
		loadedVersion = version;
		if (!valid)
			Logger::console.error(("Earned FRS reward configuration rejected: " + error).c_str());
	}
	if (valid)
		output = cached;
	return valid;
}

}
