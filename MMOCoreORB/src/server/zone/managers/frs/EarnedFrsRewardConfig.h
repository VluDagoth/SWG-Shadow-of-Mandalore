#pragma once

#include <string>

#include "EarnedFrsRewardPolicy.h"

namespace conf { class ConfigManager; }

namespace EarnedFrsRewardConfig {

// Reads one complete immutable snapshot. On failure, output is unchanged.
bool loadValidated(conf::ConfigManager& manager,
		EarnedFrsRewardPolicy::Config& output, std::string& error);

// Cached production adapter, automatically refreshed with ConfigManager's
// version. Invalid configuration fails closed and is logged once per version.
bool current(EarnedFrsRewardPolicy::Config& output);

}
