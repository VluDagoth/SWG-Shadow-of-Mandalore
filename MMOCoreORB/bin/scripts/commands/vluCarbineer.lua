-- The combat manager resolves hit-dependent effects and Switchfire's HAM discount.
AddCommand {
    name="carbinerunningburst", characterAbility="carbineRunningBurst",
    damageMultiplier=2.0, speedMultiplier=1.1, accuracyBonus=0,
    healthCostMultiplier=1, actionCostMultiplier=0.75, mindCostMultiplier=0.5,
    animation="fire_7_single", animType=GENERATE_RANGED, combatSpam="s_auto",
    poolsToDamage=RANDOM_ATTRIBUTE, weaponType=CARBINEWEAPON, range=-1,
}
AddCommand {
    name="carbineinterdict", characterAbility="carbineInterdict",
    damageMultiplier=1.5, speedMultiplier=1.5, accuracyBonus=10,
    healthCostMultiplier=1, actionCostMultiplier=1.5, mindCostMultiplier=0.5,
    coneAction=true, coneAngle=30, animation="fire_7_single", animType=GENERATE_RANGED,
    combatSpam="burstblast", poolsToDamage=RANDOM_ATTRIBUTE, weaponType=CARBINEWEAPON, range=-1,
}
AddCommand {
    name="carbinebreakcontact", characterAbility="carbineBreakContact",
    damageMultiplier=1.5, speedMultiplier=1, accuracyBonus=10,
    healthCostMultiplier=1, actionCostMultiplier=1.25, mindCostMultiplier=0.5,
    animation="fire_5_special_single", animType=GENERATE_RANGED, combatSpam="attack",
    poolsToDamage=RANDOM_ATTRIBUTE, weaponType=CARBINEWEAPON, range=16,
}
