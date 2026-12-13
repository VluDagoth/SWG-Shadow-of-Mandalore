-- Append-only reward identities. Stock appearances and normal powerup rules;
-- native fixed initialization supplies real modifiers and persistent uses.
for _,row in ipairs({
    {"vlu_gcw_ammunition","GCW Calibrated Ammunition (+20% damage, 1,000 uses)",false},
    {"vlu_black_sun_ranged_mod","Black Sun Ranged Overcharger (+30% damage, 1,000 uses)",false},
    {"vlu_black_sun_melee_mod","Black Sun Melee Overcharger (+30% damage, 1,000 uses)",true},
}) do
    local parent=row[3] and object_tangible_powerup_weapon_melee_generic or object_tangible_powerup_weapon_ranged_power
    ObjectTemplates:addTemplate(parent:new {customName=row[2]},
        "object/tangible/powerup/weapon/"..row[1]..".iff")
end
ObjectTemplates:addTemplate(object_tangible_wearables_armor_bounty_hunter_armor_bounty_hunter_chest_plate:new {
    customName="Black Sun Shadowweave Operative Chestplate",
    -- Match the existing native Bounty Hunter armor reload rules from creation.
    rating=HEAVY,vulnerability=0,specialResists=0,
    kinetic=75,energy=75,electricity=75,stun=75,blast=75,heat=75,cold=75,acid=75,lightSaber=80,
    healthEncumbrance=75,actionEncumbrance=75,mindEncumbrance=75,maxCondition=50000,
    skillMods={{"camouflage",30},{"mask_scent",30},{"ranged_defense",20}},
},"object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_shadowweave.iff")
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Black Sun Emergency Escape Device (single use)",
    objectMenuComponent="VluFactionEscapeMenu",
},"object/tangible/loot/misc/vlu_black_sun_escape.iff")
