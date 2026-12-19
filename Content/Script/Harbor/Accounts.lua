-- Single owner for CP, batch custody, receipts and reproducible draws.
local C = require("Harbor.Config")
local T = require("Harbor.TradeConfig")
local A = {goods={},recipes={}}
for _,g in ipairs(C.goods) do A.goods[g.id]=g end
for _,r in ipairs(C.recipes) do A.recipes[r.id]=r end

function A.int(n, max)
    assert(math.type(n)=="integer" and n>0 and n<=(max or 1000000),"数量或金额超出范围")
    return n
end
function A.round(n) return math.floor(n+.5) end
function A.balance(s) return s.cash+(s.cashCents or 0)/100 end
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
function A.note(s,body,page,id,item)
    s.notice=body
    table.insert(s.messages,{at=s.now,body=body,page=page,id=id,item=item})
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

function A.money(s,kind,delta,source,report,details)
    assert(math.type(delta)=="integer" and s.cash+delta>=0,"可用信用点不足")
    s.cash=s.cash+delta
    local entry={id=source or s.business or A.id(s,"账"),at=s.now,
        kind=kind,delta=delta,balance=A.balance(s),report=report~=false,details=details}
    table.insert(s.ledger,entry)
    return entry
end
function A.pending(s,source,amount,details)
    assert(source and math.type(amount)=="integer" and amount>=0 and not s.pending[source],"待收款重复或金额无效")
    if amount>0 then
        s.payouts=s.payouts or {}
        assert(not s.payouts[source],"款项已结清")
        s.pending[source]=amount
        s.payouts[source]=details or {}
        s.payouts[source].at=s.now
    end
end
function A.claim(s,id)
    local total=0
    for _,k in ipairs(A.keys(s.pending)) do
        if not id or k==id then
            local amount=s.pending[k]
            local info=s.payouts and s.payouts[k]
            if info then info.claimed=s.now end
            A.money(s,"领取",amount,k,true,info)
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
    return A.round(plus*100)/100,A.round(minus*100)/100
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
    return bin and bin~="hand" and bin~="bag" and bin~="overflow" and bin~="floor" and bin~="unpacked"
        and bin~="pack" and bin~="public" and not bin:match("^customer") and not bin:match("^inbound")
        and not bin:match("^buffer") and not bin:match("^搬运") and not bin:match("^feed") and not bin:match("^work")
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
    b.origin,b.offset=b.id,0
    table.insert(s.batches,b)
    return b
end
function A.findBatch(s,id)
    if not id then return end
    for _,b in ipairs(s.batches) do if b.id==id then return b end end
end
function A.freshness(s,b)
    local life=A.goods[b.item].life
    if life and b.expires then return math.max(0,math.min(100,math.ceil((b.expires-s.now)*100/life))) end
    return 100
end
function A.condition(s,b)
    local g=A.goods[b.item]
    return A.freshness(s,b)<=(g.near or T.stock.near) and (g.discount or T.stock.discount) or 100
