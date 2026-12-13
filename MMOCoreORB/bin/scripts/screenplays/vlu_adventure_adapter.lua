-- Persistence boundary. A failed or racing write returns no state to the world
-- controller; it must not spawn, advance or award on an uncommitted transition.
local P=dofile("scripts/screenplays/vlu_adventure_policy.lua")
local Underworld=dofile("scripts/screenplays/vlu_underworld_rules.lua")
local Release=dofile("scripts/screenplays/vlu_underworld_release.lua")
local Living=dofile("scripts/screenplays/vlu_living_release.lua")
local A={}
function A.load(backend,owner,catalogue)
    local raw=backend:read()
    local j=P:decode(raw,owner,catalogue)
    if not j then return nil,nil,"invalid_record" end
    return j,raw
end
function A.transition(backend,owner,catalogue,method,...)
    if Living.admissions~=true and (method=='start' or method=='earnRumor') then
        return nil,'maintenance'
    end
    local first=select(1,...)
    if Release.admissions~=true and (method=='reserveForge' or
        (method=='start' and first=='nemesis') or
        (method=='reserveReward' and ({signal_kit=true,nemesis_trophy=true,last_word=true})[first])) then
        return nil,'maintenance'
    end
    if not ({earnRumor=true,start=true,progress=true,abandon=true,reserveReward=true,rememberExit=true,clearExit=true,
        reconcileUnderworld=true,reserveForge=true})[method] then
        return nil,"invalid_transition"
    end
    local j,raw,why=A.load(backend,owner,catalogue)
    if not j then return nil,why end
    local n,error=P[method](P,j,catalogue,...)
    if not n then return nil,error end
    local encoded=P:encode(n,catalogue)
    if not encoded then return nil,"invalid_result" end
    if not backend:commit(raw,encoded) then return nil,"retry" end
    return n
end
function A.deliverForge(backend,owner,catalogue)
    local j,raw,why=A.load(backend,owner,catalogue)
    if not j then return nil,why end
    if not j.underworld or j.underworld.pending==false then return nil,"no_pending" end
    local receipt=j.underworld.pending
    local recipe=Underworld.recipes[receipt.recipe]
    if not recipe or type(recipe.template)~="string"
        or not recipe.template:match("^object/weapon/vlu_war_forge_[a-z]+%.iff$") then return nil,"invalid_recipe" end
    local n,error=P:forgeDelivered(j,catalogue,receipt.sequence)
    if not n then return nil,error end
    local encoded=P:encode(n,catalogue)
    if not encoded then return nil,"invalid_result" end
    -- Existing native transaction commits item, inventory link and the entire
    -- adventure ledger together. Never debit/grant/update in separate calls.
    local object=backend:deliver(recipe.template,raw,encoded)
    if not object then return nil,"delivery_pending" end
    return object,n
end
function A.deliver(backend,owner,catalogue)
    local j,raw,why=A.load(backend,owner,catalogue)
    if not j then return nil,why end
    if not j.pending then return nil,"no_pending" end
    local reward=catalogue.rewards[j.pending.reward]
    if not reward or type(reward.template)~="string" or #reward.template>256
        or not reward.template:match("^object/[%w_/-]+%.iff$") then return nil,"invalid_recipe" end
    local n,error=P:delivered(j,catalogue,j.pending.id)
    if not n then return nil,error end
    local encoded=P:encode(n,catalogue)
    if not encoded then return nil,"invalid_result" end
    -- Native operation commits the object, inventory link and this exact
    -- journal together. Full inventory leaves the already-paid claim intact.
    local object=backend:deliver(reward.template,raw,encoded)
    if not object then return nil,"delivery_pending" end
    return object,n
end
function A.native(p)
    if p==nil or not SceneObject(p):isPlayerCreature() then return nil end
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost==nil then return nil end
    local backend={}
    function backend:read() return readScreenPlayData(p,"VluAdventure","ledger") or "" end
    function backend:commit(old,new) return PlayerObject(ghost):commitVluAdventureState(old,new) end
    function backend:deliver(template,old,new) return PlayerObject(ghost):deliverVluAdventureItem(template,old,new) end
    return backend
end
return A
