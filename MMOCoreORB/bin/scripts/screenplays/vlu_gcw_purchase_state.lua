-- Pure purchase state machine, intentionally not registered.
-- Integration MUST commit the returned ledger and exact GCW balance together
-- under a player lock/durable transaction. Never implement this as independent
-- awardExperience + writeScreenPlayData calls. Delivery must atomically consume
-- the entitlement with the inventory grant. Unacknowledged delivery is retried
-- by receipt identity, never by issuing a second item.
local Policy=dofile('scripts/screenplays/vlu_gcw_requisitions_policy.lua')
local State={version=1}
local MAX_SEQUENCE=9007199254740000
local function integer(n,max)
    return type(n)=='number' and n==n and n>=0 and n<=max and n==math.floor(n)
end
local function clone(value)
    if type(value)~='table' then return value end
    local result={};for k,v in pairs(value) do result[k]=clone(v) end;return result
end
local function valid(state)
    return type(state)=='table' and state.version==State.version
        and type(state.owner)=='string' and state.owner:match('^[1-9]%d*$')
        and integer(state.sequence,MAX_SEQUENCE)
end
function State.new(owner)
    if type(owner)~='string' or not owner:match('^[1-9]%d*$') then return nil,'owner' end
    return {version=State.version,owner=owner,sequence=0}
end
-- One outstanding purchase per player bounds ledger size. Sequence is never
-- recycled, even on cancellation. Object IDs remain strings (no float rounding).
function State.issue(state,owner,id,quantity,context,capabilities,now)
    if not valid(state) or state.owner~=owner then return nil,'owner' end
    if state.pending then return nil,'delivery_pending' end
    if state.sequence==MAX_SEQUENCE then return nil,'sequence_exhausted' end
    local quote,reason=Policy.quote(id,quantity,context,capabilities,now)
    if not quote then return nil,reason end
    local next=clone(state)
    next.sequence=next.sequence+1
    next.quote=quote
    next.token=owner..':'..string.format('%.0f',next.sequence)
    return next,next.token
end
function State.cancel(state,owner,token)
    if not valid(state) or state.owner~=owner or type(token)~='string'
        or token~=state.token or not state.quote then return nil,'stale_request' end
    local next=clone(state);next.quote=nil;next.token=nil
    return next
end
function State.commit(state,owner,token,context,capabilities,now)
    if not valid(state) or state.owner~=owner or type(token)~='string' then return nil,'owner' end
    if state.pending and state.pending.token==token then return nil,'delivery_pending' end
    if state.last and state.last.token==token then return nil,'already_completed' end
    if state.pending or token~=state.token or not state.quote then return nil,'stale_request' end
    -- Quote comes ONLY from trusted persisted state; caller supplies the token.
    local quote,reason=Policy.revalidate(state.quote,context,capabilities,now)
    if not quote then return nil,reason end
    local next=clone(state)
    next.pending={token=token,id=quote.id,quantity=quote.quantity,currency=quote.currency,
        cost=quote.cost,revision=quote.revision}
    next.quote=nil;next.token=nil
    -- Adapter checks expected balance and persists these changes atomically.
    return next,{currency=quote.currency,expected=context.balance,
        balance=context.balance-quote.cost,entitlement=clone(next.pending)}
end
-- Call ONLY inside the same durable transaction as actual inventory delivery.
-- If no room, keep entitlement intact. No automatic refund after ambiguous grant.
function State.delivered(state,owner,token,receipt)
    if not valid(state) or state.owner~=owner or not state.pending
        or state.pending.token~=token then return nil,'stale_delivery' end
    if type(receipt)~='string' or #receipt==0 or #receipt>128
        or not receipt:match('^[%w:_%-]+$') then return nil,'receipt' end
    local next=clone(state)
    next.last={token=token,receipt=receipt};next.pending=nil
    return next
end
-- One native delivery call creates exactly one inventory item. Keep the paid
-- entitlement until every purchased unit has a durable receipt. The native
-- ledger CAS and item write MUST share the same transaction for each call.
function State.deliveredOne(state,owner,token,receipt)
    if not valid(state) or state.owner~=owner or not state.pending
        or state.pending.token~=token then return nil,'stale_delivery' end
    if type(receipt)~='string' or #receipt==0 or #receipt>128
        or not receipt:match('^[%w:_%-]+$') then return nil,'receipt' end
    local pending=state.pending
    if not integer(pending.quantity,10) or pending.quantity<1 then return nil,'quantity' end
    local receipts=pending.receipts or {}
    if type(receipts)~='table' or #receipts>=pending.quantity then return nil,'receipts' end
    for _,previous in ipairs(receipts) do
        if previous==receipt then return nil,'duplicate_receipt' end
    end
    local next=clone(state)
    next.pending.receipts=clone(receipts)
    table.insert(next.pending.receipts,receipt)
    if #next.pending.receipts==pending.quantity then
        next.last={token=token,receipt=receipt};next.pending=nil
    end
    return next
end
return State
