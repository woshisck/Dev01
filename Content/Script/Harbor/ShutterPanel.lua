local Cast=require("Harbor.Cast")
local A=require("Harbor.Accounts")
local C=require("Harbor.ShutterConfig")
local W=require("Harbor.Shutter")
local Panel={}

local function clear(u)
    u.page,u.stack,u.message,u.bagOpen=nil,{},nil,nil
    u.windowSign,u.windowQty=nil,nil
    u.shutterStep,u.windowLot,u.invalidTag=nil,nil,nil
end

local function display(u,s,act)
    local stock=W.available(s)
    if stock==0 then return u:text("熟食售罄 · 去食品台做盐渍鱼") end
    local n=math.min(stock,u.windowQty or C.display)
    local price=u.windowPrice or A.goods.Food.base
    u:head("熟食标识    "..A.goods.Food.name.."    可售 "..stock.." 份")
    u:stepper("陈列",n.." 份",
        n>1 and function() u.windowQty=n-1 end or nil,
        n<stock and function() u.windowQty=n+1 end or nil)
    u:stepper("单价",price.." CP",
        price>1 and function() u.windowPrice=price-1 end or nil,
        price<C.maxPrice and function() u.windowPrice=price+1 end or nil)
    u:text("留在屋内 "..(stock-n).." 份            合计 "..(price*n).." CP")
    act("挂牌并营业",function(x) return W.start(x,"food",n,price) end,"Food",true)
end

local function staff(u,s,act)
    local keeper=s.opening.window.keeper
    local employee=s.staff[keeper]
    if employee then
        act(employee.name.." · "..(W.guarded(s,false) and "在岗" or "未到岗").."    自己看守",
            function(x) W.assign(x,nil) end)
    end
    for _,i in ipairs(A.keys(s.staff)) do
        local p=s.staff[i]
        if keeper~=i and p.trade and (p.main=="stall" or p.second=="stall" and p.secondary~=false) then
            act("委托 "..p.name.."    底价 "..(p.floor or 0).." · 额度 "..p.limit,function(x) W.assign(x,i) end)
        end
    end
end

local function cupboard(u,s,act)
    local w=s.opening.window
    if u.shutterStep=="drawer" then
        u:head("熟食营业资格证    ·    理事会印")
        u:text("持证人    本人            代办人    "..Cast.guardian)
        u:text("抽屉角落压着旧价签。证在手里，路人还看不见。")
        act("取出熟食营业资格证",W.takeCard,true)
    else
        act("柜台下的抽屉",function() end,not s.opening.cabinet or s.opening.pump,"drawer")
    end
end

