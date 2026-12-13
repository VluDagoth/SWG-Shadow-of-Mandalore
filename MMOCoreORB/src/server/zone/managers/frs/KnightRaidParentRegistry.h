#pragma once

#include <cmath>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Narrow non-owning lifecycle bridge for temporary mission interiors. Mission
// creation/removal owns registration and closing; raids can only attach. No
// engine callback is ever made while this registry's mutex is held.
namespace KnightRaidParents {

struct SpawnContext {
	uint64_t buildingID = 0;
	uint64_t generation = 0;
	uint64_t cellID = 0;
	std::string zone;
	float x = 0;
	float z = 0;
	float y = 0;
	float exitX = 0;
	float exitZ = 0;
	float exitY = 0;

	bool finite() const {
		return !zone.empty() && std::isfinite(x) && std::isfinite(z) &&
				std::isfinite(y) && std::isfinite(exitX) &&
				std::isfinite(exitZ) && std::isfinite(exitY);
	}
	bool validParent() const {
		return buildingID != 0 && generation != 0 && cellID != 0 && finite();
	}
	bool validOutdoor() const {
		return buildingID == 0 && generation == 0 && cellID == 0 && finite();
	}
};

struct RaidIdentity {
	uint64_t ownerID = 0;
	uint64_t generation = 0;

	bool valid() const { return ownerID != 0 && generation != 0; }
	bool operator==(const RaidIdentity& other) const {
		return ownerID == other.ownerID && generation == other.generation;
	}
};

struct RaidIdentityHash {
	size_t operator()(const RaidIdentity& value) const {
		return std::hash<uint64_t>()(value.ownerID) ^
				(std::hash<uint64_t>()(value.generation) << 1);
	}
};

class Registry {
	struct Entry {
		uint64_t generation = 0;
		std::string zone;
		float exitX = 0;
		float exitZ = 0;
		float exitY = 0;
		bool closing = false;
		std::unordered_set<uint64_t> allowedCells;
		std::unordered_set<RaidIdentity, RaidIdentityHash> attachments;
	};

	mutable std::mutex mutex;
	std::unordered_map<uint64_t, Entry> entries;

	bool removableUnlocked(uint64_t buildingID, uint64_t generation) const {
		auto found = entries.find(buildingID);
		return found != entries.end() && found->second.generation == generation &&
				found->second.closing && found->second.attachments.empty();
	}

public:
	static Registry& instance() {
		static Registry value;
		return value;
	}

	bool registerParent(uint64_t buildingID, uint64_t generation,
			const std::string& zone, const std::vector<uint64_t>& allowedCells,
			float exitX, float exitZ, float exitY) {
		if (buildingID == 0 || generation == 0 || zone.empty() ||
				allowedCells.empty() || !std::isfinite(exitX) ||
				!std::isfinite(exitZ) || !std::isfinite(exitY))
			return false;
		Entry candidate;
		candidate.generation = generation;
		candidate.zone = zone;
		candidate.exitX = exitX;
		candidate.exitZ = exitZ;
		candidate.exitY = exitY;
		for (uint64_t cellID : allowedCells) {
			if (cellID == 0)
				return false;
			candidate.allowedCells.insert(cellID);
		}
		std::lock_guard<std::mutex> guard(mutex);
		return entries.emplace(buildingID, std::move(candidate)).second;
	}

	bool attach(uint64_t buildingID, uint64_t parentGeneration,
			uint64_t ownerID, uint64_t raidGeneration) {
		RaidIdentity raid{ownerID, raidGeneration};
		if (!raid.valid())
			return false;
		std::lock_guard<std::mutex> guard(mutex);
		auto found = entries.find(buildingID);
		if (found == entries.end() || found->second.closing ||
				found->second.generation != parentGeneration)
			return false;
		return found->second.attachments.insert(raid).second;
	}

	bool context(uint64_t buildingID, uint64_t parentGeneration,
			uint64_t cellID, float x, float z, float y, SpawnContext& out) const {
		if (!std::isfinite(x) || !std::isfinite(z) || !std::isfinite(y))
			return false;
		std::lock_guard<std::mutex> guard(mutex);
		auto found = entries.find(buildingID);
		if (found == entries.end() || found->second.closing ||
				found->second.generation != parentGeneration ||
				found->second.allowedCells.count(cellID) == 0)
			return false;
		out.buildingID = buildingID;
		out.generation = parentGeneration;
		out.cellID = cellID;
		out.zone = found->second.zone;
		out.x = x;
		out.z = z;
		out.y = y;
		out.exitX = found->second.exitX;
		out.exitZ = found->second.exitZ;
		out.exitY = found->second.exitY;
		return out.validParent();
	}

	bool detach(uint64_t buildingID, uint64_t parentGeneration,
			uint64_t ownerID, uint64_t raidGeneration) {
		const RaidIdentity raid{ownerID, raidGeneration};
		if (!raid.valid())
			return false;
		std::lock_guard<std::mutex> guard(mutex);
		auto found = entries.find(buildingID);
		if (found == entries.end() || found->second.generation != parentGeneration)
			return false;
		return found->second.attachments.erase(raid) == 1;
	}

	// Snapshot callers after closing is committed, so callbacks run outside the
	// mutex. Repeating the exact close returns the remaining exact attachments.
	bool beginClosing(uint64_t buildingID, uint64_t generation,
			std::vector<RaidIdentity>& attachments) {
		attachments.clear();
		{
			std::lock_guard<std::mutex> guard(mutex);
			auto found = entries.find(buildingID);
			if (found == entries.end() || found->second.generation != generation)
				return false;
			found->second.closing = true;
			attachments.assign(found->second.attachments.begin(),
					found->second.attachments.end());
		}
		return true;
	}

	bool registered(uint64_t buildingID, uint64_t generation) const {
		std::lock_guard<std::mutex> guard(mutex);
		auto found = entries.find(buildingID);
		return found != entries.end() && found->second.generation == generation;
	}

	bool removable(uint64_t buildingID, uint64_t generation) const {
		std::lock_guard<std::mutex> guard(mutex);
		return removableUnlocked(buildingID, generation);
	}

	bool eraseClosed(uint64_t buildingID, uint64_t generation) {
		std::lock_guard<std::mutex> guard(mutex);
		if (!removableUnlocked(buildingID, generation))
			return false;
		entries.erase(buildingID);
		return true;
	}
};

} // namespace KnightRaidParents
