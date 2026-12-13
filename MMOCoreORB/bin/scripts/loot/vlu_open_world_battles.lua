-- Keep stock component identities so existing schematic slots accept these materials.
local function reward(key, name, path, stats)
    local group="vlu_front_"..key
    addLootItemTemplate(group.."_item",{minimumLevel=0,maximumLevel=-1,customObjectName=name,
        directObjectTemplate="object/"..path..".iff",craftingValues=stats or {},
        customizationStringNames={},customizationValues={}})
    addLootGroupTemplate(group,{description="",minimumLevel=0,maximumLevel=-1,
        lootItems={{itemTemplate=group.."_item",weight=10000000}}})
end
local weapon="tangible/component/weapon/"
local damage={{"mindamage",650,850,0},{"maxdamage",750,950,0},{"useCount",1,1,0}}
reward("capacitor","Siege Capacitor",weapon.."blaster_power_handler",damage)
reward("targeting","Salvaged Walker Targeting Assembly",weapon.."scope_weapon",damage)
reward("head","Powered Striking Head",weapon.."reinforcement_core",damage)
local gland={}
for _,attribute in ipairs({"hardiness","fortitude","dexterity","endurance","intellect","cleverness","dependability","courage","fierceness","power"}) do
    table.insert(gland,{attribute,800,950,0})
end
reward("gland","Redjaw Adrenal Gland","tangible/component/dna/dna_template_generic",gland)
local segment="tangible/component/armor/armor_segment_enhancement_krayt"
local plating={{"armor_special_type",0,0,0},{"kineticeffectiveness",40,50,10},{"useCount",1,1,0}}
reward("walkerplate","Frosthammer Ablative Plate",segment,plating)
reward("flightplate","Last Guard Flight Plating",segment,plating)
local gun={{"mindamage",7000,9000,0},{"maxdamage",14000,18000,0}}
reward("siegegun","Causeway Siege Projector","weapon/ranged/heavy/heavy_particle_beam",gun)
reward("carbine","Highwayman's Patrol Carbine","weapon/ranged/carbine/carbine_e11",gun)
reward("hammer","Foundry Breaker","weapon/melee/2h_sword/2h_sword_maul",{{"mindamage",8000,10000,0},{"maxdamage",17000,20000,0}})
reward("wolf","Red Canopy Boar-Wolf Companion","tangible/deed/pet_deed/boar_wolf_deed")
reward("helmet","Scorched Pilot's Helmet","tangible/wearables/armor/vlu_icefield_helmet")
reward("chest","Walker Commander's Chestplate","tangible/wearables/armor/vlu_icefield_chest_plate")
