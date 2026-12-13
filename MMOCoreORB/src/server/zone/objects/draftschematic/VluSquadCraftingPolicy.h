#ifndef VLUSQUADCRAFTINGPOLICY_H_
#define VLUSQUADCRAFTINGPOLICY_H_

namespace VluSquadCraftingPolicy {
inline const char* requiredSkill(uint32 product) {
	// Reuse the existing start/finish/factory gates for single-dose companion
	// supplies. This does not change any existing field-equipment requirement.
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_training.iff") ||
		product == STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_recovery.iff") ||
		product == STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_conditioning.iff"))
		return "outdoors_bio_engineer_master";
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_rally.iff"))
		return "outdoors_squadleader_novice";
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_field.iff"))
		return "outdoors_squadleader_support_02";
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_fortified.iff"))
		return "outdoors_squadleader_defense_04";
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_base_command.iff"))
		return "outdoors_squadleader_master";
	if (product == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_supplies.iff"))
		return "outdoors_squadleader_novice";
	return nullptr;
}

template <typename Creature>
bool mayCraft(Creature* player, uint32 product) {
	const char* skill = requiredSkill(product);
	return skill == nullptr || (player != nullptr && player->isPlayerCreature() && player->hasSkill(skill));
}

inline bool mayManufacture(uint32 product) {
	// These items require personal crafting rather than factory blueprints.
	return requiredSkill(product) == nullptr;
}
}

#endif
