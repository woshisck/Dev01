local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local M=require("Harbor.Market")
local P=C.market
local O={}
local function current(rows,record)
    for _,entry in ipairs(rows) do if record==entry then return end end
    error("订单已变化，请刷新页面")
end
local function escrow(s,delta,id)
    assert(s.escrow+delta>=0,"托管款不足")
    A.money(s,delta>0 and "预付" or "解冻",-delta,id,false)
    s.escrow=s.escrow+delta
end
local function paySeller(s,o,n,first)
    if o.selling then
        local details={item=o.item,n=o.n,price=o.price,gross=o.n*o.price,order=o.id,net=n}
        if first then A.money(s,"合同首款",n,o.id,true,details)
        else
            details.fee,details.loss,details.first=o.fee,o.loss,o.first
            A.pending(s,o.id,n,details)
        end
    else
        s.escrow=s.escrow-n
        s.merchants.street.cash=s.merchants.street.cash+n
        -- Paid from escrow. Book the actual expense without charging cash again.
        table.insert(s.ledger,{id=o.id,at=s.now,kind="采购交割",delta=-n,balance=A.balance(s),report=true,
            details={item=o.item,n=o.n,price=o.price,order=o.id,escrow=true}})
    end
end
local function lock(s,buy,sell,n)
    local price=buy.seq<sell.seq and buy.price or sell.price
    local gross=n*price
    local first=A.round(gross*P.upfront/100)
    local id=A.id(s,"单")
    local selling=sell.mine
    local o={id=id,item=sell.item,n=n,price=price,first=first,held=gross-first,
        due=s.now+P.delivery,selling=selling,arrived=0,sent=0,status="履约中",trips={},
        bin=selling and id or "inbound"..id,locked=s.now,sellId=sell.id,buyId=buy.id,spread=(buy.price-price)*n}
    if selling then
        A.move(s,o.item,n,sell.id,id)
        s.merchants.street.cash=s.merchants.street.cash+(buy.price-price)*n
    else
        A.add(s,o.item,n,o.bin,100,sell.expires,"street")
        if buy.price>price then escrow(s,-(buy.price-price)*n,id) end
    end
    paySeller(s,o,first,true)
    buy.left,sell.left=buy.left-n,sell.left-n
    table.insert(s.orders,o)
    A.note(s,id.." 成交 "..n.." 件，单价 "..price.." CP","orders",o.id)
end
local function canSell(s)
    for _,o in ipairs(s.orders) do if o.outstanding then return false end end
    return true
end
local function match(s,l)
    -- A standing offer can cross a new street bid after another contract
    -- defaulted. Freeze this direction only, leaving withdrawals and purchases open.
    if not l.mine and l.side=="buy" and not canSell(s) then return end
    local rows={}
    for _,r in ipairs(s.book) do
        if r.mine~=l.mine and r.side~=l.side and r.item==l.item and r.left>0 and r.untilAt>s.now
            and ((l.side=="buy" and r.price<=l.price) or (l.side=="sell" and r.price>=l.price)) then
            table.insert(rows,r)
        end
    end
    table.sort(rows,function(a,b)
        if a.price==b.price then return a.seq<b.seq end
        if l.side=="buy" then return a.price<b.price end
        return a.price>b.price
    end)
    for _,r in ipairs(rows) do
        if l.left==0 then break end
        local n=math.min(l.left,r.left)
        if l.side=="buy" then lock(s,l,r,n) else lock(s,r,l,n) end
    end
