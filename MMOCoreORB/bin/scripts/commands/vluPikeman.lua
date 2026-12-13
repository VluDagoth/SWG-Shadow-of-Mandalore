-- New techniques supplement, rather than replace, existing polearm commands.
for _,row in ipairs({
    {"longthrust","longThrust",3.0,12,0},
    {"sweepingarc","sweepingArc",2.0,6,90},
    {"hookanddrag","hookAndDrag",1.5,8,0},
    {"impalingthrust","impalingThrust",3.5,6,0},
    {"hamstringsweep","hamstringSweep",1.5,6,90},
    {"disruptingjab","disruptingJab",1.5,6,0},
}) do
    AddCommand {
        name=row[1], characterAbility=row[2],
        damageMultiplier=row[3], speedMultiplier=1.5, accuracyBonus=20,
        healthCostMultiplier=1, actionCostMultiplier=1, mindCostMultiplier=.5,
        animation="combo_2b", animType=GENERATE_INTENSITY, combatSpam="attack",
        weaponType=POLEARMWEAPON, range=row[4],
        coneAction=row[5]>0, coneAngle=row[5], coneRange=6,
    }
end
for _,row in ipairs({
    {"phalanxstance","phalanxStance"},{"reaverstance","reaverStance"},
    {"pursuerstance","pursuerStance"},{"brace","brace"},
    {"vaultingadvance","vaultingAdvance"},{"holdtheline","holdTheLine"},
    {"spearhead","spearhead"},
}) do
    AddCommand {name=row[1],characterAbility=row[2],addToCombatQueue=false}
end
