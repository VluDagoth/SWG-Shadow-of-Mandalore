local R=ParkRewards
local A,S,G,W=R.action,R.say,R.get,R.set
A("ledger","Read the water hauler's account",function(p)
    if not R.has(p,105) then return S(p,"The keeper shuts the palace accounts to strangers.") end
    local outcome=G(p,"debtOutcome")
    if outcome~="" then return S(p,"Tavi Renn: "..outcome..". The keeper has sealed the entry.") end
    if G(p,"debt")=="" then W(p,"debt",1) end
    S(p,"A water delivery was charged twice. Follow the broken seal in Barada's workshop, the cook's receipt, and the bond at the palace gate.")
end)
local clues={
 {"seal","The seal reads TR-23. Porcellus signed for the matching cistern."},
 {"receipt","Three cisterns, one hauling team. Someone pledged the team at the palace gate."},
 {"bond","The team belongs to Tavi Renn. Seek the hauler west of Bestine at -1256, -3499."},
}
for i,c in ipairs(clues) do
    A(c[1],"Examine the account marking",function(p)
        if tonumber(G(p,"debt"))~=i then return S(p,"The mark needs a matching entry from the palace ledger.") end
        W(p,"debt",i+1);S(p,c[2])
    end)
end
A("debtor","Ask Tavi to settle the account",function(p)
    if G(p,"debt")~="4" then return S(p,"Bring the seal, receipt and bond references.") end
    W(p,"debt",5);S(p,"Tavi offers 500 credits from the team's feed purse. Or propose a year of water deliveries. Take your terms to the palace ledger.")
end)
local terms={"Collected from the hauler","Paid by the bearer","Commuted to a year of water deliveries"}
for i,label in ipairs({"Collect Tavi's debt","Pay 500 credits yourself","Petition Jabba for the hauler's service"}) do
    A("ledger",label,function(p)
        if G(p,"debt")~="5" or G(p,"debtOutcome")~="" then return S(p,"No settlement is awaiting your seal.") end
        if i==3 then
            W(p,"debt",7);return S(p,"The keeper unlocks the audience rail. Present the hauling bond to Jabba himself.")
        end
        if i==2 then
            if CreatureObject(p):getCashCredits()<500 then return S(p,"The keeper requires 500 credits in cash.") end
            CreatureObject(p):subtractCashCredits(500)
        end
        W(p,"debtOutcome",terms[i]);W(p,"debt",6);R:badge(p,157)
        S(p,"Jabba accepts. The keeper enters your name beside the settlement: "..terms[i]..".")
    end)
end

A("jabba","Offer the hauling team’s service",function(p,o)
    if G(p,"debt")~="7" then return S(p,"The Hutt ignores you. Bring a petition from the palace keeper.") end
    spatialChat(o,"One year. Every cistern full. Let the keeper ink the bond.")
    W(p,"debtOutcome",terms[3]);W(p,"debt",6);R:badge(p,157)
end)

local buyers={
 {"yellow scarf","black caf","The moons are early."},
 {"yellow scarf","blue milk","Only the second moon."},
 {"blue sash","black caf","No moon tonight."},
}
local function caseFor(p)
    local ref=G(p,"claim_briefcase")
    local o=ref~="" and getSceneObject(ref)
    if o and R.held(p,o) and R.tag(o,"owner")==R.id(p) then return o end
    S(p,"Bring your false-bottom briefcase in your main inventory.")
end
local function clue(p)
    local b=buyers[tonumber(G(p,"buyer"))]
    if b then S(p,"Bestine cantina: "..b[1]..", "..b[2]..". Countersign: "..b[3]) end
end
local function chase(p)
    local old=G(p,"runner");local runner=old~="" and getSceneObject(old)
    if runner and R.tag(runner,"owner")==R.id(p) then return runner end
    local x,y=-1240,-3516
    -- All three handoffs are in the Bestine cantina. The agent can recover
    -- an escaped runner from the same route after a disconnect or restart.
    if SceneObject(p):getZoneName()~="tatooine" then return end
    runner=R:place("runner","commoner_tatooine","Fleeing freight runner","tatooine",x,getTerrainHeight(p,x,y),y,0)
    if runner then
        R.mark(runner,"owner",R.id(p));W(p,"runner",R.id(runner))
        AiAgent(runner):setAiTemplate("manualescortwalk")
        AiAgent(runner):setManualDestination(-1194,getTerrainHeight(p,-1194,-3490),-3490,0)
        R.way(p,"tatooine",-1194,-3490,"Freight runner's escape route")
        createEvent(180000,R.screenplayName,"runnerEscapes",runner,"")
    end
    return runner
end
function R:runnerEscapes(o)
    if o and self.tag(o,"role")=="runner" then self.remove(o) end
