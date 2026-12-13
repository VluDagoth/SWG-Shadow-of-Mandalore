-- Membership recruiters are neutral contacts, not GCW recruiters or combat mobs.
for _, group in ipairs({
	{"death_watch", "Death Watch", "object/mobile/dressed_death_watch_red.iff"},
	{"black_sun", "Black Sun", "object/mobile/dressed_black_sun_henchman.iff"},
}) do
	local mobile = Creature:new {
		customName = group[2] .. " Recruiter",
		socialGroup = group[1] == "death_watch" and "death_watch" or "", faction = "", level = 1,
		chanceHit = 0, damageMin = 0, damageMax = 0, baseXp = 0,
		baseHAM = 10000, baseHAMmax = 10000, armor = 0,
		resists = {0,0,0,0,0,0,0,0,0},
		meatType = "", meatAmount = 0, hideType = "", hideAmount = 0,
		boneType = "", boneAmount = 0, milk = 0, tamingChance = 0,
		ferocity = 0, pvpBitmask = NONE, creatureBitmask = NONE,
		optionsBitmask = INVULNERABLE + CONVERSABLE, diet = HERBIVORE,
		templates = {group[3]}, lootGroups = {}, weapons = {}, attacks = {},
		conversationTemplate = "vlu_" .. group[1] .. "_membership",
	}
	CreatureTemplates:addCreatureTemplate(mobile, "vlu_" .. group[1] .. "_recruiter")
end
