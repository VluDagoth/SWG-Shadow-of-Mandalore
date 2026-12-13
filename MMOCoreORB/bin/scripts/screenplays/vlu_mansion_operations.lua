-- Mansion-local planning. Departure uses the existing free, verified exit;
-- an expedition starts only after the player has returned to the wilderness.
local A=dofile('scripts/screenplays/vlu_adventure_adapter.lua')
local C=dofile('scripts/screenplays/vlu_adventure_catalogue.lua')
local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
VluMansionOperations=ScreenPlay:new{screenplayName='VluMansionOperations'}
registerScreenPlay('VluMansionOperations',false)
local function id(p) return string.format('%d',SceneObject(p):getObjectID()) end
local function key(p,s) return 'VluMansionOperations:'..id(p)..':'..s end
function VluMansionOperations:ready(p,host)
    if not p or not host or not SceneObject(p):isPlayerCreature()
        or readScreenPlayData(p,'VluFactionMembership','black_sun')~='1' then return false end
    local cellId=SceneObject(host):getParentID()
    local cell=cellId~=0 and getSceneObject(cellId)
    if not cell then return false end
    local buildingId=SceneObject(cell):getParentID()
    local index=readData('VluBlackSun:mansionIndex:'..buildingId)
    local building=VluBlackSunMansion and VluBlackSunMansion:building(index)
    if not building or SceneObject(building):getObjectID()~=buildingId
        or readData('VluMansionOperations:host:'..id(host))~=buildingId
        or SceneObject(p):getParentID()~=cellId
        or SceneObject(p):getZoneName()~=SceneObject(host):getZoneName()
        or not SceneObject(p):isInRangeWithObject(host,8) then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead()
        and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isInCombat()
        and not CreatureObject(p):isRidingMount() and BuildingObject(building):isAllowedEntry(p)
end
function VluMansionOperations:message(p,text)
    if p then CreatureObject(p):sendSystemMessage('Mansion Operations: '..text) end
end
function VluMansionOperations:show(p,host)
    if not self:ready(p,host) then return end
    local backend=A.native(p)
    if backend then
        local _,why=A.transition(backend,id(p),C,'reconcileUnderworld')
        if why and why~='up_to_date' then
            self:message(p,'Your material record is busy or needs verification. No expedition rewards were changed.');return
        end
    end
    local j=backend and A.load(backend,id(p),C)
    if not j then self:message(p,'Your expedition record could not be verified. Nothing was changed.');return end
    local wins=j.completed.nemesis or 0
    local earned=wins>=10 and 2 or (wins>=5 and 1 or 0)
    local previous=readScreenPlayData(p,self.screenplayName,'room_tier') or ''
    local roomsAvailable=type(refreshVluMansionRooms)=='function'
    if roomsAvailable and earned>0 and previous~='2' and previous~=tostring(earned) then
        writeScreenPlayData(p,self.screenplayName,'room_tier',tostring(earned))
    end
    local hostCell=getSceneObject(SceneObject(host):getParentID())
    local mansion=hostCell and getSceneObject(SceneObject(hostCell):getParentID())
    if mansion and roomsAvailable then refreshVluMansionRooms(p,mansion) end
    local serial=readData(key(p,'serial'))+1
    if serial>1000000 then return end
    local choices={['1']='rewards',['2']='rival',['3']='depart'}
    local options={
        {'Review expedition rewards',serial*100+1},
        {'Rival intelligence briefing',serial*100+2},
        {'Leave the mansion and pursue your rival',serial*100+3},
    }
    if VluUnderworldStrongholds then
        choices['4']='stronghold';options[4]={'Leave and establish an Underworld Stronghold',serial*100+4}
        choices['5']='claim';options[5]={'Recover an earned stronghold reward',serial*100+5}
    end
    if VluGuildExpeditions then
        local n=#options+1;choices[tostring(n)]='guild'
        options[n]={'Leave and assemble a guild strike team (2-8 members)',serial*100+n}
    end
    local text='Plan your next expedition from the mansion. Your completed collections and earned rewards are retained between visits.\n'..
        'Expedition tokens: '..j.tokens..'\nRival victories: '..(j.completed.nemesis or 0)..
        '\nCurrent rival threat tier: '..math.min(10,j.nemesis+1)..' of 10.'
    text=text..'\nHonors Gallery: '..(wins>=5 and 'earned' or 'requires 5 rival victories')..
        '. Command Office: '..(wins>=10 and 'earned' or 'requires 10 rival victories')..'.'
    if not roomsAvailable then text=text..'\nThe honors rooms are temporarily unavailable.' end
    if VluGuildExpeditions then text=text..'\nGuild contracts require two to eight members of your guild, each explicitly enrolling at the outdoor assembly console. Shared objective rewards use the existing expedition record.' end
    if j.active then text=text..'\nActive expedition: '..C.routes[j.active.route].name end
    if j.pending then text=text..'\nA reserved reward is awaiting inventory delivery.' end
    if j.underworld then
        local material=j.underworld.materials
        text=text..'\nWar Forge materials: '..material.beskar..' beskar fragments, '..material.cipher..
            ' cipher matrices, '..material.core..' command cores. Materials are credited from verified expedition completions.'
    end
    writeData(key(p,'serial'),serial)
    writeStringSharedMemory(key(p,'menu'),assert(Codec.encode({serial=serial,host=id(host),expires=os.time()+60,choices=choices})))
    LuaSuiManager():sendListBox(host,p,'Mansion Operations Room',text,2,'Cancel','','Choose',
        self.screenplayName,'selection',8,options)
