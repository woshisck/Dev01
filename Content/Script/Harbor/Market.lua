local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local T=require("Harbor.TradeConfig")
local People=require("Harbor.People")
local P=C.market
local M={}

local function customerId(id)
    if type(id)~="string" then return end
    local i=tonumber(id:match("^npc(%d+)$"))
    if i and id=="npc"..i and People.rules.roster[i] and People.rules.roster[i].kind=="customer" then return i end
end
local function cashTarget(id)
    if customerId(id) then return T.customers.budget end
    return id:match("^npc") and T.privateTrade.budget or P.merchantCash
end
local function template(id,g)
    if id=="official" then return g.stock,g.need end
    -- New supplies belong to the official counter, not the legacy NPC order book.
    if g.shelf then return 0,customerId(id) and g.meal=="Food" and T.customers.need or 0 end
    if id=="street" then return math.min(P.vendorCap,g.stock),g.need end
    if id=="black" then return 0,g.need end
    return math.min(T.privateTrade.stock,g.stock),math.min(customerId(id) and T.customers.need or T.privateTrade.need,g.need)
end
local function merchant(id)
    local m={cash=cashTarget(id),stock={},need={},lots={}}
    for _,g in ipairs(C.goods) do m.stock[g.id],m.need[g.id]=template(id,g) end
    return m
end
function M.init(s)
    s.merchants={}
    for _,id in ipairs({"official","street","black"}) do s.merchants[id]=merchant(id) end
    for i=7,12 do s.merchants["npc"..i]=merchant("npc"..i) end
    for _,g in ipairs(C.goods) do
        s.quotes[g.id]={q=g.base,ref=g.base,history={},window={},pressure=0}
    end
    s.revision=1
end
-- Restore only missing fields from pre-catalogue saves. Never replenish used
-- stock or replace any historical quote during a load.
function M.restoreCargo(s)
    for _,g in ipairs(require("Harbor.Cargo").goods) do
        local k=g.id
        if not s.quotes[k] then s.quotes[k]={q=g.base,ref=g.base,history={},window={},pressure=0} end
        for id,m in pairs(s.merchants) do
            local stock,need=template(id,g)
            if m.stock[k]==nil then m.stock[k]=stock end
            if m.need[k]==nil then m.need[k]=need end
        end
    end
end
function M.contact(s,number)
    assert(math.type(number)=="integer" and number>=7 and number<=12,"联系人已离开")
    local id="npc"..number
    if not s.merchants[id] then s.merchants[id]=merchant(id) end
    return id
end
local function reserved(s,id)
    local held,stock,need=0,{},{}
    if id=="street" then
        for _,l in ipairs(s.book) do
            if not l.mine and l.left>0 then
                local target=l.side=="buy" and need or stock
                target[l.item]=(target[l.item] or 0)+l.left
                if l.side=="buy" then held=held+l.left*l.price end
            end
        end
        for _,o in ipairs(s.orders) do
            if o.selling and o.status=="履约中" then
                need[o.item]=(need[o.item] or 0)+o.n
                held=held+o.held
            end
        end
    end
    return held,stock,need
