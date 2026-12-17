-- The lab drives the same minute, trade, employee, production and order services
-- as the world. Synthetic supply/demand is confined to an independent scenario.
local C=require("Harbor.Config")
local A=require("Harbor.Accounts")
local M=require("Harbor.Market")
local W=require("Harbor.Workshop")
local D=require("Harbor.Day")
local P=require("Harbor.DevProfile")
local S=require("Harbor.Snapshot")
local L={}
function L.cashDelta(e)
    -- Escrow invoices are expenses, but they already left the wallet at posting.
    return e.details and e.details.escrow and 0 or e.delta
end
L.routes={"direct","cook","staff"}
L.names={direct="商行快售",cook="加工摆摊",staff="雇员加工",idle="空转",
    base="基准",shortage="供水中断",hoard="囤积",outlier="异常成交",expiry="临期",
    expand="产业扩产",regional="区域价差",poor="商户预算不足",combined="联合干预"}
L.cases={"base","shortage","hoard","outlier","expiry","expand","regional","poor","combined"}

function L.check(s)
    local seen={}
    assert(s.cash>=0 and s.escrow>=0 and s.frozen>=0,"资金为负")
    local balance=A.round(A.balance(s)*100)
    for i=#s.ledger,1,-1 do
        local e=s.ledger[i]
        assert(balance==A.round(e.balance*100),"钱包与流水不符 "..e.id)
        balance=balance-A.round(L.cashDelta(e)*100)
        assert(balance>=0,"流水出现负余额 "..e.id)
        if e.kind=="当面交易" then
            assert(not seen[e.id],"重复交易 "..e.id)
            seen[e.id]=true
            assert(e.delta==e.income-e.expense,"交易收支不符 "..e.id)
        end
    end
    for id,amount in pairs(s.pending) do
        assert(amount>0 and not (s.payouts and s.payouts[id] and s.payouts[id].claimed),"已领款仍待领 "..id)
    end
    for _,w in pairs(s.staff) do
        assert(not seen[w.contract] and w.limit>=0,"合同或授权异常 "..w.contract)
        seen[w.contract]=true
    end
    assert(A.space(s)>=0,"仓库占用超限")
    for _,b in ipairs(s.batches) do
        assert(b.n>0 and math.type(b.n)=="integer" and A.goods[b.item] and not seen[b.id],"库存异常 "..b.id)
        seen[b.id]=true
    end
    for id,m in pairs(s.merchants) do
        assert(m.cash>=0 and not seen[id],"商家预算或编号冲突 "..id)
        seen[id]=true
        for item,n in pairs(m.stock) do
            assert(A.goods[item] and n>=0 and M.standard(m,item)>=0 and m.need[item]>=0,"商家库存或需求异常 "..id.." / "..item)
        end
    end
    local due=0
    for _,l in ipairs(s.book) do
        assert(l.left>=0,"挂单余量异常 "..l.id)
        if l.mine and l.side=="buy" then due=due+l.left*l.price end
    end
    for _,o in ipairs(s.orders) do
        assert(o.n>=o.sent and o.sent>=o.arrived and not seen[o.id],"合同重复或运量不符 "..o.id)
        seen[o.id]=true
        if not o.selling then due=due+o.held end
        if o.status~="履约中" then assert(o.held==0,"已结订单仍有托管 "..o.id) end
    end
    assert(s.escrow==due,"预付款与合同不符")
    for _,l in ipairs(s.stalls) do
        assert(l.left==A.count(s,l.item,l.id),"摊位占用不符 "..l.id)
        for _,id in ipairs(l.receipts or {}) do
            assert(not seen[id],"摊位重复收款 "..id)
            seen[id]=true
        end
    end
    for id,row in pairs(s.samples) do
        assert(row.item and row.n>0 and row.price>0 and row.buyer~=row.seller,"无效样本 "..id)
        assert(not (s.excluded and s.excluded[id]),"样本分类冲突 "..id)
    end
    for _,r in ipairs(C.recipes) do
        local station=s.stations[r.id]
        if station.task then
            local count=0
            for _,t in ipairs(s.work) do
                if t.id==station.task and not t.closed and t.station==r.id then count=count+1 end
            end
            assert(count==1,r.id.." 工位指向无效任务")
        end
    end
    return true
end
local function decide(s)
    local q=s.queue[1]
    if q then
        local action=q.amount and (s.cash>=q.amount and "pay" or "defer") or "help"
        D.decide(s,q.id,action)
    end
end
local function advance(s,to,stall)
    while not s.ending and (s.now<to or s.queue[1]) do
        if s.queue[1] then decide(s)
        else
            assert(not s.game,"有待完成小游戏")
            D.minute(s,s.now+1,stall)
        end
    end
