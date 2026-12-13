VluRecruiterPrestige=ScreenPlay:new{screenplayName="VluRecruiterPrestige"}
registerScreenPlay("VluRecruiterPrestige",false)
function VluRecruiterPrestige:redeem(p,id)
    if p==nil or not SceneObject(p):isPlayerCreature() then return end
    local item=getSceneObject(id);local ghost=CreatureObject(p):getPlayerObject()
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not item or not ghost or not inv or not PlayerObject(ghost):isOnline() or CreatureObject(p):isInCombat()
        or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated()
        or SceneObject(item):getParentID()~=SceneObject(inv):getObjectID() then return end
    local faction=SceneObject(item):getTemplateObjectPath():match('^object/tangible/loot/misc/vlu_field_(%a+)_citation%.iff$')
    if faction~='imperial' and faction~='rebel' then return end
    local progress=PlayerObject(ghost):getVluGcwProgress()
    local points=type(progress)=='table' and progress.campaignPoints or 0
    if VluGcwCampaign then points=math.max(points,VluGcwCampaign:progress(p)) end
    if points<15000 or not VluGcwCampaign or VluGcwCampaign:finales(p)<1 or
        (faction=='imperial' and not TangibleObject(p):isImperial()) or
        (faction=='rebel' and not TangibleObject(p):isRebel()) then
        CreatureObject(p):sendSystemMessage("This citation requires matching faction membership, 15,000 earned campaign points and a victorious finale. It remains unspent.");return
    end
    local skill='vlu_distinguished_'..faction
    if CreatureObject(p):hasSkill(skill) then
        CreatureObject(p):sendSystemMessage("This title is already permanently unlocked. The citation remains unspent.");return
    end
    awardSkill(p,skill)
    if not CreatureObject(p):hasSkill(skill) then
        CreatureObject(p):sendSystemMessage("Title unlock was not confirmed. The citation remains unspent.");return
    end
    SceneObject(item):destroyObjectFromWorld();SceneObject(item):destroyObjectFromDatabase()
    CreatureObject(p):sendSystemMessage("Distinguished service title unlocked permanently. Select or remove it through your character sheet.")
end
VluRecruiterCitationMenu={}
VluRecruiterPaintMenu={}
function VluRecruiterPaintMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Customize Campaign Equipment")
end
function VluRecruiterPaintMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and n==20 then createEvent(1,"VluGcwRequisitions","paintStart",p,string.format('%d',SceneObject(obj):getObjectID())) end
    return 0
end
function VluRecruiterCitationMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Unlock Distinguished Service Title")
end
function VluRecruiterCitationMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and n==20 then createEvent(1,"VluRecruiterPrestige","redeem",p,string.format('%d',SceneObject(obj):getObjectID())) end
    return 0
end
