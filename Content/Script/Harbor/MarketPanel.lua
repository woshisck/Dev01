local C=require("Harbor.Config")
local T=require("Harbor.TradeConfig")
local A=require("Harbor.Accounts")
local M=require("Harbor.Market")
local View=require("Harbor.CommerceView")
local Inventory=require("Harbor.InventoryPanel")
local V={}
local Cargo=require("Harbor.Cargo")
local cp=View.cp
local function eventMark(s,item)
    local tide=s.hazards and s.hazards.tide
    if not tide then return "" end
    if item~="Minnow" and item~="RawWater" and item~="CleanWater" then return "" end
    local phase=({"海潮预警","海潮高峰","海潮回落"})[tide.phase]
    if not phase then return "" end
    return "    "..phase.." · "..(item=="CleanWater" and "净水需求" or "来货供应")
end

local function history(u,s,k)
    local q=s.quotes[k]
    local key=u.marketPeriod or 1
    local days=T.alerts.periods[key]
    local since=s.now-days*1440
    local baseAt=u.periodBase and since or (s.now//1440)*1440
    local label=u.periodBase and "区间起点" or "昨收"
    local rows,base={},nil
    local hi,lo=0,math.huge
    for _,h in ipairs(q.history) do
        if h.at<baseAt then base=h.price end
        if h.at>=since then
            rows[#rows+1]=h
            hi,lo=math.max(hi,h.price),math.min(lo,h.price)
            if u.periodBase and not base then base=h.price end
        end
    end
    u:button("最近 "..(days==1 and "24 小时" or days.." 天").."    ·    切换周期",function()
        u.marketPeriod=key%#T.alerts.periods+1
        u.historyPage=1
    end)
    u:button("对比 "..label.."    "..(base and cp(base).."  "..string.format("%+.1f%%",100*(q.ref/base-1)) or "无基准"),
        function() u.periodBase=not u.periodBase end)
    if #rows==0 then return u:text("区间内无有效成交样本。") end
    local steps={"▁","▂","▃","▄","▅","▆","▇","█"}
    local function chart(key)
        local values={}
        local max,min=0,math.huge
        local start=math.max(1,#rows-31)
        for i=start,#rows do
            local n=rows[i][key]
            if n then max,min=math.max(max,n),math.min(min,n) end
        end
        for i=start,#rows do
            local n=rows[i][key]
            values[#values+1]=n and steps[max==min and 4 or 1+A.round((n-min)/(max-min)*7)] or "·"
        end
        return table.concat(values)
    end
    u:text("参考价趋势    "..chart("price").."    "..lo.." – "..hi)
    u:text("成交中位价    "..chart("median"))
    u:text("成交量趋势    "..chart("volume"))
    local recent={}
    for i=#rows,1,-1 do recent[#recent+1]=rows[i] end
    View.page(u,"historyPage",recent,function(h)
        u:text(u.time(h.at).."   参考 "..h.price.."   成交中位 "..(h.median or "—").."   "..h.volume.." 件")
    end,5)
end
local function best(s,k)
    local bid,ask
    if A.open(s) and not s.conflict then
        for _,l in ipairs(s.book) do
            if l.item==k and l.left>0 and l.untilAt>s.now then
                if l.side=="buy" then bid=math.max(bid or 0,l.price)
                else ask=math.min(ask or math.huge,l.price) end
            end
        end
    end
    return bid and cp(bid) or "暂无求购",ask and cp(ask) or "暂无在售"
end
local function alert(u,s,k)
    local up=u.alertUp~=false
    local saved=M.threshold(s,k,up)
    local price=u.alertPrice or saved or A.goods[k].base
    local function set(value)
        assert(math.type(value)=="integer" and value>=1 and value<=99999,"阈值应为正整数")
        u.alertPrice=value
    end
    if u.input then u:input("阈值 CP",tostring(price),function(text) set(tonumber(text)) end)
    else
        u:button("阈值 −1",function() set(math.max(1,price-1)) end)
        u:button("阈值 +1",function() set(price+1) end)
    end
    u:button("触发方向 · "..(up and "上穿" or "下穿"),function() u.alertUp,u.alertPrice=not up,nil end)
    u:act("设置提醒 · "..cp(price),function(x)
        M.setThreshold(x,k,up,price)
    end)
    if saved then
        u:act("关闭 "..(up and "上穿" or "下穿")..cp(saved).." 提醒",function(x) M.setThreshold(x,k,up,nil) end)
    end
end
function V.market(u,s)
    local k=u.marketItem
    if not s.history then
        u:act("开通行情服务    "..cp(C.costs.history),function(x)
            assert(not x.history,"已经开通")
            A.money(x,"行情服务",-C.costs.history)
            x.history=true
        end)
        u:text("当前仅显示实时报价，开通后可查看参考价、历史及提醒。")
    end
    if k then
        local q=s.quotes[k]
        u:button("返回全部商品",function() u.marketItem=nil end)
        u:head(A.goods[k].name.."    仓库 "..A.count(s,k,"room").." 件"..eventMark(s,k))
        if A.open(s) and not s.conflict then
            u:text("街贩 · 买入 "..cp(M.unit(s,"street",k,true)).."   卖出 "..cp(M.unit(s,"street",k,false)))
        else u:text("街贩渠道暂不可用") end
        if s.history then
            local bid,ask=best(s,k)
            u:text("线上最高求购 "..bid.."    最低在售 "..ask)
            local last=q.history[#q.history]
            u:text(last and "参考 "..cp(q.ref).."    最后有效期 "..u.time(last.at) or "样本不足，尚无参考价")
            history(u,s,k)
            alert(u,s,k)
        end
        local followed=s.watch and s.watch[k]
        u:act(followed and "取消关注" or "关注商品",function(x)
            x.watch=x.watch or {}
            x.watch[k]=not followed or nil
        end)
        u:button("到线上市场",function() View.select(u,k) u:go("orders") end)
        u:button("查看我的库存",function() View.select(u,k) u:go("inventory") end)
        return
    end
    if u.input then
        u:input("搜索商品",u.marketSearch or "",function(q) u.marketSearch=q u.marketPage=1 end)
    end
    if u.marketSearch and u.marketSearch~="" then u:button("清除搜索",function() u.marketSearch=nil u.marketPage=1 end) end
    u:button(u.followed and "收藏夹 · 切换全部" or "全部商品 · 只看关注",function() u.followed=not u.followed u.marketPage=1 end)
    local index=u.marketCategory or 1
    local category=T.categories[index]
    u:button("类别 · "..category.name.."   ›",function()
        u.marketCategory=index%#T.categories+1
        u.marketPage=1
    end)
    if not A.open(s) or s.conflict then u:text("街市暂时关闭，可查看历史。") end
    local rows={}
    for _,g in ipairs(C.goods) do
        local search=(u.marketSearch or ""):lower()
        local title=g.name..g.id:lower()..(g.id=="Minnow" and "原鱼" or "")
        if g.id~="Waste" and (index==1 or category[g.id]) and title:find(search,1,true) and
            (not u.followed or s.watch and s.watch[g.id]) then
            rows[#rows+1]=g
        end
    end
    if #rows==0 then return u:text("没有符合条件的商品。") end
    View.page(u,"marketPage",rows,function(g)
        local item=g.id
        local quote=A.open(s) and not s.conflict and
            "    买 "..M.unit(s,"street",item,true).."    卖 "..M.unit(s,"street",item,false) or "    休市"
        local held=0
        for _,b in ipairs(s.batches) do if b.item==item and b.owner=="self" then held=held+b.n end end
        local ref=s.history and #s.quotes[item].history>0 and "   参考 "..s.quotes[item].ref or ""
        local star=s.watch and s.watch[item] and "★ " or ""
        u:button(star..g.name.."    持有 "..held..quote..ref..eventMark(s,item),function()
            u.marketItem,u.alertPrice,u.historyPage=item,nil,1
        end)
    end)
end
local function near(u,id)
    return id:match("^npc") and u:near(id) or not id:match("^npc") and (u:near("shop") or u:near("npc6"))
end
local function current(u,s)
    if u.partner then return M.contact(s,u.partner) end
    return View.channels[u.channel] and u.channel or "official"
end
local function clear(u)
    u:clearTrade()
    u.tradeBatches={}
end
local function change(u,s,k,buying,batch)
    assert(not u.counter,"已收到最终报价，请先确认或清空")
    local side,other=u.buy,u.sell
    if not buying then side,other=other,side end
    assert(not other[k],"同一物品不能双向选择，请先移除")
    if not buying then
        if side[k] then assert(u.tradeBatches[k]==batch,"修改指定批次前请先移除原行") end
        u.tradeBatches[k]=batch
    end
    side[k]=(side[k] or 0)+u.qty
    u.draft=nil
end
function V.goodsDetail(u,s)
    local id=current(u,s)
    local k=u.detailItem or u.item
    local g,q=A.goods[k],s.quotes[k]
    local buying=u.detailBuy~=false
    local batch=u.detailBatch
    local price,b=M.unit(s,id,k,buying,batch,u.proxy)
    local n=buying and s.merchants[id].stock[k] or A.count(s,k,"room",batch)
    u:head(g.name.."    "..View.channel(id).."    "..(buying and "我买入" or "我卖出")..eventMark(s,k))
    u:button("切换至"..(buying and "卖出" or "买入"),function() u.detailBuy=not buying end)
    if not near(u,id) or not A.open(s) then return u:text("请在营业期间到场交易。") end
    if id=="black" and buying then return u:text("该渠道只办理买断") end
    if buying and g.sellOnly then return u:text("商行只收购这件货物。") end
    if g.hint then u:text(g.hint) end
    u:text("可用 "..n.." 件    实价 "..cp(price).."    品质 "..(b and b.quality or 100))
    if b and b.expires then u:text("剩余 "..(b.expires-s.now).." 分钟    鲜度 "..A.freshness(s,b).."%") end
    if s.history then
        if #q.history==0 then u:text("行情样本不足")
        else
            local ref=A.round(q.ref*(b and b.quality*A.condition(s,b)/10000 or 1))
            u:text("同规格参考 "..cp(ref).."    差额 "..cp(price-ref))
        end
    end
    u:quantity()
    if n>0 and (price>0 or (not buying and id=="official" and k=="FishScale")) then
        u:button("加入"..(buying and "买入" or "卖出").."篮",function()
            change(u,s,k,buying,batch)
            u.page=table.remove(u.stack) or "shop"
        end)
    end
    if not buying then
        u:button("按临期顺序选货",function() u.detailBatch=nil end)
        for _,lot in ipairs(s.batches) do
            if lot.bin=="room" and lot.item==k then
                u:button((lot.id==batch and "● " or "")..lot.id.." × "..lot.n.."    品质 "..lot.quality.."    鲜度 "..A.freshness(s,lot).."%",
                    function() u.detailBatch=lot.id end)
            end
        end
    end
end
local function basket(u,s,id)
    local ok,d=pcall(M.quote,s,id,u.buy,u.sell,false,u.proxy,u.tradeBatches)
    local response=ok and s.offers and s.offers[d.key]
    local active=response and response.accepted and response.deadline>s.now and response.rev==s.revision
    if active then ok,d=pcall(M.quote,s,id,u.buy,u.sell,true,u.proxy,u.tradeBatches) end
    if ok then
        u.draft=d
        for _,buy in ipairs({true,false}) do
            local amount=cp(buy and d.cost or d.income)
            u:text((buy and "买入    " or "卖出    ")..amount,"metric",amount)
            for _,l in ipairs(d.lines) do if l.buy==buy then u:text(View.line(l)) end end
        end
        u:section("footer","")
        u:text("费用 "..cp(d.fee),"metric",cp(d.fee))
        local net=cp(math.abs(d.net))
        u:text((d.net==0 and "等额互换 " or d.net>0 and "净支付 " or "净收入 ")..net,"amount",net)
        u:text("确认后余额 "..cp(A.balance(s)-d.net))
        local personal=s.opening and s.opening.rules==4 and s.opening.outside and id=="official"
        if personal then
            local due,est=require("Harbor.Electricity").totals(s)
            local ticket=s.now%1440<C.day.ticketAt and (require("Harbor.Day").ticket(s)+(s.debt or 0)) or 0
            local rest=A.balance(s)-d.net-ticket-(due+est)/100
            u:text(rest<0 and ("扣除船票和预计电费还差 "..cp(-rest)) or ("留足票和电费后 "..cp(rest)))
        end
        if d.net>s.cash then u:text("可用余额不足，还差 "..cp(d.net-A.balance(s))) end
        local pickup=d.cost>0 and u.bag and not s.packOff and u.world and u.world.IsHarborStreet and u.world:IsHarborStreet()
        local bag=pickup and (personal or u.pickup) and u.bag
        u:act("确认交易   "..(d.net==0 and "等额互换" or (d.net>0 and "付 " or "收 ")..cp(math.abs(d.net))),function(x)
            assert(near(u,id),"已离开交易对象")
            assert(not bag or u.world:IsHarborStreet(),"已离开街区")
            assert(not personal or d.cost==0 or bag,"请装备背包后再取货")
            local receipt=M.confirm(x,d,bag)
            if x.opening and x.opening.outside and id=="official" and next(receipt.buy) and not x.opening.log.shopping then
                x.opening.log.shopping={at=x.now,value=next(receipt.buy),receipt=receipt.id}
            end
            A.note(x,x.opening and ("成交 · 余额 "..cp(A.balance(x))) or "成交 · "..receipt.id.."    可用 "..cp(A.balance(x)),"statement")
            return receipt
        end,function(receipt)
            clear(u)
            u.message=(s.opening and "成交   " or receipt.id.." · 成交   ")..(receipt.net==0 and "等额互换 " or receipt.net>0 and "支出 " or "收入 ")..cp(math.abs(receipt.net))..
                "   余额 "..cp(A.balance(s))..(receipt.packed and "   入包 "..receipt.packed.." · 街面 "..receipt.floor or "")
        end,s.opening and "primary" or nil)
        u:section("middle","本次交易")
        if personal then
            u:text("背包自提 · 放不下的留在街面")
        elseif pickup then
            u:button(bag and "背包自提 · 放不下的留在街面，点击改送仓库" or "送往仓库 · 点击改为背包自提",
                function() u.pickup=not u.pickup end)
        end
        if d.special then
            if response then
                u:text(not response.accepted and "对方已拒绝再报价，仍可按原价交易"
                    or active and "最终报价有效至 "..u.time(response.deadline) or "最终报价已失效，恢复原价")
            else
                u:act("提出最后一次议价",function(x) return M.offer(x,d) end)
            end
        end
    else
        u:text(View.error(d))
    end
    u:button("清空重选",function() clear(u) end)
    for _,side in ipairs({u.buy,u.sell}) do
        for _,k in ipairs(A.keys(side)) do
            if side[k]>1 then
                u:button("减少一件 · "..A.goods[k].name,function() side[k]=side[k]-1 u.draft=nil end)
            end
            u:button("移除"..(side==u.buy and "买入" or "卖出").." · "..A.goods[k].name.." × "..side[k],function()
                side[k],u.tradeBatches[k]=nil,nil
            end)
        end
    end
end
function V.shop(u,s)
    local id=current(u,s)
    if not near(u,id) then return u:text("请走到交易对象身旁") end
    if not A.open(s) then return u:text("休市 · "..u.time(C.day.open):sub(-5).." 开门") end
    if not u.tradeBatches or not next(u.buy) and not next(u.sell) then u.tradeBatches={} end
    local m=s.merchants[id]
    u:section("middle","本次交易")
    if s.opening and s.opening.rules==4 and s.opening.outside and id=="official" and A.day(s)==3 then
        u:text("工人 · 明早八点换班，来不及等现做。")
        if not s.opening.log.shift then u:act("记下换班消息",function(x) require("Harbor.Opening").hint(x,"商行") end) end
    end
    local selected=next(u.buy) or next(u.sell)
    if selected then basket(u,s,id)
    else
        if s.opening and not s.opening.log.shopping then
            u:head("挑选明天要用的原料")
            u:text("点左边的货物买入，点右边的库存卖出。留好 "..require("Harbor.Day").ticket(s).." CP 船票。")
        else
            u:head("选择要买入或卖出的物品")
            u:text("点击商品或拖到这里，点详情可查看价格和批次。")
        end
        u:section("footer","")
        u:text("净支付    0 CP     ·     尚未选货")
        u:section("middle","本次交易")
    end
    u:quantity()
    u:section("left",View.channel(id).."   /   供货")
    if not u.partner then
        local nextChannel=({official="street",street="black",black="official"})[id]
        u:button("切换到"..View.channel(nextChannel),function()
            u.channel,u.shopPage=nextChannel,1
            clear(u)
        end)
    end
    if s.conflict and id~="official" then return u:text("渠道冲突中，官方商行仍可采购。") end
    if id=="black" and not s.permit then
        u:act("办理准入 "..cp(C.costs.permit),function(x)
            assert(not x.permit and A.open(x) and near(u,id),"已办理或不符合准入条件")
            A.money(x,"准入费",-C.costs.permit)
            x.permit=true
        end)
        return
    end
    if s.lateShipment then u:text("商行补货延至 "..u.time(s.lateShipment).."，街贩另购不取消原到货。") end
    if next(s.staff) then
        local w=s.staff[u.proxy]
        u:button("经手人 · "..(w and w.name.."  (含费上限 "..w.limit..")" or "自己").."   ›",function()
            u.proxy=u:nextStaff(s,u.proxy)
        end)
    end
    local function card(k,buying,n)
        local batch=not buying and u.tradeBatches[k] or nil
        local price=M.unit(s,id,k,buying,batch,not buying and u.proxy or nil)
        local chosen=(buying and u.buy or u.sell)[k] or 0
        local caption=(buying and "买入  " or "卖出  ")..A.goods[k].name.."    "..cp(price)..
            (buying and "    余 " or "    有 ")..n.."    已选 "..chosen
        u:product(caption,function() change(u,s,k,buying,batch) end,k,function()
            u.detailItem,u.detailBuy,u.detailBatch=k,buying,batch
            u:go("goodsDetail")
        end,chosen)
    end
    local shelf=id=="official" and (u.shopShelf or 1) or 1
    if id=="official" then
        for i,label in ipairs(Cargo.sections) do
            u:button((i==shelf and "● " or "")..label,function() u.shopShelf,u.shopPage=i,1 end,"app")
        end
    end
    local stock={}
    for _,g in ipairs(C.goods) do
        if (g.shelf or 1)==shelf and not g.sellOnly and g.id~="Waste" and m.stock[g.id]>0 and id~="black" then
            stock[#stock+1]=g.id
        end
    end
    if s.opening and s.opening.rules==4 and id=="official" then
        -- Keep both groceries on the first page even when the other shelves are full.
        for _,item in ipairs({"CleanWater","Minnow"}) do
            for i,k in ipairs(stock) do
                if k==item then table.insert(stock,1,table.remove(stock,i)) break end
            end
        end
    end
    if #stock==0 then u:text(id=="black" and "仅收购玩家货物" or "暂时无货") end
    View.page(u,"shopPage",stock,function(k) card(k,true,m.stock[k]) end,4)
    u:section("right","我   /   可售库存")
    u:head("可用 "..cp(A.balance(s)))
    local any=false
    for _,g in ipairs(C.goods) do
        local n=A.count(s,g.id,"room")
        if g.id~="Waste" and n>0 and (not g.shelf or id=="official") then card(g.id,false,n) any=true end
    end
    if not any then u:text("仓库没有可出售的货物") end
    Inventory.nearby(u,s)
end
return V
