-- Atomic native delivery: no Lua createLoot/destroy sequence and no client prices.
VluLootCrateMenu = {}

function VluLootCrateMenu:eligible(item, player)
    if item == nil or player == nil or not SceneObject(player):isPlayerCreature() then return false end
    local inventory = SceneObject(player):getSlottedObject("inventory")
    return inventory ~= nil and SceneObject(item):getParentID() == SceneObject(inventory):getObjectID()
end

function VluLootCrateMenu:fillObjectMenuResponse(item, menu, player)
    if menu ~= nil and self:eligible(item, player) then
        LuaObjectMenuResponse(menu):addRadialMenuItem(20, 3, "Open Supply Crate")
    end
end

function VluLootCrateMenu:handleObjectMenuSelect(item, player, selected)
    if selected ~= 20 or not self:eligible(item, player) then return 0 end
    local ghost = CreatureObject(player):getPlayerObject()
    if ghost == nil then return 0 end
    local result = PlayerObject(ghost):openVluLootCrate(item)
    local messages = {
        [0] = "Keep the crate directly in your inventory and finish combat or trading before opening it.",
        [2] = "Make room for all crate rewards first. Your crate has not been consumed.",
        [3] = "The rewards could not be saved. Your crate has not been consumed; please try again shortly.",
        [4] = "This crate is spent or has an unsupported number of uses. It cannot be opened again.",
        [5] = "A crate reward is unavailable. Your crate has not been consumed. Please report this crate to support.",
        [6] = "Take this artifact outdoors before revealing its treasure.",
    }
    if result ~= 1 then
        CreatureObject(player):sendSystemMessage(messages[result] or messages[0])
    end
    return 0
end
