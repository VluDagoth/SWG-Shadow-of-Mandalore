-- Trusted runtime callers must derive eligibility and recipe
-- capabilities from the server, never from a client request or saved SUI text.
local State=dofile('scripts/screenplays/vlu_gcw_purchase_state.lua')
local Codec=dofile('scripts/screenplays/vlu_gcw_purchase_codec.lua')
local Policy=dofile('scripts/screenplays/vlu_gcw_requisitions_policy.lua')
local Adapter={}
local upgradeKinds={}
for _,recipe in ipairs(dofile('scripts/screenplays/vlu_gcw_upgrade_recipes.lua')) do upgradeKinds[recipe.kind]=true end
function Adapter.load(backend,owner)
    local text=backend:readLedger()
    if text=='' then return State.new(owner),text end
    local state,reason=Codec.decode(text,owner)
    if not state then return nil,nil,reason end
    return state,text
end
local function contextWithBalance(backend,context,id)
    if type(context)~='table' then return nil end
    local currency=Policy.currencyFor(context.faction,id)
    if not currency then return nil end
    local result={};for k,v in pairs(context) do result[k]=v end
    result.balance=backend:balance(currency)
    return result,currency
end
function Adapter.issue(backend,owner,id,quantity,context,capabilities,now)
    local state,text,reason=Adapter.load(backend,owner)
    if not state then return nil,reason end
    local current,currency=contextWithBalance(backend,context,id)
    if not current then return nil,'faction' end
    local next,token=State.issue(state,owner,id,quantity,current,capabilities,now)
    if not next then return nil,token end
    local encoded,error=Codec.encode(next)
    if not encoded then return nil,error end
    if not backend:checkpoint(currency,current.balance,current.balance,text,encoded) then return nil,'retry' end
    return token
end
function Adapter.commit(backend,owner,token,context,capabilities,now)
    local state,text,reason=Adapter.load(backend,owner)
    if not state then return nil,reason end
    local current=contextWithBalance(backend,context,state.quote and state.quote.id)
    if not current then return nil,'faction' end
    local next,delta=State.commit(state,owner,token,current,capabilities,now)
    if not next then return nil,delta end
    local encoded,error=Codec.encode(next)
    if not encoded then return nil,error end
    if not backend:checkpoint(delta.currency,delta.expected,delta.balance,text,encoded) then return nil,'retry' end
    return true
end
function Adapter.deliverOne(backend,owner,recipes)
    local state,text,reason=Adapter.load(backend,owner)
    if not state then return nil,reason end
    if not state.pending then return nil,'no_pending_delivery' end
    -- Recipes are trusted immutable server configuration: a paid catalogue row
    -- resolves to one complete item per purchased unit. Never a client path.
    local recipe=type(recipes)=='table' and recipes[state.pending.id]
    if type(recipe)~='table' or recipe.revision~=state.pending.revision
        or type(recipe.template)~='string' or #recipe.template>256
        or not recipe.template:match('^object/[%w_/-]+%.iff$') then return nil,'recipe_unavailable' end
    local template=recipe.template
    -- The receipt's currency records the faction that paid, even after a
    -- faction change. Never choose paid-delivery appearance from current UI.
    if template:match('^object/tangible/wearables/armor/composite/vlu_gcw_') then
        local faction=({gcw_currency_imperial='imperial',gcw_currency_rebel='rebel'})[state.pending.currency]
        if not faction then return nil,'recipe_unavailable' end
        template=template:gsub('%.iff$','_'..faction..'.iff')
    end
    local unit=#(state.pending.receipts or {})+1
    local receipt=state.pending.token..':unit:'..unit
    local next,error=State.deliveredOne(state,owner,state.pending.token,receipt)
    if not next then return nil,error end
    local encoded,encodeError=Codec.encode(next)
    if not encoded then return nil,encodeError end
    local item=backend:deliver(template,text,encoded)
    if not item then return nil,'delivery_pending' end
    return item,next.pending~=nil
end
-- Native backend bindings. No independent Lua XP or screenplay-data writes.
function Adapter.upgradeOne(backend,owner,recipes,target)
    local state,text,reason=Adapter.load(backend,owner)
    if not state then return nil,reason end
    if not state.pending then return nil,'no_pending_delivery' end
    local recipe=type(recipes)=='table' and recipes[state.pending.id]
    if not recipe or recipe.revision~=state.pending.revision or
        not upgradeKinds[recipe.kind] then
        return nil,'recipe_unavailable'
    end
    if target==nil then return nil,'target' end
    local next,error=State.deliveredOne(state,owner,state.pending.token,state.pending.token..':unit:1')
    if not next then return nil,error end
    local encoded,why=Codec.encode(next);if not encoded then return nil,why end
    if not backend:upgrade(target,recipe.kind,text,encoded) then return nil,'upgrade_pending' end
    return true
end
function Adapter.contributeOne(backend,owner,guildID)
    local state,text,reason=Adapter.load(backend,owner)
    if not state then return nil,reason end
    if not state.pending then return nil,'no_pending_delivery' end
    local amount=({gcw_guild_contribution=10000,gcw_guild_major_contribution=100000})[state.pending.id]
    if not amount or state.pending.revision~=1 or type(guildID)~='string' or not guildID:match('^%d+$') then return nil,'recipe_unavailable' end
    local next,error=State.deliveredOne(state,owner,state.pending.token,state.pending.token..':unit:1')
    if not next then return nil,error end
    local encoded,why=Codec.encode(next);if not encoded then return nil,why end
    if not backend:contribute(guildID,amount,text,encoded,state.pending.currency) then return nil,'contribution_pending' end
    return true
end
function Adapter.native(player)
    if player==nil or not SceneObject(player):isPlayerCreature() then return nil end
    local ghost=CreatureObject(player):getPlayerObject()
    if ghost==nil then return nil end
    local backend={}
    function backend:readLedger() return readScreenPlayData(player,'VluGcwPurchase','ledger') or '' end
    function backend:balance(currency) return PlayerObject(ghost):getVluRequisitionBalance(currency) end
    function backend:checkpoint(currency,expected,replacement,old,new)
        return PlayerObject(ghost):commitVluGcwPurchaseState(currency,expected,replacement,old,new)
    end
    function backend:deliver(template,old,new)
        return PlayerObject(ghost):deliverVluGcwPurchaseItem(template,old,new)
    end
    function backend:upgrade(target,kind,old,new)
        return PlayerObject(ghost):applyVluGcwPurchaseUpgrade(target,kind,old,new)
    end
    function backend:contribute(guildID,amount,old,new,currency)
        return PlayerObject(ghost):contributeVluGcwGuild(guildID,amount,old,new,currency)
    end
    return backend
end
return Adapter
