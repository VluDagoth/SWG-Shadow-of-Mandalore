local function register(id, name, template, values)
    local group = "vlu_legend_" .. id
    local leaf = group .. "_item"
    addLootItemTemplate(leaf, {minimumLevel=0, maximumLevel=-1, customObjectName=name,
        directObjectTemplate="object/" .. template .. ".iff", craftingValues=values or {},
        customizationStringNames={}, customizationValues={}})
    addLootGroupTemplate(group, {description="", minimumLevel=0, maximumLevel=-1,
        lootItems={{itemTemplate=leaf, weight=10000000}}})
end

local component = "tangible/component/weapon/"
local function damage(low, high)
    return {{"mindamage",low,high,0},{"maxdamage",low,high,0},{"useCount",1,1,0}}
end
register("glass","Glass Krayt Fang",component.."vlu_glass_krayt_fang",damage(650,850))
register("basilisk","Ancient Actuator",component.."vibro_unit_nightsister",damage(700,900))
register("keeper","Resonant Nightsister Crystal",component.."vibro_unit_nightsister",damage(675,875))
register("maw","White Maw Sinew",component.."acklay_bone_reinforcement_core",damage(750,950))
register("collector","Pressure-Sealed Disruptor Component",component.."blaster_power_handler_enhancement_krayt",damage(675,900))
register("segment","Ancient Forge Armor Segment","tangible/component/armor/armor_segment_enhancement_krayt",
    {{"armor_special_type",0,0,0},{"kineticeffectiveness",40,50,10},{"useCount",1,1,0}})
for index,name in ipairs({"Iron Bell Staff Core","Silver Bell Harmonic Core","Obsidian Bell Staff Weight"}) do
    local stats=damage(300+index*30,500+index*30)
    local bonus=({{"hitpoints",600,900,0},{"attackspeed",0,-0.8,1},{"woundchance",10,20,0}})[index]
    table.insert(stats,bonus)
    register("staff"..index,name,component.."vibro_unit_nightsister",stats)
end
register("cannon","Basilisk Siege Cannon","weapon/ranged/heavy/heavy_particle_beam",
    {{"mindamage",7000,9000,0},{"maxdamage",14000,18000,0},{"attackspeed",5,3,1},{"maxrange",64,64,0}})
register("helmet","Collector's Antique Diving Helmet","tangible/wearables/armor/marine/armor_marine_helmet")
register("bell","The Keeper's Bell","tangible/furniture/decorative/vlu_keeper_bell")
register("scale","Shed Glass Krayt Scale","tangible/furniture/decorative/vlu_glass_scale")
addLootGroupTemplate("vlu_legend_pearl",{description="",minimumLevel=0,maximumLevel=-1,
    lootItems={{itemTemplate="krayt_dragon_pearl_flawless",weight=10000000}}})
