-- Cosmetic edits require current ownership and earned standing at every stage.
-- Reuses the quartermaster's player-bound, expiring, single-use SUI tokens.
local walkers={tcg_at_pt_walker=true,walker_at_rt_camo=true,walker_at_rt_reg=true,walker_at_xt=true,
 walker_at_xt_player=true,vehicle_atpt=true,vehicle_atrt=true,vehicle_atxt=true,walker_at_st=true,
 hoth_at_st=true,temp_walker1=true,vehicle_atst=true,vehicle_atat=true}
function VluGcwRequisitions:paintReady(p,kit)
    if not p or not kit or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject();local inv=SceneObject(p):getSlottedObject('inventory')
    if not ghost or not inv or not PlayerObject(ghost):isOnline() or CreatureObject(p):isInCombat()
        or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated() or CreatureObject(p):isRidingMount()
        or (not TangibleObject(p):isImperial() and not TangibleObject(p):isRebel())
        or SceneObject(kit):getParentID()~=SceneObject(inv):getObjectID()
        or SceneObject(kit):getTemplateObjectPath()~='object/tangible/loot/misc/vlu_field_finish_kit.iff' then return false end
    local progress=PlayerObject(ghost):getVluGcwProgress()
    local points=type(progress)=='table' and progress.campaignPoints or 0
    if VluGcwCampaign then points=math.max(points,VluGcwCampaign:progress(p)) end
    return points>=5000
end
function VluGcwRequisitions:paintTarget(p,obj)
    if not obj then return false end
    local inv=SceneObject(p):getSlottedObject('inventory')
    local kind=SceneObject(obj):getGameObjectType()
    if kind>=256 and kind<264 then return inv and SceneObject(obj):getParentID()==SceneObject(inv):getObjectID() end
    local model=SceneObject(obj):getTemplateObjectPath():match('^object/mobile/vehicle/([a-z0-9_]+)%.iff$')
    if not walkers[model] then return false end
    local owner=CreatureObject(obj):getOwner()
    return owner and SceneObject(owner):getObjectID()==SceneObject(p):getObjectID()
        and SceneObject(obj):getZoneName()==SceneObject(p):getZoneName()
        and SceneObject(obj):getParentID()==SceneObject(p):getParentID()
        and SceneObject(obj):isInRangeWithObject(p,8) and not CreatureObject(obj):isInCombat()
end
function VluGcwRequisitions:paintStart(p,kitID)
    local kit=getSceneObject(kitID)
    if not self:paintReady(p,kit) then self:message(p,'Bring your finishing kit and earn 5,000 campaign points before using this service.');return end
    local box=self:menu(p,'paintSelected','Campaign Equipment Finish','Select unequipped armor or your targeted walker. Only supported appearance palettes are listed. No statistics or condition are changed.')
    local count=0
    local function add(obj)
        if self:paintTarget(p,obj) and (TangibleObject(obj):getPaletteColorCount('/private/index_color_1')>0 or TangibleObject(obj):getPaletteColorCount('/private/index_color_2')>0) then
            box.add(SceneObject(obj):getDisplayedName(),kitID..':'..self:owner(obj));count=count+1
        end
    end
    local inv=SceneObject(p):getSlottedObject('inventory')
    for i=0,math.min(1000,SceneObject(inv):getContainerObjectsSize())-1 do add(SceneObject(inv):getContainerObject(i)) end
    add(getSceneObject(CreatureObject(p):getTargetID()))
    if count==0 then self:message(p,'No owned equipment with a supported color palette was found. Fixed-color appearances cannot be repainted.');return end
    box.sendTo(p)
end
function VluGcwRequisitions:paintSelected(p,box,event,row)
    local data=self:stored(p,box,event,row)
    if data then createEvent(1,self.screenplayName,'paintChoices',p,data) end
end
function VluGcwRequisitions:paintChoices(p,data)
    local kitID,targetID=(data or ''):match('^(%d+):(%d+)$')
    if not kitID then return end
    local kit,target=getSceneObject(kitID),getSceneObject(targetID)
    if not self:paintReady(p,kit) or not self:paintTarget(p,target) then return end
    local box=self:menu(p,'paintColorSelected','Choose Equipment Color','Choose a primary or secondary palette index. You may reopen the reusable kit to change it again. Unsupported channels are omitted.')
    for channel=1,2 do
        local count=TangibleObject(target):getPaletteColorCount('/private/index_color_'..channel)
        for value=0,math.min(count,256)-1 do
            box.add((channel==1 and 'Primary' or 'Secondary')..' palette '..value,data..':'..channel..':'..value)
        end
    end
    box.sendTo(p)
end
function VluGcwRequisitions:paintColorSelected(p,box,event,row)
    local data=self:stored(p,box,event,row)
    if data then createEvent(1,self.screenplayName,'paintApply',p,data) end
end
function VluGcwRequisitions:paintApply(p,data)
    local kitID,targetID,channel,value=(data or ''):match('^(%d+):(%d+):([12]):(%d+)$')
    if not kitID then return end
    local kit,target=getSceneObject(kitID),getSceneObject(targetID)
    if not self:paintReady(p,kit) or not self:paintTarget(p,target) then return end
    local key='/private/index_color_'..channel;value=tonumber(value)
    if value<0 or value>=math.min(256,TangibleObject(target):getPaletteColorCount(key)) then return end
    TangibleObject(target):setCustomizationVariable(key,value)
    self:message(p,'Equipment color updated. Statistics and condition are unchanged.')
end
