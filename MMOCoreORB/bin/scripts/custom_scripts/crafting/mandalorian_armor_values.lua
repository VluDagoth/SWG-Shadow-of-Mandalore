-- Crafting recalculates armor stats from experimental properties. Supply the
-- standard suit's own values, including the utility belt's separate defaults.
return function(armor)
    local properties = {
        {"sockets", 0}, {"hit_points", armor.maxCondition},
        {"armor_effectiveness", armor.kinetic or 0},
        {"armor_integrity", armor.maxCondition},
        {"armor_health_encumbrance", armor.healthEncumbrance or 0},
        {"armor_action_encumbrance", armor.actionEncumbrance or 0},
        {"armor_mind_encumbrance", armor.mindEncumbrance or 0},
        {"armor_rating", armor.rating or 0}, {"armor_special_type", armor.specialResists or 0},
        {"armor_special_effectiveness", armor.kinetic or 0}, {"armor_special_integrity", 0}
    }
    armor.numberExperimentalProperties = {}
    armor.experimentalProperties = {}
    armor.experimentalWeights = {}
    armor.experimentalGroupTitles = {}
    armor.experimentalSubGroupTitles = {}
    armor.experimentalMin = {}
    armor.experimentalMax = {}
    armor.experimentalPrecision = {}
    armor.experimentalCombineType = {}
    for i, property in ipairs(properties) do
        armor.numberExperimentalProperties[i] = 1
        armor.experimentalProperties[i] = "XX"
        armor.experimentalWeights[i] = 1
        armor.experimentalGroupTitles[i] = "null"
        armor.experimentalSubGroupTitles[i] = property[1]
        armor.experimentalMin[i] = property[2]
        armor.experimentalMax[i] = property[2]
        armor.experimentalPrecision[i] = 0
        armor.experimentalCombineType[i] = 4
    end
end
