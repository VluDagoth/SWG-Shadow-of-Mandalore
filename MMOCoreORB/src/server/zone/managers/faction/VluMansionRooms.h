#pragma once
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
struct lua_State;

namespace VluMansionRooms {
int refresh(lua_State*);
inline int requiredTier(SceneObject* object) {
    if(object==nullptr || !object->isCellObject())return 0;
    auto parent=object->getParent().get();
    if(!parent || parent->getServerObjectCRC()!=STRING_HASHCODE("object/building/player/vlu_black_sun_mansion.iff"))return 0;
    auto cell=cast<CellObject*>(object);
    return cell->getCellNumber()==11 ? 1 : (cell->getCellNumber()==13 ? 2 : 0);
}
inline bool allowsTier(int required,const String& earned) {
    return required==0 || ((required==1 || required==2) &&
        (earned=="2" || (required==1 && earned=="1")));
}
inline bool allows(SceneObject* cell,SceneObject* object) {
    const int required=requiredTier(cell);
    if(required==0 || object==nullptr || !object->isPlayerCreature())return true;
    auto player=object->asCreatureObject();
    auto parent=cell->getParent().get();
    auto ghost=player ? player->getPlayerObject() : nullptr;
    return ghost && parent && parent->isBuildingObject() && parent->asBuildingObject()->isAllowedEntry(player) &&
        allowsTier(required,ghost->getScreenPlayData("VluMansionOperations","room_tier"));
}
}
