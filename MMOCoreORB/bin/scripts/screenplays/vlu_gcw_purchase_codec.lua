-- Bounded data-only ledger format. Never evaluate saved text as Lua code.
local Policy=dofile('scripts/screenplays/vlu_gcw_requisitions_policy.lua')
local Codec={}
local schemas={
    H={{'version','n'},{'owner','s'},{'sequence','n'}},
    Q={{'token','s'},{'id','s'},{'quantity','n'},{'cost','n'},{'currency','s'},
       {'faction','s'},{'revision','n'},{'issuedAt','n'},{'expiresAt','n'}},
    P={{'token','s'},{'id','s'},{'quantity','n'},{'cost','n'},{'currency','s'},{'revision','n'}},
    L={{'token','s'},{'receipt','s'}},
}
local function number(n,max)
    return type(n)=='number' and n==n and n>=0 and n<=max and n==math.floor(n)
end
local function word(s)
    return type(s)=='string' and #s>0 and #s<=128 and s:match('^[%w:_%-]+$')~=nil
end
local function owner(s)
    return type(s)=='string' and #s<=20 and s:match('^[1-9]%d*$')~=nil
end
local function token(s,state,current)
    if not word(s) then return false end
    local id,seq=s:match('^(%d+):(%d+)$')
    seq=tonumber(seq)
    return id==state.owner and number(seq,9007199254740000) and seq>=1
        and (not current or seq==state.sequence) and seq<=state.sequence
end
local function validate(state)
    if type(state)~='table' or state.version~=1 or not owner(state.owner)
        or not number(state.sequence,9007199254740000) then return false end
    if state.quote and state.pending then return false end
    if (state.quote~=nil)~=(state.token~=nil) then return false end
    local entry=state.quote or state.pending
    if entry then
        if type(entry)~='table' or not token(state.token or entry.token,state,true) then return false end
        local row=Policy.catalogue()[entry.id]
        if not row or entry.revision~=Policy.revision
            or not number(entry.quantity,row.maxQuantity) or entry.quantity<1
            or entry.cost~=entry.quantity*row.cost
            or (entry.currency~=Policy.currencyFor('imperial',entry.id) and entry.currency~=Policy.currencyFor('rebel',entry.id)) then return false end
        if state.quote then
            if Policy.currencyFor(entry.faction,entry.id)~=entry.currency
                or not number(entry.issuedAt,9007199254740000)
                or entry.expiresAt~=entry.issuedAt+Policy.quoteLifetime then return false end
        elseif entry.receipts then
            if type(entry.receipts)~='table' or #entry.receipts>=entry.quantity then return false end
            local seen={}
            for _,receipt in ipairs(entry.receipts) do
                if not word(receipt) or seen[receipt] then return false end
                seen[receipt]=true
            end
            local count=0;for key in pairs(entry.receipts) do
                if not number(key,#entry.receipts) or key<1 then return false end
                count=count+1
            end
            if count~=#entry.receipts then return false end
        end
    end
    return not state.last or (type(state.last)=='table'
        and token(state.last.token,state,false) and word(state.last.receipt))
end
function Codec.encode(state)
    if not validate(state) then return nil,'invalid_ledger' end
    local lines={}
    local function line(tag,row)
        local fields={tag}
        for _,field in ipairs(schemas[tag]) do
            local value=row[field[1]]
            if field[2]=='n' then
                if not number(value,9007199254740991) then return false end
                value=string.format('%.0f',value)
            elseif not word(value) then return false end
            fields[#fields+1]=value
        end
        lines[#lines+1]=table.concat(fields,'|');return true
    end
    if not line('H',state) then return nil,'header' end
    if state.quote then
        local q={token=state.token};for k,v in pairs(state.quote) do q[k]=v end
        if not line('Q',q) then return nil,'quote' end
    end
    if state.pending then
        if not line('P',state.pending) then return nil,'pending' end
        for _,receipt in ipairs(state.pending.receipts or {}) do lines[#lines+1]='R|'..receipt end
    end
    if state.last and not line('L',state.last) then return nil,'last' end
    local result=table.concat(lines,'\n')
    if #result>16384 then return nil,'size' end
    return result
end
function Codec.decode(text,expectedOwner)
    if type(text)~='string' or #text==0 or #text>16384 or not owner(expectedOwner)
        or text:find('[^%w:_|%-%\n]') then return nil,'invalid_ledger' end
    local rows,receipts={},{}
    for line in (text..'\n'):gmatch('(.-)\n') do
        local fields={};for field in (line..'|'):gmatch('(.-)|') do fields[#fields+1]=field end
        local tag=fields[1]
        if tag=='R' then
            if #fields~=2 or not rows.P or #receipts>=9 or not word(fields[2]) then return nil,'receipt' end
            receipts[#receipts+1]=fields[2]
        else
            local schema=schemas[tag]
            if not schema or rows[tag] or #fields~=#schema+1 then return nil,'record' end
            local row={}
            for i,field in ipairs(schema) do
                local value=fields[i+1]
                if field[2]=='n' then
                    if not value:match('^%d+$') then return nil,'number' end
                    value=tonumber(value)
                end
                row[field[1]]=value
            end
            rows[tag]=row
        end
    end
    local state=rows.H
    if not state or state.owner~=expectedOwner then return nil,'owner' end
    state.quote=rows.Q;state.pending=rows.P;state.last=rows.L
    if state.quote then state.token=state.quote.token;state.quote.token=nil end
    if state.pending and #receipts>0 then state.pending.receipts=receipts end
    -- Canonical readback rejects duplicate/reordered/truncated records and
    -- alternative number encodings; malformed existing ledgers are not reset.
    if Codec.encode(state)~=text then return nil,'noncanonical_ledger' end
    return state
end
return Codec
