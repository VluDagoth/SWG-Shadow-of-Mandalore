local worlds = {
    kashyyyk={"katarn","webweaver","hunter","slaver"},
    mustafar={"tulrus","xandank","flea","miner"},
    ordmantell={"rat","hound","breaker","brigand"},
}
for planet, residents in pairs(worlds) do
    local entries = {}
    for _, id in ipairs(residents) do
        local mobile = "vlu_frontier_" .. id
        local pack = mobile .. "_party"
        addLairTemplate(pack, Lair:new {
            mobiles={{mobile,1}}, spawnLimit=9, buildingsVeryEasy={}, buildingsEasy={},
            buildingsMedium={}, buildingsHard={}, buildingsVeryHard={}, mobType="npc", buildingType="none",
        })
        table.insert(entries, {lairTemplateName=pack,spawnLimit=-1,minDifficulty=1,maxDifficulty=1,
            numberToSpawn=0,weighting=1,size=25})
    end
    if planet == "ordmantell" then
        for _, patrol in ipairs({
            {"global_brigand_squad_neutral_none",25},
            {"global_brigand_camp_neutral_small_theater",20},
        }) do
            table.insert(entries, {lairTemplateName=patrol[1],spawnLimit=-1,minDifficulty=2,
                maxDifficulty=6,numberToSpawn=0,weighting=1,size=patrol[2]})
        end
    end
    addSpawnGroup("vlu_" .. planet .. "_wilds", {lairSpawns=entries})
end