end
function O.post(s,side,item,n,price,mine,batch)
    assert(A.open(s) and not s.conflict,"线上渠道暂停")
    assert(side=="buy" or side=="sell","挂单方向错误")
    assert(A.goods[item] and item~="Waste","规格不符")
    A.int(n) A.int(price)
    if mine then
        assert(s.online~=false,"请先开通线上交易")
        if side=="buy" then
            assert(s.cash>=n*price+(s.frozen==0 and C.costs.deposit or 0),"可用余额不足以支付押金与全额预付")
        else
            for _,row in ipairs(A.preview(s,item,n,"room",batch)) do
                assert(row.batch.quality==100,"仅支持标准品质现货，请到街市按实物估价")
            end
            assert(canSell(s),"须先结清违约订单的首款")
        end
    end
    local id=A.id(s,"list")
    local g=A.goods[item]
    local l={id=id,seq=s.serial,side=side,item=item,mine=mine,left=n,price=price,
        untilAt=s.now+P.expiry,expires=g.life and s.now+g.life,posted=s.now,initial=n}
    local m=s.merchants.street
    if mine then
        if side=="buy" then
            if s.frozen==0 then
                A.money(s,"开通押金",-C.costs.deposit,id,false)
                s.frozen=C.costs.deposit
            end
            escrow(s,n*price,id)
        else A.move(s,item,n,"room",id,batch) end
    elseif side=="buy" then
        assert(m.cash>=n*price and m.need[item]>=n,"商户预算或需求不足")
        m.cash=m.cash-n*price
        m.need[item]=m.need[item]-n
    else
        assert(M.standard(m,item)>=n,"商户库存不足")
        m.stock[item]=m.stock[item]-n
    end
    table.insert(s.book,l)
    match(s,l)
    return id
end
function O.amend(s,l,expected,left,price)
    current(s.book,l)
    assert(l.left>0 and l.left==expected and left>=0 and left<=expected and math.type(left)=="integer","余量变化，请重新确认")
    A.int(price)
    local removed=expected-left
    if left>0 and price~=l.price then
        assert(l.mine,"不能代替市场修改价格")
        assert(A.open(s) and not s.conflict and l.untilAt>s.now,"无法改价")
        assert(l.side~="sell" or canSell(s),"须先结清违约订单的首款")
    end
    local m=s.merchants.street
    if l.mine then
        if l.side=="buy" then
            local diff=left*price-expected*l.price
            if diff~=0 then escrow(s,diff,l.id) end
        elseif removed>0 then A.move(s,l.item,removed,l.id,"room") end
    elseif l.side=="buy" then
        m.cash=m.cash+removed*l.price
        m.need[l.item]=m.need[l.item]+removed
    elseif not l.expires or l.expires>s.now then m.stock[l.item]=m.stock[l.item]+removed end
    l.left=left
    if left>0 and price~=l.price then
        s.serial=s.serial+1
        l.price,l.seq=price,s.serial
        match(s,l)
    end
end
function O.closeAccount(s)
    assert(s.frozen>0,"尚未开通")
    for _,l in ipairs(s.book) do assert(not (l.mine and l.side=="buy" and l.left>0),"仍有求购单") end
    for _,o in ipairs(s.orders) do assert(o.selling or o.status~="履约中","仍有合同") end
    A.money(s,"退还押金",s.frozen,nil,false)
    s.frozen=0
end
local function dock(s)
    for _,p in ipairs(s.places) do
        if p.id=="dock" and not p.stowed then return p.x,p.y-1 end
    end
end
local function dispatchWorker(s,w,world)
    local W=require("Harbor.Workshop")
    local cursor={x=w.x,y=w.y}
    local function check(x,y)
        for i=1,C.room.width*C.room.depth do
            local why=W.approach(s,cursor,x,y,world)
            if not why then return end
            assert(why=="前往操作位",why)
        end
        error("码头路线暂时阻断")
    end
    local x,y=dock(s)
    assert(x,"未设置交付点")
    check(C.lane.storeX,C.lane.storeY)
    check(x,y)
end
local function cargoBin(o,id)
    return (o.selling and "cargo" or "inbound")..id
end
local function loadTrip(s,o,trip)
    local left=trip.n
    for _,item in ipairs({o.item,"Waste"}) do
        local n=math.min(left,A.count(s,item,o.bin))
        if n>0 then A.move(s,item,n,o.bin,trip.bin) end
        left=left-n
    end
    assert(left==0,"合同实物数量不足")
    trip.loaded=true
end
local function shiftEnd(s,w)
    return C.shift.to+(w.extra==A.day(s) and (w.overtime or C.shift.extra) or 0)
