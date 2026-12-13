#pragma once
#include <ctime>
#include "CombatQueueCommand.h"
#include "VluOrbitalPolicy.h"
#include "server/zone/Zone.h"
#include "server/zone/InRangeObjectsVector.h"
#include "server/zone/managers/faction/BlackSunCombat.h"
#include "server/zone/packets/scene/PlayClientEffectLocMessage.h"

// Point-locked strike: no delayed tracking of the originally selected creature.
// All scheduled work revalidates the caller and each victim; no structure path.
class VluOrbitalStrikeCommand : public CombatQueueCommand {
    class Impact : public CombatQueueCommand {
    public:
        int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override {
            return GENERALERROR; // Internal synchronous impact only, never a queued ability.
        }
        Impact(ZoneProcessServer* process, bool playerControlled, bool fire, float distance)
            : CombatQueueCommand("orbitalstrike", process) {
            minDamage = VluOrbitalPolicy::damage(playerControlled, fire, false, distance);
            maxDamage = VluOrbitalPolicy::damage(playerControlled, fire, true, distance);
            damageType = fire ? SharedWeaponObjectTemplate::HEAT : SharedWeaponObjectTemplate::BLAST;
            damageMultiplier = 1.f; accuracyBonus = 100;
            healthCostMultiplier = actionCostMultiplier = mindCostMultiplier = 0;
            weaponType = ~uint32(0); range = 105; poolsToDamage = CombatManager::HEALTH;
            combatSpam = "attack"; animation = "fire_5_special_single"; animType = GENERATE_RANGED;
            if (fire) {
                DotEffect burning;
                burning.setDotType(CreatureState::ONFIRE); burning.setDotPool(CreatureAttribute::HEALTH);
                burning.setDotDuration(15); burning.setDotStrength(playerControlled ? 250 : 1000);
                burning.setDotPotency(100); burning.setDotChance(100);
                Vector<String> defenses; defenses.add("resistance_fire"); defenses.add("fire_resist");
                burning.setDefenderStateDefenseModifers(defenses);
                dotEffects.add(burning);
            }
        }
    };

    static Vector<ManagedReference<SceneObject*>> snapshot(Zone* zone, float x, float y, float radius) {
        Vector<ManagedReference<SceneObject*>> objects;
        ReadLocker zoneLock(zone);
        InRangeObjectsVector nearby;
        zone->getInRangeObjects(x, y, radius, &nearby, false, false);
        for (int i = 0; i < nearby.size(); ++i)
            objects.add(static_cast<SceneObject*>(nearby.getUnsafe(i)));
        return objects;
    }

    static bool active(CreatureObject* player, Zone* zone) {
        if (player == nullptr || !player->isPlayerCreature() || zone == nullptr ||
            player->getZone() != zone || player->getParentID() != 0 || !player->hasSkill("combat_commando_master") ||
            player->isDead() || player->isIncapacitated() || player->isRidingMount() || player->isKnockedDown()) return false;
        auto ghost = player->getPlayerObject();
        return ghost != nullptr && ghost->isOnline() && !ghost->isLoading() && !ghost->isAFK() &&
            !(player->getStateBitmask() & (CreatureState::FEIGNDEATH | CreatureState::FROZEN |
                CreatureState::SWIMMING | CreatureState::CRAFTING)) &&
            player->getActiveSession(SessionFacadeType::TRADE) == nullptr &&
            player->getActiveSession(SessionFacadeType::CRAFTING) == nullptr;
    }

