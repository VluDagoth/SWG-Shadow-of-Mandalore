#include "VluMedicalServicesMenuComponent.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include <array>

constexpr int VluMedicalServicesMenuComponent::PRICE;
constexpr int VluMedicalServicesMenuComponent::DURATION;
constexpr byte VluMedicalServicesMenuComponent::DOCTOR;
constexpr byte VluMedicalServicesMenuComponent::ENTERTAINER;

uint32 VluMedicalServicesMenuComponent::buffCRC(int attribute) {
    static const uint32 crcs[] = {0x98321369, 0x815D85C5, 0x7F86D2C6,
        0x4BF616E2, 0x71B5C842, 0xED0040D9, 0x11C1772E, 0x2E77F586, 0x3EC6FCB6};
    return attribute >= 0 && attribute < 9 ? crcs[attribute] : 0;
}

bool VluMedicalServicesMenuComponent::package(byte selection, int& first, int& last, int& amount) {
    if (selection == DOCTOR) { first = 0; last = 6; amount = 30000; return true; }
    if (selection == ENTERTAINER) { first = 6; last = 9; amount = 25000; return true; }
    return false;
}

ManagedReference<Buff*> VluMedicalServicesMenuComponent::makeBuff(CreatureObject* player, int attribute, int amount) {
    ManagedReference<Buff*> buff = new Buff(player, buffCRC(attribute), DURATION,
        attribute < 6 ? BuffType::MEDICAL : BuffType::PERFORMANCE);
    Locker locker(buff);
    buff->setAttributeModifier(attribute, amount);
    return buff;
}

bool VluMedicalServicesMenuComponent::payment(int cash, int bank, int& cashDebit, int& bankDebit) {
    cashDebit = bankDebit = 0;
    // Do not overflow a signed sum when both balances approach the credit cap.
    if (cash < 0 || bank < 0 || int64(cash) + int64(bank) < PRICE) return false;
    cashDebit = cash < PRICE ? cash : PRICE;
    bankDebit = PRICE - cashDebit;
    return true;
}

void VluMedicalServicesMenuComponent::fillObjectMenuResponse(SceneObject* terminal,
        ObjectMenuResponse* response, CreatureObject* player) const {
    TangibleObjectMenuComponent::fillObjectMenuResponse(terminal, response, player);
    response->addRadialMenuItem(DOCTOR, 3, "Doctor buffs +30,000 (24h) - 10,000 credits");
    response->addRadialMenuItem(ENTERTAINER, 3, "Entertainer buffs +25,000 (24h) - 10,000 credits");
}

int VluMedicalServicesMenuComponent::handleObjectMenuSelect(SceneObject* terminal,
        CreatureObject* player, byte selection) const {
    int first = 0, last = 0, amount = 0;
    if (!package(selection, first, last, amount))
        return TangibleObjectMenuComponent::handleObjectMenuSelect(terminal, player, selection);
    // The radial dispatcher holds the terminal and player locks throughout.
    if (terminal == nullptr || player == nullptr || !player->isPlayerCreature()) return 0;
    const auto crc=terminal->getServerObjectCRC();
    const bool imperial=crc==STRING_HASHCODE("object/tangible/terminal/vlu_field_imperial_medical_terminal.iff");
    const bool rebel=crc==STRING_HASHCODE("object/tangible/terminal/vlu_field_rebel_medical_terminal.iff");
    if (crc != STRING_HASHCODE("object/tangible/terminal/vlu_medical_services.iff") && !imperial && !rebel) return 0;
    if ((imperial && !player->isImperial()) || (rebel && !player->isRebel())) {
        player->sendSystemMessage("This medical terminal serves members of its faction."); return 0;
    }
    if (terminal->getZone() == nullptr || player->getZone() != terminal->getZone()
            || player->getParentID() != terminal->getParentID() || !player->isInRange(terminal, 6)) {
        player->sendSystemMessage("Move within 6 meters of the medical services terminal.");
        return 0;
    }
    if (player->isInCombat() || player->isIncapacitated() || player->isDead()) {
        player->sendSystemMessage("Medical services are unavailable during combat or incapacitation.");
        return 0;
    }
    // Never silently reduce a stronger buff. Check the whole package before paying.
    bool needsRefresh = false;
    for (int i = first; i < last; ++i) {
        ManagedReference<Buff*> old = player->getBuff(buffCRC(i));
        if (old == nullptr) { needsRefresh = true; continue; }
        Locker locker(old);
        if (old->getAttributeModifierValue(i) > amount) {
            player->sendSystemMessage("You already have a stronger buff in this package. No credits charged.");
            return 0;
        }
        if (old->getAttributeModifierValue(i) < amount || old->getTimeLeft() < DURATION - 60)
            needsRefresh = true;
    }
    if (!needsRefresh) {
        player->sendSystemMessage("This buff package is already freshly applied. No credits charged.");
        return 0;
    }
    int cashDebit, bankDebit;
    if (!payment(player->getCashCredits(), player->getBankCredits(), cashDebit, bankDebit)) {
        player->sendSystemMessage("This package costs 10,000 credits. You do not have enough cash and bank credits.");
        return 0;
    }
    std::array<ManagedReference<Buff*>, 9> buffs;
    for (int i = first; i < last; ++i) buffs[i] = makeBuff(player, i, amount);
    if (cashDebit) player->subtractCashCredits(cashDebit);
    if (bankDebit) player->subtractBankCredits(bankDebit);
    for (int i = first; i < last; ++i) {
        Locker locker(buffs[i]);
        // Normal BuffList path replaces the same standard slot, persists and activates.
        player->addBuff(buffs[i]);
    }
    player->sendSystemMessage(selection == DOCTOR
        ? "Purchased 24-hour doctor buffs: +30,000 Health, Strength, Constitution, Action, Quickness and Stamina. Cost: 10,000 credits."
        : "Purchased 24-hour entertainer buffs: +25,000 Mind, Focus and Willpower. Cost: 10,000 credits.");
    return 0;
}
