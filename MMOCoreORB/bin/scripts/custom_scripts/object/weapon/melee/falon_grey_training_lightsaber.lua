-- Falon Grey's restored first lightsaber. It keeps the normal one-handed
-- training-saber appearance, certification, speed, costs, crystal chamber,
-- and combat classification while giving this progression reward its own
-- server-side damage profile. No client asset is required.

object_weapon_melee_sword_crafted_saber_falon_grey_training = object_weapon_melee_sword_crafted_saber_sword_lightsaber_training:new {
	armorPiercing = HEAVY,
	minDamage = 1000,
	maxDamage = 1200,
	forceCost = 0,

	-- The weapon is awarded by progression rather than crafted, but keep its
	-- inherited crafting metadata internally consistent with the fixed range.
	experimentalMin = {0, 0, 1000, 1200, 4.8, 2, 18, 20, 35, 40},
	experimentalMax = {0, 0, 1000, 1200, 4.5, 10, 15, 15, 25, 25},
}

ObjectTemplates:addTemplate(object_weapon_melee_sword_crafted_saber_falon_grey_training,
	"object/weapon/melee/sword/crafted_saber/falon_grey_training_lightsaber.iff")
