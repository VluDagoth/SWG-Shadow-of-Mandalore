-- The corresponding command-table rows carry the state and locomotion masks.
-- Native code independently enforces profession, leadership, range and cooldowns.
for _, ability in ipairs({"focusFire", "holdPosition", "breakContact", "emergencyResupply"}) do
    AddCommand {
        name = string.lower(ability),
        characterAbility = ability,
        addToCombatQueue = false,
    }
end