end
-- A quote and a transfer must resolve exactly the same eligible batches.
function A.preview(s,item,n,from,batch)
    assert(A.goods[item],"客户原件或非商品不能交易")
    A.int(n)
    local available,total={},0
    for _,b in ipairs(s.batches) do
        if b.item==item and b.bin==from and (not batch or b.id==batch)
            and (from~="room" or (b.owner=="self" and (not b.expires or b.expires>s.now))) then
            table.insert(available,b)
            total=total+b.n
        end
    end
    assert(total>=n,(batch and "指定批次" or A.goods[item].name).."可用 "..total.." 件，还差 "..(n-total).." 件")
    table.sort(available,function(a,b)
        local x,y=a.expires or math.huge,b.expires or math.huge
        if x==y then return tonumber(a.id:match("%d+$"))<tonumber(b.id:match("%d+$")) end
        return x<y
    end)
    local left,plan=n,{}
    for _,b in ipairs(available) do
        local qty=math.min(left,b.n)
        plan[#plan+1]={batch=b,n=qty}
        left=left-qty
        if left==0 then break end
    end
    return plan
end
local function split(s,b,n,to)
    local part=A.copy(b)
    part.slot,part.hand=nil,nil
    b.n=b.n-n
    b.origin,b.offset=b.origin or b.id,b.offset or 0
    part.origin,part.offset=b.origin,b.offset+b.n
    part.n,part.id,part.bin=n,A.id(s,"批"),to
    table.insert(s.batches,part)
    return part
end
function A.split(s,batch,n)
    local b=assert(A.findBatch(s,batch),"批次已转出")
    assert((b.bin=="room" or b.bin=="locked") and A.int(n)<b.n,"仅可拆分自有堆中的部分物品")
    return split(s,b,n,b.bin).id
end
-- A lock is custody, while the box is a location inside the shared warehouse.
-- Moving the whole stack changes neither batch identity nor reservation status.
function A.transferBox(s,batch,box)
    local b=assert(A.findBatch(s,batch),"批次已转出")
    assert((b.bin=="room" or b.bin=="locked") and b.owner=="self" and T.stock.boxes[box],"无法移至该箱")
    b.box,b.slot=box,nil
end
-- Keep the two carry slots independent. Old saves can have unslotted lots,
-- which can still be put away using the batch list.
function A.hands(s)
    local slots,waiting={},{}
    for _,b in ipairs(s.batches) do
        if b.bin=="hand" then
            if (b.hand==1 or b.hand==2) and not slots[b.hand] then slots[b.hand]=b
            else waiting[#waiting+1]=b end
        end
    end
    for _,b in ipairs(waiting) do
        if not slots[1] then slots[1]=b elseif not slots[2] then slots[2]=b end
    end
    return slots
end
function A.freeHands(s)
    local slots=A.hands(s)
    local o=s.opening
    local held=o and o.rules==4 and ((o.box.carried and 1 or 0)+(o.key and o.key.location=="hand" and 1 or 0)+(o.pump and o.pump.location=="hand" and 1 or 0)) or 0
    return math.max(0,2-(slots[1] and 1 or 0)-(slots[2] and 1 or 0)-(s.carry and 1 or 0)-held)
end
function A.move(s,item,n,from,to,batch)
    A.int(n)
    assert(from~=to,"来源与目标相同")
    if from=="locked" then assert(to=="room","请先解锁本批物资") end
    if to=="hand" then assert(A.count(s,nil,to)+n+(s.carriedUnits or 0)<=C.handCapacity,"手持已满") end
    if usesSpace(to) and not usesSpace(from) then
        assert(A.space(s)>=n,"仓库空间不足")
    end
    local plan=A.preview(s,item,n,from,batch)
    local slots=to=="hand" and A.hands(s)
    if slots then
        assert(#plan<=A.freeHands(s),"双手已占用，请先腾手")
    end
    local moved={}
    for _,part in ipairs(plan) do
        local b,qty=part.batch,part.n
        if qty==b.n then
            if to then b.bin=to moved[#moved+1]=b else b.n=0 end
        else
            if to then moved[#moved+1]=split(s,b,qty,to) else b.n=b.n-qty end
        end
    end
    for i=#s.batches,1,-1 do
        if s.batches[i].n==0 then table.remove(s.batches,i) end
    end
    for _,b in ipairs(moved) do
        local locking=(from=="room" and to=="locked") or (from=="locked" and to=="room")
        if not locking then b.box,b.slot,b.hand=nil,nil,nil end
        if slots then
            b.hand=slots[1] and 2 or 1
            slots[b.hand]=b
        end
    end
    return moved
end
function A.drop(s,id,n,street)
    local b=assert(A.findBatch(s,id),"手持物已转出")
    assert(b.bin=="hand" and b.owner=="self","只能放下手持物")
    local part=A.move(s,b.item,n,"hand",street and "public" or "floor",id)[1]
    if street then part.owner="public" end
    return part.id
end
-- The native bag returns the quantity it actually rejected. Leave that exact
-- remainder on the original pile rather than making a second ground instance.
function A.pickup(s,id,n,street,bag)
    local b=assert(A.findBatch(s,id),"地面批次已消失")
    assert(street and b.bin=="public" and b.owner=="public" or
        not street and b.bin=="floor" and b.owner=="self","无权拾取或已离开该区域")
    assert(A.int(n)<=b.n,"地面余量已变化")
    if bag then
        assert(not s.packOff,"请先装备背包")
        n=n-bag:AddItem(b.item,n)
    else
        if A.freeHands(s)==0 then return 0 end
        n=math.min(n,C.handCapacity-A.count(s,nil,"hand")-(s.carriedUnits or 0))
    end
    if n<=0 then return 0 end
    local part=A.move(s,b.item,n,b.bin,bag and "bag" or "hand",id)[1]
    part.owner="self"
    return n
end
function A.ground(s,street)
    if street then s.awaySince=nil return end
    for i=#s.batches,1,-1 do
        local b=s.batches[i]
        if b.bin=="public" and b.owner=="public" then
            s.awaySince=s.awaySince or s.now
            if s.now-s.awaySince>=T.stock.clearAfter then table.remove(s.batches,i) end
        end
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
    local function ordinary(b)
        return (b.bin=="room" or b.bin=="locked") and b.item~="Scrap" and not b.instance and not b.hidden and
            not (s.source and s.source[b.item]==b.id)
    end
    for _,b in ipairs(s.batches) do
        if ordinary(b) then
            local key=table.concat({b.item,b.owner,b.quality,b.bin,b.box or 1},"/")
            local dest=first[key]
            local limit=A.goods[b.item].stack or T.stock.stack
            if dest then
                local count=math.min(limit-dest.n,b.n)
                dest.n=dest.n+count
                if b.expires and (not dest.expires or b.expires<dest.expires) then dest.expires=b.expires end
                b.n=b.n-count
                if dest.n==limit then first[key]=nil end
            end
            while b.n>limit do split(s,b,limit,b.bin) end
            if b.n>0 and b.n<limit then first[key]=b end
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
            if b.bin:match("^work") or b.bin:match("^feed") then affected[b.bin:sub(5)]=true end
            if s.source and s.source[b.item]==b.id then s.source[b.item]=nil end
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
        history=false,pinned=true,ignored={},taught={},reports={},wakes=0,source={},payouts={},
        online=T.online.opening==0,alerts={},watch={},stockAlerts={},purchase={}}
    for _,item in ipairs(A.keys(C.initial)) do A.add(s,item,C.initial[item]) end
    return s
end
return A
