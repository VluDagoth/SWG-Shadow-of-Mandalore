StarportWorldBossesScreenPlay = ScreenPlay:new {
	numberOfActs = 1,

	screenplayName = "StarportWorldBossesScreenPlay",
}

registerScreenPlay("StarportWorldBossesScreenPlay", true)

-- Per-planet starport / landing-pad centers: {name, x, z, y}
local starports = {
	dantooine = {
		{"Mining Outpost", -635.97, 3, 2507.01},
		{"Imperial Outpost", -4208.66, 3, -2350.24},
		{"Agro Outpost", 1569.66, 4, -6415.76},
	},
	dathomir = {
		{"Trade Outpost", 618.89, 6.04, 3092.01},
		{"Science Outpost", -49.02, 18, -1584.73},
	},
	endor = {
		{"Smuggler Outpost", -950.59, 73, 1553.41},
		{"Research Outpost", 3201.66, 24, -3499.76},
	},
	lok = {
		{"Nym's Stronghold", 478.93, 9, 5511.96},
	},
	rori = {
		{"Restuss Starport", 5340, 80, 5734},
		{"Narmle Starport", -5374.07, 80, -2188.61},
		{"Rebel Outpost", 3691.90, 96, -6403.44},
	},
	talus = {
		{"Dearic Starport", 263.58, 6, -2952.13},
		{"Nashal Starport", 4453.72, 2, 5354.33},
		{"Imperial Outpost", -2226, 20, 2319},
	},
	yavin4 = {
		{"Labor Outpost", -6921.67, 73, -5726.52},
		{"Mining Outpost", -267.24, 35, 4896.30},
		{"Imperial Outpost", 4054.1, 37, -6216.9},
	},
}

-- Mixed elite rosters per planet: native world bosses + Jedi/Sith/Night Sister force users
local worldBosses = {
	corellia = {
		"lord_nyax", "dark_jedi_master", "sith_shadow_commander", "dark_jedi_knight",
		"nightsister_elder", "dolac_dark_jedi_knight", "light_jedi_sentinel", "dark_jedi_sentinel",
	},
	dantooine = {
		"graul_marauder", "mammoth_thune", "feral_force_wielder", "dark_jedi_master",
		"sith_shadow_taskmaster", "nightsister_spell_weaver", "dark_jedi_knight", "sith_shadow_mercenary",
	},
	dathomir = {
		"axkva_min", "nightsister_elder", "spiderclan_elder", "singing_mountain_clan_councilwoman",
		"nightsister_spell_weaver", "nightsister_stalker", "dark_jedi_master", "sith_shadow_commander",
	},
	endor = {
		"gorax", "kilnstrider", "blurrg_raptor", "dark_jedi_knight",
		"sith_shadow_pirate", "nightsister_stalker", "dolac_dark_jedi_master", "dark_jedi_sentinel",
	},
	lok = {
		"giant_dune_kimogila", "enraged_dune_kimogila", "giant_kimogila", "kimogila_dwarf",
		"dark_jedi_master", "sith_shadow_commander", "nightsister_elder", "dark_jedi_knight",
	},
	naboo = {
		"peko_peko_albatross", "zogor_storm", "dark_jedi_knight", "light_jedi_sentinel",
		"sith_shadow_thug", "nightsister_spell_weaver", "dolac_dark_jedi_knight", "dark_jedi_sentinel",
	},
	rori = {
		"captain_hassk", "mutant_bark_mite_queen", "voracious_patriarch", "dark_jedi_master",
		"sith_shadow_mercenary", "nightsister_ranger", "dark_jedi_knight", "dolac_dark_jedi_master",
	},
	talus = {
		"erran_sif", "hirsch_sif", "mire_marauder", "dark_jedi_knight",
		"sith_shadow_pirate", "nightsister_stalker", "light_jedi_sentinel", "dark_jedi_sentinel",
	},
	tatooine = {
		"krayt_dragon_grand", "krayt_dragon_ancient", "krayt_dragon_adolescent", "giant_canyon_krayt_dragon",
		"canyon_krayt_dragon", "tusken_executioner", "dark_jedi_master", "sith_shadow_commander",
	},
	yavin4 = {
		"drenn_zebber", "mad_angler", "stintaril_prowler", "dark_jedi_master",
		"dolac_dark_jedi_knight", "sith_shadow_taskmaster", "nightsister_elder", "dark_jedi_knight",
	},
}

-- One outer ring (60-110m) = 8 bosses per starport
local offsets = {
	{60, 0}, {-60, 0}, {0, 60}, {0, -60},
	{45, 45}, {-45, 45}, {45, -45}, {-45, -45},
}

function StarportWorldBossesScreenPlay:start()
	for planet, spList in pairs(starports) do
		if (isZoneEnabled(planet)) then
			for i = 1, #spList do
				self:spawnBossRing(planet, spList[i])
			end
		end
	end
end

function StarportWorldBossesScreenPlay:spawnBossRing(planet, sp)
	local bosses = worldBosses[planet]
	if bosses == nil then
		return
	end

	local bx, bz, by = sp[2], sp[3], sp[4]
	local bossCount = #bosses
	local respawn = 1800

	for i = 1, #offsets do
		local off = offsets[i]
		local boss = bosses[((i - 1) % bossCount) + 1]
		spawnMobile(planet, boss, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end
end
