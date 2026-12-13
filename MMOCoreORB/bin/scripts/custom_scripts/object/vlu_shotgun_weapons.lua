-- Additive shotgun prototypes; each native reader receives materialized own fields.
local function copyValue(value)
    if type(value) ~= "table" then return value end
    local out = {}
    for key, entry in pairs(value) do out[key] = copyValue(entry) end
    return out
end
local function collectFields(base, fields, seen)
    if base == nil or seen[base] then return end
    seen[base] = true
    collectFields(getmetatable(base), fields, seen)
    for key, value in pairs(base) do
        if key ~= "__index" and type(value) ~= "function" then fields[key] = copyValue(value) end
    end
end
local function fromBase(base, overrides)
    local fields = {}
    -- Core native readers consume raw Lua fields. Flatten the complete donor
    -- chain so inherited recipe/stat arrays are materialized on every target.
    collectFields(base, fields, {})
    for key, value in pairs(overrides) do fields[key] = value end
    return base:new(fields)
end
local definitions = {
 {id="p41_splitjaw",name="P41 Splitjaw Scattergun",kind="pistol",base=object_weapon_ranged_pistol_pistol_westar_34,draftBase=object_draft_schematic_weapon_pistol_westar_34},
 {id="p42_hexmaw",name="P42 Hexmaw Scattergun",kind="pistol",base=object_weapon_ranged_pistol_pistol_westar_34,draftBase=object_draft_schematic_weapon_pistol_westar_34},
 {id="p43_thunderclap",name="P43 Thunderclap Scattergun",kind="pistol",base=object_weapon_ranged_pistol_pistol_westar_34,draftBase=object_draft_schematic_weapon_pistol_westar_34},
 {id="c42_cyclone",name="C42 Cyclone Scattergun",kind="carbine",base=object_weapon_ranged_carbine_ep3_carbine_dc15,draftBase=object_draft_schematic_weapon_carbine_dc15},
 {id="c43_rackhound",name="C43 Rackhound Scattergun",kind="carbine",base=object_weapon_ranged_carbine_ep3_carbine_dc15,draftBase=object_draft_schematic_weapon_carbine_dc15},
 {id="r41_dreadwake",name="R41 Dreadwake Scattergun",kind="rifle",base=object_weapon_ranged_rifle_ep3_rifle_dc15,draftBase=object_draft_schematic_weapon_rifle_dc15},
 {id="r42_tempest",name="R42 Tempest Scattergun",kind="rifle",base=object_weapon_ranged_rifle_ep3_rifle_dc15,draftBase=object_draft_schematic_weapon_rifle_dc15},
 {id="r43_ironclap",name="R43 Ironclap Scattergun",kind="rifle",base=object_weapon_ranged_rifle_ep3_rifle_dc15,draftBase=object_draft_schematic_weapon_rifle_dc15},
}
for _, d in ipairs(definitions) do
 local weapon="object/weapon/ranged/"..d.kind.."/"; local draft="object/draft_schematic/weapon/"
 local sharedWeapon=weapon.."shared_vlu_"..d.id..".iff"; local sharedDraft=draft.."shared_vlu_"..d.id..".iff"
 ObjectTemplates:addClientTemplate(SharedWeaponObjectTemplate:new {clientTemplateFileName=sharedWeapon},sharedWeapon)
 ObjectTemplates:addTemplate(fromBase(d.base,{clientTemplateFileName=sharedWeapon,customName=d.name}),weapon.."vlu_"..d.id..".iff")
 ObjectTemplates:addClientTemplate(SharedDraftSchematicObjectTemplate:new {clientTemplateFileName=sharedDraft},sharedDraft)
 ObjectTemplates:addTemplate(fromBase(d.draftBase,{clientTemplateFileName=sharedDraft,customObjectName=d.name,targetTemplate=weapon.."vlu_"..d.id..".iff"}),draft.."vlu_"..d.id..".iff")
end