end
local function trade(s,buy,sell,channel)
    local valid,d=pcall(M.quote,s,channel or "official",buy,sell)
    if not valid then return false,d end
    return A.commit(s,"lab-"..(s.serial+1),function(x)
        x.serial=x.serial+1
        return M.confirm(x,d)
    end)
end
local function summary(s,cash)
    local income,expense,wages,work,production=0,0,0,0,0
    local units,firstSale,soldOut,unpaid=0,nil,nil,0
    for _,e in ipairs(s.ledger) do
        if e.report then
            income=income+(e.income or math.max(0,e.delta))
            expense=expense+(e.expense or -math.min(0,e.delta))
            if e.kind=="合同工资" or e.kind=="加班费" then wages=wages-e.delta end
            if e.at//1440==s.now//1440 and (e.income or e.delta)>0 then firstSale=firstSale or e.at end
        end
    end
    for _,row in pairs(s.samples) do units=units+row.n end
    for _,l in ipairs(s.stalls) do
        if l.lastSale and l.lastSale//1440==s.now//1440 and l.left==0 then
            soldOut=math.max(soldOut or 0,l.lastSale)
        end
    end
    for _,b in ipairs(s.bills) do if not b.paid then unpaid=unpaid+b.amount end end
    for _,r in pairs(s.reports) do work=work+r.minutes production=production+r.output end
    return {cash=A.balance(s),delta=A.round((A.balance(s)-cash)*100)/100,
        income=A.round(income*100)/100,expense=A.round(expense*100)/100,wages=wages,
        stock=A.count(s,"Food")+A.count(s,"Minnow"),labour=work,production=production,
        at=s.now,outcome=s.ending and s.ending.outcome or "未结局",samples=units,
        firstSale=firstSale,soldOut=soldOut,unpaid=unpaid,
        debt=s.debt or 0,escrow=s.escrow}