    void pulse(CreatureObject* player, Zone* zone, const Vector3& point, const String& token, bool fire) const {
        Locker playerLock(player);
        if (!active(player, zone) || player->getWorldPosition().distanceTo(point) > VluOrbitalPolicy::RANGE ||
            player->getPlayerObject()->getScreenPlayData("VluCommandoCooldown", "orbitalstrike") != token) return;
        if (!fire) {
            // A broad five-burst impact using verified stock visual/audio assets.
            // Visual offsets do not enlarge the independently checked damage radius.
            const float offsets[][2] = {{0, 0}, {-8, 0}, {8, 0}, {0, -8}, {0, 8}};
            for (const auto& offset : offsets) {
                const float x = point.getX() + offset[0], y = point.getY() + offset[1];
                player->broadcastMessage(new PlayClientEffectLoc("clienteffect/combat_explosion_lair_large.cef",
                    zone->getZoneName(), x, zone->getHeight(x, y), y), true);
            }
        }
        auto nearby = snapshot(zone, point.getX(), point.getY(), VluOrbitalPolicy::RADIUS);
        // Independent nonpersistent weapon: equipped damage/weapon swaps cannot
        // multiply strike damage or consume the player's ammunition.
        auto weapon = server->getZoneServer()->createObject(
            STRING_HASHCODE("object/weapon/ranged/vehicle/vehicle_atst_ranged.iff"), 0).castTo<WeaponObject*>();
        if (weapon == nullptr) return;
        weapon->setMinDamage(1); weapon->setMaxDamage(1); weapon->setMaxRange(105); weapon->setAttackSpeed(1);
        int hitCount = 0;
        for (int i = 0; i < nearby.size() && hitCount < 64; ++i) {
            ManagedReference<SceneObject*> object = nearby.get(i);
            auto victim = object->asCreatureObject();
            if (victim == nullptr || victim == player) continue;
            Locker targetLock(victim, player);
            // Cross-locking can release the player. Recheck after acquiring it.
            if (!active(player, zone) || player->getWorldPosition().distanceTo(point) > VluOrbitalPolicy::RANGE ||
                player->getPlayerObject()->getScreenPlayData("VluCommandoCooldown", "orbitalstrike") != token) return;
            const float distance = victim->getWorldPosition().distanceTo(point);
            if (victim->getZone() != zone || victim->getParentID() != 0 || victim->isDead() ||
                victim->isIncapacitated() || VluOrbitalPolicy::falloff(distance) <= 0 ||
                !victim->isAttackableBy(player) || !CollisionManager::checkLineOfSight(player, victim)) continue;
            const bool controlled = victim->isPlayerCreature() || victim->isPet() || victim->isVehicleObject();
            Impact impact(server, controlled, fire, distance);
            impact.doCombatAction(player, victim->getObjectID(), "", weapon);
            ++hitCount;
        }
    }
public:
    VluOrbitalStrikeCommand(const String& name, ZoneProcessServer* process) : CombatQueueCommand(name, process) {}
    int doQueueCommand(CreatureObject* player, const uint64& target, const UnicodeString& arguments) const override {
        if (player == nullptr || !player->isPlayerCreature() || !player->hasSkill("combat_commando_master")) return GENERALERROR;
        ManagedReference<Zone*> zone = player->getZone();
        if (!active(player, zone) || !checkStateMask(player) || !checkInvalidLocomotions(player)) return INVALIDSTATE;
        float x = 0, y = 0;
        if (arguments.isEmpty()) {
            auto selected = server->getZoneServer()->getObject(target != 0 ? target : player->getTargetID());
            if (selected == nullptr || !selected->isCreatureObject() || selected == player) return INVALIDTARGET;
            Locker targetLock(selected, player);
            if (!active(player, zone) || selected->getZone() != zone || selected->getParentID() != 0 ||
                !selected->asCreatureObject()->isAttackableBy(player) || !CollisionManager::checkLineOfSight(player, selected)) return INVALIDTARGET;
            x = selected->getWorldPositionX(); y = selected->getWorldPositionY();
        } else if (!VluOrbitalPolicy::coordinates(arguments.toString().toCharArray(), x, y)) {
            player->sendSystemMessage("Use /orbitalStrike with a selected enemy, or /orbitalStrike x y for an outdoor ground point.");
            return INVALIDPARAMETERS;
        }
        if (std::hypot(x - player->getWorldPositionX(), y - player->getWorldPositionY()) > VluOrbitalPolicy::RANGE) return TOOFAR;
        Vector3 point(x, y, zone->getHeight(x, y));
        if (!std::isfinite(point.getZ()) || player->getWorldPosition().distanceTo(point) > VluOrbitalPolicy::RANGE) return TOOFAR;
        std::int64_t ready = 0, now = std::time(nullptr);
        auto ghost = player->getPlayerObject();
        if (!BlackSunCombat::number(ghost->getScreenPlayData("VluCommandoCooldown", "orbitalstrike"), ready) || ready > now) return GENERALERROR;
        if (player->getHAM(CreatureAttribute::ACTION) <= 1000 || player->getHAM(CreatureAttribute::MIND) <= 500) return INSUFFICIENTHAM;
        const String token = String::valueOf(now + VluOrbitalPolicy::RECHARGE);
        ghost->setScreenPlayData("VluCommandoCooldown", "orbitalstrike", token);
        player->inflictDamage(player, CreatureAttribute::ACTION, 1000, true);
        player->inflictDamage(player, CreatureAttribute::MIND, 500, true);
        auto nearby = snapshot(zone, x, y, 64);
        const String warning = "ORBITAL STRIKE IN 5 SECONDS near " + String::valueOf(int(x)) + ", " + String::valueOf(int(y)) + ". Clear the 25m blast zone!";
        for (int i = 0; i < nearby.size(); ++i) {
            auto object = nearby.get(i);
            if (object != player && object->isPlayerCreature()) object->asCreatureObject()->sendSystemMessage(warning);
        }
        player->sendSystemMessage(warning);
        ManagedReference<CreatureObject*> caster = player;
        for (int tick = 0; tick < 4; ++tick)
            Core::getTaskManager()->scheduleTask([this, caster, zone, point, token, tick] {
                pulse(caster, zone, point, token, tick != 0);
            }, "VluOrbitalStrikePulse", VluOrbitalPolicy::WARNING_MS + tick * 5000);
        return SUCCESS;
    }
};
