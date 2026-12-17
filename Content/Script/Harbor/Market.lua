local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local P=C.market
local M={}
function M.init(s)
    s.merchants={}
    for _,id in ipairs({"official","street","black"}) do
        local m={cash=P.merchantCash,stock={},need={}}
        s.merchants[id]=m
        for _,g in ipairs(C.goods) do
            m.stock[g.id]=id=="official" and g.stock or (id=="street" and math.min(g.stock,P.vendorCap) or 0)
            m.need[g.id]=g.need
            s.quotes[g.id]={q=g.base,ref=g.base,history={},window={},pressure=0}
        end
    end
    s.revision=1
end
function M.restock(s)
    for _,id in ipairs(A.keys(s.merchants)) do
        local m=s.merchants[id]
        m.cash=math.max(m.cash,P.merchantCash)
        for _,g in ipairs(C.goods) do
            local target=id=="official" and g.stock or (id=="street" and math.min(g.stock,P.vendorCap) or 0)
            if s.tide and (g.id=="RawWater" or g.id=="Minnow") then target=target//2 end
            m.stock[g.id]=math.max(m.stock[g.id],target)
            m.need[g.id]=g.need
        end
    end
    s.revision=s.revision+1
    s.lateShipment=nil
end
function M.sample(s,id,item,n,price,buyer,seller,standard)
    if s.samples[id] or n<=0 or price<=0 or seller==buyer or standard==false then return end
    local row={at=s.now,item=item,n=n,price=price,buyer=buyer,seller=seller,id=id}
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
    if #rows<3 or total<10 or #A.keys(buyers)<2 or #A.keys(sellers)<2 then return end
    table.sort(rows,function(a,b) return a.price<b.price end)
    local sum=0
    for _,r in ipairs(rows) do
        sum=sum+r.n
        if sum*2>=total then
            local diff=r.price-q.ref
            local shock=math.abs(x)>=P.shock and math.abs(q.pressure)>=P.shock and x*q.pressure>0 and diff*x>0
            q.ref=A.round(q.ref+diff*(shock and .5 or .2))
            table.insert(q.history,{at=now,price=q.ref,volume=total})
            return
        end
    end
