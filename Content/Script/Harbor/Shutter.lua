-- EXP-01. One display, one live visit. Money, batches and merchant demand stay in Market.
local A=require("Harbor.Accounts")
local C=require("Harbor.ShutterConfig")
local M=require("Harbor.Market")
local People=require("Harbor.People")
local Staff=require("Harbor.Workshop")
local Config=require("Harbor.Config")
local Plan=require("Harbor.OpeningPlan")
local W={}
function W.story(s)
    local o=s.opening
    return o and o.rules==4 and not o.free
end
local function say(s,text,minutes)
    local w=s.opening.window
    w.scene={text=text,untilAt=s.now+(minutes or 5)}
    w.streetStop=s.now
end
local function hasKitchen(s)
    for _,p in ipairs(s.places) do
        if p.id=="kitchen" and not p.stowed and s.stations.kitchen then return true end
    end
end


function W.init(s)
    local o=s.opening
    o.window=o.window or {open=false,trading=false,sold=0,version=0,events={},visits=0,
        holder="player",license={food=true}}
    return o.window
end
function W.current(s)
    local id=s.opening.window.stall
    if id then
        for _,l in ipairs(s.stalls) do if l.id==id then return l end end
    end
end
local dishes=require("Harbor.Cargo").dishes
local function cooked(k)
    return k=="Food" or (A.goods[k] and A.goods[k].meal=="Food")
end
function W.available(s,item)
    if W.story(s) then
        local meal=require("Harbor.Meal")
        local n=0
        for _,k in ipairs(dishes) do
            if not item or k==item then n=n+meal.stock(s,k)+meal.stock(s,k,"room") end
        end
        return n
    end
    local count=0
    for _,b in ipairs(s.batches) do
        if b.item=="Food" and b.bin=="room" and b.owner=="self" and (not b.expires or b.expires>s.now) then
            count=count+b.n
        end
    end
    return count
end
-- The highlighted sign is a proposal. Changing it must not interrupt a visit
-- or move stock until the player actually opens for business.
function W.defaultSign(s)
    local o,w=s.opening,s.opening.window
    if w.trading then return w.sign end
    if o.cabinet and not o.free and not o.pump and o.log and not o.log.service then return "repair" end
    return "food"
end
local function invalidate(w)
    w.version,w.request=w.version+1,nil
end
function W.alarm(s)
    local w,l=s.opening.window,W.current(s)
    invalidate(w)
    w.trading,w.nextVisit,w.passer=false,nil,nil
    if l then l.active=false end
end
function W.open(s,yes)
    local w=s.opening.window
    assert(not yes or not s.opening.alarm,"警报期间请保持关窗")
    if not yes then W.alarm(s) end
    w.open=yes
end
local function blocked(s,sign)
    local o,w=s.opening,s.opening.window
    if o.alarm then return "警报期间暂停售货" end
    if not w.open then return "请先支起木盖板" end
    if not o.gift then return "请先收下窗口的物资" end
    if not sign then return "请先挂上营业标识" end
    if sign=="food" then
        if w.holder~="player" then return "熟食证持有人与本人不符" end
        if not w.license.food then return "缺少熟食经营许可" end
        if W.story(s) then
            if not w.card then return "先从柜台抽屉取出熟食证" end
            if not hasKitchen(s) then return "先摆好食品台再挂证" end
        end
    elseif sign=="repair" then
        if not o.cabinet then return "先用钥匙打开维修工具柜" end
        if o.pump or s.commission then return "请先交还手头的送修件" end
    else return "标识不符" end
end
function W.takeCard(s)
    local w=s.opening.window
    assert(w.open and s.opening.gift and not s.opening.alarm and not s.opening.outside,"请在柜台收件后查看抽屉")
    assert(w.license.food and w.holder=="player","没有本人的熟食营业资格证")
    if not w.card then w.card=A.id(s,"熟食证") end
    return w.card
end
function W.unhook(s)
    local w=s.opening.window
    assert(w.open and not s.opening.outside and not w.trading,"先暂停营业再取下标识")
    W.alarm(s)
    w.sign=nil
end
function W.sign(s,sign)
    local reason=blocked(s,sign)
    assert(not reason,reason)
    local w=s.opening.window
    if w.sign==sign then return end
    if W.story(s) then assert(not w.sign,"先取下挂钩上的标识") end
    W.alarm(s)
    w.sign=sign