end
function O.ship(s,o,qty,worker,world)
    current(s.orders,o)
    assert(o.status=="履约中" and (not s.conflict or o.rerouted) and s.now+P.trip<=o.due,"无法按期送达")
    assert(A.int(qty,C.handCapacity)<=o.n-o.sent,"超出可发量")
    if worker then
        local w=assert(s.staff[worker],"员工已离职")
        local off=shiftEnd(s,w)
        assert(w.carry and w.limit>=qty*o.price and not w.busy and not w.haul and not w.activeTask
            and (w.main=="carry" or w.second=="carry" and w.secondary~=false) and not w.suspended
            and A.between(s.now,C.shift.from,off) and s.now%1440+P.trip<=off,"搬运授权、班次或额度不足")
        dispatchWorker(s,w,world)
        w.busy=o.id
    elseif o.selling then
        assert(not s.carry and not s.playerTask and A.freeHands(s)>0 and
            A.count(s,nil,"hand")+qty<=C.handCapacity,"需要一只空手和足够运力，请先放下物品或结束手头工作")
        s.carry,s.carriedUnits=o.id,qty
    end
    local id=A.id(s,"运")
    local trip={id=id,n=qty,worker=worker,eta=s.now+P.trip,bin=cargoBin(o,id)}
    if not worker then loadTrip(s,o,trip) end
    table.insert(o.trips,trip)
    o.sent=o.sent+qty
    return id
end

-- Inspection records identify the shipment and event, never a fresh stack of
-- the same SKU. A spoiled item cannot be damaged again.
function O.damage(s,o,tripId,n,id)
    current(s.orders,o)
    assert(id and o.status=="履约中","订单已结束")
    o.damage=o.damage or {}
    if o.damage[id] then return false end
    for _,trip in ipairs(o.trips) do
        if trip.id==tripId then
            assert(trip.loaded and not trip.done,"货物不在途中")
            A.move(s,o.item,n,trip.bin,nil)
            A.add(s,"Waste",n,trip.bin,0,nil,o.selling and "self" or "street")
            trip.damage=(trip.damage or 0)+n
            o.damage[id]=n
            return true
        end
    end
    error("运单已失效")
end
local function unload(s,o,t,arrived)
    if t.bin then
        for _,b in ipairs(s.batches) do
            if b.bin==t.bin then b.bin=o.bin end
        end
    end
    local w=s.staff[t.worker]
    if w and w.busy==o.id then w.busy=nil end
    if not t.worker and s.carry==o.id then s.carry,s.carriedUnits=nil,nil end
    t.done=true
    if arrived then o.arrived=o.arrived+t.n else t.returned=true end
end
function O.reroute(s,o)
    current(s.orders,o)
    assert(o.status=="履约中" and s.conflict and s.passage and not o.rerouted and o.arrived<o.n,
        "未取得通行权或已无需改道")
    local eta=o.sent<o.n and s.now+P.trip or s.now
    for _,trip in ipairs(o.trips) do if not trip.done then eta=math.max(eta,trip.eta) end end
    assert(eta<=o.due,"预计来不及到达")
    A.money(s,"改道",-C.costs.reroute,o.id)
    o.rerouted=true
end
function O.accept(s,o)
    current(s.orders,o)
    assert(o.status=="履约中" and o.arrived==o.n,"整单尚未到齐")
    local good=A.count(s,o.item,o.bin)
    local lost=o.n-good
    local fee=math.min(o.held,A.round(good*o.price*P.commission/100))
    local loss=math.min(o.held-fee,lost*o.price)
    local standard=0
    assert(o.selling or A.space(s)>=good,"仓库空间不足，请腾出容量后验收")
    for _,b in ipairs(s.batches) do
        if b.bin==o.bin and b.item==o.item then
            if A.condition(s,b)==100 and b.quality==100 then standard=standard+b.n end
            if o.selling then M.receive(s.merchants.street,b,b.n) else b.owner="self" end
        end
    end
    if o.selling then
        if good>0 then A.move(s,o.item,good,o.bin,nil) end
        s.merchants.street.cash=s.merchants.street.cash+loss
        A.release(s,o.bin)
    else
        if good>0 then
            A.move(s,o.item,good,o.bin,"room")
            M.recordPurchase(s,o.item,good,o.price)
        end
        if lost>0 then A.move(s,"Waste",lost,o.bin,nil) end
        if loss>0 then escrow(s,-loss,o.id) end
        s.escrow=s.escrow-fee
        if fee>0 then table.insert(s.ledger,{id=o.id,at=s.now,kind="订单佣金",delta=-fee,balance=A.balance(s),report=true,
            details={order=o.id,escrow=true}}) end
    end
    o.fee,o.loss,o.lost,o.accepted=fee,loss,lost,s.now
    paySeller(s,o,o.held-fee-loss,false)
    if lost>0 then s.trust=s.trust-1 end
    M.sample(s,o.id,o.item,standard,o.price,o.selling and "street" or "player",o.selling and "player" or "street")
    o.held,o.status=0,"已验收"
    local people=package.loaded["Harbor.People"]
    if o.selling and people and people.record then
        people.record(s,6,lost>0 and "运输货损" or "按期交付",lost>0 and -1 or 1,o.id.."/验收","商会")
    end
    A.note(s,o.id.." 已验收 · 损耗 "..lost.." 件 · 佣金 "..fee.." CP","orders",o.id)
