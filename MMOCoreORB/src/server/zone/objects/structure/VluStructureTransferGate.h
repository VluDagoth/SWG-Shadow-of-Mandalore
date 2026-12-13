#pragma once
#include <cstdint>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <unordered_set>
#include <vector>

// Transfers share a read gate, not an exclusive global transfer mutex. Only the
// short, non-blocking demolition snapshot takes exclusive ownership. It must
// never wait for object/container locks or load objects while holding this gate.
// Sealed IDs remain rejected after parents detach during destruction; pointers
// are not retained or reused as identity. Normal transfers remain concurrent.
namespace VluStructureTransferGate {
struct Registry {
    std::shared_timed_mutex mutex;
    std::unordered_set<std::uint64_t> sealed;
};
inline Registry& registry() { static Registry value; return value; }
inline unsigned& depth() { static thread_local unsigned value = 0; return value; }
inline bool& snapshotHeld() { static thread_local bool value = false; return value; }

class Operation {
    std::shared_lock<std::shared_timed_mutex> lock;
public:
    Operation() : lock(registry().mutex, std::defer_lock) {
        if (snapshotHeld()) throw std::logic_error("Mutation attempted inside demolition snapshot");
        if (depth() == 0) lock.lock();
        ++depth();
    }
    ~Operation() { --depth(); }
    Operation(const Operation&) = delete;
    Operation& operator=(const Operation&) = delete;
    bool allows(std::uint64_t id) const { return registry().sealed.count(id) == 0; }
    bool hasSealed() const { return !registry().sealed.empty(); }
};

class Snapshot {
    std::unique_lock<std::shared_timed_mutex> lock;
public:
    Snapshot() : lock(registry().mutex, std::defer_lock) {
        if (depth() == 0 && !snapshotHeld()) lock.try_lock();
        if (acquired()) snapshotHeld() = true;
    }
    ~Snapshot() { release(); }
    bool acquired() const { return lock.owns_lock(); }
    bool seal(const std::vector<std::uint64_t>& ids) {
        if (!acquired() || ids.empty() || registry().sealed.size() + ids.size() > 100000) return false;
        for (auto id : ids) if (id == 0 || registry().sealed.count(id)) return false;
        // Allocation failure must not leave half a batch sealed.
        auto next = registry().sealed;
        next.insert(ids.begin(), ids.end());
        registry().sealed.swap(next);
        return true;
    }
    bool unseal(const std::vector<std::uint64_t>& ids) {
        if (!acquired()) return false;
        for (auto id : ids) registry().sealed.erase(id);
        return true;
    }
    void release() { if (lock.owns_lock()) { snapshotHeld() = false; lock.unlock(); } }
};
}