end
function W.list(s,n,price,bag,batch,item)
    local w,l=s.opening.window,W.current(s)
    assert(w.sign=="food","请先挂上熟食标识")
    local reason=blocked(s,w.sign)
    assert(not reason,reason)
    assert(not l or l.left==0,"已有陈列，请先撤回余货")
    if W.story(s) then
        assert(not s.opening.outside,"请回到柜台陈列")
        -- Own counter can be laid out before opening. Move real batches only on
        -- confirmation; picked-up food goes first and no warehouse copy is made.
        local Meal=require("Harbor.Meal")
        local b=batch and assert(A.findBatch(s,batch),"所选批次已转出")
        item=item or (b and b.item) or "Food"
        assert(cooked(item) and A.int(n)<=W.available(s,item),"可用数量不足，请调整陈列份数")
        local carry=math.min(n,Meal.stock(s,item))
        if b then
            assert(b.item==item and b.n>=n and (b.bin=="room" or b.bin=="hand" or b.bin=="bag")
                and Meal.first(s,item,b.bin,b.id),"所选批次不够陈列")
            carry=b.bin=="room" and 0 or n
        end
        assert(carry<=A.space(s),"柜台和储物箱已满，先腾出位置")
        local id=A.id(s,"stall")
        if n>carry then A.move(s,item,n-carry,"room",id,batch) end
        local offer=price and A.int(price,C.maxPrice)
        W.alarm(s)
        w.stall,w.guardChosen=id,nil
        table.insert(s.stalls,{id=id,item=item,left=n,price=offer or (item=="Food" and C.samplePrice or A.goods[item].bid),priced=offer~=nil,
            keeper=w.keeper,active=false,shutter=true,sold=0,earned=0,receipts={},opened=s.now})
        if carry>0 then Meal.transfer(s,item,carry,id,bag,batch) end
        return id
    end
    assert(A.open(s),"08:00 开市后可陈列")
    local id=M.listStall(s,"Food",n,price,w.keeper)
    W.alarm(s)
    w.stall=id
    l=W.current(s)
    l.shutter,l.active=true,false
    return l.id
end
function W.price(s,price)
    local w,l=s.opening.window,W.current(s)
    assert(l and l.left>0 and w.open and w.sign=="food" and not s.opening.alarm,"先把商品摆上窗台")
    A.int(price,C.maxPrice)
    if l.price~=price then
        invalidate(w)
        if w.trading then w.nextVisit=s.now+C.firstVisit end
    end
    l.price,l.priced,w.priceMiss=price,true,nil
end
function W.withdraw(s)
    local l=assert(W.current(s),"没有陈列")
    if s.opening.window.sign=="food" then W.alarm(s) end
    A.release(s,l.id)
    l.left=0
    s.opening.window.stall=nil
end
function W.trade(s,yes)
    if not yes then return W.alarm(s) end
    local w,l=s.opening.window,W.current(s)
    local reason=blocked(s,w.sign)
    assert(not reason,reason)
    assert(A.open(s),"营业时间为 08:00 至 22:00")
    if w.sign=="food" then
        assert(l and l.left>0 and cooked(l.item),"请先陈列可售熟食")
        if W.story(s) then
            assert(A.day(s)>1 or s.opening.log.breakfast,"吃完早饭、喝完水，再开始营业")
            assert(l.priced,"请确认每份售价")
            assert(w.guardChosen,"请选择看守人")
            assert(not s.opening.outside,"请回到窗口营业")
        end
        l.active=true
    end
    if not w.trading then
        invalidate(w)
        w.trading,w.nextVisit=true,s.now+C.firstVisit
    end
end
-- Called inside the panel's transaction. Signing, displaying and starting
-- sales share one receipt. A paused window resumes its existing display.
function W.start(s,sign,n,price)
    assert(not W.story(s),"请在窗口分步挂牌、陈列并选择看守人")
    local o,w=s.opening,s.opening.window
    local l=W.current(s)
    assert(not o.outside and A.open(s),"请在营业时间回到窗口")
    assert(not w.trading or w.sign~=sign,"已经在营业")
    if sign=="food" and n then
        assert(not l or l.left==0,"已有陈列，请先撤回余货")
        assert(A.int(n)<=W.available(s),"可售数量已变动")
        A.int(price,C.maxPrice)
    elseif sign=="food" then
        assert(l and l.left>0,"没有可续售的陈列")
    end
    W.sign(s,sign)
    if sign=="food" and n then W.list(s,n,price) end
    W.trade(s,true)
    if sign=="food" then return w.stall end
