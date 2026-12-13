-- Weapon-only one-use rewards. Armour is granted by the native Master Armorsmith group.
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Champion's Sword",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/1h_sword_champions.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_1h_sword_champions.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Elite Gaderiffi Baton",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/1h_sword_elite_gaderiffi.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_1h_sword_elite_gaderiffi.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Blade of Nyenthi'oris",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/1h_sword_nyenthioris.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_1h_sword_nyenthioris.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: RSF Sword",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/1h_sword_rsf.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_1h_sword_rsf.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Xris Acid Sword",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/1h_sword_xris.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_1h_sword_xris.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Two-Handed Kashyyyk Sword",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/2h_sword_kashyyyk.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_2h_sword_kashyyyk.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: C-M Frag Storm Heavy Shotgun",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/heavy_frag_storm.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_heavy_frag_storm.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Pulse Cannon",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/heavy_pulse_cannon.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_heavy_pulse_cannon.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Nak'tra Crystal Knife",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/knife_naktra_crystal.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_knife_naktra_crystal.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Cryo Lance",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/lance_cryo.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_lance_cryo.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Electric Polearm",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/lance_electric.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_lance_electric.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Kashyyyk Bladestick",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/lance_kashyyyk_bladestick.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_lance_kashyyyk_bladestick.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: C-M 'Dead Bolt' Pistol",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/pistol_cm_deadbolt.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_pistol_cm_deadbolt.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: The Legendary Crimson Nova Pistol",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/pistol_crimson_nova.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_pistol_crimson_nova.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: C-M 'Reaper' Sniper Rifle",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/rifle_cm_reaper.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_rifle_cm_reaper.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: The Legendary Vortex Rifle",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/rifle_vortex.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_rifle_vortex.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Metal Combat Fan",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/unarmed_fan.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_unarmed_fan.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Massassi Knuckler",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/unarmed_massassi.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_unarmed_massassi.iff")
end
do
	local schematic = SharedTangibleObjectTemplate:new {
		templateType = LOOTSCHEMATIC,
		clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_stormtrooper_chest_plate_crafted_schematic.iff",
		customObjectName = "Schematic: Tenebrous Edge",
		objectMenuComponent = "LootSchematicMenuComponent",
		attributeListComponent = "LootSchematicAttributeListComponent",
		requiredSkill = "crafting_weaponsmith_master",
		targetDraftSchematic = "object/draft_schematic/weapon/unarmed_tenebrous.iff",
		targetUseCount = 1,
	}
	ObjectTemplates:addTemplate(schematic, "object/tangible/loot/loot_schematic/vlu_tarkin/vlu_tarkin_recipe_weapon_unarmed_tenebrous.iff")
end
