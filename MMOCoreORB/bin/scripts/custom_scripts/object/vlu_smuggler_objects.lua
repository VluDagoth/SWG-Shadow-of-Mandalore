-- Existing client appearances: no unverified appearance or sound dependency.
ObjectTemplates:addTemplate(object_weapon_ranged_pistol_pistol_fwg5:new {
    customName="Quiet Negotiator",minDamage=12500,maxDamage=22500,
    attackSpeed=1.5,armorPiercing=3,
},"object/weapon/ranged/pistol/vlu_smuggler_negotiator.iff")
ObjectTemplates:addTemplate(object_weapon_ranged_pistol_pistol_dl44:new {
    customName="Last Word Holdout",minDamage=14000,maxDamage=26000,
    attackSpeed=1.7,armorPiercing=3,
},"object/weapon/ranged/pistol/vlu_smuggler_holdout.iff")
for _,row in ipairs({{"transponder","Forged Transponder"},{"pass","Inspection Pass"},{"escape","Escape Toolkit"}}) do
    ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
        customName=row[2],objectMenuComponent="VluSmugglerToolMenu",
    },"object/tangible/loot/misc/vlu_smuggler_"..row[1]..".iff")
end
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Encrypted Slicing Chip",
},"object/tangible/loot/misc/vlu_smuggler_slice_chip.iff")
ObjectTemplates:addTemplate(object_tangible_terminal_terminal_mission:new {
    customName="Underworld Shipping Terminal",objectMenuComponent="VluSmugglerContactMenu",
},"object/tangible/terminal/vlu_smuggler_shipping.iff")
