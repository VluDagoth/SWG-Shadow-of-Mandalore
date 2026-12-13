-- Costs, legality and weapon requirements use the normal combat command path.
AddCommand {name="cheapshot", characterAbility="cheapShot", damageMultiplier=2.5,
    speedMultiplier=1.5, accuracyBonus=25, healthCostMultiplier=1,
    actionCostMultiplier=1.5, mindCostMultiplier=1, weaponType=PISTOLWEAPON,
    animation="fire_5_special_single", animType=GENERATE_RANGED, combatSpam="attack", range=-1}
AddCommand {name="sabotageweapon", characterAbility="sabotageWeapon", damageMultiplier=2,
    speedMultiplier=1.5, accuracyBonus=20, healthCostMultiplier=1,
    actionCostMultiplier=1.5, mindCostMultiplier=1, weaponType=PISTOLWEAPON,
    animation="fire_5_special_single", animType=GENERATE_RANGED, combatSpam="attack", range=-1}
AddCommand {name="smokeandmirrors", characterAbility="smokeAndMirrors", damageMultiplier=0,
    poolsToDamage=0, speedMultiplier=1.5, healthCostMultiplier=1,
    actionCostMultiplier=2, mindCostMultiplier=1.5, weaponType=PISTOLWEAPON,
    areaAction=true, splashDamage=true, areaRange=12, range=24,
    stateEffects={StateEffect(BLIND_EFFECT,{}, {"blind_defense"},
        {"jedi_state_defense","resistance_states"},90,0,12)},
    animation="fire_5_special_single", animType=GENERATE_RANGED, combatSpam="attack"}
AddCommand {name="nothingpersonal", characterAbility="nothingPersonal", damageMultiplier=2,
    speedMultiplier=2, accuracyBonus=30, healthCostMultiplier=1.5,
    actionCostMultiplier=2, mindCostMultiplier=1.5, weaponType=PISTOLWEAPON,
    animation="fire_5_special_single", animType=GENERATE_RANGED, combatSpam="attack", range=-1}
AddCommand {name="loadeddice", characterAbility="loadedDice", addToCombatQueue=false}
AddCommand {name="slipthenet", characterAbility="slipTheNet", addToCombatQueue=false}
AddCommand {name="underworldnetwork", characterAbility="underworldNetwork", addToCombatQueue=false}
