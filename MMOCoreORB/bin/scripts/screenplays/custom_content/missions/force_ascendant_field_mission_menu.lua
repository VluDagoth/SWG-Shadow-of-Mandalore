-- Lua supplies only the radial label. Native mission ownership, live defender
-- count, attempt-specific item identity, range and phase are rechecked on use.
ForceAscendantFieldMissionMenuComponent = {}
-- Cargo is scenery owned by the mission, not a player loot container.
ForceAscendantFieldCargoMenuComponent = {}
function ForceAscendantFieldCargoMenuComponent:fillObjectMenuResponse() end
function ForceAscendantFieldCargoMenuComponent:handleObjectMenuSelect() return 0 end
function ForceAscendantFieldMissionMenuComponent:fillObjectMenuResponse(pObject,pMenu,pPlayer)
    if pObject == nil or pMenu == nil or pPlayer == nil then return end
    local label = "Contact Recovery Team (Access Keycard Required)"
    local name = SceneObject(pObject):getCustomObjectName()
    if name == "Secured Research Archive" then label = "Recover Research and Request Extraction"
    elseif name == "Research Recovery Contact" then label = "Deliver Stolen Research" end
    LuaObjectMenuResponse(pMenu):addRadialMenuItem(20,3,label)
end
function ForceAscendantFieldMissionMenuComponent:handleObjectMenuSelect(pObject,pPlayer,selectedID)
    if pObject ~= nil and pPlayer ~= nil and selectedID == 20 then
        SceneObject(pObject):useForceAscendantFieldMission(pPlayer)
    end
    return 0
end
