-- Vlu reference weapon set. No acquisition or login grants.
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


object_weapon_ranged_pistol_shared_vlu_p21_emberwheel = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p21_emberwheel.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p21_emberwheel, "object/weapon/ranged/pistol/shared_vlu_p21_emberwheel.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p21_emberwheel.iff", customName = "P21 Emberwheel Pistol", damageType = HEAT}), "object/weapon/ranged/pistol/vlu_p21_emberwheel.iff")
object_draft_schematic_weapon_shared_vlu_p21_emberwheel = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p21_emberwheel.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p21_emberwheel, "object/draft_schematic/weapon/shared_vlu_p21_emberwheel.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p21_emberwheel.iff", customObjectName = "P21 Emberwheel Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p21_emberwheel.iff"}), "object/draft_schematic/weapon/vlu_p21_emberwheel.iff")

object_weapon_ranged_rifle_shared_vlu_r31_ironstorm = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r31_ironstorm.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r31_ironstorm, "object/weapon/ranged/rifle/shared_vlu_r31_ironstorm.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r31_ironstorm.iff", customName = "R31 Ironstorm Rifle", damageType = KINETIC}), "object/weapon/ranged/rifle/vlu_r31_ironstorm.iff")
object_draft_schematic_weapon_shared_vlu_r31_ironstorm = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r31_ironstorm.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r31_ironstorm, "object/draft_schematic/weapon/shared_vlu_r31_ironstorm.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r31_ironstorm.iff", customObjectName = "R31 Ironstorm Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r31_ironstorm.iff"}), "object/draft_schematic/weapon/vlu_r31_ironstorm.iff")

object_weapon_ranged_carbine_shared_vlu_c21_copperhead = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c21_copperhead.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_carbine_shared_vlu_c21_copperhead, "object/weapon/ranged/carbine/shared_vlu_c21_copperhead.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c21_copperhead.iff", customName = "C21 Copperhead Carbine", damageType = ENERGY}), "object/weapon/ranged/carbine/vlu_c21_copperhead.iff")
object_draft_schematic_weapon_shared_vlu_c21_copperhead = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c21_copperhead.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_c21_copperhead, "object/draft_schematic/weapon/shared_vlu_c21_copperhead.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_carbine_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c21_copperhead.iff", customObjectName = "C21 Copperhead Carbine", targetTemplate = "object/weapon/ranged/carbine/vlu_c21_copperhead.iff"}), "object/draft_schematic/weapon/vlu_c21_copperhead.iff")

object_weapon_ranged_rifle_shared_vlu_r32_verdant = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r32_verdant.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r32_verdant, "object/weapon/ranged/rifle/shared_vlu_r32_verdant.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r32_verdant.iff", customName = "R32 Verdant Rifle", damageType = ACID}), "object/weapon/ranged/rifle/vlu_r32_verdant.iff")
object_draft_schematic_weapon_shared_vlu_r32_verdant = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r32_verdant.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r32_verdant, "object/draft_schematic/weapon/shared_vlu_r32_verdant.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r32_verdant.iff", customObjectName = "R32 Verdant Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r32_verdant.iff"}), "object/draft_schematic/weapon/vlu_r32_verdant.iff")

object_weapon_ranged_rifle_shared_vlu_r33_horizon = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r33_horizon.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r33_horizon, "object/weapon/ranged/rifle/shared_vlu_r33_horizon.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r33_horizon.iff", customName = "R33 Horizon Rifle", damageType = COLD}), "object/weapon/ranged/rifle/vlu_r33_horizon.iff")
object_draft_schematic_weapon_shared_vlu_r33_horizon = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r33_horizon.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r33_horizon, "object/draft_schematic/weapon/shared_vlu_r33_horizon.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r33_horizon.iff", customObjectName = "R33 Horizon Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r33_horizon.iff"}), "object/draft_schematic/weapon/vlu_r33_horizon.iff")

