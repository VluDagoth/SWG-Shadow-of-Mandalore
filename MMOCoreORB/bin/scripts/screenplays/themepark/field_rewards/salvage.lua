local R=ParkRewards
local A,S,G,W=R.action,R.say,R.get,R.set
local wrecks={{494,4738,"KEEL 6F"},{575,4776,"GYRO 11"},{539,4824,"NOZZLE B"}}
A("transponder","Sweep for engine signatures",function(p,o)
    if not R.held(p,o) or R.tag(o,"owner")~=R.id(p) then return end
    if SceneObject(p):getZoneName()~="lok" then return S(p,"Tune the salvage band on Lok. Start east of Nym's stronghold near 400, 4670.") end
    local n=tonumber(G(p,"activeWreck"))
    if not n then
        n=1+(tonumber(G(p,"plates")) or 0)%3;W(p,"activeWreck",n)
    end
    local dx=wrecks[n][1]-SceneObject(p):getWorldPositionX()
    local dy=wrecks[n][2]-SceneObject(p):getWorldPositionY()
    S(p,string.format("Salvage carrier %d%%, bearing %03d degrees. Sweep again as you move.",math.max(1,math.floor(10000/(100+math.sqrt(dx*dx+dy*dy)))),math.floor((math.deg(math.atan2(dx,dy))+360)%360)))
end)
local fragment={"loot/misc/hyperdrive_part_s01","loot/misc/damaged_datapad","loot/misc/ledger_s01"}
for i,v in ipairs(wrecks) do
    A("wreck"..i,"Lift the stamped engine plate",function(p)
        if tonumber(G(p,"activeWreck"))~=i then return S(p,"Tune Nym's transponder to this wreck's carrier first.") end
        local n=(tonumber(G(p,"plates")) or 0)+1
        local rare=n%5==0
        local name=string.format("%s engine plate #%03d • %s",rare and "Factory proof" or "Lok salvage",n,v[3])
        local item=R.give(p,"object/tangible/painting/painting_armor_blueprint.iff",name)
        if not item then return end
        R.mark(item,"serial",v[3]);W(p,"plates",n);W(p,"activeWreck","");W(p,"found"..i,1)
        if rare and G(p,"proof")=="" then W(p,"proof",1) end
        S(p,"The maker's mark reads "..v[3]..". Nym's mechanic keeps the wreck register.")
    end)
    A("wreck"..i,"Recover the marked wreck fragment",function(p)
        if G(p,"found"..i)=="" or R.has(p,158) then return end
        local ref=G(p,"fragment"..i);local previous=ref~="" and getSceneObject(ref)
        if previous then return S(p,"You have already recovered this fragment.") end
        local item=R.give(p,"object/tangible/"..fragment[i]..".iff",v[3].." — wreck fragment")
        if item then R.mark(item,"finder",R.id(p));W(p,"fragment"..i,R.id(item)) end
    end)
end
A("mechanic","Open the missing ship register",function(p)
    S(p,"Windlass: 6F / 11 / B. Tin Mynock: 6F / 14 / C. Dust Eel: 2K / 11 / B. Match keel, gyro and nozzle in that order.")
end)
for _,ship in ipairs({"Tin Mynock","Windlass","Dust Eel"}) do
    A("mechanic","Identify the "..ship,function(p)
        if R.has(p,158) then return end
        local parts={}
        for i=1,3 do
            local ref=G(p,"fragment"..i);local item=ref~="" and getSceneObject(ref)
            if not item or R.tag(item,"finder")~=R.id(p) or not R.held(p,item) then return S(p,"Bring all three marked fragments in your inventory.") end
            parts[i]=item
        end
        if ship~="Windlass" then return S(p,"The numbers don't match. Check the register.") end
        R:badge(p,158);for _,item in ipairs(parts) do R.remove(item) end
        S(p,"The mechanic crosses Windlass off the missing list. Her crew's families will finally know.")
    end)
end
A("mechanic","Claim a matching slugthrower display",function(p)
    if G(p,"proof")~="1" then return S(p,"Find a factory proof plate at one of the Lok wrecks.") end
    if R.give(p,"object/tangible/furniture/gcw/gcw_weapon_rack_01.iff","Nym's Slugthrower Display — factory proof series") then W(p,"proof",2) end
end)