end
local function route(profile,id,seed,days)
    assert(C.day.powerOn<C.day.powerOff and C.day.open+20<C.day.close and C.day.close<=C.day.powerOff,
        "经营对照需白天营业，且收摊不晚于停电")
    local s=P.new(profile,seed,"savings")
    local starting=s.cash
    local rows={}
    if id=="staff" then W.hire(s,1) end
    for day=1,days do
        local base=(day-1)*1440
        local reason=""
        advance(s,base+C.day.open+10)
        if s.ending then
            local r=summary(s,starting)
            r.day,r.reason=day,r.outcome
            rows[#rows+1]=r
            break
        end
        local price=M.price(s,"official","Minnow",true)
        local n=math.min(30,(s.cash-8)//price,s.merchants.official.stock.Minnow,A.space(s))
        if id~="idle" and n>0 then
            local ok,detail=trade(s,{Minnow=n},{})
            if not ok then reason=detail
            elseif id=="direct" then
                local count=math.min(n,s.merchants.official.need.Minnow)
                if count>0 then
                    local paid,why=trade(s,{},{Minnow=count})
                    if not paid then reason=why end
                end
            else
                advance(s,s.now+10)
                local t=W.queue(s,"kitchen",n,id=="staff" and 1 or "player",false)
                if id=="cook" then W.arrive(s,t) end
                while not s.ending and not t.closed and s.now<base+C.day.close-10 do
                    advance(s,s.now+1)
                end
                if not t.closed then reason=t.blocked or "工时不足" end
                advance(s,s.now+10)
                local available=A.count(s,"Food","room")
                if not s.ending and available>0 and A.open(s) then
                    M.listStall(s,"Food",available,25)
                end
            end
        elseif id~="idle" then reason="资金、空间或鲜鱼不足" end
        advance(s,base+C.day.powerOff,id=="cook" or id=="staff")
        if not s.ending and s.cash>=C.goal then D.win(s) end
        L.check(s)
        local r=summary(s,starting)
        if id=="direct" and r.firstSale and r.stock==0 then r.soldOut=r.firstSale end
        r.day,r.reason=day,reason
        rows[#rows+1]=r
        if s.ending or day==days then break end
        if s.playerTask then W.takeover(s) end
        D.sleep(s)
        advance(s,s.sleepUntil)
        if not s.ending then s=S.decode(S.encode(s)) end
    end
    local result=A.copy(rows[#rows])
    result.rows,result.route,result.seed,result.version,result.ledger=rows,id,seed,profile.version,s.ledger
    return result
end
function L.route(profile,id,seed,days)
    assert(id=="direct" or id=="cook" or id=="staff" or id=="idle","未知经营路线")
    return P.with(profile,route,profile,id,seed or profile.run.seed,days or profile.run.days)
end
function L.compare(profile,seed,days)
    local rows={}
    for _,id in ipairs(L.routes) do rows[#rows+1]=L.route(profile,id,seed,days) end
    return rows
end

-- The fixture supplies local demand, incoming goods, budget and scripted actions.
-- Prices, rejection and settlement are always resolved by Harbor.Market.
local function market(profile,scenario,seed,days,cooperative)
    assert(C.day.powerOn<C.day.powerOff and math.max(C.day.open,C.market.restockAt)+1+C.market.period<C.day.powerOff,
        "市场对照需在停电前完成一次补货和报价")
    local s=P.new(profile,seed)
    local run=profile.run
    s.debug=true
    local initial=s.cash
    -- Reserve covers daily fees only for these long-term *market* observations.
    -- Do not inject money in the no-GM routes above.
    local reserve=days*(C.costs.ticket+C.costs.tax+C.costs.turf+150)
    A.money(s,"调试 · 市场观察备用金",reserve,"GM-reserve",false)
    local rows={}
    local count=0
    for day=1,days do
        local base=(day-1)*1440
        advance(s,base+math.max(C.day.open,C.market.restockAt)+1)
        if s.ending then break end
        local street=s.merchants.street
        local interrupted=(scenario=="shortage" or scenario=="combined") and day>=10 and day<15
        local shops=run.workshops
        if (scenario=="expand" or scenario=="combined") and day>=20 then shops=shops+run.extraShops end
        local capacity=shops*2+run.pickers//2
        local supply=interrupted and 0 or capacity
        if scenario=="hoard" and day>=10 and day<20 then supply=supply//4 end
        if scenario=="regional" then supply=supply//3 end
        street.stock.CleanWater=street.stock.CleanWater-M.standard(street,"CleanWater")+supply
        street.need.CleanWater=run.residents//5+(interrupted and run.residents//5 or 0)
        if scenario=="expiry" and A.space(s)>=2 then A.add(s,"CleanWater",2,"room",100,s.now+10) end
        if scenario=="outlier" then
            M.sample(s,"GM-outlier-"..day,"CleanWater",1,999,"market","market",false)
        end
        local reason=""
        local before=A.balance(s)
        local n=math.min(2,street.stock.CleanWater)
        if n>0 and not s.conflict then
            local ok,why=trade(s,{CleanWater=n},{},"street")
            if not ok then reason=why end
        else reason="缺货或限制通行" end
        if scenario=="poor" then s.merchants.street.cash=1 end
        advance(s,s.now+C.market.period)
        -- A.commit replaces nested tables, so re-read the counter at each boundary.
        local sell=math.min(2,A.count(s,"CleanWater","room"),s.merchants.street.need.CleanWater)
        if sell>0 and not s.conflict and A.open(s) then
            local ok,why=trade(s,{},{CleanWater=sell},"street")
            if not ok then reason=why end
        end
        local sold=0
        for _,row in pairs(s.samples) do
            if row.item=="CleanWater" and row.at>=base and row.at<base+1440 then sold=sold+row.n end
        end
        local q=s.quotes.CleanWater
        rows[#rows+1]={day=day,price=q.q,reference=q.ref,stock=s.merchants.street.stock.CleanWater,volume=sold,
            demand=q.demand or 0,supply=q.supply or 0,capacity=capacity,cash=A.balance(s),delta=A.round((A.balance(s)-before)*100)/100,
            shortage=interrupted,reason=reason,waste=A.count(s,"Waste"),actors=run.residents+run.pickers+shops,
            at=s.now,excluded=#A.keys(s.excluded or {}),budget=s.merchants.street.cash}
        count=count+sold
        L.check(s)
        advance(s,base+C.day.powerOff)
        if s.ending then break end
        D.sleep(s)
        advance(s,s.sleepUntil)
        if cooperative then coroutine.yield(day,scenario) end
    end
    local out=summary(s,initial+reserve)
    out.seed,out.scenario,out.rows,out.version=seed,scenario,rows,profile.version
    out.traded,out.actors,out.reserve=count,run.residents+run.pickers+run.workshops,reserve
    return out
end
function L.market(profile,scenario,seed,days)
    local found=false
    for _,id in ipairs(L.cases) do if id==scenario then found=true end end
    assert(found,"未知市场场景")
    return P.with(profile,market,profile,scenario,seed or profile.run.seed,days or profile.run.days)
end
function L.job(profile,scenario,seed)
    local thread=coroutine.create(function()
        local base=market(profile,"base",seed,profile.run.days,true)
        local other=market(profile,scenario,seed,profile.run.days,true)
        return base,other
    end)
    return function()
        -- Never yield while a shared Config field is overridden. Each resume
        -- has its own protected lifetime, including an interrupted or failed job.
        local ok,a,b=P.with(profile,coroutine.resume,thread)
        assert(ok,a)
        return coroutine.status(thread)=="dead",a,b
    end
end
return L
