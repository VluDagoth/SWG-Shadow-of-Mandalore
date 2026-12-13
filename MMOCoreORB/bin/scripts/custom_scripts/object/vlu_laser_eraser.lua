-- The Annihilator: special-heavy weapon with stable existing template identities.
-- Native readers require inherited arrays/scalars to be raw fields on the final
-- prototype, so materialize the complete donor chain before applying overrides.
local function copyValue(value)
	if (type(value) ~= "table") then return value end
	local output = {}
	for key, entry in pairs(value) do output[key] = copyValue(entry) end
	return output
end

local function collectFields(base, fields, seen)
	if (base == nil or seen[base]) then return end
	seen[base] = true
	collectFields(getmetatable(base), fields, seen)
	for key, value in pairs(base) do
		if (key ~= "__index" and type(value) ~= "function") then fields[key] = copyValue(value) end
	end
end

local function fromBase(base, overrides)
	local fields = {}
	collectFields(base, fields, {})
	for key, value in pairs(overrides) do fields[key] = value end
	return base:new(fields)
end

local sharedWeapon = "object/weapon/ranged/heavy/shared_vlu_laser_eraser.iff"
local serverWeapon = "object/weapon/ranged/heavy/vlu_laser_eraser.iff"
local sharedDraft = "object/draft_schematic/weapon/shared_vlu_laser_eraser.iff"
local serverDraft = "object/draft_schematic/weapon/vlu_laser_eraser.iff"

ObjectTemplates:addClientTemplate(SharedWeaponObjectTemplate:new {
	clientTemplateFileName = sharedWeapon
}, sharedWeapon)

ObjectTemplates:addTemplate(fromBase(object_weapon_ranged_rifle_rifle_flame_thrower, {
	clientTemplateFileName = sharedWeapon,
	customName = "The Annihilator",
	-- fromBase materializes generic tangible defaults as raw fields. The
	-- generic menu would otherwise overwrite the weapon menu read from DERV.
	objectMenuComponent = "WeaponObjectMenuComponent",
	weaponType = SPECIALHEAVYWEAPON,
	damageType = BLAST,
	armorPiercing = HEAVY,
	certificationsRequired = { "cert_rifle_flame_thrower" },
	xpType = "combat_rangedspecialize_heavy"
}), serverWeapon)

ObjectTemplates:addClientTemplate(SharedDraftSchematicObjectTemplate:new {
	clientTemplateFileName = sharedDraft
}, sharedDraft)

ObjectTemplates:addTemplate(fromBase(object_draft_schematic_weapon_rifle_flame_thrower, {
	clientTemplateFileName = sharedDraft,
	customObjectName = "The Annihilator",
	targetTemplate = serverWeapon
}), serverDraft)

-- The arsenal variants use the original Annihilator's client firing setup.
for _,v in ipairs({
	{"ash_battery_rotary_cannon","Ash Battery Rotary Cannon",HEAT,19000,31000,1.55},
	{"garrison_zero_repeater","Garrison Zero Repeater",BLAST,16000,26000,1.15}
}) do
	ObjectTemplates:addTemplate(fromBase(object_weapon_ranged_rifle_rifle_flame_thrower, {
		clientTemplateFileName=sharedWeapon, customName=v[2], objectMenuComponent="WeaponObjectMenuComponent",
		weaponType=SPECIALHEAVYWEAPON, damageType=v[3], armorPiercing=HEAVY, minDamage=v[4], maxDamage=v[5],
		attackSpeed=v[6], idealAccuracy=35, certificationsRequired={"cert_rifle_flame_thrower"},
		xpType="combat_rangedspecialize_heavy"
	}),"object/weapon/ranged/heavy/"..v[1]..".iff")
end
