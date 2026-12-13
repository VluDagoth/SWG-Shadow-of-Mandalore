for _, spec in ipairs({
	{"forceHealStun", STUNNED_STATE}, {"forceHealBlind", BLINDED_STATE},
	{"forceHealIntimidate", INTIMIDATED_STATE}, {"forceHealDizzy", DIZZY_STATE},
}) do
	AddCommand { name=spec[1]:lower(), characterAbility=spec[1], statesToHeal=spec[2],
		healStateCost=40, range=16, allowedTarget=FORCE_HEAL_TARGET_SELF + FORCE_HEAL_TARGET_OTHER }
end

for _, spec in ipairs({
	{"forceDiagnosis",0}, {"forceTreatment",50}, {"forceStealth1",65}, {"forceStealth2",65}, {"forceStealth3",65},
	{"formSoresu",0}, {"formDjemSo",0}, {"formAtaru",0}, {"ataruLeap",25},
	{"forceFocus",100}, {"forceRage",150}, {"forceSurge",75}, {"forceRenewal",100}, {"bladeIntercept",0},
	{"areaHealHealth",100}, {"areaHealAction",100}, {"areaHealMind",100}, {"areaHealAll",100},
}) do
	AddCommand {name=spec[1]:lower(), characterAbility=spec[1], forceCost=spec[2], addToCombatQueue=false}
end

for _, spec in ipairs({
	{"forceDrainHealth", HEALTH_ATTRIBUTE}, {"forceDrainAction", ACTION_ATTRIBUTE},
	{"forceDrainMind", MIND_ATTRIBUTE}, {"forceDrainAll", HEALTH_ATTRIBUTE + ACTION_ATTRIBUTE + MIND_ATTRIBUTE},
	{"forceCrush", HEALTH_ATTRIBUTE},
}) do
	AddCommand {name=spec[1]:lower(), characterAbility=spec[1], range=24,
		forceCost=spec[1]=="forceCrush" and 150 or 100, minDamage=1400, maxDamage=2200, damageMultiplier=1,
		forceAttack=true, damageType=KINETIC_DAMAGE, poolsToDamage=spec[2], accuracySkillMod="mindblast_accuracy",
		animation="force_choke_1", combatSpam="forcechoke", speed=2}
end
AddCommand {name="bladeriposte", characterAbility="bladeRiposte", range=5,
	weaponType=JEDIWEAPON, damageMultiplier=3, forceCostMultiplier=1,
	poolsToDamage=RANDOM_ATTRIBUTE, speedMultiplier=1, animation="combo_2b", combatSpam="saberslash2"}
for _, ability in ipairs({"crystalSense","crystalFind","crystalExtract","resonanceSurvey","resonanceHarvest"}) do
	AddCommand {name=ability:lower(), characterAbility=ability, addToCombatQueue=false}
end
