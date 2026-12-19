-- Only primitive data, explicit lengths, no executable Lua in a save.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local S={}
local function checksum(data)
    local h=2166136261
    for i=1,#data do h=((h~data:byte(i))*16777619)&0xffffffff end
    return string.format("%08x",h)
end
function S.pack(s)
    local out={}
    local function write(v,depth)
        assert(depth<=32,"存档层级过深")
        if type(v)=="table" then
            local keys={}
            for k in pairs(v) do
                assert(type(k)=="number" or type(k)=="string","无效的存档键")
                keys[#keys+1]=k
            end
            table.sort(keys,function(a,b)
                if type(a)~=type(b) then return type(a)<type(b) end
                return a<b
            end)
            out[#out+1]="{"..#keys..":"
            for _,k in ipairs(keys) do write(k,depth+1) write(v[k],depth+1) end
        elseif type(v)=="boolean" then out[#out+1]=v and "t" or "f"
        else
            assert(type(v)=="string" or (type(v)=="number" and math.abs(v)<math.huge),"存档值无效")
            local str=type(v)=="string" and v or math.type(v)=="float" and string.format("%.17g",v) or tostring(v)
            out[#out+1]=(type(v)=="string" and "s" or "n")..#str..":"..str
        end
    end
    write(s,0)
    local body=table.concat(out)
    assert(#body+12<=16777216,"存档超出容量")
    return "ARK1"..checksum(body)..body
end
function S.unpack(data)
    assert(type(data)=="string" and #data<=16777216 and data:sub(1,4)=="ARK1"
        and data:sub(5,12)==checksum(data:sub(13)),"存档校验失败")
    local i=13
    local function read(depth)
        assert(depth<=32 and i<=#data,"无效存档结构")
        local tag=data:sub(i,i)
        i=i+1
        if tag=="t" then return true end
        if tag=="f" then return false end
        local j=assert(data:find(":",i,true))
        local n=assert(tonumber(data:sub(i,j-1)))
        assert(math.type(n)=="integer" and n>=0 and n<=#data-j)
        i=j+1
        if tag=="{" then
            local x={}
            for _=1,n do
                local key=read(depth+1)
                assert(x[key]==nil)
                x[key]=read(depth+1)
            end
            return x
        end
        local str=data:sub(i,i+n-1)
        i=i+n
        if tag=="s" then return str end
        assert(tag=="n")
        local v=assert(tonumber(str))
        assert(math.abs(v)<math.huge)
        return v
    end
    local s=read(0)
    assert(i==#data+1,"存档有多余数据")
    return s
end
function S.encode(s)
    assert(not s.debug and s.wake==s.now and not s.ending and not s.sleepUntil,"只能保存正式局起床时点")
    return S.pack(s)
end
function S.decode(data)
    local s=S.unpack(data)
    assert(type(s)=="table" and not s.debug and s.version==C.version and s.now==s.wake and s.cash>=0 and s.escrow>=0
        and s.frozen>=0 and s.wakes>0 and not s.sleepUntil and not s.ending,"存档版本或状态不符")
    for _,b in ipairs(s.batches) do assert(A.goods[b.item] and b.n>0) end
    require("Harbor.Cast").restore(s)
    require("Harbor.Market").restoreCargo(s)
    for _,g in ipairs(C.goods) do assert(s.quotes[g.id]) end
    for _,r in ipairs(C.recipes) do assert(s.stations[r.id]) end
    local W=require("Harbor.Workshop")
    if not W.place(s,"crate") then
        for _,p in ipairs(C.places) do
            if p.id=="crate" then table.insert(s.places,A.copy(p)) end
        end
    end
    W.validate(s.places)
    require("Harbor.Electricity").restore(s)
    return s
end
return S