local function chooseStock(u,s,act)
    local meal=require("Harbor.Meal")
    local total=W.available(s)
    if total<1 then return u:text("还没有可用熟食，在食品台做好后先领取。") end
    if u.shutterStep~="stock" then
        u:button("陈列 · 添加商品",function()
            u.shutterStep,u.windowQty,u.windowLot,u.windowDish="stock",1,nil,nil
        end,"primary")
        return
    end
    local choices={}
    for _,k in ipairs(require("Harbor.Cargo").dishes) do
        if W.available(s,k)>0 then choices[#choices+1]=k end
    end
    local item=u.windowDish or choices[1]
    local stock=W.available(s,item)
    if #choices>1 or stock==0 then
        for _,k in ipairs(choices) do
            u:button((k==item and "● " or "")..meal.name(s,k),function()
                u.windowDish,u.windowLot,u.windowQty=k,nil,1
            end,"batch",k)
        end
    end
    if stock==0 then return u:text("这道菜已经售罄，请改选现货。") end
    local label="随身优先"
    local lots={}
    local selected,name=0,nil
    for _,bin in ipairs({"hand","bag","room"}) do
        for _,b in ipairs(s.batches) do
            if b.bin==bin and b.item==item and meal.first(s,item,bin,b.id) then
                lots[#lots+1]=b
                local product=meal.name(s,item,b)
                name=not name and product or name==product and name or "熟食"
                if b.id==u.windowLot then
                    selected,stock=#lots,b.n
                    label=({hand="手持",bag="背包",room="储物箱"})[bin].." · "..b.id
                end
            end
        end
    end
    if selected>0 then name=meal.name(s,item,lots[selected]) end
    u:button((name or "熟食").."    "..label.."    ›",function()
        local choice=lots[selected+1]
        u.windowLot,u.windowQty=choice and choice.id,1
    end,"batch",item)
    local n=math.min(stock,u.windowQty or 1)
    u:stepper("准备陈列",n.." 份",
        n>1 and function() u.windowQty=n-1 end or nil,
        n<stock and function() u.windowQty=n+1 end or nil)
    u:text("可用 "..stock.."    →    陈列 "..n.."    ·    原处剩 "..(stock-n))
    local batch=u.windowLot
    act("确认上架",function(x) W.list(x,n,nil,u.bag,batch,item) end,true,"price")
    u:button("返回",function() u.shutterStep=nil end,"choice")
end

local function priceTag(u,s,l,act)
    local amount=u.windowPrice or l.price
    u:head("价签    ·    "..W.label(s,l).." ×"..l.left)
    u:stepper("单价",amount.." CP",
        amount>1 and function() u.windowPrice,u.invalidTag=amount-1,nil end or nil,
        amount<C.maxPrice and function() u.windowPrice,u.invalidTag=amount+1,nil end or nil)
    u:input("输入单价",amount,function(v)
        local n=tonumber(v)
        u.invalidTag=not (n and math.type(n)=="integer" and n>=1 and n<=C.maxPrice)
        if not u.invalidTag then u.windowPrice=n end
    end)
    u:text("每份售价    ·    18:00 单独收船票")
    if u.invalidTag then u:text("请填写 1 至 "..C.maxPrice.." 的整数")
    else act("确认价格",function(x) W.price(x,amount) end,true) end
    if l.priced then u:button("保留原价",function() u.shutterStep=nil end,"choice") end
end

local function pending(u,s,w,act)
    local r=w.request
    if r and r.kind=="order" and r.viewing then
        u:head("晚班前送熟鱼 ×"..r.n)
        u:text(("自备食材   ·   本店营业窗   ·   %02d:%02d 前"):format(r.due%1440//60,r.due%60))
        u:text(("交付收款　%d CP    ·    超时取消，保留原货"):format(r.n*r.price))
        act("接下订单，暂停零售",function(x) W.catering(x,r.id,true,true) end,true,"done")
        act("谢绝订单",function(x) W.catering(x,r.id,false,true) end,false,"done")
        return true
    end
    local order=w.catering
    if order then
        local l=W.current(s)
        u:text(("晚班订单  ·  熟鱼 ×%d  ·  %02d:%02d 前"):format(order.n,order.due%1440//60,order.due%60))
        if w.sign=="food" and l and l.item=="Food" and l.left>=order.n and not w.request then
            act("交付餐点    +"..order.n*order.price.." CP",function(x) W.deliver(x,order.id,true) end,true,"done")
            return true
        end
        u:text("请把订单的熟鱼一起摆到窗台，先别开始零售。")
    end
end

local function storyPanel(u,s)
    local o,w=s.opening,s.opening.window
    local l=W.current(s)
    local stocked=l and l.left>0
    local function act(label,fn,primary,nextStep)
        u:act(label,function(x)
            assert(u:near("stall") and not x.opening.outside,"请回到柜台")
            return fn(x)
        end,function()
            u.message,u.shutterStep=nil,nextStep
            if nextStep=="price" then u.windowPrice,u.invalidTag=W.current(s).price,nil end
            if nextStep=="done" then clear(u) end
        end,primary and "primary" or "choice")
    end
    if A.day(s)==1 and not o.log.breakfast then
        u:text("先给自己做份早饭，吃鱼喝水后再来开店。")
        act("放下木盖板",function(x) W.open(x,false) end,false,"done")
        return
    end
    if pending(u,s,w,act) then return end
    local function repair()
        act("挂上扳手和齿轮",function(x) W.sign(x,"repair") end,not w.card and u.shutterStep~="drawer")
    end
    if not w.sign then
        if stocked then u:text("余货 ×"..l.left.." 未在售，开窗无人时仍有风险。") end
        if o.cabinet and not o.pump and not w.card then repair() end
        if not w.card then cupboard(u,s,act)
        else
            u:head("窗侧挂钩    ·    空")
            act("挂上熟食证",function(x) W.sign(x,"food") end,true)
            if o.cabinet and not o.pump then repair() end
        end
    elseif w.trading then
        u:head(w.sign=="food" and W.label(s,l).." ×"..l.left.."     "..l.price.." CP / 份" or "扳手和齿轮    ·    接修中")
        u:button("回到窗边",function() clear(u) end,"primary")
        act("暂停营业",function(x) W.trade(x,false) end)
    elseif w.sign=="repair" then
        if stocked then u:text("余货 ×"..l.left.." 暂停销售，开窗无人时仍有风险。") end
        if o.pump then u:text("已收原件，可换回熟食标识。")
        elseif A.open(s) then act("承接维修",function(x) W.trade(x,true) end,true,"done")
        else u:text("08:00 开市后可接修") end
    elseif not stocked then
        u:head("熟食    ·    未营业")
        chooseStock(u,s,act)
    elseif not l.priced or u.shutterStep=="price" then
        priceTag(u,s,l,act)
    else
        u:head(W.label(s,l).." ×"..l.left.."    ·    每份 "..l.price.." CP")
        if not w.guardChosen then act("看守人 · 本人",function(x) W.assign(x,nil) end,true)
        elseif A.open(s) then act("开始营业",function(x) W.trade(x,true) end,true,"done")
        else u:text("08:00 开市，摆好的货还在，届时回来营业。") end
        if next(s.staff) then staff(u,s,function(label,fn) act(label,fn) end) end
    end
    if w.sign=="food" and stocked and l.priced and u.shutterStep~="price" then
        act("修改价签",function(x) W.trade(x,false) end,false,"price")
    end
    if w.sign and not w.trading then
        local label=w.sign=="food" and "取下熟食标识" or "取下维修标识"
        act(label,function(x) W.unhook(x) end)
    end
    if stocked then act("撤回余货到储物箱    ×"..l.left,W.withdraw) end
    act("放下木盖板",function(x) W.open(x,false) end,false,"done")
end

function Panel.draw(u,s,suppressPrimary)
    local o,w=s.opening,s.opening.window
    if not u:near("stall") or o.outside then return u:text("请走到营业窗前") end
    local function act(label,fn,icon,primary,close)
        u:act(label,function(x)
            assert(u:near("stall") and not x.opening.outside,"请走到营业窗前")
            return fn(x)
        end,function()
            u.message=nil
            if close or primary then clear(u) end
        end,primary and "primary" or icon and "batch" or nil,icon)
    end
    local function shut(x) W.open(x,false) end
    if not w.open then
        if o.alarm then return u:text("警报中 · 已关窗") end
        -- Stay here to sign for the delivery after opening the shutter.
        return u:act("支起木盖板",function(x)
            assert(u:near("stall") and not x.opening.outside,"请走到营业窗前")
            W.open(x,true)
        end,function() u.message=nil end,"primary")
    end
    if o.alarm then return act("放下木盖板",shut,nil,true) end
    if not o.gift then return end
    if W.story(s) and not suppressPrimary then return storyPanel(u,s) end
    if not suppressPrimary and A.open(s) then
        local sign=u.windowSign or W.defaultSign(s)
        local food=sign=="food"
        local l=W.current(s)
        local stocked=l and l.left>0
        if w.trading and w.sign==sign then
            if food and stocked then
                u:head(A.goods.Food.name.." ×"..l.left.."    "..l.price.." CP / 份")
            else
                u:head("扳手标识    接修中")
            end
            u:button("回到窗边",function() clear(u) end,"primary")
            act("暂停营业",function(x) W.trade(x,false) end)
        elseif food and stocked then
            u:head("熟食标识    "..A.goods.Food.name.." ×"..l.left.."    "..l.price.." CP / 份")
            act("恢复营业",function(x) return W.start(x,"food") end,"Food",true)
        elseif food then
            display(u,s,act)
        elseif not o.pump then
            u:head("扳手标识    维修")
            act("挂牌接修",function(x) W.start(x,"repair") end,"SpareParts",true)
        end
        if food and (w.keeper or next(s.staff)) then staff(u,s,act) end
        if o.cabinet and not o.pump then
            u:button(food and "改挂扳手标识" or "改挂熟食标识",function()
                u.windowSign=food and "repair" or "food"
            end,"batch",food and "SpareParts" or "Food")
        end
    end
    local l=W.current(s)
    if l and l.left>0 then
        act("撤回余货    "..A.goods[l.item].name.." ×"..l.left,W.withdraw,l.item)
    end
    act("放下木盖板",shut,nil,false,true)
end
local function amount(n)
    if n==math.floor(n) then return tostring(math.floor(n)) end
    return ("%.2f"):format(n)
end
function Panel.math(u,s)
    if not W.story(s) or A.day(s)<C.shiftDay then return end
    u:button(u.shopMath and "收起算账示例" or "卖一份能留下多少？    试算",function() u.shopMath=not u.shopMath end)
    if not u.shopMath then return end
    local last=s.opening.window.lastSale
    if last then u:text(("最近售出 %d 份    实收 %d CP"):format(last.n,last.total)) end
    for i=#s.ledger,1,-1 do
        local e=s.ledger[i]
        if e.details and e.details.channel=="official" then
            local bought=false
            for _,l in ipairs(e.details.lines or {}) do
                if l.item=="Minnow" and l.buy then
                    u:text(("最近商行进鱼 %d 条    单价 %d CP"):format(l.n,l.price))
                    bought=true
                    break
                end
            end
            if bought then break end
        end
    end
    u:head("以下为示例    ·    没有计入电费和工资")
    local plan=require("Harbor.OpeningPlan")
    local fish,water,ticket=plan.shopPrices.Minnow[1],plan.shopPrices.CleanWater[1],plan.ticket
    local margin,life=C.samplePrice-fish,fish+water+ticket
    u:text(("卖 %d − 进鱼 %d = 每份余 %d CP"):format(C.samplePrice,fish,margin))
    u:text(("自己吃喝 %d ＋ 票 %d = 每天 %d CP"):format(fish+water,ticket,life))
    u:text(("卖两份 %+d CP    ·    卖三份 %+d CP"):format(2*margin-life,3*margin-life))
end
function Panel.plans(u,s)
    if not W.story(s) then return end
    local w=s.opening.window
    local r=w.request
    if r then
        local label,id=W.bubble(s,u:near("stall"))
        if label then
            u:act(label,function(x) return require("Harbor.Opening").reply(x,id,true,u:near("stall")) end,
                function(result)
                    if result=="repair" then u:go("openPump")
                    elseif result=="order" then u:go("openWindow") else clear(u) end
                end,"choice")
            u:act("婉拒",function(x) W.answer(x,id,false,u:near("stall")) end)
        else u:text("营业窗有人等候   ·   回柜台后处理") end
    end
    if w.catering then
        u:text(("熟鱼 ×%d   ·   %02d:%02d 前送至营业窗"):format(w.catering.n,w.catering.due%1440//60,w.catering.due%60))
    end
    if w.hireLead then
        u:button(u.hireHint and "收起看摊消息" or "有人找看摊的活",function() u.hireHint=not u.hireHint end)
        if u.hireHint then
            local cfg=require("Harbor.Config")
            for _,p in ipairs(cfg.candidates) do
                if p.main=="stall" then
                    u:text(("%s   %02d:%02d–%02d:%02d   %d CP / 日"):format(p.name,cfg.shift.from//60,cfg.shift.from%60,
                        cfg.shift.to//60,cfg.shift.to%60,p.wage))
                    break
                end
            end
            u:text("看摊可限熟食、份数和底价。也可提前备货。")
            u:text("示例 · 每份余 7，工资 10，多卖两份赚 4，只卖一份亏 3。")
        end
    end
    if w.firstSale then
        local f=w.firstSale
        u:text(("首单实收 %d CP    可用 %s → %s    票款 %d → %d 张"):format(f.total,amount(f.cash),
            amount(f.balance),f.oldTickets,f.tickets))
    end
    Panel.math(u,s)
end
return Panel
