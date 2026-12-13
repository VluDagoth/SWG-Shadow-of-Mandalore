#include "EncounterSiteLease.h"

#include <algorithm>
#include <cmath>

namespace EncounterSiteLease {

Registry& Registry::instance() {
	static Registry registry;
	return registry;
}

bool Registry::valid(const Key& key, const std::string& zone, float x, float y,
		float extent) {
	const auto kind = static_cast<uint8_t>(key.kind);
	return kind >= static_cast<uint8_t>(Kind::MISSION) &&
			kind <= static_cast<uint8_t>(Kind::WORLD_PLACEMENT) && key.owner != 0 &&
			(key.kind == Kind::MISSION || key.generation != 0) && !zone.empty() &&
			std::isfinite(x) && std::isfinite(y) && std::isfinite(extent) &&
			extent >= 0.f;
}

bool Registry::availableLocked(const Key& key, const std::string& zone, float x,
		float y, float extent) const {
	if (!valid(key, zone, x, y, extent))
		return false;
	for (const auto& lease : leases) {
		if (lease.key == key || lease.zone != zone)
			continue;
		const bool placement = key.kind == Kind::WORLD_PLACEMENT ||
				lease.key.kind == Kind::WORLD_PLACEMENT;
		// World placement protects personal trials only. Do not alter ambient
		// density elsewhere, mission publication at its own lease, or raid rules.
		if (placement && key.kind != Kind::PERSONAL_TRIAL &&
				lease.key.kind != Kind::PERSONAL_TRIAL) continue;
		const float required = placement ? extent + lease.extent :
				std::max(MINIMUM_CENTER_SEPARATION, extent + lease.extent);
		const float dx = x - lease.x;
		const float dy = y - lease.y;
		if (dx * dx + dy * dy < required * required)
			return false;
	}
	return true;
}

bool Registry::available(const Key& key, const std::string& zone, float x, float y,
		float extent) const {
	std::lock_guard<std::mutex> guard(mutex);
	return availableLocked(key, zone, x, y, extent);
}

bool Registry::acquire(const Key& key, const std::string& zone, float x, float y,
		float extent) {
	std::lock_guard<std::mutex> guard(mutex);
	if (!availableLocked(key, zone, x, y, extent))
		return false;
	auto existing = std::find_if(leases.begin(), leases.end(),
			[&](const Lease& lease) { return lease.key == key; });
	const Lease replacement{key, zone, x, y, extent};
	if (existing == leases.end())
		leases.push_back(replacement);
	else
		*existing = replacement;
	return true;
}

bool Registry::release(const Key& key) {
	std::lock_guard<std::mutex> guard(mutex);
	const auto oldSize = leases.size();
	leases.erase(std::remove_if(leases.begin(), leases.end(),
			[&](const Lease& lease) { return lease.key == key; }), leases.end());
	return leases.size() != oldSize;
}

bool Registry::contains(const Key& key) const {
	std::lock_guard<std::mutex> guard(mutex);
	return std::any_of(leases.begin(), leases.end(),
			[&](const Lease& lease) { return lease.key == key; });
}

size_t Registry::size() const {
	std::lock_guard<std::mutex> guard(mutex);
	return leases.size();
}

} // namespace EncounterSiteLease