end
function VluMansionOperations:selection(p,sui,event,index)
    if not p or not sui or tonumber(event)~=0 then return end
    local host=LuaSuiBox(sui):getUsingObject()
    if not self:ready(p,host) then return end
    local state=Codec.decode(readStringSharedMemory(key(p,'menu')) or '')
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if type(state)~='table' or state.host~=id(host) or type(state.expires)~='number'
        or state.expires<os.time() or type(state.serial)~='number' or type(state.choices)~='table'
        or not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize()
        or box:getMenuObjectID(n)~=state.serial*100+n+1 then return end
    local action=state.choices[tostring(n+1)]
    if action~='rewards' and action~='rival' and action~='depart' and action~='stronghold' and action~='claim' and action~='guild' then return end
    deleteStringSharedMemory(key(p,'menu'))
    createEvent(1,self.screenplayName,'action',p,id(host)..':'..action)
end
function VluMansionOperations:action(p,args)
    local hostId,action=args:match('^(%d+):([a-z]+)$')
    local host=hostId and getSceneObject(hostId)
    if not self:ready(p,host) then return end
    local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
    if not j then return end
    if action=='rewards' then
        if VluAdventureBroker then VluAdventureBroker:action(p,hostId..':rewards') end
    elseif action=='rival' then
        self:message(p,'Intercept the command courier, follow the trail, defeat the command post and confront the Revenant Commander. '..
            'Your durable record currently places the commander at tier '..math.min(10,j.nemesis+1)..
            '. Only verified expedition completion advances this record. You must leave the mansion to begin pursuit.')
    elseif action=='guild' then
        if j.active or j.escape or (j.cooldowns.guild or 0)>os.time() or not VluGuildExpeditions or
            not VluGuildExpeditions:admitPlanet(SceneObject(p):getZoneName()) or
            type(readVluAdventureGuild)~='function' or not readVluAdventureGuild(p) or
            not getSceneObject(readData(VluGuildExpeditions:worldKey('controller'))) then
            self:message(p,'A guild contract requires guild membership, an available campaign team and no unfinished expedition or campaign cooldown.');return
        end
        if not VluBlackSunMansion:exit(p) then self:message(p,'Departure failed. No guild contract was started.');return end
        if not VluGuildExpeditions:queue('request',p) then
            self:message(p,'You departed safely, but the guild assembly service is unavailable. No fee was charged.')
        end
    elseif action=='claim' then
        if not VluUnderworldStrongholds or not VluUnderworldStrongholds:queue('claim',p) then
            self:message(p,'Stronghold reward recovery is unavailable. Your earned claim has not been changed.')
        end
    elseif action=='stronghold' then
        if j.active or j.escape or not VluUnderworldStrongholds or
            not getSceneObject(readData('VluUnderworldStrongholds:controller')) then
            self:message(p,'Finish or recover your expedition first, and check that stronghold operations are available.');return
        end
        if not VluBlackSunMansion:exit(p) then self:message(p,'Departure failed. No stronghold was created.');return end
        if not VluUnderworldStrongholds:queue('request',p) then self:message(p,'You departed safely, but no stronghold was created.') end
    elseif action=='depart' then
        if j.active or j.escape or (j.cooldowns.nemesis or 0)>os.time() then
            self:message(p,'Finish or recover your current expedition and wait for any pursuit cooldown before departing.');return
        end
        if not VluAdventureNemesis or not VluAdventureNemesis:admitPlanet(SceneObject(p):getZoneName())
            or not getSceneObject(readData(VluAdventureNemesis:worldKey('controller'))) then
            self:message(p,'Rival pursuit is unavailable here. You have not been moved or charged.');return
        end
        if not VluBlackSunMansion:exit(p) then self:message(p,'Departure failed. No expedition was started.');return end
        if not VluAdventureNemesis:queue('request',p) then
            self:message(p,'You have left safely, but pursuit is unavailable. No fee was charged.')
        end
    end
end
VluMansionOperationsMenu={}
function VluMansionOperationsMenu:fillObjectMenuResponse(obj,response,p)
    if VluMansionOperations:ready(p,obj) then LuaObjectMenuResponse(response):addRadialMenuItem(20,3,'Open Operations Room') end
end
function VluMansionOperationsMenu:handleObjectMenuSelect(obj,p,n)
    if n==20 then VluMansionOperations:show(p,obj) end
    return 0
end
