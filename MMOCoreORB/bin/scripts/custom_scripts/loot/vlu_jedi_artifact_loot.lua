-- One artifact per successful dedicated Master-tier Jedi roll.
-- Integer weights differ by only one part in ten million.
vlu_jedi_master_artifacts = {
    description = "", minimumLevel = 0, maximumLevel = 0,
    lootItems = {
        {itemTemplate = "ancient_jedaii_holocron_cube", weight = 3333334},
        {itemTemplate = "ancient_jedaii_holocron_dode", weight = 3333333},
        {itemTemplate = "ancient_jedaii_holocron_triangle", weight = 3333333},
    },
}
addLootGroupTemplate("vlu_jedi_master_artifacts", vlu_jedi_master_artifacts)
