local A=dofile('scripts/screenplays/vlu_adventure_adapter.lua')
local C=dofile('scripts/screenplays/vlu_adventure_catalogue.lua')
local R=dofile('scripts/screenplays/vlu_underworld_rules.lua')
local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
VluWarForge=ScreenPlay:new{screenplayName='VluWarForge'}
registerScreenPlay('VluWarForge',false)
local function id(p) return string.format('%d',SceneObject(p):getObjectID()) end
local function key(p,s) return 'VluWarForge:'..id(p)..':'..s end
function VluWarForge:message(p,text) CreatureObject(p):sendSystemMessage('War Forge: '..text) end
function VluWarForge:show(p,args)
    local hostId=tonumber(args)
    local host=hostId and VluDeathWatch:host(p,hostId)
    if not host then return end
    local backend=A.native(p);if not backend then return end
    local _,why=A.transition(backend,id(p),C,'reconcileUnderworld')
    if why and why~='up_to_date' then self:message(p,'Your record is busy. No materials were spent.');return end
    local j=A.load(backend,id(p),C)
    if not j or not j.underworld then return end
    local serial=readData(key(p,'serial'))+1
    if serial>1000000 then return end
    local m=j.underworld.materials
    local text='Forge a signature weapon using materials earned from verified expeditions. Standard weapon certification is required.\n'..
        'Beskar fragments: '..m.beskar..' | Cipher matrices: '..m.cipher..' | Command cores: '..m.core..'\n'
    local choices,options={},{}
    if j.underworld.pending~=false then
        text=text..'Your '..R.recipes[j.underworld.pending.recipe].name..' is already paid for and awaiting delivery. Free inventory space and retry; no second charge.\n'
        choices['1']='recover';options[1]={'Recover reserved weapon',serial*100+1}
    elseif j.pending then
        self:message(p,'Recover your reserved expedition reward before forging a weapon.');return
    else
        for i,name in ipairs({'breach','pursuit','resolve'}) do
            local r=R.recipes[name];local cost=r.materials
            text=text..'\n'..r.name..': '..r.description..'\n'
            choices[tostring(i)]=name
            options[i]={r.name..' — '..cost.beskar..' beskar / '..cost.cipher..' cipher / '..cost.core..' cores',serial*100+i}
        end
    end
    if VluUnderworldStrongholds then
        local n=#options+1;choices[tostring(n)]='stronghold';options[n]={'Establish an Underworld Stronghold in the wilderness',serial*100+n}
        n=#options+1;choices[tostring(n)]='claim';options[n]={'Recover an earned stronghold reward',serial*100+n}
    end
    writeData(key(p,'serial'),serial)
    writeStringSharedMemory(key(p,'menu'),assert(Codec.encode({serial=serial,host=id(host),expires=os.time()+60,choices=choices})))
    LuaSuiManager():sendListBox(host,p,'Mandalorian War Forge',text,2,'Cancel','','Forge',self.screenplayName,'selection',8,options)
end
function VluWarForge:selection(p,sui,event,index)
    if not p or not sui or tonumber(event)~=0 then return end
    local host=LuaSuiBox(sui):getUsingObject()
    if not host then return end
    local hostId=SceneObject(host):getObjectID()
    if not VluDeathWatch:host(p,hostId) then return end
    local state=Codec.decode(readStringSharedMemory(key(p,'menu')) or '')
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if type(state)~='table' or state.host~=id(host) or type(state.expires)~='number'
        or state.expires<os.time() or type(state.serial)~='number' or type(state.choices)~='table'
        or not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize()
        or box:getMenuObjectID(n)~=state.serial*100+n+1 then return end
    local action=state.choices[tostring(n+1)]
    if action~='recover' and action~='stronghold' and action~='claim' and not R.recipes[action] then return end
    deleteStringSharedMemory(key(p,'menu'))
    createEvent(1,self.screenplayName,'action',p,id(host)..':'..action)
end
function VluWarForge:action(p,args)
    local hostId,action=(args or ''):match('^(%d+):([a-z]+)$')
    if not hostId or not VluDeathWatch:host(p,tonumber(hostId)) then return end
    if action=='stronghold' or action=='claim' then
        if not VluUnderworldStrongholds or not VluUnderworldStrongholds:queue(action=='claim' and 'claim' or 'request',p) then
            self:message(p,'Stronghold operations are unavailable. Nothing was spent.')
        end
        return
    end
    local backend=A.native(p);if not backend then return end
    if action~='recover' then
        if not R.recipes[action] then return end
        local reserved,why=A.transition(backend,id(p),C,'reserveForge',action,'death_watch')
        if not reserved then
            self:message(p,why=='materials' and 'Not enough earned materials. Nothing was spent.' or
                'A claim is pending or your record changed. Reopen the forge; nothing was spent by this request.')
            return
        end
    end
    local object,why=A.deliverForge(backend,id(p),C)
    if object then self:message(p,'Your forged weapon has been delivered to your inventory.')
    else self:message(p,'Delivery is pending. Reopen the forge to recover your reserved weapon without another material charge.') end
end
