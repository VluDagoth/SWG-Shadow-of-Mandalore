includeFile("vlu_faction_armor_palettes.lua")
VluFactionArmorPaint=ScreenPlay:new {screenplayName="VluFactionArmorPaint"}
registerScreenPlay("VluFactionArmorPaint",false)
local presets={death_watch={"bloodguard","wraith","ghost","overlord"},
    black_sun={"thug","henchman","guard","assassin"}}
function VluFactionArmorPaint:ready(p,comm,faction)
    if not presets[faction] or p==nil or comm==nil or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline()
        and VluFactionMembership:isMember(p,faction)
        and not CreatureObject(p):isDead() and not CreatureObject(p):isIncapacitated()
        and not CreatureObject(p):isInCombat() and not CreatureObject(p):isRidingMount()
        and SceneObject(comm):isASubChildOf(p)
        and SceneObject(comm):getTemplateObjectPath()=="object/tangible/loot/misc/vlu_"..faction.."_communicator.iff"
end
function VluFactionArmorPaint:piece(p,obj,faction)
    local inv=SceneObject(p):getSlottedObject("inventory")
    if obj==nil or inv==nil or SceneObject(obj):getParentID()~=SceneObject(inv):getObjectID() then return nil end
    local path=SceneObject(obj):getTemplateObjectPath()
    if faction=="death_watch" then
        return path:match("^object/tangible/wearables/armor/mandalorian/armor_mandalorian_([a-z_]+)%.iff$")
            or path:match("^object/tangible/wearables/armor/mandalorian/vlu_death_watch_([a-z_]+)%.iff$")
    elseif faction=="black_sun" then
        return path:match("^object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_([a-z_]+)%.iff$")
    end
end
function VluFactionArmorPaint:queue(p,comm,faction,n)
    if type(n)~="number" or n~=math.floor(n) or n<1 or n>4 or not self:ready(p,comm,faction) then return end
    local inv=SceneObject(p):getSlottedObject("inventory")
    if inv==nil then return end
    local sui=SuiListBox.new(self.screenplayName,"selected")
    sui.setTitle("Faction Armor Paint")
    sui.setPrompt("Choose an unequipped armor piece for the "..presets[faction][n].." paint scheme. Statistics and condition will not change.")
    for i=0,math.min(250,SceneObject(inv):getContainerObjectsSize())-1 do
        local obj=SceneObject(inv):getContainerObject(i)
        local part=self:piece(p,obj,faction)
        if part then
            local counts={}
            for _,key in ipairs({"/private/index_color_1","/private/index_color_2"}) do
                counts[key]=TangibleObject(obj):getPaletteColorCount(key)
            end
            if VluFactionArmorPalettes.plan(faction,presets[faction][n],part,counts) then
                sui.add(part:gsub("_"," ").." ("..tostring(i+1)..")",string.format("%d:%d:%s:%d",
                    SceneObject(comm):getObjectID(),SceneObject(obj):getObjectID(),faction,n))
            end
        end
    end
    if sui.size()==0 then
        CreatureObject(p):sendSystemMessage("No compatible, unequipped faction armor was found in your main inventory.")
        return
    end
    sui.sendTo(p)
end
function VluFactionArmorPaint:selected(p,pSui,eventIndex,row)
    if p==nil or pSui==nil or tonumber(eventIndex)~=0 then return end
    local index=tonumber(row)
    if not index or index~=math.floor(index) or index<0 or index>=250 then return end
    local page=LuaSuiBoxPage(pSui):getSuiPageData()
    if page==nil then return end
    local args=LuaSuiPageData(page):getStoredData(tostring(index))
    if type(args)~="string" or #args>128 then return end
    -- The row resolves to server-stored data, never client-supplied object IDs.
    createEvent(1,self.screenplayName,"apply",p,args)
end
function VluFactionArmorPaint:apply(p,args)
    local commID,itemID,faction,n=string.match(args or "","^(%d+):(%d+):([a-z_]+):([1-4])$")
    if not commID then return end
    local comm=getSceneObject(tonumber(commID));local obj=getSceneObject(tonumber(itemID))
    if not self:ready(p,comm,faction) then return end
    local part=self:piece(p,obj,faction);if not part then return end
    local counts={}
    for _,key in ipairs({"/private/index_color_1","/private/index_color_2"}) do
        counts[key]=TangibleObject(obj):getPaletteColorCount(key)
    end
    local preset=presets[faction][tonumber(n)]
    local plan=VluFactionArmorPalettes.plan(faction,preset,part,counts)
    if not plan then
        CreatureObject(p):sendSystemMessage("That NPC paint scheme is not supported by this armor piece. Nothing was changed.")
        return
    end
    -- Validate every channel before any writes. Never change template, stats,
    -- condition, sockets, slicing, ownership or item identity; repeat is idempotent.
    for _,key in ipairs({"/private/index_color_1","/private/index_color_2"}) do
        if plan[key]~=nil then TangibleObject(obj):setCustomizationVariable(key,plan[key]) end
    end
    CreatureObject(p):sendSystemMessage("Applied the "..preset.." armor paint scheme. Armor statistics and condition are unchanged.")
end