end
function W.assign(s,i)
    local w,l=s.opening.window,W.current(s)
    local p=s.staff[i]
    assert(not i or (p and p.trade and (p.main=="stall" or p.second=="stall" and p.secondary~=false)),"员工未获看摊授权")
    w.keeper,w.contract,w.guardChosen=i,p and p.contract,true
    if l then
        -- When a contract ends Workshop releases all of that employee's stalls.
        -- The owner still controls whether this particular window is trading.
        l.keeper,l.active=i,w.trading and w.sign=="food" and l.left>0
    end
end
local function guard(s,near)
    local o,w=s.opening,s.opening.window
    if near and not (o.outside or s.playerTask or s.sleepUntil or s.carry or s.game) then return "player" end
    local p=s.staff[w.keeper]
    if w.sign=="food" and p and p.contract==w.contract and p.trade and Staff.on(s,p) and p.serving
        and (p.main=="stall" or p.second=="stall" and p.secondary~=false)
        and not (p.busy or p.haul or p.activeTask) then return w.keeper end
end
function W.guarded(s,near) return guard(s,near)~=nil end

-- Silent event. Persist even misses and races so a reload cannot reroll a completed attempt.
function W.loss(s,id,near)
    local w,l=s.opening.window,W.current(s)
    if w.events[id] then return w.events[id].lost end
    local event={lost=false,at=s.now}
    if w.open and l and l.left>0 and A.count(s,l.item,l.id)>0
        and not W.guarded(s,near) and A.draw(s,100)<=C.unattended then
        local b=A.preview(s,l.item,1,l.id)[1].batch
        event.batch,event.stall,event.lost=b.id,l.id,true
        A.move(s,l.item,1,l.id,nil,b.id)
        l.left=l.left-1
    end
    w.events[id]=event
    return event.lost
end
function W.theftId(s)
    local id="街摊取物/"..A.day(s)
    if A.open(s) and not s.opening.window.events[id] then return id end
end
function W.steal(s,id)
    local o,w=s.opening,s.opening.window
    if w.events[id] and w.events[id].text then return w.events[id].text end
    assert(o.outside and id and W.theftId(s)==id,"街摊未营业或今日已试过")
    local m,item=s.merchants.street,C.theftItem
    assert(M.standard(m,item)>0,"摊上没有可拿的现货")
    assert(A.space(s)>0,"仓库空间不足")
    local event={at=s.now,caught=A.draw(s,100)<=C.noticed}
    if event.caught then
        event.paid=math.min(s.cash,C.compensation)
        event.unpaid=C.compensation-event.paid
        event.reputation=id.."/声望"
        People.record(s,C.shopkeeper,"街摊偷窃",-C.reputation,event.reputation)
        s.trust=s.trust-C.reputation
        if event.paid>0 then
            event.payment=A.money(s,"街摊赔偿",-event.paid,id.."/赔偿").id
            m.cash=m.cash+event.paid
        end
        event.text="被发现 · 声望 −"..C.reputation.." · 赔偿 "..event.paid.." CP"
        if event.unpaid>0 then event.text=event.text.." · 未付 "..event.unpaid end
    else
        event.batch=A.add(s,item,1).id
        m.stock[item]=m.stock[item]-1
        event.text=A.goods[item].name.." ×1 已入库"
    end
    s.revision=s.revision+1
    w.events[id]=event
    return event.text
end

-- Keep dish identity on the listing. Basic cooked variants share Food but
-- still carry their recipe labels on their lots.
function W.label(s,l,n)
    if not W.story(s) then return A.goods.Food.name end
    local meal=require("Harbor.Meal")
    local name
    if n then
        for _,part in ipairs(A.preview(s,l.item,n,l.id)) do
            local label=meal.name(s,l.item,part.batch)
            if name and label~=name then return "熟食" end
            name=label
        end
    else
        for _,b in ipairs(s.batches) do
            if b.bin==l.id and b.item==l.item and b.n>0 then
                local label=meal.name(s,b.item,b)
                if name and label~=name then return "熟食" end
                name=label
            end
        end
    end
    return name or "熟食"
