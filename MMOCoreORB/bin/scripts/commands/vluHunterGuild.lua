-- Single-target techniques use normal weapon range, costs and combat legality.
for _,r in ipairs({
    {"breachshot","breachShot",3.0},{"neuraldisruptor","neuralDisruptor",1.5},
    {"concussionrocket","concussionRocket",2.0},{"capturecable","captureCable",1.0},
    {"executionprotocol","executionProtocol",5.0},
}) do
    AddCommand {name=r[1],characterAbility=r[2],
        damageMultiplier=r[3],speedMultiplier=1.5,accuracyBonus=15,
        healthCostMultiplier=1,actionCostMultiplier=1.5,mindCostMultiplier=1,
        animation="fire_3_special_single",animType=GENERATE_RANGED,
        combatSpam="attack",weaponType=RANGEDWEAPON+MELEEWEAPON+HEAVYWEAPON+SPECIALHEAVYWEAPON,
        range=-1}
end
for _,r in ipairs({
    {"huntersdossier","huntersDossier"},{"targetanalysis","targetAnalysis"},
    {"countermeasureburst","countermeasureBurst"},{"adaptiveshield","adaptiveShield"},
}) do
    AddCommand {name=r[1],characterAbility=r[2],addToCombatQueue=false}
end
