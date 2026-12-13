-- The creature recipe uses this stable deed identity. Load its shared definition
-- before the existing pet deed, without enabling unrelated card-game content.
object_tangible_tcg_series4_shared_mount_deed_peko_peko = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/tcg/series4/shared_mount_deed_peko_peko.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_tcg_series4_shared_mount_deed_peko_peko,
	"object/tangible/tcg/series4/shared_mount_deed_peko_peko.iff")
includeFile("custom_content/tangible/tcg/series4/mount_deed_peko_peko.lua")
