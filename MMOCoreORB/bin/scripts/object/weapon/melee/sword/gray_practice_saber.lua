-- Fixed training hilt. No crystal container, crafting group or regular saber certification.
local practice = object_weapon_melee_sword_sword_lightsaber_sleeksilver:new {
	clientTemplateFileName = "object/weapon/melee/sword/shared_gray_practice_saber.iff",
	objectName = "@gray_path:practice",
	detailedDescription = "@gray_path:practice_d",
	certificationsRequired = { "cert_gray_practice" },
	xpType = "combat_meleespecialize_onehandlightsaber",
	armorPiercing = NONE,
	minDamage = 28,
	maxDamage = 68,
	attackSpeed = 4.8,
	forceCost = 4,
	woundsRatio = 0,
	childObjects = {},
}

ObjectTemplates:addTemplate(practice, "object/weapon/melee/sword/gray_practice_saber.iff")