end
local function resumeSales(s)
    if not s.resumeSales or not A.open(s) or s.conflict then return end
    s.resumeSales=nil
    for _,l in ipairs(s.book) do
        if not l.mine and l.side=="buy" and l.left>0 and l.untilAt>s.now then match(s,l) end
    end
end
-- A seller cannot repeatedly take an advance, time out, and relist the same
-- stock. Return the advance exactly once, separately from the escrow refund.
function O.returnAdvance(s,o)
    current(s.orders,o)
    assert(o.outstanding and o.selling,"无需返还首款")
    A.money(s,"违约返还首款",-o.outstanding,o.id)
    s.merchants.street.cash=s.merchants.street.cash+o.outstanding
    o.recovered,o.outstanding=o.outstanding,nil
    A.release(s,o.bin)
    if o.status=="超时关闭" and canSell(s) then
        s.resumeSales=true
        resumeSales(s)
    end
end
function O.default(s,o)
    current(s.orders,o)
    assert(o.status=="履约中" and s.now>o.due and o.arrived<o.n,"尚未违约或订单已结束")
    for _,trip in ipairs(o.trips) do if not trip.done then unload(s,o,trip,false) end end
    local m=s.merchants.street
    if o.selling then
        m.cash=m.cash+o.held
        o.outstanding=o.first
        if s.cash>=o.first then O.returnAdvance(s,o) end
    else
        escrow(s,-o.held,o.id)
        local partial=math.min(m.cash,o.first)
        m.cash=m.cash-partial
        o.recovered=partial
        A.money(s,"追回首款",partial,o.id)
        if partial<o.first then o.toRecover=o.first-partial end
        for i=#s.batches,1,-1 do
            local b=s.batches[i]
            if b.bin==o.bin then
                if b.item==o.item then M.receive(m,b,b.n) end
                table.remove(s.batches,i)
            end
        end
    end
    o.refund,o.held,o.status=o.held,0,"超时关闭"
    local people=package.loaded["Harbor.People"]
    if o.selling and people and people.record then people.record(s,6,"卖方交货超时",-3,o.id.."/违约","商会") end
    s.trust=s.trust-1
    A.note(s,o.id.." 超时，退回托管 "..o.refund.." CP，"..(o.outstanding and "返还首款后可解锁物资" or "首款单列"),"orders",o.id)
end

local function advanceTrip(s,o,trip,world)
    if s.conflict and not o.rerouted then
        trip.eta=trip.eta+1
        trip.reason="通道封锁"
        return
    end
    if trip.worker and trip.bin then
        local W=require("Harbor.Workshop")
        local w=s.staff[trip.worker]
        -- Day.minute has already advanced the clock. The last minute of
        -- the shift, e.g. 17:59 to 18:00, still includes the final handoff.
        if not w or w.suspended or not A.between(s.now-1,C.shift.from,shiftEnd(s,w)) then
            trip.reason="等待原员工到岗"
            return
        end
        local x,y=dock(s)
        if not x then trip.reason="等待交付点恢复" return end
        if not trip.loaded then
            trip.reason=W.approach(s,w,C.lane.storeX,C.lane.storeY,world)
            if not trip.reason then loadTrip(s,o,trip) end
            return
        end
        trip.reason=W.approach(s,w,x,y,world)
        if trip.reason then return end
    end
    trip.reason=nil
    if trip.eta<=s.now then unload(s,o,trip,true) end
