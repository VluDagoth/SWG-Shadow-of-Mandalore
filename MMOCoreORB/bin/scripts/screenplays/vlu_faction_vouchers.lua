-- The native operation owns validation, standing limits and atomic persistence.
-- Never accept a client-supplied faction, quantity or replacement balance.
VluFactionVoucherMenu = {}

function VluFactionVoucherMenu:eligible(item, player)
    if item == nil or player == nil or not SceneObject(player):isPlayerCreature() then return false end
    local inventory = SceneObject(player):getSlottedObject("inventory")
    return inventory ~= nil and SceneObject(item):getParentID() == SceneObject(inventory):getObjectID()
end

function VluFactionVoucherMenu:fillObjectMenuResponse(item, menu, player)
    if menu ~= nil and self:eligible(item, player) then
        LuaObjectMenuResponse(menu):addRadialMenuItem(20, 3, "Redeem 1,000 Faction Standing")
    end
end

function VluFactionVoucherMenu:handleObjectMenuSelect(item, player, selected)
    if selected ~= 20 or not self:eligible(item, player) then return 0 end
    local ghost = CreatureObject(player):getPlayerObject()
    if ghost == nil then return 0 end
    local result = PlayerObject(ghost):redeemVluFactionVoucher(item)
    if result == 3 then
        CreatureObject(player):sendSystemMessage("Redemption could not be saved. Your voucher has not been consumed; please try again shortly.")
    elseif result == 4 then
        CreatureObject(player):sendSystemMessage("This voucher is spent or has an unsupported number of uses. It cannot be redeemed again.")
    elseif result ~= 1 then
        CreatureObject(player):sendSystemMessage("Keep the voucher directly in your inventory and finish combat or trading before redeeming it.")
    end
    return 0
end
