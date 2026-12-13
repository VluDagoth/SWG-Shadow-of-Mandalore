-- Narrow registrations for the catacomb building and its entry/exit terminals.
object_building_heroic_shared_exar_kun_tomb = SharedBuildingObjectTemplate:new {
    clientTemplateFileName = "object/building/heroic/shared_exar_kun_tomb.iff"
}
ObjectTemplates:addClientTemplate(object_building_heroic_shared_exar_kun_tomb, "object/building/heroic/shared_exar_kun_tomb.iff")
object_building_heroic_exar_kun_tomb = object_building_heroic_shared_exar_kun_tomb:new {
    customName = "Exar Kun's Catacombs"
}
ObjectTemplates:addTemplate(object_building_heroic_exar_kun_tomb, "object/building/heroic/exar_kun_tomb.iff")

object_tangible_terminal_vlu_exar_entry = object_tangible_terminal_terminal_mission:new {
    customName = "Exar Kun's Catacombs — Group Entrance",
    objectMenuComponent = "VluExarEntrance"
}
ObjectTemplates:addTemplate(object_tangible_terminal_vlu_exar_entry, "object/tangible/terminal/vlu_exar_entry.iff")
object_tangible_terminal_vlu_exar_exit = object_tangible_terminal_terminal_mission:new {
    customName = "Catacomb Exit",
    objectMenuComponent = "VluExarExit"
}
ObjectTemplates:addTemplate(object_tangible_terminal_vlu_exar_exit, "object/tangible/terminal/vlu_exar_exit.iff")

object_tangible_loot_loot_schematic_shared_naktra_knife_schematic = SharedTangibleObjectTemplate:new {
    clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_naktra_knife_schematic.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_shared_naktra_knife_schematic, "object/tangible/loot/loot_schematic/shared_naktra_knife_schematic.iff")
object_tangible_loot_loot_schematic_naktra_knife_schematic = object_tangible_loot_loot_schematic_shared_naktra_knife_schematic:new {
    templateType = LOOTSCHEMATIC,
    objectMenuComponent = "LootSchematicMenuComponent",
    attributeListComponent = "LootSchematicAttributeListComponent",
    requiredSkill = "crafting_weaponsmith_master",
    targetDraftSchematic = "object/draft_schematic/weapon/knife_naktra_crystal.iff",
    targetUseCount = 1
}
ObjectTemplates:addTemplate(object_tangible_loot_loot_schematic_naktra_knife_schematic, "object/tangible/loot/loot_schematic/naktra_knife_schematic.iff")

vlu_exar_broken_lightsaber_hilt_016_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_016.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_016_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_016.iff")
vlu_exar_broken_lightsaber_hilt_016 = vlu_exar_broken_lightsaber_hilt_016_shared:new { customName = "Broken Lightsaber Hilt 016" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_016, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_016.iff")

vlu_exar_broken_lightsaber_hilt_017_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_017.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_017_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_017.iff")
vlu_exar_broken_lightsaber_hilt_017 = vlu_exar_broken_lightsaber_hilt_017_shared:new { customName = "Broken Lightsaber Hilt 017" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_017, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_017.iff")

vlu_exar_broken_lightsaber_hilt_018_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_018.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_018_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_018.iff")
vlu_exar_broken_lightsaber_hilt_018 = vlu_exar_broken_lightsaber_hilt_018_shared:new { customName = "Broken Lightsaber Hilt 018" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_018, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_018.iff")

vlu_exar_broken_lightsaber_hilt_019_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_019.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_019_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_019.iff")
vlu_exar_broken_lightsaber_hilt_019 = vlu_exar_broken_lightsaber_hilt_019_shared:new { customName = "Broken Lightsaber Hilt 019" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_019, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_019.iff")

vlu_exar_broken_lightsaber_hilt_020_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_020.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_020_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_020.iff")
vlu_exar_broken_lightsaber_hilt_020 = vlu_exar_broken_lightsaber_hilt_020_shared:new { customName = "Broken Lightsaber Hilt 020" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_020, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_020.iff")

vlu_exar_broken_lightsaber_hilt_021_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_021.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_021_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_021.iff")
vlu_exar_broken_lightsaber_hilt_021 = vlu_exar_broken_lightsaber_hilt_021_shared:new { customName = "Broken Lightsaber Hilt 021" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_021, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_021.iff")

vlu_exar_broken_lightsaber_hilt_022_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_022.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_022_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_022.iff")
vlu_exar_broken_lightsaber_hilt_022 = vlu_exar_broken_lightsaber_hilt_022_shared:new { customName = "Broken Lightsaber Hilt 022" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_022, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_022.iff")

vlu_exar_broken_lightsaber_hilt_023_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_023.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_broken_lightsaber_hilt_023_shared, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_023.iff")
vlu_exar_broken_lightsaber_hilt_023 = vlu_exar_broken_lightsaber_hilt_023_shared:new { customName = "Broken Lightsaber Hilt 023" }
ObjectTemplates:addTemplate(vlu_exar_broken_lightsaber_hilt_023, "object/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_023.iff")

vlu_exar_pr_atf_sith_altar_shared = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/storyteller/prop/shared_pr_atf_sith_altar.iff" }
ObjectTemplates:addClientTemplate(vlu_exar_pr_atf_sith_altar_shared, "object/tangible/storyteller/prop/shared_pr_atf_sith_altar.iff")
vlu_exar_pr_atf_sith_altar = vlu_exar_pr_atf_sith_altar_shared:new { customName = "Sith Altar" }
ObjectTemplates:addTemplate(vlu_exar_pr_atf_sith_altar, "object/tangible/storyteller/prop/pr_atf_sith_altar.iff")
