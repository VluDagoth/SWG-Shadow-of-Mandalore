#pragma once
#include <ctime>
#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/waypoint/WaypointObject.h"
#include "server/zone/objects/creature/buffs/RangerVisibility.h"

class RangerTrackResultSuiCallback : public SuiCallback {
    int trackType;
    time_t expires;
public:
    RangerTrackResultSuiCallback(ZoneServer* server, int type)
        : SuiCallback(server), trackType(type), expires(std::time(nullptr) + 60) {}

    void run(CreatureObject* player, SuiBox* box, uint32 eventIndex, Vector<UnicodeString>* args) override {
        if (eventIndex != 0 || player == nullptr || box == nullptr || !box->isListBox() ||
            args == nullptr || args->size() < 1 || server == nullptr || std::time(nullptr) > expires ||
            !player->isPlayerCreature() || !player->hasSkill("outdoors_ranger_novice") ||
            player->getZone() == nullptr || player->getParentID() != 0 ||
            player->isDead() || player->isIncapacitated()) return;
        if ((trackType == 1 && !player->hasSkill("outdoors_ranger_harvest_02")) ||
            (trackType == 2 && !player->hasSkill("outdoors_ranger_harvest_04"))) return;
        auto list = cast<SuiListBox*>(box);
        const int index = Integer::valueOf(args->get(0).toString());
        if (index < 0 || index >= list->getMenuSize()) return;
        auto object = server->getObject(list->getMenuObjectID(index));
        auto target = object != nullptr ? object->asCreatureObject() : nullptr;
        auto ghost = player->getPlayerObject();
        if (target == nullptr || ghost == nullptr) return;
        Locker targetLock(target, player);
        if (target == player || target->getZone() != player->getZone() ||
            target->getParentID() != 0 || target->isInvisible() || RangerVisibility::hiddenFrom(target, player) || target->isDead() ||
            !player->isInRange(target, 2048)) {
            player->sendSystemMessage("That trail is no longer available. Track the area again.");
            return;
        }
        // Separate from find/friend/mission waypoints; each selection replaces
        // only the previous Ranger tracking marker, never player-created markers.
        constexpr int rangerWaypoint = 15401;
        ManagedReference<WaypointObject*> waypoint = server->createObject(0xc456e788, 1).castTo<WaypointObject*>();
        if (waypoint == nullptr) return;
        Locker waypointLock(waypoint);
        waypoint->setPlanetCRC(target->getPlanetCRC());
        waypoint->setPosition(target->getWorldPositionX(), 0, target->getWorldPositionY());
        waypoint->setColor(WaypointObject::COLOR_GREEN);
        waypoint->setCustomObjectName(target->getDisplayedName(), false);
        waypoint->setSpecialTypeID(rangerWaypoint);
        waypoint->setActive(true);
        ghost->addWaypoint(waypoint, false, true);
        player->sendSystemMessage("Tracking waypoint set to the target's last known position.");
    }
};
