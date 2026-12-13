#pragma once

#include "system/lang/String.h"

namespace ClientVersionPolicy {
	// Only this explicit server configuration enables migration. Never accept
	// the configuration label itself as a client version.
	constexpr char migration[] = "SOM-X64-000001+20050408-18:00";
	constexpr char legacy[] = "20050408-18:00";
	constexpr char x64[] = "SOM-X64-000001";

	inline bool accepts(const String& required, const String& version) {
		if (required == migration) {
			return (version.length() == sizeof(legacy) - 1 && version == legacy) ||
			       (version.length() == sizeof(x64) - 1 && version == x64);
		}

		return required.isEmpty() || required == version;
	}
}
