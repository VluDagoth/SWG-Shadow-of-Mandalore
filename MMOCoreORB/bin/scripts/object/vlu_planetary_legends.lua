-- Stock combat droid: available at registration time and renderable without a client patch.
ObjectTemplates:addTemplate(object_mobile_shared_super_battle_droid:new {
    gameObjectType=1024,
},"object/mobile/vlu_basilisk_boss.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_ep3_rewards_wke_windchime:new {
    customName="The Keeper's Bell",objectMenuComponent="VluLegendTrophyMenu",
},"object/tangible/furniture/decorative/vlu_keeper_bell.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_decorative_tanning_hide_s02:new {
    customName="Shed Glass Krayt Scale",
},"object/tangible/furniture/decorative/vlu_glass_scale.iff")
ObjectTemplates:addTemplate(object_tangible_deed_pet_deed_wampa_deed:new {
    customName="White Maw Wampa Specimen",mobileTemplate="vlu_white_maw_specimen",
},"object/tangible/deed/pet_deed/vlu_white_maw_specimen.iff")
ObjectTemplates:addTemplate(object_tangible_component_weapon_acklay_bone_reinforcement_core:new {
    customName="Glass Krayt Fang",
},"object/tangible/component/weapon/vlu_glass_krayt_fang.iff")
for _,name in ipairs({"tauntaun_tracks","fused_sand"}) do
    local sharedPath="object/tangible/furniture/decorative/shared_vlu_"..name..".iff"
    local shared=SharedTangibleObjectTemplate:new {clientTemplateFileName=sharedPath}
    ObjectTemplates:addClientTemplate(shared,sharedPath)
    ObjectTemplates:addTemplate(shared:new {},"object/tangible/furniture/decorative/vlu_"..name..".iff")
end
