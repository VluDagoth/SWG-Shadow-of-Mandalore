VluFactionEquipment=ScreenPlay:new{screenplayName="VluFactionEquipment"}
registerScreenPlay("VluFactionEquipment",false)
function VluFactionEquipment:escape(p,id)
    local item=getSceneObject(id)
    if p and item and SceneObject(p):isPlayerCreature() then
        if not CreatureObject(p):useVluFactionEscape(item) then
            CreatureObject(p):sendSystemMessage("Escape device not activated: matching membership (Black Sun for its device, Imperial or Rebel for field equipment), an unused device in your inventory and a ready three-minute recharge are required. Cannot use while mounted, dead, incapacitated, invisible, AFK, trading, crafting or slicing.")
        end
    end
end
VluFactionEscapeMenu={}
function VluFactionEscapeMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Activate Emergency Escape (+50% speed, 10 seconds)")
end
function VluFactionEscapeMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and n==20 then
        createEvent(1,"VluFactionEquipment","escape",p,string.format("%d",SceneObject(obj):getObjectID()))
    end
    return 0
end
