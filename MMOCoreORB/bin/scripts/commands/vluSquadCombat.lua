-- Player admission and independent recharge timers are enforced natively.
AddCommand {
    name="squadsuppressivefire", characterAbility="squadSuppressiveFire",
    damageMultiplier=2.5, speedMultiplier=1.5, accuracyBonus=15,
    healthCostMultiplier=1, actionCostMultiplier=1.5, mindCostMultiplier=1,
    stateEffects={StateEffect(STUN_EFFECT,{}, {"stun_defense"},
        {"jedi_state_defense","resistance_states"},75,0,8)},
    animation="fire_5_special_single", animType=GENERATE_RANGED,
    combatSpam="attack", weaponType=RANGEDWEAPON, range=-1,
}
AddCommand {
    name="squadbreachshot", characterAbility="squadBreachShot",
    damageMultiplier=4, speedMultiplier=2, accuracyBonus=25,
    healthCostMultiplier=1, actionCostMultiplier=2, mindCostMultiplier=1.5,
    stateEffects={StateEffect(DIZZY_EFFECT,{}, {"dizzy_defense"},
        {"jedi_state_defense","resistance_states"},80,0,12)},
    animation="fire_5_special_single", animType=GENERATE_RANGED,
    combatSpam="attack", weaponType=RANGEDWEAPON, range=-1,
}
AddCommand {
    name="squadlaststand", characterAbility="squadLastStand", addToCombatQueue=false,
}