object_weapon_ranged_carbine_shared_vlu_c22_deepcurrent = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c22_deepcurrent.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_carbine_shared_vlu_c22_deepcurrent, "object/weapon/ranged/carbine/shared_vlu_c22_deepcurrent.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c22_deepcurrent.iff", customName = "C22 Deepcurrent Carbine", damageType = ELECTRICITY}), "object/weapon/ranged/carbine/vlu_c22_deepcurrent.iff")
object_draft_schematic_weapon_shared_vlu_c22_deepcurrent = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c22_deepcurrent.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_c22_deepcurrent, "object/draft_schematic/weapon/shared_vlu_c22_deepcurrent.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_carbine_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c22_deepcurrent.iff", customObjectName = "C22 Deepcurrent Carbine", targetTemplate = "object/weapon/ranged/carbine/vlu_c22_deepcurrent.iff"}), "object/draft_schematic/weapon/vlu_c22_deepcurrent.iff")

object_weapon_ranged_rifle_shared_vlu_r34_aeon = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r34_aeon.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r34_aeon, "object/weapon/ranged/rifle/shared_vlu_r34_aeon.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r34_aeon.iff", customName = "R34 Aeon Rifle", damageType = STUN}), "object/weapon/ranged/rifle/vlu_r34_aeon.iff")
object_draft_schematic_weapon_shared_vlu_r34_aeon = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r34_aeon.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r34_aeon, "object/draft_schematic/weapon/shared_vlu_r34_aeon.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r34_aeon.iff", customObjectName = "R34 Aeon Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r34_aeon.iff"}), "object/draft_schematic/weapon/vlu_r34_aeon.iff")

object_weapon_ranged_carbine_shared_vlu_c23_forgeguard = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c23_forgeguard.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_carbine_shared_vlu_c23_forgeguard, "object/weapon/ranged/carbine/shared_vlu_c23_forgeguard.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c23_forgeguard.iff", customName = "C23 Forgeguard Carbine", damageType = HEAT}), "object/weapon/ranged/carbine/vlu_c23_forgeguard.iff")
object_draft_schematic_weapon_shared_vlu_c23_forgeguard = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c23_forgeguard.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_c23_forgeguard, "object/draft_schematic/weapon/shared_vlu_c23_forgeguard.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_carbine_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c23_forgeguard.iff", customObjectName = "C23 Forgeguard Carbine", targetTemplate = "object/weapon/ranged/carbine/vlu_c23_forgeguard.iff"}), "object/draft_schematic/weapon/vlu_c23_forgeguard.iff")

object_weapon_ranged_pistol_shared_vlu_p22_arclight = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p22_arclight.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p22_arclight, "object/weapon/ranged/pistol/shared_vlu_p22_arclight.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p22_arclight.iff", customName = "P22 Arclight Pistol", damageType = ELECTRICITY}), "object/weapon/ranged/pistol/vlu_p22_arclight.iff")
object_draft_schematic_weapon_shared_vlu_p22_arclight = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p22_arclight.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p22_arclight, "object/draft_schematic/weapon/shared_vlu_p22_arclight.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p22_arclight.iff", customObjectName = "P22 Arclight Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p22_arclight.iff"}), "object/draft_schematic/weapon/vlu_p22_arclight.iff")

object_weapon_ranged_pistol_shared_vlu_p23_amberfall = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p23_amberfall.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p23_amberfall, "object/weapon/ranged/pistol/shared_vlu_p23_amberfall.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p23_amberfall.iff", customName = "P23 Amberfall Pistol", damageType = KINETIC}), "object/weapon/ranged/pistol/vlu_p23_amberfall.iff")
object_draft_schematic_weapon_shared_vlu_p23_amberfall = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p23_amberfall.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p23_amberfall, "object/draft_schematic/weapon/shared_vlu_p23_amberfall.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p23_amberfall.iff", customObjectName = "P23 Amberfall Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p23_amberfall.iff"}), "object/draft_schematic/weapon/vlu_p23_amberfall.iff")

object_weapon_ranged_pistol_shared_vlu_p24_ashlock = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p24_ashlock.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p24_ashlock, "object/weapon/ranged/pistol/shared_vlu_p24_ashlock.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p24_ashlock.iff", customName = "P24 Ashlock Pistol", damageType = KINETIC}), "object/weapon/ranged/pistol/vlu_p24_ashlock.iff")
object_draft_schematic_weapon_shared_vlu_p24_ashlock = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p24_ashlock.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p24_ashlock, "object/draft_schematic/weapon/shared_vlu_p24_ashlock.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p24_ashlock.iff", customObjectName = "P24 Ashlock Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p24_ashlock.iff"}), "object/draft_schematic/weapon/vlu_p24_ashlock.iff")

