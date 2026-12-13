local Adapter=dofile('scripts/screenplays/vlu_gcw_purchase_adapter.lua')
local Policy=dofile('scripts/screenplays/vlu_gcw_requisitions_policy.lua')
local items=dofile('scripts/screenplays/vlu_gcw_reward_items.lua')
local upgrades=dofile('scripts/screenplays/vlu_gcw_upgrade_recipes.lua')
local recipes={}
local upgradeRecipes={}
local descriptions={}
local categories={}
for _,row in ipairs(dofile('scripts/screenplays/vlu_recruiter_catalogue.lua').rows) do
    if row.template then
        items[#items+1]={row.id,row.name,row.cost,row.template,row.faction,row.description,row.participation,row.requiresFinale}
    end
    categories[row.id]=row.category
end
for _,item in ipairs(items) do
    recipes[item[1]]={revision=1,template=item[4]}
    descriptions[item[1]]=item[6] or ""
end
for _,item in ipairs(upgrades) do
    upgradeRecipes[item.id]={revision=1,kind=item.kind}
    descriptions[item.id]=item.description
end
local donations={gcw_guild_contribution=10000,gcw_guild_major_contribution=100000}
for id in pairs(donations) do descriptions[id]="Permanently contributes to your current guild's project for your current faction. No withdrawals or planetary control points. Redemption requires a second confirmation of the receiving guild." end
local capabilities={inventory_item=true,permanent_upgrade=true,guild_contribution=true}
VluGcwRequisitions=ScreenPlay:new {screenplayName="VluGcwRequisitions"}
registerScreenPlay("VluGcwRequisitions",false)
function VluGcwRequisitions:menu(p,callback,title,prompt)
    local owner=self:owner(p)
    -- Each validated navigation step gets a matching page and recruiter lease.
    writeData(self:key(p)..":until",os.time()+120)
    local sequence=readData(self:key(p)..":menuSequence")+1
    writeData(self:key(p)..":menuSequence",sequence)
    local count=0
    local box=SuiListBox.new(self.screenplayName,callback)
    box.setStoredData("vlu:owner",owner)
    box.setStoredData("vlu:sequence",string.format("%d",sequence))
    box.setStoredData("vlu:expires",string.format("%d",os.time()+120))
    box.setTitle(title or "Faction Quartermaster");box.setPrompt(prompt or "")
    local menu={}
    menu.setTitle=box.setTitle;menu.setPrompt=box.setPrompt
    function menu.add(label,value)
        count=count+1
        local token=string.format("%s:%d:%d",owner,sequence,count)
        box.setStoredData("vlu:value:"..token,value);box.add(label,token)
    end
    function menu.sendTo(actor) box.sendTo(actor) end
    return menu
end
function VluGcwRequisitions:currencyLabel(faction,id)
    return Policy.currencyFor(faction,id)=="faction_points_"..faction and "faction points" or "GCW currency"
end
function VluGcwRequisitions:owner(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluGcwRequisitions:key(p) return "VluGcwRequisitions:"..self:owner(p) end
function VluGcwRequisitions:message(p,text) CreatureObject(p):sendSystemMessage("Faction quartermaster: "..text) end
function VluGcwRequisitions:context(p,host)
    if p==nil or host==nil or not SceneObject(p):isPlayerCreature() then return nil end
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost==nil or not PlayerObject(ghost):isOnline() or CreatureObject(p):isDead()
        or CreatureObject(p):isIncapacitated() or CreatureObject(p):isInCombat()
        or CreatureObject(p):isRidingMount() then return nil end
    if SceneObject(p):getZoneName()~=SceneObject(host):getZoneName()
        or SceneObject(p):getParentID()~=SceneObject(host):getParentID()
        or not SceneObject(p):isInRangeWithObject(host,8) then return nil end
    local faction=recruiterScreenplay:getFactionFromHashCode(CreatureObject(p):getFaction())
    local vendor=recruiterScreenplay:getRecruiterFaction(host)
    if not faction or vendor~=faction then return nil end
    local progress=PlayerObject(ghost):getVluGcwProgress()
    if type(progress)~='table' then return nil end
    local earned=progress.campaignPoints
    if VluGcwCampaign~=nil then earned=math.max(earned,VluGcwCampaign:progress(p)) end
    return {player=true,connected=true,alive=true,canShop=true,faction=faction,vendorFaction=vendor,
        campaignRank=progress.campaignRank,campaignPoints=earned,participation=earned,
        campaignFinales=VluGcwCampaign and VluGcwCampaign:finales(p) or 0,
        guildRank=progress.guildRank,guildPoints=progress.guildPoints,guildID=progress.guildID,inGuild=progress.guildID~=nil}
end
function VluGcwRequisitions:show(p,host)
    local context=self:context(p,host);if not context then return end
    writeData(self:key(p)..":host",SceneObject(host):getObjectID())
    writeData(self:key(p)..":until",os.time()+120)
    self:showCategory(p,"")
end
function VluGcwRequisitions:category(id)
    if categories[id] then return categories[id] end
    if upgradeRecipes[id] then return "GCW permanent upgrades" end
    if donations[id] then return "Guild projects" end
    return "GCW campaign rewards"
end
function VluGcwRequisitions:showCategory(p,category)
    local context=self:leasedContext(p);if not context then return end
    local backend=Adapter.native(p)
    local state=Adapter.load(backend,self:owner(p))
    if not state then self:message(p,"Your purchase record needs review; no currency was charged.");return end
    local prompt="Faction points: "..tostring(backend:balance("faction_points_"..context.faction))..
        ". GCW currency: "..tostring(backend:balance(Policy.currencyFor(context.faction)))..
        ". Campaign career points: "..context.participation..". Everyday rewards use faction points; campaign rewards and upgrades use GCW currency. Prices are fixed and shown before confirmation; keep at least 200 faction points. One paid order at a time. A full inventory preserves your paid delivery. Select an item for its exact statistics and requirements. Existing certification and faction equip rules apply."
    local sui=self:menu(p,"selected","Faction Quartermaster"..(category~="" and ": "..category or ""),prompt)
    if state.pending then
        sui.add("Recover my paid delivery (no additional charge)","recover")
    elseif category=="" then
        local found={}
        for _,item in ipairs(items) do
            if not item[5] or item[5]==context.faction then found[self:category(item[1])]=true end
        end
        found["GCW permanent upgrades"]=true
        if context.inGuild then found["Guild projects"]=true end
        local names={};for name in pairs(found) do names[#names+1]=name end;table.sort(names)
        for _,name in ipairs(names) do sui.add(name,"category:"..name) end
        if VluGcwCampaign then sui.add("Talus campaign: refresh objective waypoints","campaign_navigation") end
    else
        for _,item in ipairs(items) do
            if self:category(item[1])==category and (not item[5] or item[5]==context.faction) then
                sui.add(item[2].." — "..item[3].." "..self:currencyLabel(context.faction,item[1])..
                    (item[7] and context.participation<item[7] and " [Requires "..item[7].." career points]" or "")..
                    (item[8] and context.campaignFinales<1 and " [Requires finale victory]" or ""),item[1])
            end
        end
        if category=="GCW permanent upgrades" then
            for _,item in ipairs(upgrades) do
                sui.add(item.name.." — "..item.cost.." GCW currency"..
                    (item.rank and context[item.track..'Rank']<item.rank and " [Requires "..item.track.." rank "..item.rank.."]" or ""),item.id)
            end
        elseif category=="Guild projects" and context.inGuild then
            for _,id in ipairs({"gcw_guild_contribution","gcw_guild_major_contribution"}) do
                sui.add(Policy.catalogue()[id].name.." — "..donations[id].." GCW currency",id)
            end
        end
        sui.add("Back to categories","category:")
    end
    sui.sendTo(p)
end
function VluGcwRequisitions:stored(p,box,event,row)
    if p==nil or box==nil or tonumber(event)~=0 then return nil end
    local n=tonumber(row)
    if not n or n~=math.floor(n) or n<0 or n>=1000 then return nil end
    local page=LuaSuiBoxPage(box):getSuiPageData();if page==nil then return nil end
    local stored=LuaSuiPageData(page)
    local data=stored:getStoredData(string.format("%d",n))
    if type(data)~="string" or #data>128 then return nil end
    local owner=self:owner(p)
    local sequence=readData(self:key(p)..":menuSequence")
    if stored:getStoredData("vlu:owner")~=owner
        or stored:getStoredData("vlu:sequence")~=string.format("%d",sequence) then return nil end
    if (tonumber(stored:getStoredData("vlu:expires")) or 0)<=os.time() then
        self:message(p,"This menu expired. Reopen the recruiter and select the reward again. No currency was charged.")
        return nil
    end
    local value=stored:getStoredData("vlu:value:"..data)
    if type(value)~="string" or value=="" then return nil end
    writeData(self:key(p)..":menuSequence",sequence+1)
    return value
end
function VluGcwRequisitions:selected(p,box,event,row)
    local id=self:stored(p,box,event,row)
    if id and id:sub(1,9)=="category:" then
        createEvent(1,self.screenplayName,"showCategory",p,id:sub(10));return
    end
    if id=='campaign_navigation' then createEvent(1,self.screenplayName,'navigate',p,'');return end
    if id=="recover" or recipes[id] or upgradeRecipes[id] or donations[id] then createEvent(1,self.screenplayName,"quote",p,id) end
end
function VluGcwRequisitions:navigate(p)
    if self:leasedContext(p) and VluGcwCampaign then VluGcwCampaign:waypoints(p) end
end
function VluGcwRequisitions:leasedContext(p)
    if p==nil or not SceneObject(p):isPlayerCreature() then return nil end
    if readData(self:key(p)..":until")<=os.time() then
        self:message(p,"This recruiter session expired. Reopen the recruiter to continue. Any paid delivery remains saved.")
        return nil
    end
    return self:context(p,getSceneObject(readData(self:key(p)..":host")))
end
function VluGcwRequisitions:quote(p,id)
    local context=self:leasedContext(p);if not context then return end
    if id=="recover" then self:deliver(p);return end
    if not recipes[id] and not upgradeRecipes[id] and not donations[id] then return end
    local token,reason=Adapter.issue(Adapter.native(p),self:owner(p),id,1,context,capabilities,os.time())
    if not token then self:message(p,"Purchase unavailable ("..tostring(reason).."). No new charge was made.");return end
    local item=Policy.catalogue()[id]
    local sui=self:menu(p,"confirmed")
    sui.setTitle("Confirm Faction Requisition")
    local currency=self:currencyLabel(context.faction,id)
    sui.setPrompt(item.name.." costs "..item.cost.." "..currency..". "..descriptions[id]..
        " A paid delivery or upgrade remains saved until redeemed. Upgrades require a compatible owned target; close any trade or crafting session. Permanent tiers stop at three. Specializations replace the selected mode.")
    sui.add("Pay "..item.cost.." "..currency.." and receive "..item.name,token)
    sui.sendTo(p)
end
function VluGcwRequisitions:confirmed(p,box,event,row)
    local token=self:stored(p,box,event,row)
    if token and token:match("^%d+:%d+$") then createEvent(1,self.screenplayName,"purchase",p,token) end
end
function VluGcwRequisitions:purchase(p,token)
    local context=self:leasedContext(p);if not context then return end
    local ok,reason=Adapter.commit(Adapter.native(p),self:owner(p),token,context,capabilities,os.time())
    if not ok then self:message(p,"Purchase not repeated ("..tostring(reason).."). Reopen requisitions to recover an outstanding delivery.");return end
    self:deliver(p)
end
function VluGcwRequisitions:deliver(p)
    if not self:leasedContext(p) then return end
    local state=Adapter.load(Adapter.native(p),self:owner(p))
    if state and state.pending and upgradeRecipes[state.pending.id] then self:showUpgradeTargets(p,state.pending.id);return end
    if state and state.pending and donations[state.pending.id] then self:showContribution(p);return end
    local item,reason=Adapter.deliverOne(Adapter.native(p),self:owner(p),recipes)
    if item then self:message(p,"Delivered to your inventory.")
    else self:message(p,"Delivery remains saved. Make room and use Recover my paid delivery. You will not be charged again.") end
end
function VluGcwRequisitions:showContribution(p)
    local context=self:leasedContext(p);if not context then return end
    if not context.inGuild then self:message(p,"Your paid contribution remains saved. Join a guild to redeem it.");return end
    local sui=self:menu(p,"contributionSelected")
    sui.setTitle("Confirm Guild Project Recipient")
    sui.setPrompt("Contribute your paid entitlement permanently to your current guild, for "..context.faction..
        ". Leaving this guild removes access to its discounts; the points remain with the guild. There are no withdrawals. Cancelling keeps your paid entitlement.")
    sui.add("Contribute to my current guild",context.guildID)
    sui.sendTo(p)
end
function VluGcwRequisitions:contributionSelected(p,box,event,row)
    local id=self:stored(p,box,event,row)
    if id and id:match('^%d+$') then createEvent(1,self.screenplayName,"contribute",p,id) end
end
function VluGcwRequisitions:contribute(p,guildID)
    local context=self:leasedContext(p);if not context or context.guildID~=guildID then return end
    local ok=Adapter.contributeOne(Adapter.native(p),self:owner(p),guildID)
    if ok then self:message(p,"Guild project contribution recorded. Reopen requisitions to see updated progress and unlocked discounts.")
    else self:message(p,"Contribution remains saved; no additional currency was charged. Reopen requisitions to retry.") end
end
function VluGcwRequisitions:showUpgradeTargets(p,id)
    local recipe=upgradeRecipes[id];if not recipe then return end
    local sui=self:menu(p,"upgradeSelected")
    sui.setTitle("Redeem Paid Permanent Upgrade")
    sui.setPrompt(descriptions[id].." Cancelling keeps your paid entitlement. Tier limits and ownership are checked again when applying.")
    if recipe.kind:match('^walker_') or recipe.kind:match('^hireling_') then
        local target=getSceneObject(CreatureObject(p):getTargetID())
        if target~=nil then sui.add(SceneObject(target):getDisplayedName(),self:owner(target)) end
    else
        local inventory=SceneObject(p):getSlottedObject("inventory")
        if inventory~=nil then
            for i=0,math.min(SceneObject(inventory):getContainerObjectsSize(),999)-1 do
                local item=SceneObject(inventory):getContainerObject(i)
                if item~=nil then
                    local kind=SceneObject(item):getGameObjectType()
                    if (recipe.kind:match("^weapon_") and kind>=131072 and kind<131104)
                        or (recipe.kind:match("^armor_") and kind>=256 and kind<264) then
                        sui.add(SceneObject(item):getDisplayedName(),self:owner(item))
                    end
                end
            end
        end
    end
    sui.sendTo(p)
end
function VluGcwRequisitions:upgradeSelected(p,box,event,row)
    local id=self:stored(p,box,event,row)
    if id and id:match('^%d+$') then createEvent(1,self.screenplayName,"applyUpgrade",p,id) end
end
function VluGcwRequisitions:applyUpgrade(p,id)
    if not self:leasedContext(p) then return end
    local target=getSceneObject(id)
    local ok=Adapter.upgradeOne(Adapter.native(p),self:owner(p),upgradeRecipes,target)
    if ok then self:message(p,"Permanent upgrade applied. Examine the item again; store and recall a walker to refresh its displayed hull bars.")
    else self:message(p,"Upgrade not applied. Check ownership, target type, tier limit, range and trade/crafting state. Your paid upgrade remains saved; no additional currency was charged.") end
end
print("Vlu GCW requisitions: "..#items.." inventory recipes registered.")
