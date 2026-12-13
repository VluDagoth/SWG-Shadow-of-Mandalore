local W=dofile('scripts/screenplays/vlu_underworld_world_policy.lua')
local P=dofile('scripts/screenplays/vlu_adventure_policy.lua')
local A={}
function A.load(backend)
    local raw=backend:readWorld()
    if raw==nil then return nil,nil,'read_failed' end
    local w=W:decode(raw)
    if not w then return nil,nil,'invalid_world' end
    return w,raw
end
function A.initialize(backend)
    local w,raw,why=A.load(backend);if not w then return nil,why end
    local n=raw=='' and w or W:restart(w)
    local encoded=n and W:encode(n)
    if not encoded or not backend:commitWorld(raw,encoded) then return nil,'retry' end
    return n
end
function A.transition(backend,action,...)
    if not ({register=true,step=true,abort=true})[action] then return nil,'invalid_transition' end
    local w,raw,why=A.load(backend);if not w then return nil,why end
    local n,result=W[action](W,w,...)
    if not n then return nil,result end
    local encoded=W:encode(n)
    if not encoded or not backend:commitWorld(raw,encoded) then return nil,'retry' end
    return n,result
end
function A.claim(backend,catalogue,owner)
    local w,raw,why=A.load(backend);if not w then return nil,why end
    local playerRaw=backend:readPlayer()
    local j=playerRaw~=nil and P:decode(playerRaw,owner,catalogue)
    if not j then return nil,'invalid_player' end
    local n,p,error=W:claim(w,j,catalogue,owner)
    if not n then return nil,error end
    local nextWorld,nextPlayer=W:encode(n),P:encode(p,catalogue)
    if not nextWorld or not nextPlayer or not backend:commitClaim(raw,nextWorld,playerRaw,nextPlayer) then
        return nil,'retry'
    end
    return p
end
function A.native(p)
    local backend={}
    function backend:readWorld() return readVluUnderworldWorld() end
    function backend:commitWorld(old,new) return commitVluUnderworldWorld(nil,old,new,'','') end
    function backend:readPlayer()
        if not p or not SceneObject(p):isPlayerCreature() then return nil end
        return readScreenPlayData(p,'VluAdventure','ledger') or ''
    end
    function backend:commitClaim(oldWorld,newWorld,oldPlayer,newPlayer)
        if not p or not SceneObject(p):isPlayerCreature() then return false end
        return commitVluUnderworldWorld(p,oldWorld,newWorld,oldPlayer,newPlayer)
    end
    return backend
end
return A
