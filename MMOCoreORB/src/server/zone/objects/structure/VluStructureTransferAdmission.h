#pragma once
#include <set>
#include "VluStructureTransferGate.h"
#include "server/zone/objects/scene/SceneObject.h"

class VluStructureTransferAdmission {
    VluStructureTransferGate::Operation operation;
public:
    bool allows(SceneObject* object) const {
        if (!operation.hasSealed()) return true;
        std::set<SceneObject*> visited;
        ManagedReference<SceneObject*> current = object;
        while (current != nullptr) {
            if (visited.size() >= 64 || !visited.insert(current).second ||
                !operation.allows(current->getObjectID())) return false;
            current = current->getParent().get();
        }
        return true;
    }
};
