-- Existing client appearances keep the placed rewards recognizable in houses and camps.
local function prize(key, name, base)
    local parent=assert(_G["object_tangible_"..base:gsub("/","_")],base)
    ObjectTemplates:addTemplate(parent:new{customName=name,objectMenuComponent="ParkPrizeMenu"},
        "object/tangible/park_rewards/"..key..".iff")
end
prize("transponder","Nym's Salvage Transponder","furniture/decorative/radio")
prize("musicbox","Jabba's Palace Music Box","loot/misc/briefcase_s01")
prize("imperial","Imperial Command Holotable","furniture/all/frn_all_desk_radar_topology_screen")
prize("rebel","Rebel Field Map","furniture/all/frn_all_desk_map_table")
prize("stand","Sabine's Painted Armor Stand","furniture/gcw/gcw_weapon_rack_01")
prize("briefcase","Valarian's False-Bottom Briefcase","loot/misc/briefcase_s01")
prize("brazier","Nightsister Ember Brazier","furniture/decorative/slave_brazier")
prize("stones","Singing Mountain Story Stones","furniture/decorative/wod_floating_stones")
prize("standard","Terak's Hunt Standard","event_perk/banner_generic_s01")
for _,key in ipairs({"mural1","mural2","mural3","shadow1","shadow2","shadow3","cut1","cut2","cut3","grid"}) do
    local path="object/tangible/furniture/decorative/"
    local shared=path.."shared_vlu_park_"..key..".iff"
    local appearance=SharedTangibleObjectTemplate:new{clientTemplateFileName=shared}
    ObjectTemplates:addClientTemplate(appearance,shared)
    ObjectTemplates:addTemplate(appearance:new{},path.."vlu_park_"..key..".iff")
end
