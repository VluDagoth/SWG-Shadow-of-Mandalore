object_mobile_skeleton_shared_undead_humanoid = SharedCreatureObjectTemplate:new {
  clientTemplateFileName = "object/mobile/skeleton/shared_undead_humanoid.iff"
}

ObjectTemplates:addClientTemplate(object_mobile_skeleton_shared_undead_humanoid, "object/mobile/skeleton/shared_undead_humanoid.iff")

includeFile("mobile/skeleton/undead_humanoid.lua")

object_tangible_wearables_robe_shared_exar_cultist_hood_down = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/wearables/robe/shared_exar_cultist_hood_down.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_wearables_robe_shared_exar_cultist_hood_down, "object/tangible/wearables/robe/shared_exar_cultist_hood_down.iff")

includeFile("tangible/wearables/robe/exar_cultist_hood_down.lua")

includeFile("tangible/wearables/armor/mandalorian_sabine/objects.lua")

includeFile("tangible/wearables/armor/mandalorian_sabine/serverobjects.lua")