object_weapon_ranged_carbine_shared_vlu_c24_rampart = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c24_rampart.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_carbine_shared_vlu_c24_rampart, "object/weapon/ranged/carbine/shared_vlu_c24_rampart.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {clientTemplateFileName = "object/weapon/ranged/carbine/shared_vlu_c24_rampart.iff", customName = "C24 Rampart Carbine", damageType = KINETIC}), "object/weapon/ranged/carbine/vlu_c24_rampart.iff")
object_draft_schematic_weapon_shared_vlu_c24_rampart = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c24_rampart.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_c24_rampart, "object/draft_schematic/weapon/shared_vlu_c24_rampart.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_carbine_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_c24_rampart.iff", customObjectName = "C24 Rampart Carbine", targetTemplate = "object/weapon/ranged/carbine/vlu_c24_rampart.iff"}), "object/draft_schematic/weapon/vlu_c24_rampart.iff")

object_weapon_ranged_pistol_shared_vlu_p25_ioncrest = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p25_ioncrest.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p25_ioncrest, "object/weapon/ranged/pistol/shared_vlu_p25_ioncrest.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p25_ioncrest.iff", customName = "P25 Ioncrest Pistol", damageType = ENERGY}), "object/weapon/ranged/pistol/vlu_p25_ioncrest.iff")
object_draft_schematic_weapon_shared_vlu_p25_ioncrest = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p25_ioncrest.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p25_ioncrest, "object/draft_schematic/weapon/shared_vlu_p25_ioncrest.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p25_ioncrest.iff", customObjectName = "P25 Ioncrest Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p25_ioncrest.iff"}), "object/draft_schematic/weapon/vlu_p25_ioncrest.iff")

object_weapon_ranged_pistol_shared_vlu_p26_gildedstar = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p26_gildedstar.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_pistol_shared_vlu_p26_gildedstar, "object/weapon/ranged/pistol/shared_vlu_p26_gildedstar.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_pistol_pistol_westar_34, {clientTemplateFileName = "object/weapon/ranged/pistol/shared_vlu_p26_gildedstar.iff", customName = "P26 Gildedstar Pistol", damageType = STUN}), "object/weapon/ranged/pistol/vlu_p26_gildedstar.iff")
object_draft_schematic_weapon_shared_vlu_p26_gildedstar = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p26_gildedstar.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_p26_gildedstar, "object/draft_schematic/weapon/shared_vlu_p26_gildedstar.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_pistol_westar_34, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_p26_gildedstar.iff", customObjectName = "P26 Gildedstar Pistol", targetTemplate = "object/weapon/ranged/pistol/vlu_p26_gildedstar.iff"}), "object/draft_schematic/weapon/vlu_p26_gildedstar.iff")

object_weapon_ranged_rifle_shared_vlu_r35_nighttide = SharedWeaponObjectTemplate:new {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r35_nighttide.iff"}
ObjectTemplates:addClientTemplate(object_weapon_ranged_rifle_shared_vlu_r35_nighttide, "object/weapon/ranged/rifle/shared_vlu_r35_nighttide.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_weapon_ranged_rifle_ep3_rifle_dc15, {clientTemplateFileName = "object/weapon/ranged/rifle/shared_vlu_r35_nighttide.iff", customName = "R35 Nighttide Rifle", damageType = COLD}), "object/weapon/ranged/rifle/vlu_r35_nighttide.iff")
object_draft_schematic_weapon_shared_vlu_r35_nighttide = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r35_nighttide.iff"}
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_vlu_r35_nighttide, "object/draft_schematic/weapon/shared_vlu_r35_nighttide.iff")
ObjectTemplates:addTemplate(prototypeFromBase(object_draft_schematic_weapon_rifle_dc15, {clientTemplateFileName = "object/draft_schematic/weapon/shared_vlu_r35_nighttide.iff", customObjectName = "R35 Nighttide Rifle", targetTemplate = "object/weapon/ranged/rifle/vlu_r35_nighttide.iff"}), "object/draft_schematic/weapon/vlu_r35_nighttide.iff")
