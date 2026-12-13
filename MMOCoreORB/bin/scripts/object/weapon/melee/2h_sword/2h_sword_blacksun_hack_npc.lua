-- Black Sun NPC-only variant. It reuses the standard Executioner's Hack
-- appearance while keeping its stronger combat profile out of player items.
object_weapon_melee_2h_sword_2h_sword_blacksun_hack_npc = object_weapon_melee_2h_sword_2h_sword_blacksun_hack:new {
	certificationsRequired = {},
	armorPiercing = HEAVY,
	minDamage = 350,
	maxDamage = 650,
	attackSpeed = 2.0,
	woundsRatio = 30,
}

ObjectTemplates:addTemplate(object_weapon_melee_2h_sword_2h_sword_blacksun_hack_npc, "object/weapon/melee/2h_sword/2h_sword_blacksun_hack_npc.iff")