end
local function lotIds(s,l,n)
    local parts={}
    for _,part in ipairs(A.preview(s,l.item,n,l.id)) do
        local b=part.batch
        if b.owner~="self" or b.expires and b.expires<=s.now then return end
        parts[#parts+1]=b.id.."/"..part.n.."/"..b.quality
    end
    return table.concat(parts,"|")
end
local function valid(s,w,r)
    if not (r and w.trading and r.version==w.version and r.deadline>s.now and A.open(s))
        or blocked(s,w.sign) then return false end
    if r.kind=="repair" then return w.sign=="repair" end
    if r.kind=="order" then return w.sign=="food" and not w.catering and s.now<r.due end
    local l,m=W.current(s),s.merchants[r.buyer]
    return w.sign=="food" and l and l.active and l.id==r.stall and l.price==r.listed
        and l.left>=r.n and A.count(s,l.item,l.id)>=r.n
        and r.batches and lotIds(s,l,r.n)==r.batches
        and m and m.need[l.item]>=r.n and m.cash>=r.n*r.price and m.lastSale~=s.now
end
-- Recompute authority at checkout. An exceptional override never edits the contract.
local function route(s,r,near)
    local i=guard(s,near)
    if not i then return "wait" end
    if r.kind=="repair" or r.kind=="order" then return i=="player" and "ask" or "wait" end
    if i=="player" then return r.price==r.listed and "sell" or "ask" end
    local p=s.staff[i]
    if r.price<(p.floor or 0) or r.n*r.price>p.limit
        or p.windowItem and p.windowItem~="Food" or r.n>(p.windowUnits or 9999) then
        return r.special and "ask" or "reject",i
    end
    return "sell",i
end
local function settle(s,near,answer)
    local w=s.opening.window
    local r=w.request
    if not valid(s,w,r) then
        w.request=nil
        if r and w.trading then
            -- The next appointment is measured from departure. Otherwise a
            -- long wait silently replaces the old quote with an identical one.
            w.nextVisit=s.now+C.visit
            if r.deadline<=s.now then A.note(s,"顾客等不及，已经离开") end
        end
        return "expired"
    end
    local action,proxy=route(s,r,near)
    if action=="wait" then return "wait" end
    if action=="ask" then
        local applicant=proxy and s.staff[proxy].contract or "player"
        if answer==nil then r.applicant=applicant return "ask" end
        if r.applicant~=applicant then return "expired" end
    end
    if action=="reject" or answer==false then
        w.request,w.nextVisit=nil,s.now+C.visit
        return "rejected"
    end
    if r.kind=="order" then
        -- Opening the terms is not acceptance. Keep the original deadline.
        r.viewing=true
        return "order"
    end
    -- One pump can be in custody. Keep the lid up for inspection and hand-back.
    if r.kind=="repair" then W.alarm(s) return "repair" end
    local l=W.current(s)
    local count,cash=l.left,A.balance(s)
    if W.story(s) then r.itemName=W.label(s,l,r.n) end
    M.shutterSale(s,l,r,proxy)
    w.sold,w.request=w.sold+r.n,nil
    if W.story(s) then
        local after=A.balance(s)
        local ticket=Plan.ticket
        local first=not w.firstSale
        local rec={id=r.id,at=s.now,cash=cash,balance=after,n=r.n,before=count,left=l.left,
            total=r.price*r.n,buyer=r.buyer,itemName=r.itemName,oldTickets=math.floor(cash/ticket),tickets=math.floor(after/ticket)}
        w.lastSale=rec
        if first then w.firstSale=A.copy(rec) end
        w.leaving=s.now+3
        w.priceMiss=nil
        local text=("%s ×%d  +%d CP    盘中 %d → %d"):format(r.itemName,r.n,rec.total,count,l.left)
        say(s,text,first and 22 or 9)
        if first then
            local amount=require("Harbor.CommerceView").amount
            w.scene.follow=("可用 %s → %s CP    票款 %d → %d 张"):format(amount(cash),amount(after),
                rec.oldTickets,rec.tickets)
            w.scene.followAt=s.now+10
        end
    end
    if l.left==0 then W.alarm(s) else w.nextVisit=s.now+C.visit end
    return "sold"
end
function W.answer(s,id,yes,near)
    local w=s.opening.window
    if not w.request or w.request.id~=id then return "expired" end
    return settle(s,near,yes)
end
function W.bubble(s,near)
    local w=s.opening.window
    local r=w.request
    if not valid(s,w,r) then return end
    local action,proxy=route(s,r,near)
    if action~="ask" or r.applicant~=(proxy and s.staff[proxy].contract or "player") then return end
    if r.kind=="repair" then return "需求：修一台水泵",r.id end
    if r.kind=="order" then return "需求：晚班前送熟鱼 ×"..r.n,r.id end
    local total,less=r.n*r.price,r.n*(r.listed-r.price)
    return ("%s ×%d | 报价 %d"):format(W.label(s,W.current(s),r.n),r.n,total)..(less>0 and " ↓"..less or ""),r.id
end

function W.catering(s,id,agree,near)
    local w=s.opening.window
    local r=w.request
    assert(near and guard(s,near)=="player" and r and r.id==id and r.kind=="order"
        and r.viewing and valid(s,w,r),"请在窗口核对有效需求")
    if not agree then
        w.request,w.nextVisit=nil,s.now+C.visit
        return
    end
    W.alarm(s)
    w.catering={id=id,buyer=r.buyer,n=r.n,price=r.price,due=r.due}
    A.note(s,"已接单 · 晚班前送熟鱼 ×"..r.n,"openGuide")
end
function W.deliver(s,id,near)
    local w,l=s.opening.window,W.current(s)
    local c=w.catering
    assert(c and c.id==id and c.due>s.now and A.open(s),"订单已结清或超时")
    assert(near and guard(s,near)=="player" and not w.request,"先到柜台并暂停接待")
    assert(w.sign=="food" and not blocked(s,w.sign),"请挂好熟食证并支窗")
    assert(l and l.item=="Food" and l.left>=c.n and A.count(s,l.item,l.id)>=c.n,"请在窗台备足 "..c.n.." 份熟鱼")
    local m=s.merchants[c.buyer]
    assert(m and m.need.Food>=c.n and m.cash>=c.n*c.price and m.lastSale~=s.now,"顾客钱款或需求发生变化")
    local r={id=c.id,kind="food",version=w.version,buyer=c.buyer,price=c.price,n=c.n,
        listed=l.price,deadline=c.due,stall=l.id,batches=lotIds(s,l,c.n),applicant="player"}
    assert(r.batches,"交付批次已经失效")
    local trading=w.trading
    w.request,w.trading,l.active=r,true,true
    assert(settle(s,near,true)=="sold","交付失败")
    w.catering=nil
    if not trading then W.alarm(s) end
end
local function tutorialOffer(s,w,r)
    local o=s.opening
    return not o.free and o.wakeDay==1 and A.day(s)==1 and w.visits==1 and w.sold==0
        and r and r.kind=="food" and r.price<r.listed
end
function W.visit(s,near,shift)
    local w,l=s.opening.window,W.current(s)
    if w.request or not (A.open(s) and w.trading) or blocked(s,w.sign) then return end
    local r={version=w.version,deadline=s.now+C.wait,kind=w.sign}
    if w.sign=="food" then
        if not (l and l.active and l.left>0) then return end
        local price=l.price
        -- Ordinary purchases use the shelf price. Bulk requests are all-or-nothing.
        local bulk=not shift and l.left>=C.portion and price>C.discount
        local n=bulk and C.portion or 1
        local budget=shift and C.shiftBudget or W.story(s) and l.item=="Food" and w.sold==0 and C.firstBudget
        local offer=price-(bulk and C.discount or 0)
        if not budget then offer=math.min(offer,l.item=="Food" and s.quotes.Food.q or A.goods[l.item].bid) end
        if budget and offer>budget then
            w.priceMiss,w.leaving,w.nextVisit=price,s.now+3,s.now+C.visit
            say(s,"这个价，我还是赶食堂吧。    ·    可改价",7)
            return "expensive"
        end
        if A.count(s,l.item,l.id)<n then return end
        r.batches=lotIds(s,l,n)
        if not r.batches then return end
        for _,i in ipairs(People.customers(s)) do
            local id=M.contact(s,i)
            local m=s.merchants[id]
            if m.lastSale~=s.now and m.need[l.item]>=n and m.cash>=offer*n then r.buyer=id break end
        end
        if not r.buyer then return end
        w.visits=w.visits+1
        r.stall,r.listed,r.n,r.price=l.id,price,n,offer
        if tutorialOffer(s,w,r) then r.deadline=s.now+C.firstOfferWait end
        r.special=bulk or (C.specialEvery>0 and w.visits%C.specialEvery==0)
        if shift then
            r.shift,r.deadline=true,w.shift.deadline
        elseif W.story(s) and l.item=="Food" and A.day(s)>=3 and w.sold>0 and not w.catering and not w.keeper
            and C.cateringEvery>0 and w.visits%C.cateringEvery==0 and s.now%1440<C.cateringDue-60 then
            r.kind,r.price,r.n,r.due="order",C.cateringPrice,C.cateringQty,s.now-s.now%1440+C.cateringDue
        end
    end
    r.id=A.id(s,"窗访")
    w.request=r
    return settle(s,near)
end
-- The morning shift happens whether or not the player heard about it.
-- A worker who sees an empty tray can wait, but leaves at a fixed absolute time.
function W.nextTime(s)
    if not W.story(s) then return end
    local w=s.opening.window
    local t=(C.shiftDay-1)*1440+(Plan.shiftFrom or Config.day.open)
    if w.shift then
        t=w.shift.finish or w.shift.nextAt or w.shift.deadline
    end
    if w.catering and (not t or t<=s.now or w.catering.due<t) then t=w.catering.due end
    if t and t>s.now then return t end
end
local function demandConflict(s,near)
    local w=s.opening.window
    if not w.hireLead and s.playerTask and not W.guarded(s,near) then
        for _,task in ipairs(s.work or {}) do
            if task.id==s.playerTask and task.station=="kitchen" then
                w.hireLead=s.now
                A.note(s,"有人找看摊的活 · 见今日安排","openGuide")
                return
            end
        end
    end
end
local function shiftTick(s,near)
    if A.day(s)~=C.shiftDay or not A.open(s) then return false end
    local t=(C.shiftDay-1)*1440+(Plan.shiftFrom or Config.day.open)
    if s.now<t or s.now>=t+C.shiftEnd then return false end
    local w=s.opening.window
    local a=w.shift
    if not a then
        a={nextAt=t,index=0}
        w.shift=a
    end
    if a.finish then return w.sign~="repair" end
    if a.nextAt and s.now>=a.nextAt then
        a.index,a.nextAt=a.index+1,nil
        a.deadline=math.min(t+C.shiftEnd,s.now+C.shiftWait)
        if w.sign=="repair" and w.open then
            a.result,a.finish="repair",t+C.shiftEnd
            say(s,"换班的工人经过维修铺",4)
            return false
        end
        local l=W.current(s)
        if a.index==2 and (not l or l.left==0) then
            say(s,"明天也这个时候开吗？",6)
            a.empty,a.finish=true,t+C.shiftEnd
            w.leaving=s.now+4
            return true
        end
        if not w.trading or not W.guarded(s,near) or not l or l.left<1 then
            say(s,"有现成的吗？我得赶班。",6)
        end
    end
    if a.nextAt then return true end
    demandConflict(s,near)
    if s.now>=a.deadline or not w.open and s.opening.alarm then
        if w.request and w.request.shift then w.request=nil end
        a.result,a.finish="missed",t+C.shiftEnd
        w.leaving=s.now+3
        say(s,"工人看了看钟，赶去上班了",6)
        return true
    end
    if w.open and w.sign=="repair" then
        a.result,a.finish="repair",t+C.shiftEnd
        return false
    end
    if w.open and w.trading and w.sign=="food" then
        local result=w.request and settle(s,near) or W.visit(s,near,true)
        if result=="sold" then
            a.result,a.sales="sold",(a.sales or 0)+1
            if a.index==1 then a.nextAt=s.now+C.secondDelay else a.finish=t+C.shiftEnd end
        elseif result=="expensive" or result=="rejected" then
            a.result,a.finish=result,t+C.shiftEnd
        end
    end
    return true
end
local function passer(s,near,l,protected)
    local w=s.opening.window
    if not W.story(s) then
        if not protected and l and l.left>0 and s.now%C.visit==0 and not W.guarded(s,near) then
            W.loss(s,"窗台/"..s.now,near)
        end
        return
    end
    -- The room draw is silent. Keep the exact pile/version being approached,
    -- so a later person cannot take a newly laid tray in the same spot.
    if w.passer then
        local p=w.passer
        if protected or not l or l.id~=p.stall or l.left<1 or W.guarded(s,near) then
            w.passer=nil
        elseif s.now>=p.take then
            W.loss(s,p.id,near)
            w.passer,w.leaving=nil,s.now+3
        end
    elseif not protected and l and l.left>0 and not w.request and s.now%C.visit==0
        and not W.guarded(s,near) and (not w.leaving or s.now>=w.leaving) then
        w.passer={id="窗台/"..s.now,stall=l.id,take=s.now+C.passerMinutes}
    end
end
function W.hud(u,s,out)
    if not W.story(s) then return end
    local o,w=s.opening,s.opening.window
    local a=w.shift
    local waiting=a and not a.finish and not a.nextAt and a.deadline>s.now
    if not o.outside and w.open then
        local p=w.passer
        local left=p and p.take-s.now
        if p then out.windowPhase=left>=3 and 1 or left==2 and 2 or 3
        elseif w.leaving and s.now<w.leaving and not w.request and not waiting then out.windowPhase=4 end
        local lead=w.trading and not w.request and w.nextVisit and w.nextVisit>s.now
            and w.nextVisit-s.now<=C.firstVisit and not (a and a.finish and s.now<a.finish)
        local caller=o.log.breakfast and w.sold==0 and s.now-o.log.breakfast.at<Plan.firstLessonMinutes
        if lead and not out.windowPhase then
            local l=W.current(s)
            local reach=w.sign=="food" and l and l.left>0 and l.left<C.portion
                and l.price<=(l.item~="Food" and A.goods[l.item].bid or w.sold==0 and C.firstBudget or s.quotes.Food.q)
                and u.near and W.guarded(s,u:near("stall"))
            out.windowPhase=w.nextVisit-s.now>1 and 1 or reach and 3 or 2
        end
        local tap=w.tapUntil and s.now<w.tapUntil
        out.customer=not not (out.customer or waiting or out.windowPhase or lead or caller or tap)
    end
    if not u.page and not out.game and not out.bubble and not o.alarm and not o.outside
        and w.tapUntil and s.now<w.tapUntil and s.playerTask then
        out.guideTitle,out.guideHint,out.actionTarget,out.guideTarget="窗板响了一下    ·    WASD 可暂离","",nil,nil
    elseif not u.page and not out.game and not out.bubble and not o.alarm and w.scene
        and w.scene.untilAt>s.now and not o.outside then
        local text=w.scene.followAt and s.now>=w.scene.followAt and w.scene.follow or w.scene.text
        out.guideTitle,out.guideHint,out.actionTarget,out.guideTarget=text,"",nil,nil
    end
end
function W.tick(s,near)
    local o,w,l=s.opening,s.opening.window,W.current(s)
    local worker=s.staff[w.keeper]
    if w.keeper and (not worker or worker.contract~=w.contract or not worker.trade) then W.assign(s,nil) end
    local rush=false
    if W.story(s) then
        if w.catering and w.catering.due<=s.now then
            w.catering=nil
            A.note(s,"晚班已过 · 熟鱼订单到期，原货保留")
        end
        if w.request then demandConflict(s,near) end
        rush=shiftTick(s,near)
    end
    if not w.open or not A.open(s) or s.opening.alarm then
        if w.trading then W.alarm(s) end
        return
    end
    if w.trading and blocked(s,w.sign) then W.alarm(s) end
    -- Keep the first timed choice legible. Stock can still be withdrawn or
    -- spoil, and the ordinary unattended risk returns as soon as the visit ends.
    local r=w.request
    local firstQuote=C.protectFirstOffer and tutorialOffer(s,w,r) and s.now<r.deadline
    passer(s,near,l,firstQuote)
    if rush or w.passer then return end
    if w.sign=="food" and (not l or l.left==0) then
        if w.trading then W.alarm(s) end
        return
    end
    if w.request then settle(s,near) return end
    if w.trading and s.now>=w.nextVisit then
        w.nextVisit=s.now+C.visit
        W.visit(s,near)
    end
end
return W
