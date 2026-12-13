#ifndef VLU_GCW_UPGRADE_OWNER_H
#define VLU_GCW_UPGRADE_OWNER_H
#include "server/zone/objects/scene/SceneObject.h"
namespace VluGcwUpgradeOwner {
inline bool allows(ManagedWeakReference<QuadTreeEntry*> parent) {
    Reference<SceneObject*> current = parent.get().castTo<SceneObject*>();
    for (int depth = 0; current != nullptr && depth < 32; ++depth) {
        if (current->isCreatureObject()) return current->isPlayerCreature();
        current = current->getParent().get();
    }
    return current == nullptr; // Unowned display allowed; NPCs and cycles denied.
}
}
#endif
