-- Original Vlu weapon prototypes. Additive registrations, no acquisition grants.

-- Object:new inherits through __index, but native template readers use lua_next.
-- Materialize the intended base's own server fields (as the stock recipes do),
-- keeping all prototype overrides and client appearances unchanged.
local function copyPrototypeValue(value)
    if type(value) ~= "table" then return value end
    local copy = {}
    for key, entry in pairs(value) do
        copy[key] = copyPrototypeValue(entry)
    end
    return copy
end

local function prototypeFromBase(base, overrides)
    local fields = {}
    for key, value in pairs(base) do
        if key ~= "__index" and type(value) ~= "function" then
            fields[key] = copyPrototypeValue(value)
        end
    end
    for key, value in pairs(overrides) do
        fields[key] = value
    end
    return base:new(fields)
end

object_weapon_ranged_carbine_shared_vlu_c7_kestrel = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c7_kestrel.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_carbine_shared_vlu_c7_kestrel, "object/weapon/ranged/carbine/shared_vlu_c7_kestrel.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c7_kestrel.iff", customName = "C7 Kestrel Carbine", damageType = ENERGY}), "object/weapon/ranged/carbine/vlu_c7_kestrel.iff")
object_draft_schematic_weapon_shared_vlu_c7_kestrel = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c7_kestrel.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_c7_kestrel, "object/draft_schematic/weapon/shared_vlu_c7_kestrel.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_carbine_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c7_kestrel.iff", customObjectName = "C7 Kestrel Carbine", targetTemplate = "object/weapon/ranged/carbine/vlu_c7_kestrel.iff"}), "object/draft_schematic/weapon/vlu_c7_kestrel.iff")

object_weapon_ranged_carbine_shared_vlu_c12_tideglass = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c12_tideglass.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_carbine_shared_vlu_c12_tideglass, "object/weapon/ranged/carbine/shared_vlu_c12_tideglass.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c12_tideglass.iff", customName = "C12 Tideglass Carbine", damageType = COLD}), "object/weapon/ranged/carbine/vlu_c12_tideglass.iff")
object_draft_schematic_weapon_shared_vlu_c12_tideglass = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c12_tideglass.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_c12_tideglass, "object/draft_schematic/weapon/shared_vlu_c12_tideglass.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_carbine_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c12_tideglass.iff", customObjectName = "C12 Tideglass Carbine", targetTemplate = "object/weapon/ranged/carbine/vlu_c12_tideglass.iff"}), "object/draft_schematic/weapon/vlu_c12_tideglass.iff")

object_weapon_ranged_rifle_shared_vlu_r9_longwatch = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r9_longwatch.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r9_longwatch, "object/weapon/ranged/rifle/shared_vlu_r9_longwatch.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r9_longwatch.iff", customName = "R9 Longwatch Rifle", damageType = KINETIC}), "object/weapon/ranged/rifle/vlu_r9_longwatch.iff")
object_draft_schematic_weapon_shared_vlu_r9_longwatch = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r9_longwatch.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r9_longwatch, "object/draft_schematic/weapon/shared_vlu_r9_longwatch.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r9_longwatch.iff", customObjectName = "R9 Longwatch Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r9_longwatch.iff"}), "object/draft_schematic/weapon/vlu_r9_longwatch.iff")

object_weapon_ranged_rifle_shared_vlu_r4_stormline = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r4_stormline.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r4_stormline, "object/weapon/ranged/rifle/shared_vlu_r4_stormline.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r4_stormline.iff", customName = "R4 Stormline Rifle", damageType = ELECTRICITY}), "object/weapon/ranged/rifle/vlu_r4_stormline.iff")
object_draft_schematic_weapon_shared_vlu_r4_stormline = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r4_stormline.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r4_stormline, "object/draft_schematic/weapon/shared_vlu_r4_stormline.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r4_stormline.iff", customObjectName = "R4 Stormline Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r4_stormline.iff"}), "object/draft_schematic/weapon/vlu_r4_stormline.iff")

object_weapon_ranged_pistol_shared_vlu_p3_cinder = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p3_cinder.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p3_cinder, "object/weapon/ranged/pistol/shared_vlu_p3_cinder.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p3_cinder.iff", customName = "P3 Cinder Pistol", damageType = HEAT}), "object/weapon/ranged/pistol/vlu_p3_cinder.iff")
object_draft_schematic_weapon_shared_vlu_p3_cinder = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p3_cinder.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p3_cinder, "object/draft_schematic/weapon/shared_vlu_p3_cinder.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p3_cinder.iff", customObjectName = "P3 Cinder Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p3_cinder.iff"}), "object/draft_schematic/weapon/vlu_p3_cinder.iff")

object_weapon_ranged_pistol_shared_vlu_p8_veil = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p8_veil.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p8_veil, "object/weapon/ranged/pistol/shared_vlu_p8_veil.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p8_veil.iff", customName = "P8 Veil Pistol", damageType = STUN}), "object/weapon/ranged/pistol/vlu_p8_veil.iff")
object_draft_schematic_weapon_shared_vlu_p8_veil = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p8_veil.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p8_veil, "object/draft_schematic/weapon/shared_vlu_p8_veil.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p8_veil.iff", customObjectName = "P8 Veil Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p8_veil.iff"}), "object/draft_schematic/weapon/vlu_p8_veil.iff")
