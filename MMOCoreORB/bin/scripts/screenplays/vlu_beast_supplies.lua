VluBeastSupplyMenu={}
function VluBeastSupplyMenu:eligible(item,p)
    if not item or not p or not SceneObject(p):isPlayerCreature() then return false end
    local inv=SceneObject(p):getSlottedObject("inventory")
    return inv and SceneObject(item):getParentID()==SceneObject(inv):getObjectID()
end
function VluBeastSupplyMenu:fillObjectMenuResponse(item,menu,p)
    if menu and self:eligible(item,p) then
        LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Treat Selected Companion")
    end
end
function VluBeastSupplyMenu:handleObjectMenuSelect(item,p,selection)
    if selection==20 and self:eligible(item,p) then
        -- Native binding revalidates ownership, type, cooldown and the selected
        -- pet under locks before reserving/consuming a single dose.
        CreatureObject(p):useVluBeastSupply(item)
    end
    return 0
end
