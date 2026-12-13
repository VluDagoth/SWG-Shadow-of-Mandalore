-- Planet-specific opponents: never strengthen shared creatures on other worlds.
local definitions = {
	{"vlu_hutta_chemilizard", "a Nal Hutta chemilizard", "object/mobile/bolotaur.iff", 300, 300000, 450000, 3500, 5500},
	{"vlu_hutta_dragonsnake", "a Nal Hutta dragonsnake", "object/mobile/vog_eel.iff", 325, 400000, 550000, 4500, 6500},
	{"vlu_hutta_xuuva", "a Nal Hutta xuuva", "object/mobile/mynock.iff", 300, 300000, 400000, 3500, 5000},
	{"vlu_hutta_cartel_enforcer", "a hardened Hutt cartel enforcer", "object/mobile/dressed_tatooine_jabba_enforcer.iff", 350, 450000, 650000, 5000, 7500},
}

local harvest = {
	vlu_hutta_chemilizard = {meatType="meat_reptilian", meatAmount=65, hideType="hide_scaley", hideAmount=50, boneType="bone_mammal", boneAmount=35},
	vlu_hutta_dragonsnake = {boneType="bone_mammal", boneAmount=150},
	vlu_hutta_xuuva = {meatType="meat_herbivore", meatAmount=50, hideType="hide_leathery", hideAmount=70, boneType="bone_mammal", boneAmount=70},
}

for _, entry in ipairs(definitions) do
	local npc = entry[1] == "vlu_hutta_cartel_enforcer"
	local mobile = Creature:new {
		customName = entry[2],
		socialGroup = npc and "jabba" or entry[1],
		faction = "",
		level = entry[4],
		chanceHit = 2.25,
		baseHAM = entry[5], baseHAMmax = entry[6],
		damageMin = entry[7], damageMax = entry[8],
		baseXp = 18000,
		armor = 3,
		resists = {75,75,75,75,75,75,75,75,75},
		meatType = "", meatAmount = 0,
		hideType = "", hideAmount = 0,
		boneType = "", boneAmount = 0,
		milk = 0, tamingChance = 0, ferocity = 10,
		pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
		creatureBitmask = PACK,
		optionsBitmask = AIENABLED,
		diet = CARNIVORE,
		templates = {entry[3]},
		lootGroups = {},
		weapons = npc and {"dark_trooper_weapons"} or {},
		conversationTemplate = "",
		attacks = {{"stunattack", ""}, {"knockdownattack", ""}},
	}
	for field, value in pairs(harvest[entry[1]] or {}) do
		mobile[field] = value
	end
	CreatureTemplates:addCreatureTemplate(mobile, entry[1])
end
