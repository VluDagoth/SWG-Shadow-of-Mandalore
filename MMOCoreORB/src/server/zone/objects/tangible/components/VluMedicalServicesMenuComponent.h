#ifndef VLU_MEDICAL_SERVICES_MENU_COMPONENT_H
#define VLU_MEDICAL_SERVICES_MENU_COMPONENT_H

#include "TangibleObjectMenuComponent.h"
#include "server/zone/objects/creature/buffs/Buff.h"

// Dedicated public service; deliberately independent of staff builder terminals.
class VluMedicalServicesMenuComponent : public TangibleObjectMenuComponent {
public:
    static constexpr int PRICE = 10000;
    static constexpr int DURATION = 86400;
    static constexpr byte DOCTOR = 20;
    static constexpr byte ENTERTAINER = 21;
    static uint32 buffCRC(int attribute);
    static bool package(byte selection, int& first, int& last, int& amount);
    static ManagedReference<Buff*> makeBuff(CreatureObject* player, int attribute, int amount);
    static bool payment(int cash, int bank, int& cashDebit, int& bankDebit);
    void fillObjectMenuResponse(SceneObject*, ObjectMenuResponse*, CreatureObject*) const override;
    int handleObjectMenuSelect(SceneObject*, CreatureObject*, byte) const override;
};
#endif
