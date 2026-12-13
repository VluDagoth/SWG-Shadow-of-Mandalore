local catalogue=dofile("scripts/screenplays/vlu_recruiter_catalogue.lua")
for _,row in ipairs(catalogue.regalia) do
    local parent=assert(_G[row.parent],row.parent)
    local properties={customName=row.name,faction="Imperial",skillMods={},defaultSockets=0}
    if row.fit then
        properties.playerRaces={}
        for _,species in ipairs({"bothan","human","moncal","rodian","sullustan","trandoshan","twilek","zabrak"}) do
            properties.playerRaces[#properties.playerRaces+1]="object/creature/player/"..species.."_"..row.fit..".iff"
        end
    end
    if row.client then
        properties.clientTemplateFileName=row.client
        properties.appearanceFilename=row.appearance
        properties.objectMenuComponent="TangibleObjectMenuComponent"
    end
    ObjectTemplates:addTemplate(parent:new(properties),row.template)
end
-- These existing recruiter rewards were omitted from the effective loader.
includeFile("custom_content/tangible/veteran_reward/frn_vet_rug_imperial.lua")
includeFile("custom_content/tangible/veteran_reward/frn_vet_rug_rebel.lua")
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Campaign Equipment Finishing Kit",objectMenuComponent="VluRecruiterPaintMenu",useCount=1,
},"object/tangible/loot/misc/vlu_field_finish_kit.iff")
for _,row in ipairs(catalogue.prestige) do
    ObjectTemplates:addTemplate(assert(_G[row.parent]):new {
        customName=row.name,useCount=1,
        objectMenuComponent=row.kindOfPrestige=="citation" and "VluRecruiterCitationMenu" or "TangibleObjectMenuComponent",
    },row.template)
end
for _,row in ipairs({{"power_handler","Military Power Handler",object_tangible_component_weapon_blaster_power_handler},
    {"vibro_motor","Military Vibro Motor",object_tangible_component_weapon_vibro_unit}}) do
    ObjectTemplates:addTemplate(row[3]:new {customName=row[2],useCount=25},
        "object/tangible/component/weapon/vlu_field_"..row[1]..".iff")
end
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Emergency Withdrawal Device (single use)",objectMenuComponent="VluFactionEscapeMenu",
},"object/tangible/loot/misc/vlu_field_escape.iff")
for _,row in ipairs(catalogue.services) do
    ObjectTemplates:addTemplate(object_tangible_terminal_shared_terminal_skill:new {
        customName=row.name,objectMenuComponent="VluMedicalServicesMenuComponent",
        faction=row.faction=="imperial" and "Imperial" or "Rebel",
    },row.template)
end
for _,kind in ipairs({"weapon","armor"}) do
    ObjectTemplates:addTemplate(assert(_G["object_tangible_crafting_station_"..kind.."_repair"]):new {
        customName="Field "..kind.." repair kit",useCount=5,
    },"object/tangible/crafting/station/vlu_field_"..kind.."_repair.iff")
end
for _,row in ipairs(catalogue.armor) do
    local parent=assert(_G[row.parent],"Recruiter armor parent unavailable: "..row.parent)
    local value=row.resistance
    ObjectTemplates:addTemplate(parent:new {
        customName=row.name,rating=HEAVY,vulnerability=0,specialResists=0,
        kinetic=value,energy=value,electricity=value,stun=value,blast=value,
        heat=value,cold=value,acid=value,lightSaber=value,maxCondition=100000,
        healthEncumbrance=row.encumbrance,actionEncumbrance=row.encumbrance,mindEncumbrance=row.encumbrance,
        skillMods=row.mods,faction=row.faction=="imperial" and "Imperial" or "Rebel",
    },row.template)
end
for _,row in ipairs(catalogue.weapons) do
    local parent=assert(_G[row.parent],"Recruiter weapon parent unavailable: "..row.parent)
    ObjectTemplates:addTemplate(parent:new {
        customName=row.name,minDamage=row.minDamage,maxDamage=row.maxDamage,attackSpeed=row.attackSpeed,
        damageType=assert(_G[row.damageType]),armorPiercing=HEAVY,maxRange=row.range,maxCondition=100000,
        faction=row.faction=="imperial" and "Imperial" or "Rebel",
    },row.template)
end
