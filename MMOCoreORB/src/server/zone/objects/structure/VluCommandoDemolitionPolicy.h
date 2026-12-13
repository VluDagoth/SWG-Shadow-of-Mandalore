#pragma once
#include <set>
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/tangible/sign/SignObject.h"

namespace VluCommandoDemolitionPolicy {
enum class Contents { Empty, StoredItems, Occupied, Incomplete, TooComplex };
enum class Target { None, EmptyPlayerBuilding, FactionBuilding };

// Input to final admission, not permission inferred from a name or appearance.
// The caller must obtain these facts from authoritative objects at execution.
struct Eligibility {
    bool masterCommando = false;
    bool activePlayer = false;
    bool outdoors = false;
    bool inRangeAndLineOfSight = false;
    bool enemy = false;
    bool playerBuilding = false;
    bool factionBuilding = false;
    bool protectedInfrastructure = true;
    bool ownerOnline = false;
    bool factionDestructionGatesPassed = false;
};

inline Target eligible(const Eligibility& facts, Contents contents) {
    if (!facts.masterCommando || !facts.activePlayer || !facts.outdoors ||
        !facts.inRangeAndLineOfSight || !facts.enemy || facts.protectedInfrastructure ||
        contents != Contents::Empty) return Target::None;
    if (facts.factionBuilding)
        return facts.factionDestructionGatesPassed ? Target::FactionBuilding : Target::None;
    return facts.playerBuilding && facts.ownerOnline ? Target::EmptyPlayerBuilding : Target::None;
}

// Read-only content inspection for a STABLE graph supplied by the caller.
// This is NOT a destruction authorization or a concurrency guard. Ordinary
// building locks do not serialize every ContainerComponent transfer. The future
// execution path must exclude incoming transfers and repeat this inspection
// immediately before destruction; no command may delete from this snapshot alone.
class Inspection {
    BuildingObject* building;
    std::set<SceneObject*> cells;
    std::set<SceneObject*> inspected;
    std::set<SceneObject*> active;
    int visits = 0;
    static constexpr int MAX_VISITS = 4096;
    static constexpr int MAX_CELLS = 512;

    bool intrinsic(SceneObject* object) const {
        return object != nullptr && (building->containsChildObject(object) ||
            object == building->getSignObject());
    }

    Contents fixture(SceneObject* object, bool registered, int depth = 0) {
        if (object == nullptr || object == building) return Contents::Incomplete;
        if (++visits > MAX_VISITS || depth > 32) return Contents::TooComplex;
        if (cells.count(object)) return Contents::Empty;
        if (object->isCellObject()) return Contents::Incomplete;
        if (object->isCreatureObject() || object->isVendor() || object->isPet()) return Contents::Occupied;
        if (!registered) return Contents::StoredItems;
        auto parent = object->getParent().get();
        if (parent != nullptr && parent != building && !cells.count(parent) && !active.count(parent))
            return Contents::Incomplete;
        if (active.count(object)) return Contents::Incomplete;
        if (inspected.count(object)) return Contents::Empty;
        // Empty player containers are rejected above. Registered fixtures may
        // remain, but their inventories/slots must contain absolutely nothing.
        if (object->getContainerObjectsSize() != 0 || object->getSlottedObjectsSize() != 0)
            return Contents::StoredItems;
        active.insert(object);
        const auto* children = object->getChildObjects();
        for (int i = 0; i < children->size(); ++i) {
            const auto result = fixture(children->get(i), true, depth + 1);
            if (result != Contents::Empty) return result;
        }
        active.erase(object);
        inspected.insert(object);
        return Contents::Empty;
    }

public:
    explicit Inspection(BuildingObject* value) : building(value) {}

    Contents inspect() {
        if (building == nullptr) return Contents::Incomplete;
        // Make repeated calls independent; an old result cannot hide new items.
        cells.clear(); inspected.clear(); active.clear(); visits = 0;
        if (building->getRegisteredChildCreatureCount() != 0) return Contents::Occupied;
        const int count = building->getTotalCellNumber();
        if (count <= 0) return Contents::Incomplete;
        if (count > MAX_CELLS) return Contents::TooComplex;
        if (building->getMapCellSize() != count) return Contents::Incomplete;
        for (int i = 1; i <= count; ++i) {
            auto cell = building->getCell(i);
            if (cell == nullptr || cell->getParent().get() != building || !cells.insert(cell).second)
                return Contents::Incomplete;
        }
        for (auto object : cells) {
            auto cell = static_cast<CellObject*>(object);
            if (cell->getSlottedObjectsSize() != 0) return Contents::Incomplete;
            for (int i = 0; i < cell->getContainerObjectsSize(); ++i) {
                auto item = cell->getContainerObject(i);
                if (item == nullptr || item->getParent().get() != cell) return Contents::Incomplete;
                const auto result = fixture(item, intrinsic(item));
                if (result != Contents::Empty) return result;
            }
        }
        // Include external fixtures, signs, slotted/root contents and unknown
        // cells, not just the visible rooms or the native house item counter.
        const auto* children = building->getChildObjects();
        for (int i = 0; i < children->size(); ++i) {
            const auto result = fixture(children->get(i), true);
            if (result != Contents::Empty) return result;
        }
        if (building->getSignObject() != nullptr) {
            const auto result = fixture(building->getSignObject(), true);
            if (result != Contents::Empty) return result;
        }
        for (int i = 0; i < building->getContainerObjectsSize(); ++i) {
            auto item = building->getContainerObject(i);
            const auto result = fixture(item, intrinsic(item));
            if (result != Contents::Empty) return result;
        }
        for (int i = 0; i < building->getSlottedObjectsSize(); ++i) {
            auto item = building->getSlottedObject(i);
            const auto result = fixture(item, intrinsic(item));
            if (result != Contents::Empty) return result;
        }
        return Contents::Empty;
    }
};
}
