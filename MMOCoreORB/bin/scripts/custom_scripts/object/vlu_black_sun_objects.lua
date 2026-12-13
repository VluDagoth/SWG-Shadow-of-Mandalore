-- Stock client identities retain their original appearance/animation bindings.
-- Names are assigned server-side on delivery; no donor assets are introduced.
-- NPC safehouse, not a player deed: no maintenance terminal, signs, owner,
-- storage privilege or inherited player-house child objects. Native entry
-- authorization checks independent Black Sun membership and PvP/combat state.
ObjectTemplates:addTemplate(object_building_player_shared_player_house_naboo_large_style_01:new {
    customName="Black Sun Mansion", publicStructure=1, lotSize=0,
    baseMaintenanceRate=0, childObjects={}, skillMods={},
}, "object/building/player/vlu_black_sun_mansion.iff")

local comm = object_tangible_loot_misc_shared_briefcase_s01:new {
    objectMenuComponent="VluBlackSunCommunicatorMenu", customName="Black Sun Field Communicator",
}
ObjectTemplates:addTemplate(comm, "object/tangible/loot/misc/vlu_black_sun_communicator.iff")

local pistol = object_weapon_ranged_pistol_pistol_fwg5:new {
    customName="Black Sun Silencer",
    -- Stored base damage stays unchanged; native reward policy applies25x once
    -- to both new and existing player-held copies, including wear and slicing.
    minDamage=450, maxDamage=900, attackSpeed=1.5, armorPiercing=3,
}
ObjectTemplates:addTemplate(pistol, "object/weapon/ranged/pistol/vlu_black_sun_silencer.iff")

local armor = object_tangible_wearables_armor_composite_armor_composite_chest_plate:new {
    customName="Black Sun Operative Chestplate", maxCondition=50000,
    rating=MEDIUM, healthEncumbrance=100, actionEncumbrance=100, mindEncumbrance=100,
    vulnerability=0, specialResists=0,
    kinetic=70, energy=70, blast=70, heat=70, cold=70, electricity=70,
    acid=70, stun=70, lightSaber=70,
}
ObjectTemplates:addTemplate(armor, "object/tangible/wearables/armor/composite/vlu_black_sun_chestplate.iff")

-- Additive full Bounty Hunter set; never replace existing composite pieces.
for _,part in ipairs({"helmet","chest_plate","leggings","boots","gloves","belt",
    "bicep_l","bicep_r","bracer_l","bracer_r"}) do
    local parent=_G["object_tangible_wearables_armor_bounty_hunter_armor_bounty_hunter_"..part]
    ObjectTemplates:addTemplate(parent:new {
        customName="Black Sun Bounty Hunter Armor",rating=HEAVY,maxCondition=50000,
        healthEncumbrance=100,actionEncumbrance=100,mindEncumbrance=100,
        vulnerability=0,specialResists=0,kinetic=80,energy=80,blast=80,heat=80,
        cold=80,electricity=80,acid=80,stun=80,lightSaber=80,
    },"object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_"..part..".iff")
end

-- Syndicate courier variant: standard swoop movement/seating, reduced wear.
ObjectTemplates:addTemplate(object_mobile_vehicle_speederbike_swoop:new {
    customName="Black Sun Courier Swoop", decayRate=15,
}, "object/mobile/vehicle/vlu_black_sun_courier.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_speederbike_swoop_pcd:new {
    customName="Black Sun Courier Swoop",
}, "object/intangible/vehicle/vlu_black_sun_courier_pcd.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_speederbike_swoop_deed:new {
    customName="Black Sun Courier Swoop Deed",
    controlDeviceObjectTemplate="object/intangible/vehicle/vlu_black_sun_courier_pcd.iff",
    generatedObjectTemplate="object/mobile/vehicle/vlu_black_sun_courier.iff",
}, "object/tangible/deed/vehicle_deed/vlu_black_sun_courier_deed.iff")
