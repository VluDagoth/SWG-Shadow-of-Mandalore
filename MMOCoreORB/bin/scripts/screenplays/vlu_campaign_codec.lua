-- Bounded data-only codec. No load/loadstring or executable saved data.
local C={}
function C.encode(value)
    local nodes=0
    local function encode(v,depth)
        nodes=nodes+1;assert(nodes<=50000 and depth<=12)
        if type(v)=='number' then
            assert(v==math.floor(v) and v>=0 and v<=9007199254740000)
            return 'N'..string.format('%.0f',v)..';'
        elseif type(v)=='string' then
            assert(#v<=4096 and not v:find('%z'))
            return 'S'..#v..':'..v
        elseif type(v)=='boolean' then return v and 'Y' or 'Z'
        elseif type(v)=='table' then
            local keys={};for k in pairs(v) do assert(type(k)=='string');keys[#keys+1]=k end
            table.sort(keys)
            local out={'T'..#keys..':'}
            for _,k in ipairs(keys) do out[#out+1]=encode(k,depth+1);out[#out+1]=encode(v[k],depth+1) end
            return table.concat(out)
        end
        error('unsupported value')
    end
    local ok,result=pcall(encode,value,0)
    if not ok or #result>1024*1024 then return nil end
    return result
end
function C.decode(text)
    if type(text)~='string' or #text==0 or #text>1024*1024 then return nil end
    local pos,nodes=1,0
    local function count(delimiter)
        local stop=text:find(delimiter,pos,true);assert(stop and stop-pos<=16)
        local raw=text:sub(pos,stop-1);assert(raw:match('^%d+$'))
        pos=stop+1;return assert(tonumber(raw))
    end
    local function parse(depth)
        nodes=nodes+1;assert(nodes<=50000 and depth<=12)
        local tag=text:sub(pos,pos);pos=pos+1
        if tag=='N' then return count(';') end
        if tag=='Y' then return true end
        if tag=='Z' then return false end
        if tag=='S' then
            local size=count(':');assert(size<=4096 and pos+size-1<=#text)
            local v=text:sub(pos,pos+size-1);pos=pos+size;return v
        end
        assert(tag=='T');local size=count(':');assert(size<=20000)
        local v={};for i=1,size do
            local key=parse(depth+1);assert(type(key)=='string' and v[key]==nil)
            v[key]=parse(depth+1)
        end;return v
    end
    local ok,value=pcall(parse,0)
    if not ok or pos~=#text+1 or C.encode(value)~=text then return nil end
    return value
end
return C
