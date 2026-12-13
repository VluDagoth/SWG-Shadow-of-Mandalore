object_tangible_food_crafted_nastys_dev_mandalorian_wine = object_tangible_food_crafted_shared_drink_mandalorian_wine:new {
	templateType = CONSUMABLE,

	-- Maximum Mandalorian Wine experimentation values.
	duration = 720,
	filling = 47,
	nutrition = 600,
	effectType = 1,

	fillingMin = 47,
	fillingMax = 47,
	flavorMin = 720,
	flavorMax = 720,
	nutritionMin = 600,
	nutritionMax = 600,
	quantityMin = 6,
	quantityMax = 6,

	modifiers = { "constitution", 600, "stamina", 600, "willpower", 600 },
	buffName = "food.drink_mandalorian_wine",
	buffCRC = 0,
	speciesRestriction = "",
}

ObjectTemplates:addTemplate(object_tangible_food_crafted_nastys_dev_mandalorian_wine, "object/tangible/food/crafted/nastys_dev_mandalorian_wine.iff")