end
local function weekly(s)
    if s.now%10080==0 then
        local index=s.now//10080
        if s.weekly and s.weekly[index] then return end
        local income,expense=A.report(s,index)
        local pending=0
        for _,n in pairs(s.pending) do pending=pending+n end
        s.weekly=s.weekly or {}
        s.weekly[index]={income=income,expense=expense,pending=pending}
        A.note(s,string.format("第 %d 周 · 净收支 %.2f CP · 待领 %d CP",index,income-expense,pending),"wallet")
    end
end
function O.tick(s,world)
    M.expire(s)
    if world and world.IsHarborStreet then A.ground(s,world:IsHarborStreet()) end
    weekly(s)
    for item,row in pairs(s.stockAlerts or {}) do
        local low=A.count(s,item,"room")<row.n
        if low and not row.low then A.note(s,A.goods[item].name.." 库存低于 "..row.n.." 件","inventory",nil,item) end
        row.low=low
    end
    for _,l in ipairs(s.book) do
        if l.mine and l.side=="sell" and l.left>0 then
            local n=A.count(s,l.item,l.id)
            if n<l.left then
                l.spoiled=(l.spoiled or 0)+l.left-n
                A.note(s,l.id.." 未售腐坏 "..(l.left-n).." 件","orders")
            end
            l.left=n
        end
        if l.left>0 and (l.untilAt<=s.now or (not l.mine and l.side=="sell" and l.expires and l.expires<=s.now)) then
            O.amend(s,l,l.left,0,l.price)
        end
    end
    resumeSales(s)
    for _,l in ipairs(s.stalls) do
        if l.left>0 then
            local n=A.count(s,l.item,l.id)
            if n<l.left then
                l.spoiled=(l.spoiled or 0)+l.left-n
                A.note(s,l.id.." 余货腐坏 "..(l.left-n).." 件","stall")
            end
            l.left=n
        end
        if l.request and (l.request.deadline<=s.now or l.request.n>l.left or not A.open(s)) then
            l.request=nil
            A.note(s,"摊位请示已失效","stall")
        end
        if l.lease and l.lease<=s.now and l.left>0 then
            A.release(s,l.id)
            l.left,l.active=0,false
            A.note(s,"摊位租期结束，余货已退回","stall")
        end
    end
    for _,o in ipairs(s.orders) do
        if o.status=="履约中" then
            for _,trip in ipairs(o.trips) do
                if not trip.done then advanceTrip(s,o,trip,world) end
            end
            if s.now>o.due and o.arrived<o.n then O.default(s,o)
            elseif o.sent<o.n and not o.selling and (not s.conflict or o.rerouted) and s.now+P.trip<=o.due
                and o.sent==o.arrived then O.ship(s,o,math.min(C.handCapacity,o.n-o.sent)) end
        elseif o.toRecover and s.merchants.street.cash>=o.toRecover then
            s.merchants.street.cash=s.merchants.street.cash-o.toRecover
            o.recovered=o.recovered+o.toRecover
            A.money(s,"追回首款",o.toRecover,o.id)
            o.toRecover=nil
        end
    end
end
-- One market maker uses the same inventory and cash as the street trade counter.
function O.liquidity(s)
    if not A.open(s) or s.conflict then return end
    local m=s.merchants.street
    for _,g in ipairs(C.goods) do
        local k=g.id
        if k~="Waste" then
            for _,side in ipairs({"buy","sell"}) do
                local live=false
                for _,l in ipairs(s.book) do
                    if not l.mine and l.item==k and l.side==side and l.left>0 then live=true break end
                end
                local price=M.price(s,"street",k,side=="sell",100,true)
                local qty=side=="sell" and M.standard(m,k) or math.min(m.need[k],m.cash//price)
                if qty>0 and not live then O.post(s,side,k,math.min(5,qty),price,false) end
            end
        end
    end
end
return O
