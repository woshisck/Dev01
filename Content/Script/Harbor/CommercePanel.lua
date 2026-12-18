local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local M=require("Harbor.Market")
local O=require("Harbor.Orders")
local W=require("Harbor.Workshop")
local T=require("Harbor.TradeConfig")
local View=require("Harbor.CommerceView")
local cp=View.cp
local V={}
for _,module in ipairs({"FinancePanel","MarketPanel","InventoryPanel"}) do
    for id,render in pairs(require("Harbor."..module)) do V[id]=render end
end

local function stallActions(u,s,i,k,n,price)
    local l=s.stalls[i]
    local w=s.staff[l.keeper]
    local who=l.consign and "寄售" or l.lease and "租摊" or w and w.name or "自己"
    u:head(l.id.." · "..who.."   "..A.goods[l.item].name.." × "..l.left.." @ "..l.price.."   已售 "..l.sold.." / "..cp(l.earned))
    if l.spoiled then u:text("未售腐坏 "..l.spoiled.." 件，已解除占用") end
    if l.consign then
        local held=0
        for _,key in ipairs(l.receipts or {}) do held=held+(s.pending[key] or 0) end
        u:button("寄售待领 "..cp(held).."   已领 "..cp(l.earned-held),function() u:go("wallet") end)
    end
    if l.left==0 then return end
    if l.lease then u:text("租期至 "..u.time(l.lease)) end
    local state
    if not A.open(s) then
        state=("已休市 · %02d:%02d 开市"):format(C.day.open//60,C.day.open%60)
        if not (w or l.lease or l.consign) then state=state.."，等待本人到场" end
    elseif not l.active then state="已暂停"
    elseif l.consign or l.lease then state=s.permit and not s.conflict and "渠道正常" or "准入失效"
    elseif w then state=not w.trade and "未授权" or not W.on(s,w) and "等待上班" or w.busy and "运送中" or
        w.x==C.lane.stallX and w.y==C.lane.stallY and "看摊中" or "未到岗"
    elseif u:near("stall") and not s.playerTask then state="本人看摊"
    else state="等待本人到场" end
    u:text(state.."   累计来客 "..(l.visits or 0).." 次"..
        ((l.visits or 0)>=C.market.visitors and l.sold==0 and "   尚未售出，可尝试下调价格" or ""))
    if l.request then
        local q=l.request
        local floor=w and w.floor or 0
        u:text("员工请示 · 剩 "..math.max(0,q.deadline-s.now).." 分钟    截止 "..u.time(q.deadline))
        u:text("底价 "..floor.."    顾客出价 "..q.price.."    每件相差 "..(floor-q.price).." CP   本次放行不修改授权")
        u:act("本次放行 "..q.n.." 件 @ "..q.price,function(x) M.approve(x,x.stalls[i],q.id,true) end)
        u:act("拒绝这次请求",function(x) M.approve(x,x.stalls[i],q.id,false) end)
        return
    end
    if l.counter then u:act("采用还价 "..cp(l.counter),function(x) x.stalls[i].price=l.counter x.stalls[i].counter=nil end) end
    u:act(l.active and "暂停" or "开摊",function(x)
        x.stalls[i].active=not l.active
    end)
    if l.item==k and u:near("stall") then
        u:act("从仓库补货 "..n.." 件",function(x)
            assert(u:near("stall"),"已离开摊位")
            M.restockStall(x,x.stalls[i],n,u.batch)
        end)
        if l.price~=price then
            u:act("改价为 "..cp(price),function(x)
                assert(A.open(x),"请在营业期间调整售价")
                x.stalls[i].price=A.int(price)
                x.stalls[i].counter=nil
            end)
        end
        if not l.consign and u.keeper~=l.keeper then
            local keeper=u.keeper
            u:act("改由 "..(s.staff[keeper] and s.staff[keeper].name or "本人").." 看摊",function(x)
                assert(not keeper or x.staff[keeper] and x.staff[keeper].trade,"未获看摊授权")
                x.stalls[i].keeper=keeper
            end)
        end
    end
    u:act("撤回余货",function(x)
        A.release(x,l.id)
        x.stalls[i].left=0
        x.stalls[i].active=false
    end)
end
function V.stall(u,s)
    if u.stallId then
        u:button("查看全部摊位",function() u.stallId=nil end)
        for i,l in ipairs(s.stalls) do
            if l.id==u.stallId then
                if u:near("stall") and l.left>0 then u:quantity(true) end
                return stallActions(u,s,i,u.item,u.qty,u.price)
            end
        end
        return u:text("该摊位已失效")
    end
    local urgent,normal={},{}
    for i=#s.stalls,1,-1 do
        local tab=s.stalls[i].request and urgent or normal
        tab[#tab+1]=i
    end
    for _,i in ipairs(urgent) do stallActions(u,s,i,u.item,u.qty,u.price) end
    u:goods()
    u:quantity(true)
    local k,n,price=u.item,u.qty,u.price
    if not s.staff[u.keeper] then u.keeper=nil end
    u:button("看摊人 · "..(s.staff[u.keeper] and s.staff[u.keeper].name or "自己"),function()
        u.keeper=u:nextStaff(s,u.keeper)
    end)
    if u:near("stall") then
        local function list(consign,lease)
            return function(x)
                assert(u:near("stall"),"已离开摊位")
                return M.listStall(x,k,n,price,u.keeper,consign,u.batch,lease)
            end
        end
        if u.batch then u:button("指定 "..u.batch.." · 点击取消",function() u.batch=nil end) end
        u:act("上架并开摊 · 占用 "..n.." 件",list(false,false))
        if s.permit then
            u:act("黑市寄售 · 佣金 "..C.market.commission.."%",list(true,false))
            u:act("租摊自营 · "..T.stalls.leaseMinutes.." 分钟  "..cp(T.stalls.rent),list(false,true))
        end
    else u:text("到门口摊位可上架、补货和改价。") end
    u:text("本人看摊须留在门口，关闭面板让时间继续。员工须有售卖授权。")
    View.page(u,"stallPage",normal,function(i) stallActions(u,s,i,k,n,price) end,3)
end

local function listings(u,s)
    if s.online==false then
        u:act("开通线上交易 · "..cp(T.online.opening),function(x)
            assert(A.open(x) and not x.conflict and x.online==false,"服务不可用或已开通")
            A.money(x,"线上服务",-T.online.opening)
            x.online=true
        end)
        return
    end
    u:goods()
    u:quantity(true)
    local k,n,price=u.item,u.qty,u.price
    u:button(u.postSell and "出售现货 · 切换为求购" or "求购补货 · 切换为出售",function() u.postSell=not u.postSell end)
    if u.postSell then
        if u.batch then u:button("指定 "..u.batch.." · 取消指定",function() u.batch=nil end) end
        u:text("预留 "..n.." 件   按限价试算首款 "..cp(A.round(price*n*C.market.upfront/100)).."   佣金 "..C.market.commission.."%")
    else
        u:text("求购预付 "..cp(n*price).."    新增押金 "..(s.frozen>0 and 0 or C.costs.deposit))
    end
    if A.open(s) and not s.conflict then
        local side=u.postSell and "sell" or "buy"
        u:act(side=="buy" and "提交求购" or "发布现货卖单",function(x)
            return O.post(x,side,k,n,price,true,u.batch)
        end,function(id)
            u.message="已提交 "..id.." · 匹配结果见履约合同"
            u.bookPage=1
        end)
    else u:text("线上暂停新单，可查合同与撤回余量。") end
    if u.listId then u:button("查看全部挂单",function() u.listId=nil end) end
    local rows={}
    for i=#s.book,1,-1 do
        local l=s.book[i]
        if (not u.listId or l.id==u.listId) and
            (l.mine and (l.left>0 or l.spoiled) or (not l.mine and l.item==k and l.left>0 and not s.conflict and A.open(s))) then
            rows[#rows+1]=i
        end
    end
    if u.listId and #rows==0 then u:text("该挂单已撤回或全部匹配") end
    View.page(u,"bookPage",rows,function(i)
        local l=s.book[i]
        u:text((l.mine and "我的 "..l.id or "街市 ")..(l.side=="sell" and " 卖 " or " 求购 ")..A.goods[l.item].name..
            " × "..l.left.." @ "..l.price..(l.spoiled and "   腐坏 "..l.spoiled or ""))
        if l.mine and l.left>0 then
            u:act("撤回 "..l.left.." 件",function(x) O.amend(x,x.book[i],l.left,0,l.price) end)
            u:act("改为 "..n.." 件 @ "..price,function(x) O.amend(x,x.book[i],l.left,n,price) end)
        elseif not l.mine then
            u:button("按此报价填单",function() u.price,u.qty,u.postSell=l.price,l.left,l.side=="buy" end)
        end
    end,5)
end
local function contract(u,s,i)
    local o=s.orders[i]
    u:head(o.id.." · "..(o.selling and "卖出" or "买入").." "..A.goods[o.item].name.." × "..o.n.." @ "..o.price.."   "..o.status)
    u:text("首款 "..o.first.."   托管 "..o.held.."   已到 "..o.arrived.."   运输中 "..(o.sent-o.arrived).."   截止 "..u.time(o.due))
    if o.status=="履约中" then
        for _,trip in ipairs(o.trips) do
            if not trip.done then u:text(trip.id.." × "..trip.n.."   "..(trip.reason or "预计到达 "..u.time(trip.eta))) end
        end
        if s.conflict and not o.rerouted then
            u:act("本单改道 · "..C.costs.reroute.." CP",function(x) O.reroute(x,x.orders[i]) end)
        end
        if o.selling and o.sent<o.n then
            local qty=math.min(C.handCapacity,o.n-o.sent,u.qty)
            if u:near("dock") then
                u:act("亲自运送 "..qty.." 件",function(x)
                    assert(u:near("dock"),"已离开码头")
                    return O.ship(x,x.orders[i],qty)
                end)
            else u:text("亲送请到码头") end
            for _,j in ipairs(A.keys(s.staff)) do
                local w=s.staff[j]
                if W.on(s,w) and (w.main=="carry" or w.second=="carry") then
                    u:act(w.name.." 运送 "..qty.." 件",function(x) return O.ship(x,x.orders[i],qty,j,u.world) end)
                end
            end
        end
        if o.arrived==o.n then u:act("确认整单验收",function(x) O.accept(x,x.orders[i]) end) end
    elseif o.fee then u:text("佣金 "..o.fee.."    损失 "..o.loss.."   "..(s.pending[o.id] and "尾款待领" or "已结清"))
    elseif o.refund then u:text("已退托管 "..cp(o.refund).."    首款返还 "..cp(o.recovered or 0)) end
    if o.outstanding then
        u:act("返还违约首款 "..cp(o.outstanding).." 并解锁货物",function(x) O.returnAdvance(x,x.orders[i]) end)
    end
    if s.pending[o.id] then u:act("领取尾款 "..s.pending[o.id],function(x) A.claim(x,o.id) end) end
end
function V.orders(u,s)
    if u.orderId then
        u:button("查看全部挂单与合同",function() u.orderId=nil u.onlyOrders=false end)
        u:quantity()
        for i,o in ipairs(s.orders) do if o.id==u.orderId then return contract(u,s,i) end end
        return u:text("未找到该合同")
    end
    if #s.orders>0 then
        u:button(u.onlyOrders and "返回挂单市场" or "交付与验收   ›",function() u.onlyOrders=not u.onlyOrders end)
    end
    if not u.onlyOrders then listings(u,s) else u:quantity() end
    local rows={}
    for i=#s.orders,1,-1 do rows[#rows+1]=i end
    if #rows>0 then u:head("履约合同") end
    View.page(u,"contractsPage",rows,function(i) contract(u,s,i) end,3)
end
return V
