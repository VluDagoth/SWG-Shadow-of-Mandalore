-- Immutable recipes. Existing GCW IDs/prices remain untouched.
local C={rows={},armor={},weapons={},services={},prestige={}}
local function add(row)
    row.maxQuantity=1;row.currency=row.currency or "faction";row.handler=row.kind and "specialization" or "inventory_item"
    C.rows[#C.rows+1]=row
end
local roles={
    {id="assault",name="Assault",resistance=80,encumbrance=100,
        mods={{"ranged_accuracy",20},{"melee_accuracy",20}},text="+20 general ranged and melee accuracy on the chest."},
    {id="recon",name="Recon",resistance=75,encumbrance=40,
        mods={{"dodge",20},{"camouflage",20},{"knockdown_defense",15},{"dizzy_defense",15}},text="Chest: +20 dodge and camouflage, +15 knockdown and dizzy defense. Lower encumbrance and protection; camouflage abilities are not granted."},
    {id="heavy",name="Heavy Support",resistance=85,encumbrance=175,
        mods={{"ranged_defense",25},{"melee_defense",15}},text="Chest: +25 ranged defense and +15 melee defense. Higher encumbrance."},
    {id="officer",name="Officer",resistance=80,encumbrance=100,
        mods={{"healing_injury_treatment",20},{"healing_injury_speed",15},{"ranged_defense",10}},text="Chest: +20 injury treatment, +15 injury treatment speed and +10 ranged defense. Normal medical skill requirements apply."},
}
for _,faction in ipairs({"imperial","rebel"}) do
    local label=faction=="imperial" and "Imperial" or "Rebel"
    local style=faction=="imperial" and "stormtrooper" or "marine"
    -- Use the actual registered Marine pieces; unused gloves/bracer source files
    -- are not evidence of a working client appearance.
    local pieces=faction=="imperial" and {"helmet","chest_plate","leggings","boots","gloves","bicep_l","bicep_r","bracer_l","bracer_r"}
        or {"helmet","chest_plate","leggings","boots","bicep_l","bicep_r"}
    for _,role in ipairs(roles) do
        for _,piece in ipairs(pieces) do
            local id="field_"..faction.."_"..role.id.."_"..piece
            local part=({helmet="Helmet",chest_plate="Chestplate",leggings="Leggings",boots="Boots",gloves="Gloves",
                bicep_l="Left Bicep",bicep_r="Right Bicep",bracer_l="Left Bracer",bracer_r="Right Bracer"})[piece]
            local name=label.." "..role.name.." "..part
            local row={id=id,name=name,faction=faction,cost=piece=="chest_plate" and 20000 or 8000,
                category="Field armor",template="object/tangible/wearables/armor/"..style.."/vlu_"..id..".iff",
                parent="object_tangible_wearables_armor_"..style.."_armor_"..style.."_"..piece,
                resistance=role.resistance,encumbrance=role.encumbrance,
                mods=piece=="chest_plate" and role.mods or {},
                description="Heavy "..style.." armor; "..role.resistance.."% base protection against all nine damage types. "..
                    role.encumbrance.." encumbrance per HAM pool. "..(piece=="chest_plate" and role.text or "No extra skill modifiers on this piece.")..
                    " Requires matching faction membership; ordinary equip restrictions apply. Existing GCW reinforcement remains capped."}
            C.armor[#C.armor+1]=row;add(row)
        end
    end
    for _,spec in ipairs({
        {"breach","Breach Rifle","object_weapon_ranged_rifle_rifle_t21",12000,22000,1.8,"ENERGY","T-21 rifle certification",64,
            "Player weapon hits treat nonimmune armor resistance as 5% lower relative to its value. Immunities are preserved."},
        {"suppression","Suppression Carbine","object_weapon_ranged_carbine_carbine_e11",9000,17000,1.3,"ENERGY","E-11 carbine certification",64,
            "Player hits have a 25% chance to reduce general ranged/melee accuracy by 20 for six seconds. Target-wide twenty-second recharge; level-300+ wild bosses are immune."},
        {"disruption","Disruption Pistol","object_weapon_ranged_pistol_pistol_dl44",8000,15000,1.1,"ELECTRICITY","DL-44 pistol certification",35,
            "Player hits have a 25% chance to remove the GCW field-shield defense buff. Target-wide twenty-second recharge; does not remove unrelated buffs."},
        {"venom","Attrition Rifle","object_weapon_ranged_rifle_rifle_t21",10000,18000,1.8,"ACID","T-21 rifle certification",64,
            "Player hits have a 25% chance to apply a 2,000-strength Health poison for twelve seconds; normal poison resistance and cure rules apply. Target-wide twenty-second recharge."},
        {"breacher","Close Assault Baton","object_weapon_melee_baton_baton_stun",12000,24000,1.4,"STUN","Stun baton certification",5,
            "Player direct weapon hits within five metres deal 10% extra damage. No bonus for ranged or Force attacks."},
    }) do
        local id="field_"..faction.."_"..spec[1]
        local row={id=id,name=label.." "..spec[2],cost=25000,category="Field weapons",faction=faction,
            template="object/weapon/vlu_"..id..".iff",parent=spec[3],minDamage=spec[4],maxDamage=spec[5],
            attackSpeed=spec[6],damageType=spec[7],range=spec[9],effect=spec[1],
            description=spec[4].."-"..spec[5].." "..spec[7]:lower().." damage, speed "..spec[6]..", range "..spec[9]..
                "m, Heavy armor piercing. Requires "..spec[8].." and matching faction. "..spec[10]}
        C.weapons[#C.weapons+1]=row;add(row)
    end
end
for _,supply in ipairs({
    {"trauma","Field Trauma Kit (50 uses)",2000,"object/tangible/medicine/vlu_gcw_stimpack.iff","Normal treatment certification and cooldown required."},
    {"poison","Poison Treatment Kit (50 uses)",2000,"object/tangible/medicine/vlu_gcw_cure_poison.iff","Normal medical skills and treatment restrictions required."},
    {"ammunition","Calibrated Ammunition (1,000 uses)",4000,"object/tangible/powerup/weapon/vlu_gcw_ammunition.iff","+20% minimum and maximum weapon damage. Normal compatible ranged/heavy powerup rules; replaces rather than stacks with another powerup."},
    {"healing","Field Healing Station",10000,"object/tangible/loot/misc/vlu_gcw_support_healing.iff","One outdoor deployment, 30 charges, 20 minutes, 100,000 structure health. Restores up to 3,000 HAM per charge. Faction allies only; one use per minute, shared one-hour deployment cooldown; no cities/interiors."},
    {"shield","Field Shield Station",12000,"object/tangible/loot/misc/vlu_gcw_support_shield.iff","One outdoor deployment, 30 charges, 20 minutes, 100,000 structure health. Each use grants +50 defense for sixty seconds without stacking. Faction allies only; one use per minute, shared one-hour deployment cooldown; no cities/interiors."},
}) do
    add{id="field_supply_"..supply[1],name=supply[2],cost=supply[3],category="Supplies and support",template=supply[4],description=supply[5]}
end
for _,decor in ipairs({
    {"command_console","Command Room Console",6000,"object/tangible/furniture/all/frn_all_command_console.iff"},
    {"map_table","Command Room Tactical Table",8000,"object/tangible/furniture/all/frn_all_desk_map_table.iff"},
    {"equipment_chest","Command Room Equipment Chest",4000,"object/tangible/furniture/all/frn_all_toolchest_med_s01.iff"},
}) do
    add{id="field_decor_"..decor[1],name=decor[2],cost=decor[3],category="Command room",template=decor[4],description="Place in a building you control using normal furniture permissions. Decorative furnishing; no combat bonus."}
end
for _,faction in ipairs({"imperial","rebel"}) do
    local style=faction=="imperial" and "stormtrooper" or "marine"
    local pieces=faction=="imperial" and {"helmet","chest_plate","leggings","boots","gloves","bicep_l","bicep_r","bracer_l","bracer_r"}
        or {"helmet","chest_plate_rebel","leggings","boots","bicep_l","bicep_r"}
    for _,piece in ipairs(pieces) do
        local id=style.."_"..piece.."_crafted_schematic"
        add{id="field_crafting_"..id,name=style:gsub("^%l",string.upper).." "..piece:gsub("_"," ").." schematic",
            faction=faction,cost=12000,category="Crafting",
            template="object/tangible/loot/loot_schematic/"..id..".iff",
            description="Master Armorsmith required. Teaches ten uses of the established faction armor recipe. Uses normal resources, components, experimentation and customization. Crafted results depend on your materials and skill; the Field armor statistics are not guaranteed."}
    end
    local label=faction=="imperial" and "Imperial" or "Rebel"
    local id="field_"..faction.."_medical_terminal"
    local service={id=id,name=label.." Command Room Medical Terminal",faction=faction,cost=50000,currency="gcw",
        participation=5000,category="Command room",template="object/tangible/terminal/vlu_"..id..".iff",
        description="Place inside your building. Matching faction members within six metres may purchase the standard 24-hour doctor (+30,000) or entertainer (+25,000) buff package for 10,000 credits each. No combat use, duplicate fresh purchases or replacement of stronger buffs. Requires 5,000 earned campaign points to purchase."}
    C.services[#C.services+1]=service;add(service)
end
for _,kind in ipairs({"weapon","armor"}) do
    add{id="field_repair_"..kind,name="Field "..kind.." repair kit",cost=3000,category="Supplies and support",
        template="object/tangible/crafting/station/vlu_field_"..kind.."_repair.iff",
        description="Five uses, quality 75. Uses the normal repair system, including profession and crafting-station bonuses, failure risk and maximum-condition loss. This is not a guaranteed full restoration; crafted repair tools remain useful."}
end
add{id="field_emergency_withdrawal",name="Emergency Withdrawal Device",cost=5000,category="Supplies and support",
    template="object/tangible/loot/misc/vlu_field_escape.iff",
    description="Single use: +50% movement and acceleration for ten seconds. Requires Imperial or Rebel membership. Three-minute recharge shared with Black Sun escape equipment. Does not teleport, remove combat, erase bounties or change PvP flags. Cannot use while mounted, invisible, AFK, dead, incapacitated, trading, crafting or slicing."}
for _,row in ipairs({{"power_handler","Military Power Handler"},{"vibro_motor","Military Vibro Motor"}}) do
    add{id="field_component_"..row[1],name=row[2].." (25 uses)",cost=15000,category="Crafting",
        template="object/tangible/component/weapon/vlu_field_"..row[1]..".iff",
        description="Crafting component: +250 minimum damage, +500 maximum damage, -0.3 attack speed, +1,000 condition; zero added HAM costs."..
            (row[1]=="vibro_motor" and " +10 wound chance." or "")..
            " Twenty-five uses. Fits recipes accepting the corresponding standard power handler or vibro unit. Final crafted statistics depend on recipe contribution, other ingredients and experimentation."}
end
for _,faction in ipairs({"imperial","rebel"}) do
    local label=faction=="imperial" and "Imperial" or "Rebel"
    for _,row in ipairs({
        {"uniform","Campaign Dress Jacket","object_tangible_wearables_jacket_"..(faction=="imperial" and "jacket_s03" or "jacket_s16"),5000,25000},
        {"insignia","Campaign Standard",faction=="imperial" and "object_tangible_furniture_all_bestine_quest_imp_banner" or "object_tangible_furniture_all_frn_all_banner_rebel",10000,30000},
        {"citation","Distinguished Service Citation","object_tangible_loot_misc_shared_briefcase_s01",15000,10000},
    }) do
        local path=(row[1]=="uniform" and "object/tangible/wearables/jacket/" or "object/tangible/loot/misc/").."vlu_field_"..faction.."_"..row[1]..".iff"
        local item={id="field_prestige_"..faction.."_"..row[1],name=label.." "..row[2],faction=faction,
            cost=row[5],currency="gcw",participation=row[4],requiresFinale=row[1]=="citation",category="Earned prestige",template=path,parent=row[3],kindOfPrestige=row[1],
            description=row[1]=="citation" and "Unlocks the permanent Distinguished "..label.." title. The recipient must have 15,000 earned campaign points and a victorious finale. Equip or remove the title through the character sheet; it remains unlocked after resignation. No combat bonuses." or
                (row[1]=="uniform" and "Named campaign dress uniform using the established faction-style jacket appearance. Cosmetic clothing, no armor or combat bonuses." or "Named campaign standard using the established faction banner appearance. Place in your building; no combat bonuses.")}
        C.prestige[#C.prestige+1]=item;add(item)
    end
end
add{id="field_campaign_finish",name="Campaign Equipment Finishing Kit",cost=25000,currency="gcw",participation=5000,
    category="Earned prestige",template="object/tangible/loot/misc/vlu_field_finish_kit.iff",
    description="Reusable cosmetic kit. Requires 5,000 earned campaign points and Imperial or Rebel membership to use. Recolors supported primary/secondary palettes on your unequipped armor or targeted, called walker. Lists only palettes the actual appearance supports; fixed-color models cannot be repainted. No condition, damage, armor or ownership changes. Palette numbers are shown; changing colors is free and repeatable."}
C.regalia=dofile("scripts/screenplays/vlu_imperial_regalia.lua")
for _,row in ipairs(C.regalia) do add(row) end
return C
