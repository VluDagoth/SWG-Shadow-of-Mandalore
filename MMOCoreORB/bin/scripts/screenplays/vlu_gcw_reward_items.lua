-- Fixed server recipes. Never accept a client-supplied template or price.
-- These are ordinary registered inventory objects, not unimplemented vouchers.
local rows={
    {"requisition_binary_liquid","Binary Liquid",12000,"object/tangible/loot/dungeon/death_watch_bunker/binary_liquid.iff"},
    {"requisition_command_console","Command Console",15000,"object/tangible/furniture/all/frn_all_command_console.iff"},
    {"requisition_map_table","Tactical Map Table",25000,"object/tangible/furniture/all/frn_all_desk_map_table.iff"},
    {"requisition_tool_chest","Equipment Tool Chest",8000,"object/tangible/furniture/all/frn_all_toolchest_med_s01.iff"},
    {"requisition_rebel_banner","Rebel Banner",15000,"object/tangible/furniture/all/frn_all_banner_rebel.iff","rebel"},
    {"requisition_imperial_banner","Imperial Banner",15000,"object/tangible/furniture/all/bestine_quest_imp_banner.iff","imperial"},
    {"requisition_field_trauma","GCW Field Trauma Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_stimpack.iff"},
    {"requisition_poison_treatment","GCW Poison Treatment Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_cure_poison.iff"},
    {"requisition_disease_treatment","GCW Disease Treatment Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_cure_disease.iff"},
    {"requisition_health_wounds","GCW Health Wound Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_wound_health.iff"},
    {"requisition_action_wounds","GCW Action Wound Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_wound_action.iff"},
    {"requisition_strength_wounds","GCW Strength Wound Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_wound_strength.iff"},
    {"requisition_constitution_wounds","GCW Constitution Wound Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_wound_constitution.iff"},
    {"requisition_quickness_wounds","GCW Quickness Wound Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_wound_quickness.iff"},
    {"requisition_stamina_wounds","GCW Stamina Wound Kit (50 uses)",8000,"object/tangible/medicine/vlu_gcw_wound_stamina.iff"},
}
-- New IDs only: never alter the six deployed recipe identities or prices.
for _,tier in ipairs({{"standard","Standard",50000,80,10},{"elite","Elite",100000,85,20},{"legendary","Legendary",150000,90,30}}) do
    for _,role in ipairs({{"assault","Assault","rifle, pistol, carbine and melee accuracy"},
        {"defender","Defender","melee/ranged defense, dodge, block and counterattack"},
        {"medic","Field Medic","injury/wound treatment and treatment speed"}}) do
        rows[#rows+1]={"requisition_"..tier[1].."_"..role[1],
            "GCW "..tier[2].." "..role[2].." Breastplate",tier[3],
            "object/tangible/wearables/armor/composite/vlu_gcw_"..tier[1].."_"..role[1]..".iff",nil,
            "Heavy chest armor; "..tier[4].."% base resistance to every damage type, including stun and lightsabers. +"..tier[5].." "..role[3].." while equipped. 100 health/action/mind encumbrance. This purchases a new breastplate, not an upgrade to an existing item."}
    end
end
rows[#rows+1]={"requisition_healing_station","GCW Field Healing Station Controller",25000,
    "object/tangible/loot/misc/vlu_gcw_support_healing.iff",nil,
    "One outdoor deployment: 30 shared charges, 20 minutes, 100,000 structure health. Each charge restores up to 3,000 health/action/mind. Allies only; one use per minute and one deployment per hour. No deployment inside cities or buildings."}
rows[#rows+1]={"requisition_resupply_station","GCW Field Resupply Station Controller",20000,
    "object/tangible/loot/misc/vlu_gcw_support_resupply.iff",nil,
    "One outdoor deployment: 30 shared charges, 20 minutes, 100,000 structure health. Each charge supplies a 10-use, 1,000-power first aid kit. Allies only; one use per minute and one deployment per hour. No deployment inside cities or buildings."}
for _,reward in ipairs(dofile('scripts/screenplays/vlu_campaign_reward_catalogue.lua')) do
    rows[#rows+1]={reward[1],reward[2],reward[3],reward[4],nil,reward[6],reward[5],reward[7]}
end
rows[#rows+1]={"requisition_calibrated_ammunition","GCW Calibrated Ammunition",15000,
    "object/tangible/powerup/weapon/vlu_gcw_ammunition.iff",nil,
    "Weapon powerup: +20% minimum and maximum damage for 1,000 uses. Applies to supported ranged and heavy weapons through the normal Apply Powerup action. Does not stack with another weapon powerup; no permanent weapon change."}
rows[#rows+1]={"requisition_shield_station","GCW Defensive Shield Generator Controller",35000,
    "object/tangible/loot/misc/vlu_gcw_support_shield.iff",nil,
    "One outdoor deployment: 30 shared charges, 20 minutes, 100,000 structure health. Use grants +50 general defense for 60 seconds, not invulnerability or damage absorption. Faction allies only, no duplicate shield stacking; one use per minute and one support deployment per hour."}
rows[#rows+1]={"requisition_ammunition_cache","GCW Field Ammunition Cache Controller",20000,
    "object/tangible/loot/misc/vlu_gcw_support_ammunition.iff",nil,
    "One outdoor deployment: 30 shared charges, 20 minutes, 100,000 structure health. Each use supplies one Calibrated Ammunition powerup (+20% minimum/maximum damage, 1,000 uses). Faction allies only; one use per minute and one support deployment per hour."}
return rows
