#pragma once
#include "server/zone/objects/tangible/component/Component.h"

namespace VluRecruiterComponents {
inline bool initialize(SceneObject* item, const String& path) {
    const bool handler=path=="object/tangible/component/weapon/vlu_field_power_handler.iff";
    const bool motor=path=="object/tangible/component/weapon/vlu_field_vibro_motor.iff";
    if (!handler && !motor) return true;
    if (!item || !item->isComponent()) return false;
    auto component=cast<Component*>(item);
    // Called only for a newly allocated catalogue delivery, before its atomic
    // persistence. Reload and stack splitting never replenish these values.
    component->addProperty("mindamage",250,0,"expDamage");
    component->addProperty("maxdamage",500,0,"expDamage");
    component->addProperty("attackspeed",-.3f,1,"expDamage");
    component->addProperty("hitpoints",1000,0,"exp_durability");
    for (const char* key : {"attackhealthcost","attackactioncost","attackmindcost"})
        component->addProperty(key,0,0,"expEffeciency");
    if (motor) component->addProperty("woundchance",10,0,"expDamage");
    component->setUseCount(25,false);
    return true;
}
}
