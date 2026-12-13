-- The archived beast-master objects.lua is not part of the active shared
-- loader. Define this required parent here instead of enabling unrelated pets.
object_intangible_pet_beast_master_shared_bm_blackwing_rancor = SharedIntangibleObjectTemplate:new {
	clientTemplateFileName = "object/intangible/pet/beast_master/shared_bm_blackwing_rancor.iff",
	gameObjectType = 2055, -- PetControlDevice (0x807), not a generic intangible.
}
ObjectTemplates:addClientTemplate(object_intangible_pet_beast_master_shared_bm_blackwing_rancor,
	"object/intangible/pet/beast_master/shared_bm_blackwing_rancor.iff")

object_intangible_pet_beast_master_bm_blackwing_rancor = object_intangible_pet_beast_master_shared_bm_blackwing_rancor:new {

}

ObjectTemplates:addTemplate(object_intangible_pet_beast_master_bm_blackwing_rancor, "object/intangible/pet/beast_master/bm_blackwing_rancor.iff")
