#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace EncounterSiteLease {

constexpr float MINIMUM_CENTER_SEPARATION = 250.f;

enum class Kind : uint8_t {
	MISSION = 1,
	PERSONAL_TRIAL = 2,
	PERSONAL_RAID = 3,
	WORLD_PLACEMENT = 4
};

struct Key {
	Kind kind = Kind::MISSION;
	uint64_t owner = 0;
	uint64_t generation = 0;

	static Key mission(uint64_t objectiveID) {
		return Key{Kind::MISSION, objectiveID, 0};
	}
	static Key personalTrial(uint64_t playerID, uint64_t attemptGeneration) {
		return Key{Kind::PERSONAL_TRIAL, playerID, attemptGeneration};
	}
	static Key personalRaid(uint64_t playerID, uint64_t attemptGeneration) {
		return Key{Kind::PERSONAL_RAID, playerID, attemptGeneration};
	}
	static Key worldPlacement(uint64_t objectID) {
		return Key{Kind::WORLD_PLACEMENT, objectID, 1};
	}
	bool operator==(const Key& other) const {
		return kind == other.kind && owner == other.owner && generation == other.generation;
	}
};

class Registry {
	struct Lease {
		Key key;
		std::string zone;
		float x = 0;
		float y = 0;
		float extent = 0;
	};

	mutable std::mutex mutex;
	std::vector<Lease> leases;

	static bool valid(const Key& key, const std::string& zone, float x, float y,
			float extent);
	bool availableLocked(const Key& key, const std::string& zone, float x, float y,
			float extent) const;

public:
	static Registry& instance();

	bool available(const Key& key, const std::string& zone, float x, float y,
			float extent = 0) const;
	bool acquire(const Key& key, const std::string& zone, float x, float y,
			float extent = 0);
	bool release(const Key& key);
	bool contains(const Key& key) const;
	size_t size() const;
};

// Keep the reservation across world validation/publication, but never keep the
// registry mutex across world callbacks. Failure, return and exceptions release it.
class ScopedLease {
	Registry& registry;
	Key key;
	bool held;
public:
	ScopedLease(Registry& registry, const Key& key, const std::string& zone,
			float x, float y, float extent) : registry(registry), key(key),
			held(registry.acquire(key, zone, x, y, extent)) {}
	~ScopedLease() { if (held) registry.release(key); }
	ScopedLease(const ScopedLease&) = delete;
	ScopedLease& operator=(const ScopedLease&) = delete;
	explicit operator bool() const { return held; }
	void retain() { held = false; } // Transfer lifetime to the encounter session.
};

} // namespace EncounterSiteLease