end
function M.tick(s)
    if not A.open(s) or s.lastTick==s.now then return end
    s.lastTick=s.now
    for _,g in ipairs(C.goods) do
        local item=g.id
        local q=s.quotes[item]
        local supply,demand=0,0
        for _,id in ipairs({"official","street"}) do
            if id=="official" or not s.conflict then
                local m=s.merchants[id]
                local used=math.min(m.stock[item],A.draw(s,3)-1)
                if s.tide and (item=="RawWater" or item=="Minnow") then
                    used=math.min(m.stock[item],used+s.tide)
                end
                m.stock[item]=m.stock[item]-used
                supply=supply+m.stock[item]
                demand=demand+math.min(m.need[item]+used,m.cash//q.q)
            end
        end
        if s.tide and item=="CleanWater" then demand=demand+g.need*s.tide end
        for _,l in ipairs(s.book) do
            if l.item==item and l.left>0 and not s.conflict then
                if l.side=="sell" then supply=supply+l.left else demand=demand+l.left end
            end
        end
        for _,l in ipairs(s.stalls) do
            if l.item==item and l.active and l.left>0 and (not l.consign or not s.conflict) then supply=supply+l.left end
        end
        local nextQ,x=M.value(g.base,q.ref,q.q,demand,supply)
        publish(q,s.now,x)
        q.q,q.pressure,q.demand,q.supply=nextQ,x,demand,supply
    end
    s.revision=s.revision+1
end

function M.price(s,channel,item,buy,quality,proxy)
    local g,q=A.goods[item],s.quotes[item]
    if channel=="official" then return buy and g.ask or g.bid end
    local factor=(quality or 100)/100
    if channel=="black" then return buy and 0 or A.round(q.ref*factor*P.buyout/100) end
    local loss=(not buy and s.tired and not proxy) and C.day.sellLoss or 0
    return math.max(1,A.round(q.q*factor*(100+(buy and P.spread or -P.spread))*(100-loss)/10000))
end
function M.quote(s,channel,buy,sell,haggle,proxy)
    local m=assert(s.merchants[channel],"商家不存在")
    local d={channel=channel,rev=s.revision,buy=A.copy(buy),sell=A.copy(sell),lines={},
        cost=0,income=0,haggle=haggle,proxy=proxy}
    for _,side in ipairs({"buy","sell"}) do
        for _,item in ipairs(A.keys(d[side])) do
            local n=A.int(d[side][item])
            assert(not (buy[item] and sell[item]),"同一物品请合并数量")
            local incoming=side=="buy"
            local price=M.price(s,channel,item,incoming,nil,proxy)
            assert(price>0 and item~="Waste","商家不接受该货物")
            if haggle then price=A.round(price*(incoming and .95 or 1.05)) end
            local key=incoming and "cost" or "income"
            d[key]=d[key]+price*n
            table.insert(d.lines,{item=item,n=n,price=price,buy=incoming})
        end
    end
    assert(#d.lines>0,"请先选择货物")
    if haggle then
        assert(channel=="street" and d.cost+d.income>=P.special,"仅大宗摊贩交易可再报价一次")
        assert(s.trust>=0,"商人拒绝再报价")
    end
    d.fee=A.round((d.cost+d.income)*P.fee/100)
    d.net=d.cost-d.income+d.fee
    return d
end
function M.confirm(s,d)
    assert(A.open(s),"已经休市")
    assert(d.rev==s.revision,"报价已变化，请重新报价")
    assert(d.channel=="official" or not s.conflict,"渠道暂时中断")
    assert(d.channel~="black" or s.permit,"缺少黑市准入")
    local m=s.merchants[d.channel]
    local check=M.quote(s,d.channel,d.buy,d.sell,d.haggle,d.proxy)
    assert(check.net==d.net,"报价已失效")
    assert(s.cash>=check.net,"可用信用点不足")
    assert(m.cash+check.net-check.fee>=0,"商家余额不足，请减少出售量")
    if d.proxy then
        local w=s.staff[d.proxy]
        assert(w and w.trade and w.limit>=math.max(check.cost,check.income),"超过员工授权")
    end
    for i,line in ipairs(check.lines) do
        local k,n=line.item,line.n
        assert(line.price==d.lines[i].price,"单价已更新")
        if line.buy then
            assert(m.stock[k]>=n,"库存不足，请减少采购量")
        else
            assert(m.need[k]>=n,"超出商家收购需求")
            A.move(s,k,n,"room",nil)
            m.need[k]=m.need[k]-n
            m.stock[k]=m.stock[k]+n
        end
    end
    for i,line in ipairs(check.lines) do
        if line.buy then
            m.stock[line.item]=m.stock[line.item]-line.n
            A.add(s,line.item,line.n)
        end
        M.sample(s,s.business.."/"..i,line.item,line.n,line.price,
            line.buy and "player" or d.channel,line.buy and d.channel or "player",d.channel~="black")
    end
    A.money(s,"当面交易",-check.net)
    local entry=s.ledger[#s.ledger]
    entry.income,entry.expense,entry.fee=check.income,check.cost+check.fee,check.fee
    m.cash=m.cash+check.net-check.fee
    s.revision=s.revision+1
    return check
end

function M.special(s,item,n,call)
    assert(not A.open(s) and s.permit and not s.conflict,"不符合夜间收购条件")
    assert(s.visitUntil and s.visitUntil>s.now and s.visitor~=false or call,"来客已离开")
    assert(item~="Waste" and A.goods[item],"对方不收此物")
    local merchant=s.merchants.black
    local gross=M.price(s,"black",item,false)*A.int(n)
    assert(merchant.cash>=gross and merchant.need[item]>=n,"来客预算或需求不足")
    if call then A.money(s,"主动联系",-C.costs.call) end
    A.move(s,item,n,"room",nil)
    merchant.cash=merchant.cash-gross
    merchant.need[item]=merchant.need[item]-n
    merchant.stock[item]=merchant.stock[item]+n
    A.money(s,"夜间买断",gross)
    s.visitor=false
    return gross-(call and C.costs.call or 0)
end
function M.listStall(s,item,n,price,keeper,consign,batch)
    assert(A.open(s) and item~="Waste","不能上架")
    assert(not consign or (s.permit and not s.conflict),"寄售渠道不可用")
    if consign then keeper=nil end
    if keeper then assert(s.staff[keeper] and s.staff[keeper].trade,"看摊人未获授权") end
    local id=A.id(s,consign and "consign" or "stall")
    A.move(s,item,n,"room",id,batch)
    table.insert(s.stalls,{id=id,item=item,left=n,price=A.int(price),keeper=keeper,
        consign=consign,active=true,sold=0,earned=0})
    return id
end
function M.demand(need,budget,price,value,limit,stock)
    if need<=0 or price>limit then return 0 end
    return math.min(need,stock,budget//price,math.max(1,math.floor(need*(price/value)^(-P.elasticity))))
end
function M.visit(s,atStall,working)
    if not A.open(s) then return end
    for i=1,P.visitors do
        local budget,need,urgency=A.draw(s,P.visitorBudget),A.draw(s,5),.8+A.draw(s,60)/100
        for _,l in ipairs(s.stalls) do
            local worker=l.keeper and s.staff[l.keeper]
            local serving=l.consign and s.permit and not s.conflict or not l.consign and
                ((not l.keeper and atStall) or (worker and working(worker,l.keeper) and worker.trade))
            if l.active and l.left>0 and serving and not l.request then
                local v=s.quotes[l.item].q
                local limit=A.round(v*urgency)
                local price=l.price
                if price>limit and price<=1.1*limit then
                    l.counter=limit
                    if worker and worker.floor and limit>=worker.floor then price=limit end
                end
                local n=M.demand(need,budget,price,v,limit,l.left)
                if worker then
                    n=math.min(n,worker.limit//price)
                    if worker.floor and price<worker.floor then
                        if n>0 and not l.request then
                            l.request={price=price,n=n,deadline=s.now+P.visit,id=A.id(s,"请示")}
                            A.note(s,"低于授权底价 · 摊位有一笔待批请求")
                            break
                        end
                        n=0
                    end
                end
                if n>0 then
                    local gross=n*price
                    local net=gross-(l.consign and A.round(gross*P.commission/100) or 0)
                    local id=A.id(s,"售")
                    A.move(s,l.item,n,l.id,nil)
                    if l.consign then A.pending(s,id,net) else A.money(s,"摆摊",net,id) end
                    M.sample(s,id,l.item,n,price,"guest"..i,"player")
                    l.left,l.sold,l.earned=l.left-n,l.sold+n,l.earned+net
                    A.note(s,A.goods[l.item].name.." × "..n.." 售出，"..net..(l.consign and " CP 待领" or " CP 到账"))
                    break
                end
            end
        end
    end
end
return M
