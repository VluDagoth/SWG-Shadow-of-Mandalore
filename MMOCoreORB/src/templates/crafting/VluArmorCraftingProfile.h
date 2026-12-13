/* Copyright <SWGEmu> See file COPYING for copying conditions. */
#ifndef VLU_ARMOR_CRAFTING_PROFILE_H_
#define VLU_ARMOR_CRAFTING_PROFILE_H_

#include "templates/SharedTangibleObjectTemplate.h"
#include "templates/crafting/ValuesMap.h"

// This profile belongs to draft schematics, never to tangible template defaults.
// Loot and existing items therefore keep their original statistics.
namespace VluArmorCraftingProfile {
inline bool applies(SharedTangibleObjectTemplate* target) {
	return target != nullptr && target->isArmorObjectTemplate() &&
		!target->getClientTemplateFileName().contains("/armor/mandalorian/shared_armor_mandalorian_") &&
		!target->getTemplateFileName().contains("/armor/mandalorian/armor_mandalorian_");
}

inline const Vector<Reference<ResourceWeight*>>* weights() {
	static const Vector<Reference<ResourceWeight*>> profile = [] {
		Vector<Reference<ResourceWeight*>> result;
		auto add = [&result](const char* group, const char* property, float low, float high,
				int precision, const char* first, const char* second = nullptr) {
			Reference<ResourceWeight*> row = new ResourceWeight();
			row->addProperties(group, property, low, high, precision, ValuesMap::OVERRIDECOMBINE);
			row->addWeight(first, 1);
			if (second != nullptr)
				row->addWeight(second, 1);
			result.add(row);
		};
		// Composite's proven quality (OQ/SR) and condition (OQ/UT) weights.
		// Component bonuses cannot pre-cap the finished item or add special resists.
		add("null", "sockets", 10, 10, 0, "XX");
		add("null", "hit_points", 1000, 1000, 0, "XX");
		add("exp_quality", "armor_effectiveness", 1, 80, 10, "OQ", "SR");
		add("exp_resistance", "armor_integrity", 30000, 50000, 0, "OQ", "UT");
		add("null", "armor_health_encumbrance", 0, 0, 0, "XX");
		add("null", "armor_action_encumbrance", 0, 0, 0, "XX");
		add("null", "armor_mind_encumbrance", 0, 0, 0, "XX");
		add("null", "armor_rating", 3, 3, 0, "XX");
		add("null", "armor_special_type", 0, 0, 0, "XX");
		add("null", "armor_special_effectiveness", 0, 0, 0, "XX");
		add("null", "armor_special_integrity", 0, 0, 0, "XX");
		for (const auto* property : {"kineticeffectiveness", "energyeffectiveness",
				"electricaleffectiveness", "stuneffectiveness", "blasteffectiveness",
				"heateffectiveness", "coldeffectiveness", "acideffectiveness", "restraineffectiveness"})
			add("null", property, 0, 0, 0, "XX");
		return result;
	}();
	return &profile;
}
}
#endif
