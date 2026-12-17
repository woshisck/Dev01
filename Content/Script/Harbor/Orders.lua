local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local M=require("Harbor.Market")
local P=C.market
local O={}
local function escrow(s,delta,id)
    A.money(s,delta>0 and "预付" or "解冻",-delta,id,false)
    s.escrow=s.escrow+delta
end
local function paySeller(s,o,n,first)
    if o.selling then
        if first then A.money(s,"合同首款",n,o.id) else A.pending(s,o.id,n) end
    else
        s.escrow=s.escrow-n
        s.merchants.street.cash=s.merchants.street.cash+n
        -- Paid from escrow. Book the actual expense without charging cash again.
        table.insert(s.ledger,{id=o.id,at=s.now,kind="采购交割",delta=-n,balance=s.cash,report=true})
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
        bin=selling and id or "inbound"..id}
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
    A.note(s,id.." 成交 "..n.." 件，单价 "..price.." CP")
end
local function match(s,l)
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
    local id=A.id(s,"list")
    local g=A.goods[item]
    local l={id=id,seq=s.serial,side=side,item=item,mine=mine,left=n,price=price,
        untilAt=s.now+P.expiry,expires=g.life and s.now+g.life}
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
        assert(m.stock[item]>=n,"商户库存不足")
        m.stock[item]=m.stock[item]-n
    end
    table.insert(s.book,l)
    match(s,l)
    return id
end
function O.amend(s,l,expected,left,price)
    assert(l.left>0 and l.left==expected and left>=0 and left<=expected and math.type(left)=="integer","余量变化，请重新确认")
    A.int(price)
    local removed=expected-left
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
        assert(A.open(s) and not s.conflict,"无法改价")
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
function O.ship(s,o,qty,worker)
    assert(o.status=="履约中" and (not s.conflict or o.rerouted) and s.now+P.trip<=o.due,"无法按期送达")
    assert(A.int(qty,C.handCapacity)<=o.n-o.sent,"超出可发量")
    if worker then
        local w=assert(s.staff[worker],"员工已离职")
        assert(w.carry and w.limit>=qty*o.price and not w.busy and not w.haul and not w.activeTask
            and (w.main=="carry" or w.second=="carry") and not w.suspended
            and A.between(s.now,C.shift.from,C.shift.to+(w.extra==A.day(s) and C.shift.extra or 0)),"搬运授权、班次或额度不足")
        w.busy=o.id
    elseif o.selling then
        assert(not s.carry and not s.playerTask and A.count(s,nil,"hand")+qty<=C.handCapacity,"手持空间不足或正在忙")
        s.carry=o.id
    end
    local id=A.id(s,"运")
    table.insert(o.trips,{id=id,n=qty,worker=worker,eta=s.now+P.trip})
    o.sent=o.sent+qty
end
function O.accept(s,o)
    assert(o.status=="履约中" and o.arrived==o.n,"整单尚未到齐")
    local good=A.count(s,o.item,o.bin)
    local lost=o.n-good
    local fee=math.min(o.held,A.round(good*o.price*P.commission/100))
    local loss=math.min(o.held-fee,lost*o.price)
    if o.selling then
        if good>0 then A.move(s,o.item,good,o.bin,nil) end
        s.merchants.street.stock[o.item]=s.merchants.street.stock[o.item]+good
        s.merchants.street.cash=s.merchants.street.cash+loss
        A.release(s,o.bin)
    else
        if good>0 then A.move(s,o.item,good,o.bin,"room") end
        for _,b in ipairs(s.batches) do if b.bin=="room" and b.owner=="street" then b.owner="self" end end
        if lost>0 then A.move(s,"Waste",lost,o.bin,nil) end
        if loss>0 then escrow(s,-loss,o.id) end
        s.escrow=s.escrow-fee
        if fee>0 then table.insert(s.ledger,{id=o.id,at=s.now,kind="订单佣金",delta=-fee,balance=s.cash,report=true}) end
    end
    paySeller(s,o,o.held-fee-loss,false)
    if lost>0 then s.trust=s.trust-1 end
    M.sample(s,o.id,o.item,good,o.price,o.selling and "street" or "player",o.selling and "player" or "street")
    o.held,o.status,o.fee,o.loss=0,"已验收",fee,loss
end
function O.default(s,o)
    assert(o.status=="履约中","订单已结束")
    if o.selling then
        s.merchants.street.cash=s.merchants.street.cash+o.held
        A.release(s,o.bin)
    else
        escrow(s,-o.held,o.id)
        local stock=s.merchants.street.stock
        stock[o.item]=stock[o.item]+A.count(s,o.item,o.bin)
        for i=#s.batches,1,-1 do
            if s.batches[i].bin==o.bin then table.remove(s.batches,i) end
        end
    end
    o.refund,o.held,o.status=o.held,0,"超时关闭"
    s.trust=s.trust-1
    A.note(s,o.id.." 超时，退还剩余托管款 "..o.refund.." CP，首款单列")
end
function O.tick(s)
    for _,l in ipairs(s.book) do
        if l.mine and l.side=="sell" then l.left=A.count(s,l.item,l.id) end
        if l.left>0 and (l.untilAt<=s.now or (not l.mine and l.side=="sell" and l.expires and l.expires<=s.now)) then
            O.amend(s,l,l.left,0,l.price)
        end
    end
    for _,l in ipairs(s.stalls) do
        if l.left>0 then l.left=A.count(s,l.item,l.id) end
        if l.request and l.request.deadline<=s.now then l.request=nil end
    end
    for _,o in ipairs(s.orders) do
        if o.status=="履约中" then
            for _,trip in ipairs(o.trips) do
                if not trip.done and trip.eta<=s.now then
                    trip.done=true
                    o.arrived=o.arrived+trip.n
                    local w=s.staff[trip.worker]
                    if w and w.busy==o.id then w.busy=nil end
                    if not trip.worker and s.carry==o.id then s.carry=nil end
                end
            end
            if s.now>o.due and o.arrived<o.n then O.default(s,o)
            elseif o.sent<o.n and not o.selling and (not s.conflict or o.rerouted) and s.now+P.trip<=o.due
                and (o.sent==o.arrived) then O.ship(s,o,math.min(C.handCapacity,o.n-o.sent)) end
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
                local qty=side=="sell" and m.stock[k] or math.min(m.need[k],m.cash//price)
                if qty>0 and not live then O.post(s,side,k,math.min(5,qty),price,false) end
            end
        end
    end
end
return O
