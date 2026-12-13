for _,row in ipairs({{"vlu_death_watch_quartermaster","Death Watch Clan Quartermaster",1,10000,0,0},
    {"vlu_death_watch_warrior","Death Watch Contract Warrior",150,150000,750,1500},
    {"vlu_clan_raider","Rival Clan Raider",250,350000,1500,2500},
    {"vlu_clan_champion","Rival Clan Executioner",300,650000,2200,3500},
    {"vlu_clan_beast","Forest Terror",300,800000,2200,3500},
    {"vlu_clan_supply_droid","Death Watch Supply Loader",150,1000000,0,0}}) do
    local friendly=row[1]:find("vlu_death_watch",1,true)~=nil or row[1]=="vlu_clan_supply_droid"
    local contact=row[3]==1
    CreatureTemplates:addCreatureTemplate(Creature:new {
        customName=row[2],socialGroup="",faction=friendly and "death_watch" or "",level=row[3],
        chanceHit=3,damageMin=row[5],damageMax=row[6],baseXp=0,baseHAM=row[4],baseHAMmax=row[4],
        armor=3,resists={75,75,75,75,75,75,75,75,75},meatType="",meatAmount=0,hideType="",hideAmount=0,
        boneType="",boneAmount=0,milk=0,tamingChance=0,ferocity=0,
        pvpBitmask=contact and NONE or ATTACKABLE,creatureBitmask=NONE,
        optionsBitmask=contact and INVULNERABLE or AIENABLED,diet=HERBIVORE,
        templates={row[1]=="vlu_clan_beast" and "object/mobile/rancor.iff" or row[1]=="vlu_clan_supply_droid" and "object/mobile/cll8_binary_load_lifter.iff" or "object/mobile/dressed_death_watch_red.iff"},
        lootGroups={},weapons=row[1]=="vlu_clan_beast" and {} or {"black_sun_weapons"},attacks={},
    },row[1])
end
