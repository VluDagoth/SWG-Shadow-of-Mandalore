-- Mission-only until the user chooses whether shared world/pet Masters should
-- receive the same increase. Do not enable dormant faction/rebel Master data.
force_ascendant_mission_light_jedi_master = light_jedi_master:new {
    faction = "rebel",
    socialGroup = "rebel",
    level = 350,
    damageMin = 17280,
    damageMax = 31776,
    baseHAM = 417300,
    baseHAMmax = 509600,
}
CreatureTemplates:addCreatureTemplate(force_ascendant_mission_light_jedi_master, "force_ascendant_mission_light_jedi_master")

force_ascendant_mission_dark_jedi_master = dark_jedi_master:new {
    faction = "imperial",
    socialGroup = "imperial",
    level = 350,
    damageMin = 17280,
    damageMax = 31776,
    baseHAM = 417300,
    baseHAMmax = 509600,
}
CreatureTemplates:addCreatureTemplate(force_ascendant_mission_dark_jedi_master, "force_ascendant_mission_dark_jedi_master")

-- Mission-only named commanders. Retain the existing Master's normal loot but
-- leave its old artifact collection out: the native assault bonus is exactly
-- 10% for one / 5% for two and must not be compounded by another special slot.
local function assaultNormalLoot(parent)
    local slots={}
    for _,slot in ipairs(parent.lootGroups or {}) do
        local artifact=false
        for _,group in ipairs(slot.groups or {}) do
            if group.group=="vlu_jedi_master_artifacts" then artifact=true end
        end
        if not artifact then
            local copied={lootChance=slot.lootChance,groups={}}
            for _,group in ipairs(slot.groups or {}) do
                copied.groups[#copied.groups+1]={group=group.group,chance=group.chance}
            end
            slots[#slots+1]=copied
        end
    end
    return slots
end
local commanders={
    {"light","seran","Jedi Master Seran Voss"},
    {"light","talia","Jedi Master Talia Renn"},
    {"light","daren","Jedi Master Daren Sol"},
    {"dark","varek","Dark Master Varek Sorn"},
    {"dark","nira","Dark Master Nira Voss"},
    {"dark","kael","Dark Master Kael Draven"},
}
for _,row in ipairs(commanders) do
    local parent=row[1]=="light" and force_ascendant_mission_light_jedi_master or force_ascendant_mission_dark_jedi_master
    local npc=parent:new {
        objectName="",customName=row[3],randomNameTag=false,
        -- More durable commander; existing Master damage/abilities stay exact.
        baseHAM=math.floor(parent.baseHAM*1.5),baseHAMmax=math.floor(parent.baseHAMmax*1.5),
        lootGroups=assaultNormalLoot(parent),
    }
    CreatureTemplates:addCreatureTemplate(npc,"vlu_master_assault_"..row[1].."_boss_"..row[2])
end
