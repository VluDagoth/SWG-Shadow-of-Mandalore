-- Paired with the native Vlu Commando command implementation.
AddCommand { name = "orbitalstrike", characterAbility = "orbitalStrike", addToCombatQueue = false }
AddCommand { name = "demolishbuilding", characterAbility = "demolishBuilding", addToCombatQueue = false }
AddCommand {
    name = "siegebreaker", characterAbility = "siegebreaker",
    damageMultiplier = 4, speedMultiplier = 1.5, accuracyBonus = 25,
    healthCostMultiplier = 1, actionCostMultiplier = 2, mindCostMultiplier = 1.5,
    animation = "fire_5_special_single", animType = GENERATE_RANGED,
    combatSpam = "attack", weaponType = HEAVYWEAPON + SPECIALHEAVYWEAPON, range = -1,
}
AddCommand { name = "entrenchedgunner", characterAbility = "entrenchedGunner", addToCombatQueue = false }
AddCommand { name = "blastshield", characterAbility = "blastShield", addToCombatQueue = false }
AddCommand {
    name = "saturationfire", characterAbility = "saturationFire",
    damageMultiplier = 3, speedMultiplier = 2, accuracyBonus = 25,
    healthCostMultiplier = 1, actionCostMultiplier = 2, mindCostMultiplier = 1,
    animation = "fire_5_special_single", animType = GENERATE_RANGED,
    combatSpam = "attack", weaponType = HEAVYWEAPON + SPECIALHEAVYWEAPON, range = -1,
    areaAction = true, splashDamage = true, areaRange = 12,
}
local thermobaricFire = DotEffect(ONFIRE, {"resistance_fire", "fire_resist"}, HEALTH,
    false, 100, 100, 1500, 20, 100, 100)
-- Match the native DotEffect loader; the legacy shared helper misspells this key.
thermobaricFire.defenderStateDefenseModifiers = {"resistance_fire", "fire_resist"}
AddCommand {
    name = "thermobariccharge", characterAbility = "thermobaricCharge",
    damageMultiplier = 4, speedMultiplier = 2.5, accuracyBonus = 25,
    healthCostMultiplier = 1.5, actionCostMultiplier = 2, mindCostMultiplier = 1.5,
    animation = "fire_5_special_single", animType = GENERATE_RANGED,
    combatSpam = "attack", weaponType = HEAVYWEAPON + SPECIALHEAVYWEAPON, range = -1,
    areaAction = true, splashDamage = true, areaRange = 10,
    dotEffects = { thermobaricFire },
}
AddCommand {
    name = "concussionbarrage", characterAbility = "concussionBarrage",
    damageMultiplier = 2, speedMultiplier = 2, accuracyBonus = 25,
    healthCostMultiplier = 1, actionCostMultiplier = 2, mindCostMultiplier = 1,
    animation = "fire_5_special_single", animType = GENERATE_RANGED,
    combatSpam = "attack", weaponType = HEAVYWEAPON + SPECIALHEAVYWEAPON, range = -1,
    areaAction = true, splashDamage = true, areaRange = 10,
    stateEffects = {
        StateEffect(DIZZY_EFFECT, {}, {"dizzy_defense"},
            {"jedi_state_defense", "resistance_states"}, 100, 0, 15),
        StateEffect(KNOCKDOWN_EFFECT, {"knockdownRecovery", "lastKnockdown"},
            {"knockdown_defense"}, {}, 100, 0, 0),
    },
}
