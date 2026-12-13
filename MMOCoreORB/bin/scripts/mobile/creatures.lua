Creature = {
	objectName = "",
	socialGroup = "",
	faction = "",
	level = 0,
	chanceHit = 0.000000,
	damageMin = 0 * 8,
	damageMax = 0 * 8,
	range = 0,
	baseXp = 0,
	baseHAM = 0,
	armor = 0,
	resists = {0,0,0,0,0,0,0,0,0},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0.000000,
	ferocity = 0,
	pvpBitmask = NONE,
	creatureBitmask = NONE,
	diet = 0,
	scale = 1.0,

	templates = {},
	lootGroups = {},
	weapons = {},
	attacks = {},
	conversationTemplate = "",
	personalityStf = "",
	optionsBitmask = AIENABLED
}

function Creature:new (o)
	o = o or { }
	setmetatable(o, self)
    self.__index = self
    return o
end

CreatureTemplates = { }

function CreatureTemplates:addCreatureTemplate(obj, file)
	if (obj == nil) then
		print("null template specified for " .. file)
	else
		addTemplate(file, VluLootDiversity.decorate(obj, file))
	end
end

function getCreatureTemplate(crc)
	return CreatureTemplates[crc]
end

function deepcopy(t)
  local u = { }
  for k, v in pairs(t) do u[k] = v end
  return setmetatable(u, getmetatable(t))
end

function merge(a, ...)
	local r = deepcopy(a)

	for j,k in ipairs({...}) do
		for i, v in pairs(k) do
			table.insert(r,v)
		end
	end

	return r
end

includeFile("../custom_scripts/mobile/vlu_loot_diversity.lua")
includeFile("../custom_scripts/mobile/vlu_hunt_rewards.lua")
includeFile("../custom_scripts/mobile/vlu_jedi_artifact_loot.lua")
includeFile("creatureskills.lua")
includeFile("conversation.lua")
includeFile("serverobjects.lua")