end
function M.restock(s,release)
    if s.now%1440<P.restockAt then return end
    local delayed=s.lateShipment and s.now<s.lateShipment and not release
    local day=A.day(s)
    local changed=false
    for _,id in ipairs(A.keys(s.merchants)) do
        local m=s.merchants[id]
        if m.deliveryDay~=day and not (delayed and id==T.delayedRoute) then
            local held,stock,need=reserved(s,id)
            local budget=cashTarget(id)
            m.cash=math.max(m.cash,budget-held)
            for _,g in ipairs(C.goods) do
                local target,want=template(id,g)
                if s.tide and (g.id=="RawWater" or g.id=="Minnow") then target=target//2 end
                m.stock[g.id]=math.max(m.stock[g.id],target-(stock[g.id] or 0))
                -- Unsold personal purchases are still on hand after the daily
                -- cash refill. Only their consumption restores this shortfall.
                local heldItems=customerId(id) and (m.stock[g.id]-target) or 0
                m.need[g.id]=math.max(0,want-(need[g.id] or 0)-heldItems)
            end
            for key in pairs(s.offers or {}) do
                if key:sub(1,#id+1)==id.."/" then s.offers[key]=nil end
            end
            changed,m.deliveryDay=true,day
        end
    end
    if changed then s.revision=s.revision+1 end
    if not delayed then
        if changed then s.lastDelivery=s.now end
        s.lateShipment=nil
    end
end

-- Standard supplier stock is released fresh. Resale lots keep their original expiry
-- and grade even when another customer buys them back from the same counter.
function M.standard(m,item)
    local stock=m.stock[item]
    for _,b in ipairs(m.lots or {}) do if b.item==item then stock=stock-b.n end end
    return stock
end
function M.receive(m,b,n)
    m.stock[b.item]=m.stock[b.item]+n
    if b.expires or b.quality~=100 or b.instance or b.hidden or b.item=="Scrap" then
        m.lots=m.lots or {}
        local copy=A.copy(b)
        m.serial=(m.serial or 0)+1
        copy.id="售批"..m.serial
        copy.origin,copy.offset=b.origin or b.id,(b.offset or 0)+b.n-n
        copy.bin,copy.owner,copy.n=nil,nil,n
        table.insert(m.lots,copy)
        table.sort(m.lots,function(a,b)
            if a.expires==b.expires then return a.id<b.id end
            return (a.expires or math.huge)<(b.expires or math.huge)
        end)
    end
end
local function buyFromPlayer(s,id,m,b,n)
    if customerId(id) then
        local k=b.item
        local base=template(id,A.goods[k])
        m.lastUse=m.lastUse or {}
        if m.stock[k]<=base or not m.lastUse[k] then m.lastUse[k]=s.now end
    end
    M.receive(m,b,n)
    m.need[b.item]=m.need[b.item]-n
end
local function consume(m,item,n)
    m.stock[item]=m.stock[item]-n
    local lots=m.lots or {}
    for _,b in ipairs(lots) do
        if b.item==item then
            local qty=math.min(n,b.n)
            b.n,n=b.n-qty,n-qty
            if n==0 then break end
        end
    end
    for i=#lots,1,-1 do if lots[i].n==0 then table.remove(lots,i) end end
end
local function consumePurchases(s)
    for _,id in ipairs(A.keys(s.merchants)) do
        if customerId(id) then
            local m=s.merchants[id]
            m.lastUse=m.lastUse or {}
            for _,g in ipairs(C.goods) do
                local k=g.id
                local base,target=template(id,g)
                local rate=T.customers.consumption[k] or T.customers.interval
                local elapsed=s.now-(m.lastUse[k] or s.now)
                local n=math.min(m.stock[k]-base,elapsed//rate)
                if n>0 then
                    consume(m,k,n)
                    m.need[k]=math.min(target,m.need[k]+n)
                end
                if m.stock[k]<=base then m.lastUse[k]=nil
                elseif not m.lastUse[k] then m.lastUse[k]=s.now
                elseif n>0 then m.lastUse[k]=s.now-elapsed%rate end
            end
        end
    end
end
function M.expire(s)
    for id,m in pairs(s.merchants) do
        for i=#(m.lots or {}),1,-1 do
            local b=m.lots[i]
            if b.expires and b.expires<=s.now then
                m.stock[b.item]=m.stock[b.item]-b.n
                if customerId(id) then
                    local _,target=template(id,A.goods[b.item])
                    m.need[b.item]=math.min(target,m.need[b.item]+b.n)
                end
                table.remove(m.lots,i)
                s.revision=s.revision+1
            end
        end
    end
end
function M.sample(s,id,item,n,price,buyer,seller,standard)
    if not id or s.samples[id] then return end
    local why
    if not buyer or not seller or seller==buyer then why="交易主体无效"
    elseif math.type(n)~="integer" or n<=0 or math.type(price)~="integer" or price<=0 then why="无有效交割量或单价"
    elseif standard==false then why="特殊渠道、状态折价或非标品" end
    local row={at=s.now,item=item,n=n,price=price,buyer=buyer,seller=seller,id=id}
    if why then
        if s.debug then
            s.excluded=s.excluded or {}
            row.reason=why
            s.excluded[id]=row
        end
        return
    end
    if s.excluded then s.excluded[id]=nil end
    s.samples[id]=row
    table.insert(s.quotes[item].window,row)
end
function M.value(base,ref,q,demand,supply)
    local x=(demand-supply)/math.max(1,demand+supply)
    local target=((1-P.refWeight)*base+P.refWeight*ref)*(1+P.demandWeight*x)
    return math.max(1,A.round(q+P.smoothing*(target-q))),x
end
local function publish(q,now,x)
    local rows=q.window
    q.window={}
    local total,buyers,sellers=0,{},{}
    for _,r in ipairs(rows) do
        total=total+r.n
        buyers[r.buyer],sellers[r.seller]=true,true
    end
    q.volume,q.median,q.alpha=total,nil,0
    local t=T.samples
    if #rows<t.minTrades or total<t.minUnits or #A.keys(buyers)<t.minBuyers or #A.keys(sellers)<t.minSellers then return end
    table.sort(rows,function(a,b) return a.price<b.price end)
    local sum=0
    for _,r in ipairs(rows) do
        sum=sum+r.n
        if sum*2>=total then
            local diff=r.price-q.ref
            local shock=math.abs(x)>=P.shock and math.abs(q.pressure)>=P.shock and x*q.pressure>0 and diff*x>0
            q.median,q.alpha=r.price,shock and t.fast or t.slow
            q.ref=A.round(q.ref+diff*q.alpha)
            table.insert(q.history,{at=now,price=q.ref,volume=total,median=r.price})
            return
        end
    end
end
function M.aggregate(s)
    local rows={}
    for _,g in ipairs(C.goods) do rows[g.id]={demand=0,supply=0} end
    -- A counter has one wallet across products. Allocate by requested value; escrow
    -- and goods already booked online have been removed from its direct stock.
    for _,id in ipairs({"official","street"}) do
        if id=="official" or not s.conflict then
            local m=s.merchants[id]
            local total,need=0,{}
            for _,g in ipairs(C.goods) do
                local k=g.id
                -- Fixed-price shelf orders draw cash only on actual sale.
                -- They must not dilute the old simulated demand for food or tools.
                need[k]=g.shelf and 0 or m.need[k]+(m.used and m.used[k] or 0)
                if s.tide and k=="CleanWater" then need[k]=need[k]+g.need*s.tide end
                total=total+need[k]*s.quotes[k].q
            end
            for _,g in ipairs(C.goods) do
                local k=g.id
                local row=rows[k]
                row.supply=row.supply+M.standard(m,k)
                for _,b in ipairs(m.lots or {}) do
                    if b.item==k and b.quality==100 and A.condition(s,b)==100 then row.supply=row.supply+b.n end
                end
                row.demand=row.demand+math.min(need[k],(need[k]*m.cash)//math.max(1,total))
            end
        end
    end
    for _,l in ipairs(s.book) do
        if l.left>0 and not s.conflict and l.untilAt>s.now then
            local row=rows[l.item]
            if l.side=="sell" then row.supply=row.supply+l.left else row.demand=row.demand+l.left end
        end
    end
    for _,l in ipairs(s.stalls) do
        if l.active and l.left>0 and l.available~=false and (not l.consign or not s.conflict) then
            local row=rows[l.item]
            row.supply=row.supply+l.left
        end
    end
    return rows
end
function M.threshold(s,item,up)
    local saved=s.alerts and s.alerts[item]
    if not saved then return end
    if saved.price then return saved.up==up and saved.price or nil end
    return saved[up and "up" or "down"]
end
function M.setThreshold(s,item,up,price)
    assert(s.history and s.quotes[item],"请先开通行情服务")
    if price then A.int(price,99999) end
    local pair={up=M.threshold(s,item,true),down=M.threshold(s,item,false)}
    pair[up and "up" or "down"]=price
    s.alerts=s.alerts or {}
    s.alerts[item]=next(pair) and pair or nil
end
function M.refresh(s,rows)
    if not A.open(s) or s.lastTick==s.now then return end
    s.lastTick=s.now
    for _,item in ipairs(A.keys(rows)) do
        local q=s.quotes[item]
        local old=q.ref
        local demand,supply=rows[item].demand,rows[item].supply
        local nextQ,x=M.value(A.goods[item].base,q.ref,q.q,demand,supply)
        publish(q,s.now,x)
        q.q,q.pressure,q.demand,q.supply=nextQ,x,demand,supply
        local up=q.ref>old
        local threshold=M.threshold(s,item,up)
        if s.history and threshold and (up and old<threshold and q.ref>=threshold or
            not up and old>threshold and q.ref<=threshold) then
            A.note(s,A.goods[item].name..(up and " 上穿 " or " 下穿 ")..threshold.." CP","market",nil,item)
        end
    end
    s.revision=s.revision+1
end
function M.tick(s)
    if not A.open(s) or s.lastTick==s.now then return end
    consumePurchases(s)
    for _,g in ipairs(C.goods) do
        local k=g.id
        for _,id in ipairs({"official","street"}) do
            if id=="official" or not s.conflict then
                local m=s.merchants[id]
                m.used=m.used or {}
                -- Do not drain the new shelf before the street opens or advance
                -- the seeded visitor stream for each extra line in the catalogue.
                local usage=g.shelf and 0 or A.draw(s,3)-1
                if s.tide and (k=="RawWater" or k=="Minnow") then usage=usage+s.tide end
                local floor=0
                if id=="official" and s.opening and s.opening.rules==4 then
                    floor=require("Harbor.OpeningPlan").shopReserve[k] or 0
                end
                m.used[k]=math.min(math.max(0,m.stock[k]-floor),usage)
                consume(m,k,m.used[k])
            end
        end
    end
    M.refresh(s,M.aggregate(s))
end
function M.price(s,channel,item,buy,quality,proxy,condition)
    local g,q=A.goods[item],s.quotes[item]
    local factor=(quality or 100)*(condition or 100)/10000
    if channel=="official" and s.opening and s.opening.rules==4 then
        local prices=require("Harbor.OpeningPlan").shopPrices[item]
        if prices then return math.max(1,A.round(prices[buy and 1 or 2]*factor)) end
    end
    if channel=="official" then return A.round((buy and g.ask or g.bid)*factor) end
    if channel=="black" then return buy and 0 or A.round(q.ref*factor*P.buyout/100) end
    local loss=(not buy and s.tired and not proxy) and C.day.sellLoss or 0
    if loss>=100 then return 0 end
    return math.max(1,A.round(q.q*factor*(100+(buy and P.spread or -P.spread))*(100-loss)/10000))
end
local function eligible(s,channel)
    assert(A.open(s),"已休市，可先看行情")
    assert(channel=="official" or not s.conflict,"渠道暂时中断")
    assert(channel~="black" or s.permit,"缺少黑市准入")
end
local function itemsForSale(s,channel,k,n,batch)
    local m=s.merchants[channel]
    local plan={}
    for _,b in ipairs(m.lots or {}) do
        if b.item==k and n>0 then
            local qty=math.min(n,b.n)
            plan[#plan+1]={batch=b,n=qty}
            n=n-qty
        end
    end
    if n>0 then plan[#plan+1]={n=n} end
    return plan
end
function M.unit(s,channel,k,incoming,batch,proxy)
    local b
    if incoming then b=itemsForSale(s,channel,k,1)[1].batch
    elseif A.count(s,k,"room",batch)>0 then b=A.preview(s,k,1,"room",batch)[1].batch end
    return M.price(s,channel,k,incoming,b and b.quality,proxy,b and A.condition(s,b)),b
end
local function onShift(s,w)
    return w and not w.suspended and A.between(s.now,C.shift.from,C.shift.to+
        (w.extra==A.day(s) and (w.overtime or C.shift.extra) or 0))
end
local function quota(w,cost,income,fee)
    local spend=cost+fee
    return spend<=w.limit and income<=w.limit
end
local function proxyCheck(s,d)
    if not d.proxy then return end
    local w=s.staff[d.proxy]
    assert(w and w.contract==d.contract and onShift(s,w) and not w.busy and not w.haul and not w.activeTask,
        "员工离岗、合同变化或正在执行其他任务")
    assert(w.trade and quota(w,d.cost,d.income,d.fee),"超出含费代理额度")
    for _,l in ipairs(d.lines) do
        assert(l.buy or l.price>=(w.floor or 0),"低于员工授权底价")
    end
end
function M.quote(s,channel,buy,sell,haggle,proxy,batches)
    local m=assert(s.merchants[channel],"商家不存在")
    local worker=s.staff[proxy]
    local d={channel=channel,rev=s.revision,buy=A.copy(buy),sell=A.copy(sell),lines={},
        cost=0,income=0,haggle=haggle,proxy=proxy,contract=worker and worker.contract,batches=A.copy(batches or {})}
    local key={channel}
    local original=0
    for _,side in ipairs({"buy","sell"}) do
        for _,item in ipairs(A.keys(d[side])) do
            local n=A.int(d[side][item])
            local incoming=side=="buy"
            local batch=d.batches[item]
            assert(not (buy[item] and sell[item]),"同一物品请合并数量")
            assert(m.stock[item] and item~="Waste","商家不接受该货物")
            assert(not incoming or not A.goods[item].sellOnly,"商行只收购这件货物")
            if incoming then assert(m.stock[item]>=n,"商家仅余 "..m.stock[item].." 件，减少数量后重试") end
            key[#key+1]=side..item..n
            local plan=incoming and itemsForSale(s,channel,item,n) or A.preview(s,item,n,"room",batch)
            for _,part in ipairs(plan) do
                local b=part.batch
                local quality,condition=b and b.quality or 100,b and A.condition(s,b) or 100
                local price=M.price(s,channel,item,incoming,quality,proxy,condition)
                assert(price>0 or (not incoming and channel=="official" and item=="FishScale"),"商家不接受该货物")
                original=original+price*part.n
                if haggle then
                    local pct=T.negotiation.maxPercent
                    price=math.max(1,A.round(price*(100+(incoming and -pct or pct))/100))
                end
                local amount=incoming and "cost" or "income"
                d[amount]=d[amount]+price*part.n
                d.lines[#d.lines+1]={item=item,n=part.n,price=price,buy=incoming,batch=b and b.id,
                    standard=quality==100 and condition==100 and channel~="black",quality=quality,expires=b and b.expires}
            end
        end
    end
    assert(#d.lines>0,"请先选择货物")
    d.key=table.concat(key,"/")
    d.special=(channel=="street" or channel:match("^npc")~=nil) and original>=P.special
    if haggle then assert(d.special,"普通小额按现价结算") end
    d.fee=A.round((d.cost+d.income)*P.fee/100)
    d.net=d.cost-d.income+d.fee
    return d
end
-- One decision per merchant and cart in a stock period. Closing a panel never
-- rerolls the answer, even after a refusal or a timeout.
function M.offer(s,d)
    eligible(s,d.channel)
    assert(d.special and d.rev==s.revision and not d.haggle,"只能对有效特殊报价申请一次再报")
    s.offers=s.offers or {}
    assert(not s.offers[d.key],"最终答复已给出")
    local final=M.quote(s,d.channel,d.buy,d.sell,true,d.proxy,d.batches)
    proxyCheck(s,final)
    local approved=s.trust>=0 and s.merchants[d.channel].cash+final.net>=final.fee
    local response={accepted=approved,deadline=s.now+T.negotiation.minutes,rev=d.rev,net=final.net}
    s.offers[d.key]=response
    return response
end
function M.recordPurchase(s,k,n,price)
    s.purchase=s.purchase or {}
    local entry=s.purchase[k] or {cost=0,n=0}
    entry.n,entry.cost=entry.n+n,entry.cost+price*n
    s.purchase[k]=entry
end
function M.confirm(s,d,bag)
    eligible(s,d.channel)
    assert(d.rev==s.revision,"报价已变化，请重新报价")
    local m=s.merchants[d.channel]
    local check=M.quote(s,d.channel,d.buy,d.sell,d.haggle,d.proxy,d.batches)
    assert(check.net==d.net and check.fee==d.fee and check.contract==d.contract and #check.lines==#d.lines,"报价或员工已变化")
    if d.haggle then
        local response=s.offers and s.offers[check.key]
        assert(response and response.accepted and response.rev==d.rev and response.deadline>s.now and response.net==check.net,
            "商家已拒绝或最终报价已过期")
    end
    assert(s.cash>=check.net,"可用信用点不足，还差 "..(check.net-s.cash).." CP")
    assert(m.cash+check.net-check.fee>=0,"商家余额不足，请减少出售量")
    proxyCheck(s,check)
    assert(not bag or not s.packOff,"背包已卸下，请改用仓库收货")
    local free=A.space(s)
    for i,line in ipairs(check.lines) do
        local before=d.lines[i]
        assert(before and line.batch==before.batch and line.price==before.price and line.item==before.item and
            line.quality==before.quality and line.expires==before.expires and line.buy==before.buy and line.n==before.n,
            "批次或单价已变化，请重新报价")
        free=free+(line.buy and -line.n or line.n)
    end
    assert(bag or free>=0,"仓库空间不足，还需腾出 "..(-free).." 件")
    for k,n in pairs(check.sell) do assert(m.need[k]>=n,"超出商家收购需求，请减少数量") end
    local id=s.business or A.id(s,"交易")
    for _,line in ipairs(check.lines) do
        if not line.buy then
            local k,n=line.item,line.n
            buyFromPlayer(s,d.channel,m,A.findBatch(s,line.batch),n)
            A.move(s,k,n,"room",nil,line.batch)
        end
    end
    local deliveries={}
    for i,line in ipairs(check.lines) do
        if line.buy then
            local b=A.add(s,line.item,line.n,bag and "public" or "room",line.quality,line.expires,bag and "public" or "self")
            if s.opening and s.opening.rules==4 and s.opening.outside and d.channel=="official" then
                b.purchase=id
            end
            if bag then deliveries[#deliveries+1]=b end
            if line.batch then
                for _,lot in ipairs(m.lots) do
                    if lot.id==line.batch then
                        b.instance,b.hidden=lot.instance,A.copy(lot.hidden)
                        b.origin,b.offset=lot.origin,(lot.offset or 0)+lot.n-line.n
                        break
                    end
                end
            end
            consume(m,line.item,line.n)
            M.recordPurchase(s,line.item,line.n,line.price)
        end
        M.sample(s,id.."/"..i,line.item,line.n,line.price,
            line.buy and "player" or d.channel,line.buy and d.channel or "player",line.standard)
    end
    check.id=id
    local entry=A.money(s,"当面交易",-check.net,id,true,{lines=check.lines,channel=d.channel,proxy=d.proxy})
    entry.income,entry.expense,entry.fee=check.income,check.cost+check.fee,check.fee
    m.cash=m.cash+check.net-check.fee
    s.revision=s.revision+1
    local people=package.loaded["Harbor.People"]
    if people and people.record then people.record(s,tonumber(d.channel:match("^npc(%d+)")) or 6,"商行成交",1,id) end
    if bag then
        check.packed,check.floor=0,0
        local packed={}
        local ok,err=pcall(function()
            for _,b in ipairs(deliveries) do
                local n=b.n
                local qty=A.pickup(s,b.id,n,true,bag)
                packed[b.item]=(packed[b.item] or 0)+qty
                check.packed,check.floor=check.packed+qty,check.floor+n-qty
            end
        end)
        if not ok then
            for k,n in pairs(packed) do if n>0 then bag:RemoveItem(k,n) end end
            error(err,0)
        end
        s.awaySince=nil
        entry.details.packed,entry.details.floor=check.packed,check.floor
    end
    return check
end
function M.specialPrice(s,item,n)
    if item=="Waste" or not A.goods[item] then return nil,"对方不收此物" end
    local gross=0
    local ok,plan=pcall(A.preview,s,item,n,"room")
    if not ok then return nil,"所选可售库存不足" end
    for _,part in ipairs(plan) do
        local b=part.batch
        gross=gross+M.price(s,"black",item,false,b.quality,nil,A.condition(s,b))*part.n
    end
    return gross,plan
end
function M.special(s,item,n,call,requireLight)
    assert(not A.open(s) and s.permit and not s.conflict,"不符合夜间收购条件")
    assert(not requireLight or A.power(s) or s.lamp and s.lamp>s.now,"请先点灯")
    assert(s.visitUntil and s.visitUntil>s.now and s.visitor~=false or call,"来客已离开")
    local merchant=s.merchants.black
    local gross,plan=M.specialPrice(s,item,n)
    assert(gross,plan)
    assert(gross>0 and merchant.cash>=gross and merchant.need[item]>=n,"来客预算或需求不足")
    if call then A.money(s,"主动联系",-C.costs.call) end
    for _,part in ipairs(plan) do M.receive(merchant,part.batch,part.n) end
    A.move(s,item,n,"room",nil)
    merchant.cash=merchant.cash-gross
    merchant.need[item]=merchant.need[item]-n
    A.money(s,"夜间买断",gross,nil,true,{item=item,n=n})
    s.visitor=false
    return gross-(call and C.costs.call or 0)
end
function M.listStall(s,item,n,price,keeper,consign,batch,lease)
    assert(A.open(s) and item~="Waste","不能上架")
    assert(not (consign or lease) or (s.permit and not s.conflict),"寄售渠道不可用")
    if consign then keeper=nil end
    if keeper then assert(s.staff[keeper] and s.staff[keeper].trade,"看摊人未获授权") end
    A.int(price)
    A.preview(s,item,n,"room",batch)
    if lease then A.money(s,"摊位租金",-T.stalls.rent) end
    local id=A.id(s,consign and "consign" or "stall")
    A.move(s,item,n,"room",id,batch)
    table.insert(s.stalls,{id=id,item=item,left=n,price=price,keeper=keeper,
        consign=consign,active=true,sold=0,earned=0,receipts={},opened=s.now,
        lease=lease and s.now+T.stalls.leaseMinutes})
    return id
end
local function current(s,l)
    for _,row in ipairs(s.stalls) do if row==l then return end end
    error("摊位已变化，请刷新页面")
end
function M.restockStall(s,l,n,batch)
    current(s,l)
    assert(A.open(s) and l.left>0 and not l.request,"摊位已售罄或有请示")
    assert(not (l.consign or l.lease) or (s.permit and not s.conflict),"渠道已停用")
    assert(not l.lease or s.now<l.lease,"摊位已到期")
    A.move(s,l.item,n,"room",l.id,batch)
    l.left=l.left+n
end
function M.demand(need,budget,price,value,limit,stock)
    if need<=0 or price>limit then return 0 end
    return math.min(need,stock,budget//price,math.max(1,math.floor(need*(price/value)^(-P.elasticity))))
end
local function sell(s,l,n,price,buyer,id,proxy,itemName)
    local i=assert(customerId(buyer),"顾客身份无效")
    local m=assert(s.merchants[buyer],"顾客账户不存在")
    local gross=n*price
    assert(m.cash>=gross and m.need[l.item]>=n,"顾客预算或需求已变化")
    local fee=l.consign and A.round(gross*P.commission/100) or 0
    local net=gross-fee
    local info={item=l.item,n=n,price=price,gross=gross,fee=fee,net=net,stall=l.id,proxy=proxy,buyer=buyer}
    if not l.shutter then info.proxy=l.keeper end
    if itemName then info.itemName,info.channel=itemName,buyer end
    local standard=true
    for _,part in ipairs(A.preview(s,l.item,n,l.id)) do
        if part.batch.quality~=100 or A.condition(s,part.batch)~=100 then standard=false end
        buyFromPlayer(s,buyer,m,part.batch,part.n)
    end
    A.move(s,l.item,n,l.id,nil)
    m.cash=m.cash-gross
    m.lastSale=s.now
    s.revision=s.revision+1
    if l.consign then A.pending(s,id,net,info) else A.money(s,"摆摊",net,id,true,info) end
    M.sample(s,id,l.item,n,price,buyer,"player",standard)
    l.receipts=l.receipts or {}
    l.receipts[#l.receipts+1]=id
    l.left,l.sold,l.earned=l.left-n,l.sold+n,l.earned+net
    l.lastSale,l.counter=s.now,nil
    People.visit(s,i,"sold",l.item,id)
    A.note(s,(itemName or A.goods[l.item].name).." × "..n.." 售出，"..net..(l.consign and " CP 待领" or " CP 到账"),"stall")
end
-- Shutter supplies the validated visit, never a second checkout path for the same display.
function M.shutterSale(s,l,r,proxy)
    current(s,l)
    assert(l.shutter and l.active and r.stall==l.id and l.left>=r.n
        and s.opening.window.request==r and r.deadline>s.now,"营业窗来客已离开")
    sell(s,l,r.n,r.price,r.buyer,r.id,proxy,r.itemName)
end
function M.approve(s,l,id,allow)
    current(s,l)
    local r=l.request
    assert(r and r.id==id and r.deadline>s.now,"顾客已离开")
    if allow then
        local w=s.staff[l.keeper]
        assert(A.open(s) and l.active and onShift(s,w) and w.contract==r.contract and w.trade and not w.busy and
            not w.haul and not w.activeTask and r.n*r.price<=w.limit and l.left>=r.n,"员工离岗、额度不足或库存已变化")
        assert(not l.lease or (s.permit and not s.conflict and l.lease>s.now),"租摊失效")
        -- Old test snapshots used guest1..guest4 before personal accounts.
        local legacy=tonumber(r.buyer:match("^guest([1-4])$"))
        local buyer=legacy and "npc"..(8+legacy) or r.buyer
        sell(s,l,r.n,r.price,buyer,r.id)
    end
    l.request=nil
end
function M.customer(s,l,buyer,budget,need,urgency,bulk)
    if l.shutter or not A.open(s) or not l.active or l.left<=0 or l.request or budget<1 then return end
    current(s,l)
    local i=customerId(buyer)
    if not i or not People.shopping(s,i) then return end
    local m=s.merchants[M.contact(s,i)]
    if m.lastSale==s.now or m.cash<1 or m.need[l.item]<1 then return end
    need=math.min(need,m.need[l.item])
    budget=math.min(budget,m.cash)
    local worker=s.staff[l.keeper]
    if l.keeper and (not worker or not worker.trade or not onShift(s,worker) or worker.busy or worker.haul or worker.activeTask) then return end
    if (l.consign or l.lease) and (not s.permit or s.conflict or l.lease and l.lease<=s.now) then return end
    local batch=A.preview(s,l.item,1,l.id)[1].batch
    local v=math.max(1,A.round(s.quotes[l.item].q*batch.quality*A.condition(s,batch)/10000))
    local limit=A.round(v*urgency)
    local price=l.price
    l.visits=(l.visits or 0)+1
    if price>limit and price<=1.1*limit and budget>=limit then
        l.counter=limit
        if worker then price=limit end
    end
    -- Extra funds are for an exceptional offer below the employee's floor.
    -- A sale at the shelf price still uses the ordinary customer's budget.
    if bulk and worker and worker.floor and price<worker.floor then
        budget=math.min(m.cash,math.max(budget,P.specialBudget))
    end
    local n=M.demand(need,budget,price,v,limit,l.left)
    if worker then
        n=math.min(n,worker.limit//price)
        if worker.floor and price<worker.floor then
            if n>0 and n*price>=P.special then
                l.request={price=price,n=n,deadline=s.now+P.visit,id=A.id(s,"请示"),buyer=buyer,contract=worker.contract}
                People.visit(s,i,"request",l.item,l.request.id)
                A.note(s,"低于授权底价 · 摊位有一笔待批请求","stall")
                return "request"
            end
            return
        end
    end
    if n>0 then
        sell(s,l,n,price,buyer,A.id(s,"售"))
        return "sold"
    end
end
function M.visit(s,atStall,working)
    if not A.open(s) or s.lastStallVisit==s.now then return end
    s.lastStallVisit=s.now
    local shoppers=People.customers(s)
    local served={}
    for _,l in ipairs(s.stalls) do
        local worker=s.staff[l.keeper]
        l.available=l.consign and s.permit and not s.conflict or not l.consign and
            ((not l.keeper and atStall) or (worker and working and working(worker,l.keeper) and worker.trade)) or false
    end
    for i=1,P.visitors do
        local budget,need,urgency=A.draw(s,P.visitorBudget),A.draw(s,5),.8+A.draw(s,60)/100
        -- Reuse high bits so normal visits and the next market tick consume
        -- exactly the same seeded draws as before, including after a reload.
        local bulk=P.specialEvery>0 and (s.seed>>16)%P.specialEvery==0
        local contact=#shoppers>0 and shoppers[(i-1)%#shoppers+1]
        if contact and not served[contact] then
            for _,l in ipairs(s.stalls) do
                if l.available and M.customer(s,l,"npc"..contact,budget,need,urgency,bulk) then
                    served[contact]=true
                    break
                end
            end
        end
    end
end
return M
