local R=ParkRewards
local A,S,G,W=R.action,R.say,R.get,R.set
local function stage(p) return tonumber(G(p,"rescue")) or 0 end
A("dispatch","Tune the Journal distress frequency",function(p)
    if R.has(p,161) then return S(p,"Kestrel survey flight: all crew accounted for.") end
    if stage(p)==0 then W(p,"rescue",1) end
    S(p,"Static breaks: “…Kestrel… wash… aerial down…” Plot two bearings. West Ridge at -3940, -2140; South Bluff at -3710, -2310.")
end)
for i,reading in ipairs({"089 degrees, due east","001 degrees, nearly due north"}) do
    A("bearing"..i,"Rotate the loop for maximum signal",function(p)
        if stage(p)==0 then return S(p,"Tune the Journal rescue radio at the Dantooine outpost first.") end
        S(p,"Kestrel's carrier peaks at "..reading..".");W(p,"bearing"..i,1)
        if G(p,"bearing1")~="" and G(p,"bearing2")~="" and stage(p)==1 then
            W(p,"rescue",2);S(p,"The lines cross in the wash. Look for a torn tent and the hatch of a survey pod.")
        end
    end)
end
A("hatch","Lever open the survey pod",function(p)
    if stage(p)==2 then W(p,"rescue",3);S(p,"A voice under the shelter: “The aerial lead snapped. Splice it, then bring the trauma roll.”")
    else S(p,"The torn flight plate identifies the Kestrel. Two independent bearings confirm a rescue assignment.") end
end)
A("aerial","Splice the severed aerial",function(p)
    if stage(p)==3 then W(p,"rescue",4);S(p,"The aerial crackles back to life. The trauma roll lies beside the wreck.")
    else S(p,"The aerial cable trails back to the buckled hatch.") end
end)
local function patient(p)
    local ref=G(p,"patient")
    local o=ref~="" and getSceneObject(ref)
    if o and R.tag(o,"rescuer")==R.id(p) then return o end
end
function R:patientTimeout(o)
    if o and self.tag(o,"rescuer")~="" then self.remove(o) end
end
A("trauma","Stabilize the stranded surveyor",function(p)
    if stage(p)~=4 and stage(p)~=5 then return S(p,"First identify the pod and restore its aerial.") end
    local o=patient(p)
    if not o then
        local z=getTerrainHeight(p,-3714,-2137)
        o=spawnMobile("dantooine","nym_surveyor",0,-3714,z,-2137,20,0)
        if not o then return S(p,"The survivor is out of reach. Try the litter again.") end
        SceneObject(o):setCustomObjectName("Kestrel Surveyor — "..SceneObject(p):getDisplayedName())
        TangibleObject(o):setPvpStatusBitmask(0);R.mark(o,"rescuer",R.id(p));W(p,"patient",R.id(o))
        createEvent(1800000,R.screenplayName,"patientTimeout",o,"")
    elseif not R.near(p,o,15) then
        SceneObject(o):teleport(-3714,getTerrainHeight(p,-3714,-2137),-2137,0)
    end
    W(p,"rescue",5);AiAgent(o):setAiTemplate("escort");AiAgent(o):setFollowObject(p)
    spatialChat(o,"I can walk. Take me to the receiving cot by the outpost radio.")
end)
A("home","Hand the surveyor the rescue handset",function(p)
    local o=patient(p)
    if stage(p)~=5 or not o or not R.near(p,o,15) then return S(p,"Bring the Kestrel surveyor here on foot. If separated, regroup at the trauma roll.") end
    spatialChat(o,"Kestrel to base. I'm home. You can call off the search.")
    R:badge(p,161);W(p,"rescue",6);W(p,"patient","");R.remove(o)
end)

A("fuselage","Wipe ash from the hull lettering",function(p)
    S(p,"KESTREL SURVEY. An arrow marked ESCAPE HATCH points toward the torn shelter.")
end)
A("baggage","Read the instrument manifest",function(p)
    S(p,"One surveyor, one direction-finding aerial, one field trauma roll. Someone circled the trauma roll in grease pencil.")
end)
A("seat","Inspect the stained litter",function(p)
    S(p,"Bootprints lead from the survey pod. The trauma roll is lying just outside the shelter.")
end)
