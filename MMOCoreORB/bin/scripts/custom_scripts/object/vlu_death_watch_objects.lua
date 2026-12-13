ObjectTemplates:addTemplate(object_tangible_event_perk_shared_banner_generic_s01:new {
    customName="Death Watch Clan Standard",objectMenuComponent="TangibleObjectMenuComponent",
},"object/tangible/furniture/decorative/vlu_death_watch_standard.iff")
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    objectMenuComponent="VluDeathWatchCommunicatorMenu",customName="Death Watch Field Communicator",
},"object/tangible/loot/misc/vlu_death_watch_communicator.iff")
ObjectTemplates:addTemplate(object_weapon_ranged_carbine_carbine_e11:new {
    -- Native reward policy supplies25x effective damage without persisted compounding.
    customName="Death Watch Breacher Carbine",minDamage=600,maxDamage=1100,attackSpeed=2,armorPiercing=3,
},"object/weapon/ranged/carbine/vlu_death_watch_breacher.iff")
for _,part in ipairs({"helmet","chest_plate","leggings","shoes","gloves","belt","bicep_l","bicep_r","bracer_l","bracer_r"}) do
    local parent=_G["object_tangible_wearables_armor_mandalorian_armor_mandalorian_"..part]
    ObjectTemplates:addTemplate(parent:new {customName="Death Watch Veteran Armor",rating=HEAVY,maxCondition=50000,
        vulnerability=0,specialResists=0,kinetic=75,energy=75,blast=75,heat=75,cold=75,
        electricity=75,acid=75,stun=75,lightSaber=75},
        "object/tangible/wearables/armor/mandalorian/vlu_death_watch_"..part..".iff")
end
ObjectTemplates:addTemplate(object_mobile_vehicle_jetpack:new {customName="Death Watch Champion's Jetpack",decayRate=25},"object/mobile/vehicle/vlu_death_watch_jetpack.iff")
ObjectTemplates:addTemplate(object_intangible_vehicle_jetpack_pcd:new {customName="Death Watch Champion's Jetpack"},"object/intangible/vehicle/vlu_death_watch_jetpack_pcd.iff")
ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_jetpack_deed:new {
    customName="Death Watch Champion's Jetpack Deed",generatedObjectTemplate="object/mobile/vehicle/vlu_death_watch_jetpack.iff",
    controlDeviceObjectTemplate="object/intangible/vehicle/vlu_death_watch_jetpack_pcd.iff",
},"object/tangible/deed/vehicle_deed/vlu_death_watch_jetpack_deed.iff")
