local W=dofile("scripts/screenplays/vlu_adventure_world_policy.lua")
local P=dofile("scripts/screenplays/vlu_adventure_policy.lua")
local A={}
function A.load(backend,C)
    local raw=backend:readWorld()
    if raw==nil then return nil,nil,"read_failed" end
    local world=W:decode(raw,C)
    if not world then return nil,nil,"invalid_world" end
    return world,raw
end
function A.initialize(backend,C,boot)
    local raw=backend:readWorld()
    if raw==nil then return nil,"read_failed" end
    local world=raw=="" and W:new(boot) or W:decode(raw,C)
    if not world then return nil,"invalid_world" end
    if raw~="" then
        if world.boot==boot then return world end
        world=W:boot(world,C,boot)
    end
    local nextRaw=world and W:encode(world,C)
    if not nextRaw or not backend:commitWorld(raw,nextRaw) then return nil,"retry" end
    return world
end
function A.transition(backend,C,method,...)
    if not ({register=true,prove=true,close=true})[method] then return nil,"invalid_transition" end
    local world,raw,why=A.load(backend,C)
    if not world then return nil,why end
    local nextWorld,result=W[method](W,world,C,...)
    if not nextWorld then return nil,result end
    local nextRaw=W:encode(nextWorld,C)
    if not nextRaw or not backend:commitWorld(raw,nextRaw) then return nil,"retry" end
    return nextWorld,result
end
function A.claim(backend,C,owner)
    local world,worldRaw,why=A.load(backend,C)
    if not world then return nil,why end
    local raw=backend:readPlayer()
    local j=raw~=nil and P:decode(raw,owner,C)
    if not j then return nil,"invalid_player" end
    local nextWorld,nextPlayer,error=W:claim(world,j,C,owner)
    if not nextWorld then return nil,error end
    local encodedWorld=W:encode(nextWorld,C);local encodedPlayer=P:encode(nextPlayer,C)
    if not encodedWorld or not encodedPlayer then return nil,"invalid_result" end
    if not backend:commitClaim(worldRaw,encodedWorld,raw,encodedPlayer) then return nil,"retry" end
    return nextPlayer
end
function A.native(p)
    local backend={}
    function backend:readWorld() return readVluAdventureWorld() end
    function backend:commitWorld(old,new) return commitVluAdventureWorld(nil,old,new,"","") end
    function backend:readPlayer()
        if not p or not SceneObject(p):isPlayerCreature() then return nil end
        return readScreenPlayData(p,"VluAdventure","ledger") or ""
    end
    function backend:commitClaim(oldWorld,newWorld,oldPlayer,newPlayer)
        if not p or not SceneObject(p):isPlayerCreature() then return false end
        return commitVluAdventureWorld(p,oldWorld,newWorld,oldPlayer,newPlayer)
    end
    return backend
end
return A