end
A("contact","Accept a sealed consignment",function(p)
    local o=caseFor(p);if not o then return end
    if G(p,"cargo")=="stolen" then chase(p);return S(p,"A lookout spotted your runner on the Bestine freight steps. Intercept them.")
    elseif G(p,"cargo")~="" then clue(p);return end
    if (tonumber(G(p,"nextCargo")) or 0)>os.time() then return S(p,"Your next shipment arrives a week after the last dispatch.") end
    W(p,"buyer",getRandomNumber(3));W(p,"cargo","sealed");W(p,"nextCargo",os.time()+7*86400)
    R.mark(o,"cargo","A sealed pouch of forged customs papers")
    S(p,"The agent fits the pouch beneath the case's false bottom.");clue(p)
end)
A("briefcase","Lift the false bottom",function(p,o)
    if not R.held(p,o) or R.tag(o,"owner")~=R.id(p) then return end
    S(p,R.tag(o,"cargo")~="" and R.tag(o,"cargo") or "An empty velvet-lined recess. Visit the shipping agent at the Lucky Despot.")
    if G(p,"cargo")~="" then clue(p) end
end)
local decorations={
 {"loot/misc/proclamation_s01","Forged Docking Permit"},
 {"loot/misc/key_electronic_s01","Lucky Despot Berth Key"},
 {"painting/painting_bestine_lucky_despot","Signed Lucky Despot Print"},
}
for i,b in ipairs(buyers) do
    A("buyer"..i,"Ask what they're drinking",function(p) S(p,"The patron sets down "..b[2].." and murmurs, “"..b[3].."”") end)
    A("buyer"..i,"Pass over the sealed pouch",function(p)
        if G(p,"cargo")~="sealed" then return S(p,"You have no sealed consignment ready.") end
        local o=caseFor(p);if not o then return end
        if tonumber(G(p,"buyer"))~=i then
            W(p,"cargo","stolen");R.mark(o,"cargo","");chase(p);return S(p,"The patron bolts with the pouch! Catch the runner at the freight steps outside, -1240, -3516.")
        end
        local n=tonumber(G(p,"deliveries")) or 0
        local d=decorations[1+n%#decorations]
        if not R.give(p,"object/tangible/"..d[1]..".iff",d[2].." — "..SceneObject(p):getDisplayedName()) then return end
        W(p,"deliveries",n+1);W(p,"cargo","");R.mark(o,"cargo","");R:badge(p,164)
        S(p,"The countersign matches. The buyer pockets the pouch and pays in underworld memorabilia.")
    end)
end
A("runner","Intercept the runner",function(p,runner)
    if R.tag(runner,"owner")~=R.id(p) then return end
    if G(p,"cargo")~="stolen" then return S(p,"The runner has nothing of yours.") end
    local o=caseFor(p);if not o then return end
    R.remove(runner);W(p,"runner","");W(p,"cargo","sealed");R.mark(o,"cargo","Recovered sealed pouch");S(p,"You catch the runner and recover the unopened pouch.");clue(p)
end)

local murals={
 {"Dockworkers","ASH","west",387,-3140,"painting_cargoport"},
 {"Broken Patrol","WING","south",432,-3096,"painting_bw_stormtrooper"},
 {"Dawn Chorus","NINE","east",474,-3122,"painting_dance_party"},
}
R.murals=murals
for i,m in ipairs(murals) do
    A("mural"..i,"Sight along the painted lines",function(p)
        if not R.has(p,253) and G(p,"metSabine")=="" then return S(p,"Ask Sabine about her maker's mark.") end
        local x=SceneObject(p):getWorldPositionX()-m[4];local y=SceneObject(p):getWorldPositionY()-m[5]
        local view=({-x,-y,x})[i]
        if view<3 or view>8 or (i==2 and math.abs(x) or math.abs(y))>2 then
            return S(p,"Stand a few paces "..m[3].." and look back along the slashes of paint.")
        end
        W(p,"mural"..i,1);S(p,m[1]..": the lines spell "..m[2]..". A dye merchant in town (32, -8) may know the callsign.")
    end)
end
for _,code in ipairs({"ASH WING NINE","ASH NINE WING","WING ASH NINE"}) do
    A("lothalContact","Say “"..code.."”",function(p)
        if code~="ASH WING NINE" or G(p,"mural1")=="" or G(p,"mural2")=="" or G(p,"mural3")=="" then
            return S(p,"“Only dyes for sale here.”")
        end
        R:badge(p,162);S(p,"The merchant presses a paint-stained finger to her lips. “Welcome back, Ash Wing.”")
    end)
end

local stories={
 {"River","A ferrier set a reed boat loose to draw the flood away from the sleeping children."},
 {"Ash","The keeper hid the last living ember in a hollow antler and carried it across the snow."},
 {"Stone","The youngest sister heard a spring running beneath the stone and led the clan to water."},
}
R.stories=stories
for i,s in ipairs(stories) do
    A("fire"..i,"Listen to the "..s[1].." story",function(p)
        if not R.has(p,145) then return S(p,"Earn the trust of the Singing Mountain Clan first.") end
        if CreatureObject(p):getPosture()~=POSTURESITTING then return S(p,"Sit beside the fire to hear the story.") end
        S(p,s[2]);W(p,"fire"..i,1)
    end)
end
A("elder","Ask to tell a story",function(p)
    if G(p,"fire1")=="" or G(p,"fire2")=="" or G(p,"fire3")=="" then return S(p,"Sit at River, Ash and Stone. Then bring a story back to me.") end
    local question=tonumber(G(p,"question")) or getRandomNumber(3);W(p,"question",question)
    S(p,({"What carried the flood away?","Where did the keeper carry the ember?","What did the youngest sister hear?"})[question])
end)
for i,label in ipairs({"A reed boat","A hollow antler","A hidden spring"}) do
    A("elder","Answer: "..label,function(p)
        if tonumber(G(p,"question"))~=i then return S(p,"The elder waits. Listen to the story once more.") end
        R:badge(p,163);S(p,"The elder moves aside. There is a place for you at the fire.")
    end)
end
