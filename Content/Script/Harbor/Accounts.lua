-- Single owner for CP, batch custody, receipts and reproducible draws.
local C = require("Harbor.Config")
local A = {goods={},recipes={}}
for _,g in ipairs(C.goods) do A.goods[g.id]=g end
for _,r in ipairs(C.recipes) do A.recipes[r.id]=r end

function A.int(n, max)
    assert(math.type(n)=="integer" and n>0 and n<=(max or 1000000),"数量或金额超出范围")
    return n
end
function A.round(n) return math.floor(n+.5) end
function A.day(s) return s.now//1440+1 end
function A.between(t,a,b)
    t=t%1440
    return (a<b and t>=a and t<b) or (a>b and (t>=a or t<b))
end
function A.open(s) return A.between(s.now,C.day.open,C.day.close) end
function A.power(s) return A.between(s.now,C.day.powerOn,C.day.powerOff) end
function A.draw(s,n)
    s.seed=(1664525*s.seed+1013904223)%4294967296
    return 1+s.seed%n
end
function A.id(s,prefix)
    s.serial=s.serial+1
    return prefix..s.serial
end
function A.copy(t)
    if type(t)~="table" then return t end
    local r={}
    for k,v in pairs(t) do r[k]=A.copy(v) end
    return r
end
function A.keys(t)
    local keys={}
    for k in pairs(t) do keys[#keys+1]=k end
    table.sort(keys)
    return keys
end
function A.note(s,body)
    s.notice=body
    table.insert(s.messages,{at=s.now,body=body})
    if #s.messages>80 then table.remove(s.messages,1) end
end

-- Changes that fail are discarded in full, including RNG, counters and reservations.
-- Only successful confirmations occupy a business ID. No snapshots during ordinary ticks.
function A.commit(s,id,fn)
    assert(type(id)=="string" and #id>0)
    if s.receipts[id] then return true,s.receipts[id] end
    local draft=A.copy(s)
    draft.business=id
    local ok,result=pcall(fn,draft)
    if not ok then return false,tostring(result):gsub("^.-:%d+: ","") end
    draft.business=nil
    draft.receipts[id]=result or true
    for k in pairs(s) do s[k]=nil end
    for k,v in pairs(draft) do s[k]=v end
    return true,s.receipts[id]
end

function A.money(s,kind,delta,source,report)
    assert(math.type(delta)=="integer" and s.cash+delta>=0,"可用信用点不足")
    s.cash=s.cash+delta
    table.insert(s.ledger,{id=source or s.business or A.id(s,"账"),at=s.now,
        kind=kind,delta=delta,balance=s.cash,report=report~=false})
end
function A.pending(s,source,amount)
    assert(amount>=0 and not s.pending[source],"待收款重复")
    if amount>0 then s.pending[source]=amount end
end
function A.claim(s,id)
    local total=0
    for _,k in ipairs(A.keys(s.pending)) do
        if not id or k==id then
            local amount=s.pending[k]
            A.money(s,"领取",amount,k)
            s.pending[k]=nil
            total=total+amount
        end
    end
    assert(total>0,"没有可领取款项")
    return total
end
function A.report(s,week)
    local plus,minus=0,0
    for _,e in ipairs(s.ledger) do
        if e.report and e.at//10080+1==week then
            plus=plus+(e.income or math.max(0,e.delta))
            minus=minus+(e.expense or -math.min(0,e.delta))
        end
    end
    return plus,minus
end

-- Each physical unit belongs to one bin only. Reservations stay in the room.
function A.count(s,item,bin,batch)
    local n=0
    for _,b in ipairs(s.batches) do
        if (not item or b.item==item) and (not bin or b.bin==bin)
            and (not batch or b.id==batch) then n=n+b.n end
    end
    return n
end
local function usesSpace(bin)
    return bin and bin~="hand" and bin~="bag" and bin~="overflow" and not bin:match("^customer") and not bin:match("^inbound")
end
function A.space(s)
    local used=0
    for _,b in ipairs(s.batches) do
        if usesSpace(b.bin) then
            used=used+b.n
        end
    end
    return C.roomCapacity-used
end
function A.add(s,item,n,bin,quality,expires,owner)
    local g=assert(A.goods[item],"物品不存在")
    bin=bin or "room"
    A.int(n)
    if bin=="room" then assert(n<=A.space(s),"仓库空间不足") end
    local b={id=A.id(s,"批"),item=item,n=n,bin=bin,quality=quality or 100,
        expires=expires or (g.life and s.now+g.life), owner=owner or "self"}
    table.insert(s.batches,b)
    return b
end
function A.move(s,item,n,from,to,batch)
    A.int(n)
    assert(from~=to,"来源与目标相同")
    if to=="hand" then assert(A.count(s,nil,to)+n<=C.handCapacity,"手持已满") end
    if usesSpace(to) and not usesSpace(from) then
        assert(A.space(s)>=n,"仓库空间不足")
    end
    local available,total={},0
    for _,b in ipairs(s.batches) do
        if b.item==item and b.bin==from and (not batch or b.id==batch) then
            table.insert(available,b)
            total=total+b.n
        end
    end
    assert(total>=n,"可用批次不足，检查占用、过期与来源")
    table.sort(available,function(a,b)
        local x,y=a.expires or math.huge,b.expires or math.huge
        if x==y then return tonumber(a.id:match("%d+$"))<tonumber(b.id:match("%d+$")) end
        return x<y
    end)
    local left=n
    for _,b in ipairs(available) do
        local qty=math.min(left,b.n)
        if qty==b.n then
            if to then b.bin=to else b.n=0 end
        else
            b.n=b.n-qty
            if to then A.add(s,item,qty,to,b.quality,b.expires,b.owner) end
        end
        left=left-qty
        if left==0 then break end
    end
    for i=#s.batches,1,-1 do
        if s.batches[i].n==0 then table.remove(s.batches,i) end
    end
end
function A.release(s,bin)
    for _,b in ipairs(s.batches) do
        if b.bin==bin then b.bin="room" end
    end
end
function A.sort(s)
    -- A stack keeps the oldest date. Ownership, quality and reservations never merge.
    local first={}
    for _,b in ipairs(s.batches) do
        if b.bin=="room" then
            local key=table.concat({b.item,b.owner,b.quality},"/")
            local dest=first[key]
            if dest then
                dest.n=dest.n+b.n
                if b.expires and (not dest.expires or b.expires<dest.expires) then dest.expires=b.expires end
                b.n=0
            else first[key]=b end
        end
    end
    for i=#s.batches,1,-1 do if s.batches[i].n==0 then table.remove(s.batches,i) end end
    table.sort(s.batches,function(a,b)
        if a.item~=b.item then return a.item<b.item end
        if a.bin~=b.bin then return a.bin<b.bin end
        return a.id<b.id
    end)
end
function A.expire(s,bag)
    local affected={}
    for _,b in ipairs(s.batches) do
        if b.expires and b.expires<=s.now then
            if b.bin=="bag" and bag then
                -- The grid is authoritative. A stack may have left it since the last panel.
                local n=math.min(b.n,bag:GetCount(b.item))
                if n>0 and bag:RemoveItem(b.item,n) then
                    local overflow=bag:AddItem("Waste",n)
                    if overflow>0 then A.add(s,"Waste",overflow,"overflow") end
                    b.n=n-overflow
                else b.n=0 end
            end
            if b.bin:match("^work") then affected[b.bin:sub(5)]=true end
            b.item,b.expires,b.quality="Waste",nil,0
            if b.bin:match("^list") or b.bin:match("^stall") or b.bin:match("^consign") then
                b.bin="room"
            end
        end
    end
    for i=#s.batches,1,-1 do if s.batches[i].n==0 then table.remove(s.batches,i) end end
    return affected
end
function A.new()
    local s={version=C.version,now=C.day.start,seed=C.seed,cash=C.cash,frozen=0,escrow=0,
        pending={},ledger={},batches={},serial=0,receipts={},messages={},notice="",
        orders={},book={},stalls={},quotes={},samples={},staff={},work={},stations={},
        events={},queue={},bills={},places=A.copy(C.places),trust=0,stress=0,fatigue=0,
        history=false,pinned=true,ignored={},taught={},reports={},wakes=0}
    for _,item in ipairs(A.keys(C.initial)) do A.add(s,item,C.initial[item]) end
    return s
end
return A
