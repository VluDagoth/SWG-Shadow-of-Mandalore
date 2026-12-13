-- The archived frozen Tauntaun is a static prop, despite its legacy building path.
-- Register only this required snapshot object, not the unused heroic catalogue.
vlu_hoth_frozen_tauntaun_shared = SharedStaticObjectTemplate:new {
	clientTemplateFileName = "object/building/heroic/shared_frozen_tauntaun.iff",
}
ObjectTemplates:addClientTemplate(vlu_hoth_frozen_tauntaun_shared, "object/building/heroic/shared_frozen_tauntaun.iff")
ObjectTemplates:addTemplate(vlu_hoth_frozen_tauntaun_shared:new {}, "object/building/heroic/frozen_tauntaun.iff")
