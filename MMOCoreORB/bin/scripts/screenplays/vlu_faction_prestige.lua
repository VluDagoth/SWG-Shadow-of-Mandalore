includeFile("vlu_faction_reward_catalogue.lua")
VluFactionPrestige=ScreenPlay:new{screenplayName="VluFactionPrestige"}
registerScreenPlay("VluFactionPrestige",false)
function VluFactionPrestige:owner(faction)
    if faction=="black_sun" then return VluBlackSun end
    if faction=="death_watch" then return VluDeathWatch end
end
function VluFactionPrestige:earned(p,faction,amount)
    local s=self:owner(faction)
    -- Called only inside the existing successful contract's fail-closed receipt.
    if not s or not s:member(p) or s:value(p,"pending")==0 then return end
    s:save(p,"rewardTokens",math.min(1000000,s:value(p,"rewardTokens")+amount))
    s:save(p,"prestigeContracts",math.min(1000000,s:value(p,"prestigeContracts")+1))
    s:message(p,"Earned "..amount.." contract tokens. Choose your rewards at the faction quartermaster or recruiter.")
end
function VluFactionPrestige:rows(faction,day)
    local rows={}
    for _,row in ipairs(VluFactionRewardCatalogue[faction] or {}) do table.insert(rows,row) end
    if faction=="black_sun" then
        for n=1,3 do
            local item=VluFactionRewardVault[1+(day*3+n-1)%#VluFactionRewardVault]
            table.insert(rows,{id="vault_"..n,name=item.name.." (one heist key)",template=item.template,kind="vault"})
        end
    end
    table.insert(rows,{id="collection",name="Claim collection milestone (6 different rewards and 40 completed contracts)",kind="collection"})
    return rows
end
function VluFactionPrestige:showMenu(p,args)
    local id,faction=(args or ""):match("^(%d+):([a-z_]+)$")
    local s=self:owner(faction);id=tonumber(id)
    local host=s and id and s:host(p,id)
    if not host or CreatureObject(host):isDead() then return end
    local day=math.floor(os.time()/86400)
    local options={}
    for _,row in ipairs(self:rows(faction,day)) do
        local label=row.name..(row.cost and (" - "..row.cost.." tokens") or "")
        if row.kind=="finish" and s:value(p,"finish:"..row.id)==1 then label="Apply "..row.id.." armor finish (unlocked, free)" end
        table.insert(options,{label,0})
    end
    writeData(s:key(p,"prestigeHost"),id)
    writeData(s:key(p,"prestigeUntil"),os.time()+60)
    writeData(s:key(p,"prestigeDay"),day)
    LuaSuiManager():sendListBox(host,p,faction=="black_sun" and "Black Sun Prestige Exchange" or "Death Watch Prestige Armory",
        "Contract tokens: "..s:value(p,"rewardTokens")..". Heist keys: "..s:value(p,"heistKeys")..
        ". Collection: "..s:value(p,"prestigeCollection").." distinct rewards; "..s:value(p,"prestigeContracts").." completed contracts.\n\n"..
        "Tokens are earned from successful faction contracts. Choose your rewards directly. Inventory space is required; failed delivery does not spend tokens. "..
        "The collection title is permanent. Faction services still require active membership. Heist vault choices rotate at UTC midnight; one vault claim per day.",
        2,"Cancel","","Choose",self.screenplayName,faction=="black_sun" and "selectBlackSun" or "selectDeathWatch",8,options)
end
function VluFactionPrestige:selectBlackSun(p,sui,event,index) self:selected(p,sui,event,index,"black_sun") end
function VluFactionPrestige:selectDeathWatch(p,sui,event,index) self:selected(p,sui,event,index,"death_watch") end
function VluFactionPrestige:selected(p,sui,event,index,faction)
    if p==nil or sui==nil or tonumber(event)~=0 then return end
    local s=self:owner(faction);local n=tonumber(index);local host=LuaSuiBox(sui):getUsingObject()
    if not s or not host or not n or n~=math.floor(n) or n<0 or n>=#self:rows(faction,0) then return end
    local id=SceneObject(host):getObjectID();local day=math.floor(os.time()/86400)
    if readData(s:key(p,"prestigeHost"))~=id or readData(s:key(p,"prestigeUntil"))<os.time()
        or readData(s:key(p,"prestigeDay"))~=day then return end
    deleteData(s:key(p,"prestigeHost"));deleteData(s:key(p,"prestigeUntil"))
    createEvent(1,self.screenplayName,"purchase",p,string.format("%d:%s:%d:%d",id,faction,n+1,day))
end
function VluFactionPrestige:deliver(p,inv,row)
    if row.kind~="loot" then return giveItem(inv,row.template,-1) end
    -- createLoot returns no object. Resolve exactly one new inventory object,
    -- while the owning player's queued action holds the transaction receipt.
    local before={}
    for i=0,SceneObject(inv):getContainerObjectsSize()-1 do
        before[SceneObject(SceneObject(inv):getContainerObject(i)):getObjectID()]=true
    end
    createLoot(inv,row.group,200,true)
    local found=nil
    for i=0,SceneObject(inv):getContainerObjectsSize()-1 do
        local obj=SceneObject(inv):getContainerObject(i)
        if not before[SceneObject(obj):getObjectID()] then
            if found~=nil then return nil,"ambiguous" end
            found=obj
        end
    end
    return found
end
function VluFactionPrestige:purchase(p,args)
    local id,faction,n,day=(args or ""):match("^(%d+):([a-z_]+):(%d+):(%d+)$")
    id,n,day=tonumber(id),tonumber(n),tonumber(day)
    local s=self:owner(faction)
    local host=s and id and s:host(p,id)
    if not host or CreatureObject(host):isDead() or day~=math.floor(os.time()/86400) then return end
    local row=self:rows(faction,day)[n]
    if not row or s:rank(p)<VluFactionMembership.serviceRanks[row.rank or 1] then return end
    if row.kind=="finish" and s:value(p,"finish:"..row.id)==1 then
        self:finishMenu(p,host,faction,row.id);return
    end
    local cost=row.cost or 0
    if s:value(p,"rewardTokens")<cost then s:message(p,"Not enough contract tokens.");return end
    if row.kind=="key" and s:value(p,"heistKeys")>=100 then s:message(p,"Use an existing heist key first.");return end
    if row.kind=="vault" and (s:value(p,"heistKeys")<1 or s:value(p,"vaultDay")==day) then
        s:message(p,"You need a heist key and an unused daily vault claim.");return
    end
    if row.kind=="collection" then
        if s:value(p,"collectionClaimed")==1 or s:value(p,"prestigeCollection")<6 or s:value(p,"prestigeContracts")<40 then
            s:message(p,"Complete 40 contracts and collect six distinct exchange rewards. This milestone can be claimed once.");return
        end
        row={id="collection",kind="collection",name=faction=="black_sun" and "Underworld Curator's Display" or "Keeper of the Forge's Standard",
            template=faction=="black_sun" and "object/tangible/veteran_reward/frn_vet_display_stand.iff" or "object/tangible/furniture/decorative/vlu_death_watch_standard.iff"}
    end
    local service=row.kind=="key" or row.kind=="finish"
    local inv=not service and s:inventory(p) or nil
    if not service and inv==nil then return end
    if not s:beginTransaction(p,8000+n) then return end
    if row.kind=="key" then
        s:save(p,"heistKeys",s:value(p,"heistKeys")+1)
    elseif row.kind=="finish" then
        s:save(p,"finish:"..row.id,1)
        if s:value(p,"collected:"..row.id)==0 then
            s:save(p,"collected:"..row.id,1)
            s:save(p,"prestigeCollection",s:value(p,"prestigeCollection")+1)
        end
    else
        local item,problem=self:deliver(p,inv,row)
        if item==nil then
            if problem~="ambiguous" then s:save(p,"pending",0) end
            s:message(p,"Delivery was not confirmed. No tokens charged.");return
        end
        s:save(p,"pendingObject",SceneObject(item):getObjectID())
        SceneObject(item):setCustomObjectName(row.name)
        if row.kind=="vault" then
            s:save(p,"heistKeys",s:value(p,"heistKeys")-1);s:save(p,"vaultDay",day)
        elseif row.kind=="collection" then
            s:save(p,"collectionClaimed",1)
            awardSkill(p,faction=="black_sun" and "vlu_black_sun_curator" or "vlu_death_watch_forgemaster")
        elseif s:value(p,"collected:"..row.id)==0 then
            s:save(p,"collected:"..row.id,1)
            s:save(p,"prestigeCollection",s:value(p,"prestigeCollection")+1)
        end
    end
    s:save(p,"rewardTokens",s:value(p,"rewardTokens")-cost)
    s:save(p,"pending",0)
    s:message(p,"Delivered "..row.name..".")
    if row.kind=="finish" then self:finishMenu(p,host,faction,row.id) end
end

function VluFactionPrestige:finishPlan(p,obj,faction,preset)
    local part=VluFactionArmorPaint:piece(p,obj,faction)
    if not part then return nil end
    local counts={}
    for _,key in ipairs({"/private/index_color_1","/private/index_color_2"}) do
        counts[key]=TangibleObject(obj):getPaletteColorCount(key)
    end
    return VluFactionArmorPalettes.plan(faction,preset,part,counts)
end
function VluFactionPrestige:finishMenu(p,host,faction,preset)
    local s=self:owner(faction)
    if faction~="death_watch" or (preset~="tempered" and preset~="ashen")
        or s:host(p,SceneObject(host):getObjectID())==nil or s:value(p,"finish:"..preset)~=1 then return end
    local inv=SceneObject(p):getSlottedObject("inventory")
    if inv==nil then return end
    local list=SuiListBox.new(self.screenplayName,"finishSelected")
    list.setTitle("Death Watch Armor Forge")
    list.setPrompt("Select unequipped Mandalorian armor for your earned "..preset.." finish. This service is free after unlocking; stats and condition are preserved.")
    for i=0,math.min(1000,SceneObject(inv):getContainerObjectsSize())-1 do
        local obj=SceneObject(inv):getContainerObject(i)
        if self:finishPlan(p,obj,faction,preset) then
            local part=VluFactionArmorPaint:piece(p,obj,faction)
            list.add(part:gsub("_"," ").." ("..(i+1)..")",string.format("%d:%d:%s:%s:%d",SceneObject(host):getObjectID(),
                SceneObject(obj):getObjectID(),faction,preset,os.time()+60))
        end
    end
    if list.size()==0 then s:message(p,"Your finish is unlocked. Bring compatible, unequipped Mandalorian armor to the forge to apply it.");return end
    list.sendTo(p)
end
function VluFactionPrestige:finishSelected(p,sui,event,index)
    if p==nil or sui==nil or tonumber(event)~=0 then return end
    local n=tonumber(index)
    if not n or n~=math.floor(n) or n<0 or n>=1000 then return end
    local page=LuaSuiBoxPage(sui):getSuiPageData()
    if page==nil then return end
    local args=LuaSuiPageData(page):getStoredData(tostring(n))
    if type(args)~="string" or #args>160 then return end
    createEvent(1,self.screenplayName,"applyFinish",p,args)
end
function VluFactionPrestige:applyFinish(p,args)
    local hostID,itemID,faction,preset,expiry=(args or ""):match("^(%d+):(%d+):([a-z_]+):([a-z]+):(%d+)$")
    if faction~="death_watch" or (preset~="tempered" and preset~="ashen") then return end
    local s=self:owner(faction)
    local host=s:host(p,tonumber(hostID));local item=getSceneObject(tonumber(itemID))
    if not host or not item or tonumber(expiry)<os.time() or s:value(p,"finish:"..preset)~=1 then return end
    local plan=self:finishPlan(p,item,faction,preset)
    if not plan then s:message(p,"That armor no longer supports this finish. Nothing changed.");return end
    for _,key in ipairs({"/private/index_color_1","/private/index_color_2"}) do
        if plan[key]~=nil then TangibleObject(item):setCustomizationVariable(key,plan[key]) end
    end
    s:message(p,"Applied your earned "..preset.." finish. Armor statistics and condition are unchanged.")
end
