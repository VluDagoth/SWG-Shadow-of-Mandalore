#pragma once
#include "VluCommandoDemolitionPolicy.h"
#include "VluStructureTransferGate.h"
#include <vector>

// Never wait for an object/container lock while the admission gate is exclusive.
// No lazy loading is permitted: an incomplete graph is an ineligible graph.
class VluDemolitionSnapshot {
    VluStructureTransferGate::Snapshot gate;
    std::vector<ManagedReference<SceneObject*>> retained;
    std::vector<SceneObject*> objectLocks;
    std::vector<ReadWriteLock*> containerLocks;
    std::set<SceneObject*> seen;
    std::vector<std::uint64_t> ids;
    bool valid = false;

    void releaseLocks() {
        gate.release();
        for (auto i = containerLocks.rbegin(); i != containerLocks.rend(); ++i) (*i)->unlock();
        for (auto i = objectLocks.rbegin(); i != objectLocks.rend(); ++i) (*i)->unlock();
        containerLocks.clear(); objectLocks.clear();
    }

    bool node(SceneObject* object, int depth = 0) {
        if (object == nullptr || depth > 32 || retained.size() >= 4096) return false;
        if (!seen.insert(object).second) return true;
        retained.push_back(object);
        if (!object->isLockedByCurrentThread()) {
            objectLocks.reserve(objectLocks.size() + 1);
            if (!object->tryWLock()) return false;
            objectLocks.push_back(object);
        }
        auto lock = object->getContainerLock();
        if (lock == nullptr) return false;
        if (!lock->isLockedByCurrentThread()) {
            containerLocks.reserve(containerLocks.size() + 1);
            if (!lock->tryWLock()) return false;
            containerLocks.push_back(lock);
        }
        if (!object->isContainerLoaded()) return false;
        ids.push_back(object->getObjectID());
        for (int i = 0; i < object->getContainerObjectsSize(); ++i)
            if (!node(object->getContainerObject(i), depth + 1)) return false;
        for (int i = 0; i < object->getSlottedObjectsSize(); ++i)
            if (!node(object->getSlottedObject(i), depth + 1)) return false;
        const auto* children = object->getChildObjects();
        for (int i = 0; i < children->size(); ++i)
            if (!node(children->get(i), depth + 1)) return false;
        return true;
    }
public:
    explicit VluDemolitionSnapshot(BuildingObject* building) {
      try {
        if (!gate.acquired() || building == nullptr || !node(building)) return;
        const int count = building->getTotalCellNumber();
        if (count <= 0 || count > 512 || building->getMapCellSize() != count) return;
        for (int i = 1; i <= count; ++i)
            if (!node(building->getCell(i))) return;
        if (building->getSignObject() != nullptr && !node(building->getSignObject())) return;
        valid = VluCommandoDemolitionPolicy::Inspection(building).inspect() ==
            VluCommandoDemolitionPolicy::Contents::Empty;
      } catch (...) {
        releaseLocks();
        throw;
      }
    }
    ~VluDemolitionSnapshot() {
        // The gate must be released before cleanup can trigger any transfers.
        releaseLocks();
    }
    bool empty() const { return valid; }
    bool seal() {
        if (!valid || !gate.seal(ids)) return false;
        // IDs now reject admissions independently. Do not carry the entire
        // graph's locks into native observer/world/database cleanup.
        releaseLocks();
        return true;
    }
    VluDemolitionSnapshot(const VluDemolitionSnapshot&) = delete;
    VluDemolitionSnapshot& operator=(const VluDemolitionSnapshot&) = delete;
};
