local Cast=require("Harbor.Cast")
local icons=require("Harbor.Cargo").icons
-- One closure per local world. Slate holds opaque action handles, never wallet or stock copies.
local C=require("Harbor.Config")
local A=require("Harbor.Accounts")
local W=require("Harbor.Workshop")
local D=require("Harbor.Day")
local S=require("Harbor.Snapshot")
local Trade=require("Harbor.CommercePanel")
local View=require("Harbor.CommerceView")
local Jobs=require("Harbor.WorkshopPanel")
local Room=require("Harbor.RoomLayout")
local People=require("Harbor.People")
local Social=require("Harbor.PeoplePanel")
local Story=require("Harbor.TideStory")
local Guide=require("Harbor.TideGuide")
local O=require("Harbor.Opening")
local OG=require("Harbor.OpeningGuide")
local OV=require("Harbor.OpeningView")
local Plan=require("Harbor.OpeningPlan")
local U={}
U.__index=U
local apps=C.wrist.apps
local names={energy="电费账单",powerConfirm="确认电费",wallet="钱包",market="行情",inventory="库存",orders="订单",workshop="工坊",staff="员工",
    workAlert="工序已中断",people="街坊与人脉",person="交谈",relocation="资格与迁居",recruitment="候选与合同",training="熟练与成长",
    bills="账单",goodsDetail="商品详情",statement="流水明细",receipt="单笔明细",route="街区导览",crateOverflow="拆箱暂存",
    contacts="联系人",messages="消息",goals="任务",identity="身份",home="手环",menu="方舟商埠",
    layout="工位布局",pause="暂停",stall="门口摊位",shop="街市商行",bed="住处",decision="待处理",ending="本局结算",settings="设置",quit="离开第七码头"}
for _,r in ipairs(C.recipes) do names[r.id]=r.name end
names.guide,names.book,names.origin,names.thanks,names.passTime="潮巷手记","经营手册","潮巷 · 靠岸","街坊回信","等候确认"
names.business="自营备货"
for k,v in pairs(OV.names) do names[k]=v end
function U.time(t)
    return string.format("第%d天  %02d:%02d",t//1440+1,t%1440//60,t%60)
end
function U:near(id)
    return self.focus:find("|"..id.."|",1,true)~=nil or
        (id=="store" and self.focus:find("|crate|",1,true)~=nil) or
        (id=="shop" and self.focus:find("|npc6|",1,true)~=nil)
end
function U:clearTrade() self.buy,self.sell,self.draft,self.counter={},{},nil,nil end
function U:go(id,orderId)
    if self.s and self.s.opening then
        if id=="route" then id="openMap" end
        if id=="stall" then id="openWindow" end
        if id=="repair" then
            assert(self:near(id),"请到维修台附近")
            id="openCabinet"
        end
    end
    if id=="orders" then self.orderId=orderId end
    self.stack[#self.stack+1]=self.page
    self.page=id
end
function U:action(fn)
    if not fn then return "" end
    self.handle=self.handle+1
    local key="do"..self.handle
    self.actions[key]=fn
    return key
end
function U:button(label,fn,kind,value)
    if kind=="primary" or kind=="batch" then value=icons[value] or value end
    table.insert(self.rows,{label,self:action(fn),kind,value})
end
function U:stepper(label,value,less,more)
    table.insert(self.rows,{label,self:action(less),"stepper",value,"",self:action(more)})
end
function U:section(column,title)
    table.insert(self.rows,{title,"","section",column})
end
function U:tile(label,fn,icon,source,drop,tip,selected,continuation)
    table.insert(self.rows,{label,self:action(fn),"tile",icons[icon] or icon or "",source or "",self:action(drop),tip or "",
        selected and "selected" or "",continuation and "continuation" or ""})
end
function U:product(label,fn,icon,detail,qty)
    local key=self:action(fn)
    table.insert(self.rows,{label,key,"product",icons[icon] or icon,key,self:action(detail),tostring(qty)})
end
function U:text(label,kind,value) table.insert(self.rows,{label,"",kind,value}) end
function U:head(label) table.insert(self.rows,{label,"","head"}) end
function U:input(label,value,fn)
    self.handle=self.handle+1
    local key="do"..self.handle
    self.actions[key]=fn
    table.insert(self.rows,{label,key,"edit",tostring(value or "")})
end
function U:act(label,fn,after,kind,value)
    self:button(label,function()
        local ok,result=A.commit(self.s,"业务"..(self.s.serial+1),function(x)
            x.serial=x.serial+1
            return fn(x)
        end)
        if not ok then error(result,0) end
        self.message="已办理 · "..label
        if after then after(result) end
    end,kind,value)
end
function U:goods()
    local g=A.goods[self.item]
    self:button("货物   "..g.name.."     仓库 "..A.count(self.s,g.id,"room").."    ›",function()
        for i,item in ipairs(C.goods) do
            if item.id==self.item then
                local nextItem=C.goods[i%#C.goods+1]
                self.item,self.price,self.batch=nextItem.id,nextItem.base,nil
                break
            end
        end
    end)
end
function U:quantity(price)
    self:head("数量    "..self.qty..(price and "       单价    "..self.price.." CP" or ""))
    for _,n in ipairs({-1,1,10}) do
        self:button("数量 "..string.format("%+d",n),function() self.qty=math.max(1,math.min(999,self.qty+n)) end)
    end
    if price then
        for _,n in ipairs({-1,1,10}) do
            self:button("单价 "..string.format("%+d",n),function() self.price=math.max(1,math.min(9999,self.price+n)) end)
        end
    end
end
function U:nextStaff(s,i)
    for _,j in ipairs(A.keys(s.staff)) do if not i or j>i then return j end end
end
function U:lamp(s)
    local id=self.page
    local P=require("Harbor.Production")
    self:head("照明 · "..(P.lit(s,id) and "已覆盖" or "当前工位无光"))
    self:text("储能 "..(s.battery or 0).."/"..C.light.battery.." 分 · 灯油 "..(s.oil or 0).."/"..C.light.oilCapacity.." 分")
    local function light(label,mode)
        self:act(label,function(x)
            assert(self:near(id),"请走近灯具放置点")
            P.light(x,id,mode)
        end)
    end
    if not A.power(s) then
        light("在此打开储能灯","battery")
        light("在此点油灯","oil")
        if s.light then light("熄灯 · 保留余量","off") end
    end
    light("补油 · 燃料 × 1","refill")
    if s.opening and s.opening.rules==4 then
        for _,k in ipairs({"Kerosene","FishOil"}) do
            if A.count(s,k,"room")>0 then light("补油 · "..A.goods[k].name.." × 1",k) end
        end
    end
end

-- External backpack operations remain authoritative. V1 holds only provenance for its contents.
local function readBag(s,bag)
    if not bag then return end
    for _,g in ipairs(C.goods) do
        local k=g.id
        local delta=bag:GetCount(k)-A.count(s,k,"bag")
        if delta>0 then A.add(s,k,delta,"bag")
        elseif delta<0 then A.move(s,k,-delta,"bag",nil) end
    end
end
local function restoreBag(s,bag)
    if not bag then return end
    local before={}
    for _,g in ipairs(C.goods) do
        local k=g.id
        before[k]=bag:GetCount(k)
        if before[k]>0 then assert(bag:RemoveItem(k,before[k])) end
    end
    for _,g in ipairs(C.goods) do
        local n=A.count(s,g.id,"bag")
        if n>0 and bag:AddItem(g.id,n)>0 then
            for k in pairs(before) do
                local count=bag:GetCount(k)
                if count>0 then bag:RemoveItem(k,count) end
            end
            for k,count in pairs(before) do if count>0 then bag:AddItem(k,count) end end
            error("背包容量发生变化，无法继续")
        end
    end
end
function U:start(snapshot,mode,kit)
    local s=snapshot and S.decode(snapshot) or D.new(mode)
    People.init(s)
    if not self.startBag then
        self.startBag={batches={},serial=0,now=C.day.start}
        readBag(self.startBag,self.bag)
    end
    if snapshot or self.s then restoreBag(snapshot and s or self.startBag,self.bag) end
    if not snapshot and mode=="opening" and Plan.rules==4 then
        restoreBag(s,self.bag)
    elseif not snapshot then readBag(s,self.bag) end
    self.s,self.page,self.walk,self.stack,self.workers=s,nil,nil,{},{}
    self.batch,self.keeper,self.preview=nil,nil,nil
    self.qty,self.price,self.item,self.channel=1,C.goods[1].base,C.goods[1].id,"official"
    self.orderId,self.layoutId,self.message=nil,nil,nil
    self.partner,self.proxy,self.quote,self.marketItem,self.deal=nil,nil,nil,nil,nil
    self.movePreview,self.person,self.destination,self.suspendedPage=nil,nil,nil,nil
    self.inspector,self.smoke,self.fine,self.pure,self.origin=nil,nil,nil,nil,nil
    self.shopShelf,self.shopPage=nil,nil
    self.listId,self.stallId,self.pickup,self.onlyOrders=nil,nil,nil,nil
    self.gridPick,self.gridBatch,self.gridPage,self.forfeit=nil,nil,nil,nil
    self.bagOpen,self.zoom,self.noticeSeen=nil,nil,nil
    self:clearTrade()
    self.restore=s.now
    self.windowQty,self.windowPrice,self.windowSign,self.cookQty=nil,nil,nil,nil
    if s.opening or not snapshot and (mode=="opening" or mode=="freedom") then
        if not snapshot then O.start(s,mode=="freedom") end
        if not s.opening.awake then
            self.page="broadcast"
            self.knock=false
        end
        self.openNotice,self.shutterStep,self.neighborChoice,self.readingBox=nil,nil,nil,nil
    elseif self.campaign then
        if not snapshot then Story.start(s,kit) end
        Story.observe(s)
    else A.note(s,"H 手环与导览 · 去红白棚找"..Cast.merchant.."进货，食品台加工，青白棚摆摊") end
end
function U:menu()
    if self.enableOpening then
        self:head("新手故事    /    守住小店，挣出下一张船票")
        self:button("开始新局 · 木窗初开",function() self:start(nil,"opening") end)
        if self.profile.seen then
            self:button("自由经营 · 街区开放",function() self:start(nil,"freedom") end)
            self:button("迁居剧本 · 和街坊一起离开",function() self.nextMode="move" self:go("origin") end)
            self:button("潮巷开张 · 街坊委托",function() self.nextMode="savings" self:go("origin") end)
        else self:text("在故事中迎来第 "..Plan.unlockDay.." 天清晨，解锁其他剧本。") end
    elseif self.campaign then
        self:head("第七码头    /    潮巷")
        self:text("今天起，这间铺子交给你。先看看门外谁在等你。")
        self:button("开始新局 · 潮巷开张",function() self.nextMode="savings" self:go("origin") end)
        self:button("迁居剧本 · 和街坊一起离开",function() self.nextMode="move" self:go("origin") end)
    else
    self:text("贫民区  /  单房经营     目标 "..C.goal.." CP")
    self:button("开始新局  ·  存款经营",function() self:start() end)
    self:button("迁居剧本  ·  从棚屋到下城区",function() self:start(nil,"move") end)
    end
    if self.saved then
        if self.backup then self:text("主存档不可用，已找到上一次睡醒的备份") end
        self:button("继续 · "..U.time(self.saved),function() self:start(self.blob) end)
    else self:text("尚无有效睡醒存档") end
    self:button("设置",function() self:go("settings") end)
    self:button("退出游戏",function() self:go("quit") end)
    self:text("WASD 移动    E 交互    滚轮切换目标    H 手环")
    self:text("Tab 背包    B 布局    按住 Alt 查看    空格暂停    1–5 倍速")
    self:text(self.campaign and "按 T 看下一步。每天 18:00 缴船票，睡醒自动保存。" or
        "进货、加工、摆摊。每天 18:00 缴船票，夜间到床边休息，睡醒后自动保存。")
end
function U:route(s)
    self:text("选择目的地后步行前往，途中按 WASD 接管。到达后按 E 互动。")
    for _,p in ipairs(s.places) do
        if not p.stowed then self:button("前往   "..p.name,function()
            assert(not s.playerTask and not self.walk and not s.carry,"请先结束手头工作")
            self.destination,self.page=p.id,nil
        end) end
    end
end
function U:home(s)
    if s.opening then self:button("今日安排 · "..OG.task(s).title,function() self:go("openGuide") end) end
    if s.lane then self:button("潮巷手记 · "..Story.task(s).title,function() self:go("guide") end) end
    self:button("街区导览  ·  前往商行、工坊、招工点或住处",function() self:go("route") end)
    local due,estimate=require("Harbor.Electricity").totals(s)
    self:button(("电费账单     待缴 %.2f    本期预计 %.2f"):format(due/100,estimate/100),function() self:go("energy") end,"deadline")
    if s.opening and s.opening.rules==4 then OV.wrist(self,s) end
    self:head("今日待办")
    local ticket=s.now//1440*1440+C.day.ticketAt
    if s.now<ticket then
        local due=s.debt and " 共需 "..View.cp(D.ticket(s)+s.debt) or " 结算     "..View.cp(D.ticket(s))
        local name="船票缴费      "
        if s.opening and s.opening.rules==4 then
            name="船票缴费 · "
            due=" 弹窗确认   "..View.cp(D.ticket(s)+(s.debt or 0))
        end
        self:button(name..U.time(ticket):sub(-5)..due,function() self:go("bills") end,"deadline")
    end
    if next(s.pending) then self:act("一键领取全部到账款",function(x) A.claim(x) end) end
    if s.debt then
        self:button("上次船票欠款 "..s.debt.." CP · 查看合缴明细",function()
            self.payee,self.billState,self.billPeriod,self.billPage="管理局","待缴","不限",1
            self:go("bills")
        end,"deadline")
    end
    if s.unpaid then self:button("电费逾期 · 查看停机设备",function() self:go("workshop") end) end
    for _,i in ipairs(A.keys(s.staff)) do
        local w=s.staff[i]
        if w.reminder and w.reminder.untilAt>s.now then
            self:button(w.name.." · "..w.reminder.body,function() self:go("staff") end)
        end
    end
    for _,l in ipairs(s.stalls) do
        if not s.opening and l.left>0 and (l.request or l.sold==0) then
            local tip=A.open(s) and " · 尚未售出，查看定价" or
                (" · 尚未售出，%02d:%02d 开市请到摊位"):format(C.day.open//60,C.day.open%60)
            self:button(A.goods[l.item].name..(l.request and " · 等待特批" or tip),function()
                self.stallId,self.item,self.price,self.batch=l.id,l.item,l.price,nil
                self:go("stall")
            end)
        end
    end
    for _,o in ipairs(s.orders) do
        if o.status=="履约中" then self:button(o.id.." · 截止 "..U.time(o.due),function() self:go("orders",o.id) end) end
    end
    if #s.events>0 then self:button("来客等待答复 · 余 "..(s.events[1].deadline-s.now).." 分",function() self:go("messages") end) end
    if s.mode=="move" then Social.goal(self,s)
    else self:button("存款还差 "..View.cp(math.max(0,C.goal-A.balance(s))),function() self:go("goals") end) end
    if s.mode~="move" then
        local balance=A.balance(s)
        table.insert(self.rows,{"经营目标    "..View.amount(balance).." / "..C.goal.." CP","","meter",tostring(math.min(1,balance/C.goal))})
    end
    self:act(s.pinned and "取消固定" or "固定到 HUD",function(x) x.pinned=not x.pinned end)
    self:head("常用应用")
    for i,id in ipairs(apps) do
        if i==5 then self:head("全部应用") end
        local known=id~="staff" or next(s.staff) or self:near("hire") or s.hireKnown or s.mode=="move"
        if known and not (s.hiddenApps and s.hiddenApps[id]) then
            local reason=s.lockedApps and s.lockedApps[id] or C.wrist.locks[id]
            self:button(names[id]..(reason and " · "..reason or "    ›"),function()
                if reason then self.message=reason else self:go(id) end
            end,i<=4 and "shortcut" or "app")
        end
    end
    self:button("暂停与设置",function() self:go("pause") end)
end
function U:decision(s)
    local q=s.queue[1]
    local ticket=s.opening and q.kind=="ticket"
    self:head(ticket and (q.text.." CP") or q.text)
    if ticket then
        local paid=s.cash>=q.amount
        local remaining=(s.cash-(paid and q.amount or 0))*100+(s.cashCents or 0)
        local due,estimate=require("Harbor.Electricity").totals(s)
        if not paid and not s.grace then
            self:text("明日 18:00 合缴 "..(2*D.ticket(s)+D.fine(s)).." CP，含罚金 "..D.fine(s).." CP")
        end
        if paid or not s.grace then
            if due+estimate>0 then self:text(("电费另付    待缴 %.2f    预计 %.2f"):format(due/100,estimate/100)) end
            if not paid then self:text("还差 "..View.cp(q.amount-A.balance(s))) end
            self:text("可用   "..View.cp(A.balance(s)).."     →     结算后 "..View.cp(remaining/100))
        else self:text("可用   "..View.cp(A.balance(s))) end
    elseif q.amount then self:text("合计 "..q.amount.." CP    当前可用 "..View.cp(A.balance(s))) end
    local function decide(label,action)
        local primary=s.opening and (q.kind=="ticket" or q.kind=="alarm" or q.kind=="meal" and action=="eat")
        self:act(label,function(x) D.decide(x,q.id,action,self.bag) end,function()
            if s.opening then self.message=nil end
            if not s.queue[1] then
                self.page,self.suspendedPage=self.suspendedPage,nil
            end
        end,primary and "primary" or nil)
    end
    if q.kind=="alarm" then decide(s.opening.window.open and "去关窗" or "保持闭窗","ack")
    elseif q.kind=="meal" then decide("取用缺少的食物和净水","eat") decide("暂不取用","skip")
    elseif q.kind=="ticket" or q.kind=="tax" then
        if s.cash>=q.amount then decide("确认缴纳","pay")
        else decide(q.kind=="ticket" and not s.grace and "没钱 · 接受一次宽限" or "余额不足 · 结算","defer") end
    elseif q.kind=="turf" then decide("缴纳","pay") decide("拒绝","refuse")
    else decide("请求街坊协助","help") decide("自行处理","alone") end
end
function U:render()
    local s,id=self.s,self.page
    self.rows,self.actions={},{}
    if not id then return end
    if self.message then self:text(self.message) end
    if id~="decision" and id~="ending" and id~="crateOverflow" and id~="broadcast" then
        if id=="home" or self.stack[1]=="home" then
            self:button(self:isWide() and "还原" or "放大",function() self.zoom=not self:isWide() end,"nav")
        end
        if s and s.opening and id~="menu" then
            local nested=#self.stack>0
            self:button(nested and "返回    Esc" or "关闭    Esc",function()
                self:dispatch("open","pause")
            end,"nav")
        else
            if #self.stack>0 then self:button("‹  返回",function() self.page=table.remove(self.stack) end) end
            if id~="menu" then self:button("关闭    H",function()
                if id=="workAlert" then s.workAlert=nil end
                self.page=self.stack[1]=="menu" and "menu" or nil
                self.stack={}
            end) end
        end
    end
    if OV.names[id] then
        OV[id](self,s)
        if self.firstTip and self.tipPage==id then self:text(self.firstTip) end
    elseif self.campaign and (id=="guide" or id=="book" or id=="origin" or id=="thanks" or id=="passTime" or id=="business") then Guide[id](self,s)
    elseif Trade[id] then Trade[id](self,s)
    elseif Social[id] then Social[id](self,s)
    elseif Jobs[id] then Jobs[id](self,s)
    elseif A.recipes[id] then Jobs.station(self,s)
    elseif id=="menu" then self:menu()
    elseif id=="home" then self:home(s)
    elseif id=="route" then self:route(s)
    elseif id=="decision" then self:decision(s)
    elseif id=="bed" then
        self:lamp(s)
        self:act("就寝至恢复供电 · 醒来自动保存",function(x)
            assert(self:near("bed"),"已离开住处")
            D.sleep(x)
        end,function() self.page=nil end)
        self:button("工坊布局",function() self:go("layout") end)
    elseif id=="contacts" then
        self:button("街坊与人脉",function() self:go("people") end)
        self:text("街坊关系 "..s.trust.."    "..(s.trust>=0 and "愿意商谈" or "暂不接受议价"))
        self:text("街市  "..U.time(C.day.open):sub(-5).." – "..U.time(C.day.close):sub(-5).."    "..U.time(C.market.restockAt):sub(-5).." 补货")
        if s.lateShipment then self:text("到货延迟至 "..U.time(s.lateShipment).." · 可到商行另购") end
        if not A.open(s) and s.permit then
            local market=require("Harbor.Market")
            self:goods()
            self:quantity()
            if not A.power(s) and not (s.lamp and s.lamp>s.now) then
                self:text("停电期间请先到住处点灯") return
            end
            local value,reason=market.specialPrice(s,self.item,self.qty)
            if not value then self:text(reason) return end
            if s.visitor and s.visitUntil>s.now then
                self:act("接受来访 · 实收 "..value.." CP",function(x) market.special(x,self.item,self.qty,false,true) end)
                self:act("谢绝来客",function(x) x.visitor=false end)
            end
            self:act("主动联系 · 费用 "..C.costs.call.."   净收 "..(value-C.costs.call).." CP",
                function(x) market.special(x,self.item,self.qty,true,true) end)
        end
    elseif id=="messages" then
        self:act("交易通知  ·  "..(s.ignored.trade and "关" or "开"),function(x) x.ignored.trade=not x.ignored.trade end)
        self:act("忽略新到的普通来客  ·  "..(s.ignored.visit and "开" or "关"),function(x) x.ignored.visit=not x.ignored.visit end)
        for _,q in ipairs(s.events) do
            self:head(q.text.."  截止 "..U.time(q.deadline))
            self:act("出面交涉",function(x) D.minor(x,q.id,"talk") end)
            self:act("忽略此类来客",function(x) D.minor(x,q.id,"ignore") end)
        end
        for i=#s.messages,1,-1 do
            local e=s.messages[i]
            local line=U.time(e.at).."   "..e.body
            if e.page and names[e.page] then self:button(line.."  ›",function()
                self.marketItem=e.item self:go(e.page,e.id)
            end) else self:text(line) end
        end
    elseif id=="identity" then
        if s.mode=="move" then self:button("迁居登记",function() self:go("relocation") end) end
        self:head(s.community.region.."居民 · "..s.community.home)
        self:text("疲惫 "..s.fatigue.."    压力 "..s.stress.."    黑市 "..(s.permit and "准入" or "未开通"))
        self:text("累计睡醒 "..s.wakes.." 次    船票宽限 "..(s.grace and "已使用" or "未使用"))
    elseif id=="goals" then
        self:head(s.mode=="move" and People.goal(s) or "存款目标 "..View.amount(A.balance(s)).." / "..C.goal.." CP")
        self:act(s.pinned and "取消固定" or "固定到 HUD",function(x) x.pinned=not x.pinned end)
        if s.mode=="move" then Social.goal(self,s)
        elseif s.cash>=C.goal then self:act("确认通关",D.win) end
    elseif id=="pause" then
        self:text("退出不会保存，将回到最近一次睡醒。")
        self:button("恢复经营",function() self.page=nil end)
        self:button("设置",function() self:go("settings") end)
        self:button("返回主菜单",function() self.page="menu" self.stack={} end)
        self:button("退出游戏",function() self:go("quit") end)
    elseif id=="quit" then
        self:text(self.saved and "退出不会保存当前进度。下次可从 "..U.time(self.saved).." 继续。" or "尚无睡醒存档。退出后需从头开始。")
        self:button("确认退出游戏",function() self.quit=true end)
    elseif id=="settings" then
        if self.enableOpening then OV.settings(self) end
        self:button("界面宽度 · "..(self.wide and "宽" or "标准"),function() self.wide=not self.wide end)
        self:button("时间倍率   ×"..self.speed,function() self.speed=self.speed%5+1 self.rate=self.speed end)
    elseif id=="ending" then
        self:head(s.ending.outcome)
        self:text(U.time(s.ending.at).."    存款 "..View.cp(A.balance(s)).."   "..s.ending.id)
        if s.ending.destination then
            self:text("迁入 "..s.ending.destination.."    总计 "..s.ending.total.." CP")
            self:text(s.community.region.." · "..s.community.home.."    随行 "..s.ending.followers.." 人")
            self:text("登记号 "..s.community.registration.id.."    已交回 "..s.community.registration.returned)
        end
        if s.lane then Guide.ending(self,s) end
        self:button("重新开始",function()
            if s.lane then self.nextMode,self.stack,self.page=s.mode,{"menu"},"origin"
            else self:start(nil,s.mode) end
        end)
        self:button("返回主菜单",function() self.stack={} self.page="menu" end)
    end
end

function U:dispatch(cmd,arg)
    local s=self.s
    if cmd=="preferences" then
        if self.enableOpening and arg:match("^[01][01][01]$") then
            self.profile={seen=arg:sub(1,1)=="1",glow=arg:sub(2,2)=="1",hints=arg:sub(3,3)=="1"}
        end
    elseif cmd=="ready" then
        if s and s.opening and self.page=="broadcast" then OV.ready(self,s) end
    elseif cmd=="stand" then
        if s and s.opening and not self.page and s.opening.seated then OV.stand(self,s) end
    elseif cmd=="primary" then
        if not (s and s.opening and self.page) then return end
        for _,r in ipairs(self.rows) do
            if r[3]=="primary" and self.actions[r[2]] then return self:dispatch(r[2],"") end
        end
    elseif cmd=="front" then self.page="menu" self.stack={}
    elseif cmd=="offerYes" or cmd=="offerNo" then
        if not s or not s.opening or self.page or D.stop(s) then return end
        local _,id=require("Harbor.Shutter").bubble(s,self:near("stall"))
        if not id or tostring(id)~=arg then return end
        local ok,result=A.commit(s,"reply/"..arg,function(x)
            return O.reply(x,id,cmd=="offerYes",self:near("stall"))
        end)
        if not ok then error(result,0) end
        if result=="repair" then self.page,self.stack="openPump",{}
        elseif result=="order" then self.page,self.stack="openWindow",{} end
    elseif cmd=="tick" then
        if s and s.opening and self.page and not (self.bagOpen and self.page=="inventory") then return end
        D.minute(s,arg,self:near("stall"),self.bag,self.world)
        if s.lane then Story.observe(s) end
        if s.wake==arg and not s.debug then
            readBag(s,self.bag)
            local ok,blob=pcall(S.encode,s)
            if ok then self.saving=blob else A.note(s,"保存失败，已保留上次存档 · "..tostring(blob)) end
        end
    elseif cmd=="saved" then
        if arg==1 then
            self.blob,self.saved,self.backup=self.saving,s.wake,false
            A.note(s,"已保存 · "..U.time(s.wake))
        else A.note(s,"写入失败，已保留上一次睡醒存档") end
        self.saving=nil
    elseif cmd=="layoutDrag" then
        Room.drag(self,s,arg)
    elseif cmd=="layoutKey" then
        Room.key(self,s,arg)
    elseif cmd=="open" then
        if s and s.crateOverflow then return end
        if self.page=="workAlert" then s.workAlert=nil end
        if self.page=="menu" or self.page=="broadcast" then return end
        if s and s.opening and arg=="pause" and #self.stack>0 and not D.stop(s) then
            self.page,self.message=table.remove(self.stack),nil
            return
        end
        if self.stack[1]=="menu" then self.page="menu" self.stack={} return end
        if s and D.stop(s) then return end
        self.stack={}
        self.zoom,self.bagOpen=nil,nil
        self.movePreview,self.person,self.partner,self.proxy,self.workers=nil,nil,nil,nil,{}
        self.message,self.orderId,self.preview,self.stallId=nil,nil,nil,nil
        if Room.enabled(s) then self.layoutId,self.layoutValid,self.layoutKeys=nil,nil,nil end
        self:clearTrade()
        if not s then self.page="menu"
        elseif self.page then self.page=nil
        else
            assert(arg=="home" or arg=="pause" or arg=="inventory" or arg=="layout" or arg=="wallet"
                or (arg=="guide" and (s.lane or s.opening)) or self:near(arg),"目标已离开")
            self.page=({store="inventory",crate="inventory",hire="staff",dock="orders"})[arg] or arg
            self.bagOpen=arg=="inventory"
            if s.opening and s.opening.rules==4 and self.page=="inventory" then
                self.gridBatch,self.gridPick=nil,nil
                local meal,food=O.meal(s),require("Harbor.Meal")
                local item=not meal.Food and food.first(s,"Food") or not meal.CleanWater and food.first(s,"CleanWater")
                if item then View.select(self,item.item)
                elseif not meal.CleanWater and self:near("store") then View.select(self,"CleanWater") end
            end
            if arg:match("^npc%d+$") then self.person=tonumber(arg:sub(4)) self.page="person" end
            if arg=="hire" or (self.person and C.candidates[self.person]) then s.hireKnown=true end
            if arg=="dock" then self.qty=C.handCapacity end
            if s.lane and Guide.match(self,s,arg) then self.page="guide" end
            if s.opening then OV.match(self,s,arg) end
        end
    elseif cmd=="cancel" then
        if self.walk then W.stopWalk(s,self.walk) end
        self.walk,self.destination=nil,nil
        W.takeover(s)
        A.note(s,"已接管移动，工位保留进度")
    elseif cmd=="blocked" then
        if self.walk then W.stopWalk(s,self.walk) end
        self.walk,self.destination=nil,nil
        A.note(s,"操作位不可达，未扣原料")
    elseif cmd=="arrived" then
        if self.destination and not self.walk then
            local target=self.destination
            self.destination=nil
            assert(self:near(target),"目标已失效")
            if not s.opening then A.note(s,"已到达 · 按 E 互动，重叠时滚轮切换") end
            return
        end
        local id=self.walk
        self.walk=nil
        for _,t in ipairs(s.work) do
            if t.id==id and self:near(W.walkTarget(s,t)) and not W.place(s,t.station).stowed then
                if W.walkArrive(s,t,self.world,self.bag) then self.walk=t.id end
                return
            end
        end
        error("目标已失效")
    elseif cmd=="score" then
        local g=s.game
        local status,score,token=arg:match("^(%a+):([%d.-]+):(.+)$")
        assert(g and status and token==self.gameToken,"小游戏结果已过期")
        if g.field then require("Harbor.Fishery").score(s,status,tonumber(score))
        else W.score(s,g.task,g.portion,g.pupil,status,tonumber(score)) end
    elseif cmd=="init" or cmd=="backup" then
        if #arg>0 then
            local ok,data=pcall(S.decode,arg)
            if ok and (not not (data.lane or data.opening))==self.campaign then self.saved,self.blob,self.backup=data.now,arg,cmd=="backup" end
        end
    elseif self.actions[cmd] then
        self.message=nil
        if s then readBag(s,self.bag) end
        if s and s.opening and s.opening.rules==4 then OV.checkReach(self,s) end
        self.actions[cmd](arg)
    end
end
function U:isWide()
    if self.zoom~=nil then return self.zoom end
    return self.wide or false
end
function U:call(cmd,arg,focus,bag,world)
    local previous=self.page
    self.focus,self.bag,self.world=focus or "",bag,world
    self.restore,self.rate=nil,nil
    if not self.page then self.firstTip=nil end
    local ok,err=pcall(self.dispatch,self,cmd,arg)
    local s=self.s
    if s then People.init(s) end
    if not ok then
        self.message=tostring(err):gsub("^.-:%d+: ","")
        if s then A.note(s,self.message) end
        if cmd=="tick" then error(err) end
    end
    if s and s.lane and cmd~="tick" then Story.observe(s) end
    if s and self.page~="menu" and self.page~="settings" and self.stack[1]~="menu" then
        if s.ending then self.page,self.suspendedPage="ending",nil
        elseif s.queue[1] then
            if self.page~="decision" then self.suspendedPage=self.page end
            self.page="decision"
        elseif self.page=="decision" then self.page,self.suspendedPage=self.suspendedPage,nil
        elseif s.crateOverflow then self.page,self.stack="crateOverflow",{}
        elseif s.game then self.page=nil
        elseif s.workAlert and not self.page and not s.sleepUntil then self.page="workAlert" end
    end
    local out={active=s~=nil,restore=self.restore,rate=self.rate,page=self.page,validSave=self.saved~=nil,quit=self.quit,
        title=names[self.page],wide=self:isWide(),range=C.range,cell=C.room.cell,
        wrist=self.page=="home" or self.stack[1]=="home",liveBag=self.bagOpen and self.page=="inventory"}
    if s and s.opening and self.page=="decision" and s.queue[1] then
        out.title=({ticket="18:00    船票结算",meal="今日饮食",alarm="辐射兽警报"})[s.queue[1].kind] or out.title
    end
    if s and s.opening and not s.debug and not s.opening.free and not self.profile.seen and s.opening.wakeDay>=Plan.unlockDay then
        self.profile.seen,self.profileChanged=true,true
    end
    if self.profileChanged then
        local p=self.profile
        out.profileWrite=(p.seen and "1" or "0")..(p.glow and "1" or "0")..(p.hints and "1" or "0")
        self.profileChanged=nil
    end
    if s then
        out.now=s.now
        if s.lane and not s.ending then Guide.hud(s,out) end
        local balance=View.amount(A.balance(s))
        local left=(C.day.powerOff-s.now)%1440
        local grid=not A.power(s) and "停电" or left<=C.day.warning and ("即将停电 · "..left.." 分") or "有电"
        out.hud=U.time(s.now).."    "..balance.." CP    "..grid.."    "..(A.open(s) and "营业中" or "休市")
            ..(s.pinned and (s.mode=="move" and "    迁居下城区" or "    存款目标 "..C.goal) or "").."    [H] 手环"
        out.conditions=D.conditions(s)
        if s.events[1] then out.conditions=out.conditions.."    来客 · 剩余 "..(s.events[1].deadline-s.now).." 分" end
        out.tide=s.tide or 0
        out.tidePhase=s.hazards and s.hazards.tide and s.hazards.tide.phase or 0
        out.raid=s.hazards and s.hazards.raid~=nil
        out.conflict=s.conflict
        out.notice=s.notice
        local latest=s.messages[#s.messages]
        if not (s.ignored.trade and latest and latest.page=="statement") then out.feed=s.notice end
        if s.playerTask then
            for _,t in ipairs(s.work) do
                if s.playerTask==t.id then
                    local remaining=t.minutes and (t.minutes-t.progress) or 0
                    out.notice=W.recipe(t).name.."  ·  "..(t.blocked or "本份剩余 "..remaining.." 分")..
                        "    待做 "..t.left.." 份    WASD 接管"
                end
            end
        end
        out.power=A.power(s)
        out.lit=out.power or (s.lamp and s.lamp>s.now)
        if s.light then
            out.lampX,out.lampY,out.radius=s.lampX,s.lampY,C.light.radius
            out.conditions=out.conditions.."    "..(s.light=="oil" and "油灯 " or "储能灯 ")..s[s.light].." 分"
        end
        out.game=not s.queue[1] and not s.ending and s.game and s.game.path
        -- Never let a delayed score attach to a new portion or a retried lesson.
        -- The handle is session-local and is never written to a game save.
        if not out.game then self.gameToken,self.gameKey=nil,nil end
        if out.game then
            local key=table.concat({s.game.task,s.game.portion,s.game.pupil or "-"},"/")
            if self.gameKey~=key then
                self.gameSequence=(self.gameSequence or 0)+1
                self.gameKey,self.gameToken=key,key.."/"..self.gameSequence
            end
            out.gameToken=self.gameToken
            if s.game.field then out.workKind,out.workTitle=s.game.field,s.game.title end
            for _,task in ipairs(s.work) do
                if task.id==s.game.task then
                    out.workKind=task.station
                    out.workTitle=W.recipe(task).name.." · 第 "..task.portion.."/"..(task.portion+task.left-1).." 份"..
                        (task.pupil and " · 示范给 "..s.staff[task.pupil].name or "")
                    break
                end
            end
        end
        out.rounds,out.roundMs,out.passScore=C.game.rounds,math.floor(C.game.seconds*1000),C.game.threshold
        if out.game=="panFish" or out.game=="prepFish" or out.game=="fryFish" then
            out.rounds,out.roundMs,out.passScore=4,math.floor(C.panFish.seconds*1000),C.panFish.pass
        end
        out.skip=s.sleepUntil or s.skipTo
        out.save=self.saving
        out.working=s.playerTask~=nil
        out.workers=People.actors(s)
        for _,i in ipairs(A.keys(s.staff)) do
            local worker=s.staff[i]
            if W.on(s,worker) then table.insert(out.workers,{i,worker.x,worker.y,worker.name,"staff","npc"..i,i,C.jobs[worker.main]}) end
        end
        -- A workshop assignment replaces any route selected earlier in the guide.
        if self.walk or out.working or s.game or s.sleepUntil or s.ending then self.destination=nil end
        out.walk=self.destination
        out.stationStatus={}
        for _,r in ipairs(C.recipes) do
            out.stationStatus[r.id]=W.status and W.status(s,r.id) or ""
        end
        if self.walk then
            for _,t in ipairs(s.work) do if t.id==self.walk and not t.closed and t.worker=="player" then out.walk=W.walkTarget(s,t) end end
            if not out.walk then self.walk=nil end
        end
        if s.opening then
            OG.hud(self,s,out)
            if out.walk then
                local street=Plan.street[out.walk] or out.walk:match("^npc")~=nil
                if street~=s.opening.outside then
                    if self.walk then W.stopWalk(s,self.walk) end
                    self.walk,self.destination,out.walk=nil,nil,nil
                    out.feed="请先到门口换区"
                end
            end
        end
        if cmd~="tick" or self.restore then
            out.places={}
            for _,p in ipairs(s.places) do
                if not p.stowed then
                    local x,y=W.spot(p)
                    table.insert(out.places,{p.id,p.name,p.x,p.y,x,y})
                end
            end
            if s.opening then OG.places(out) end
        end
    else out.hud="[H]  方舟商埠    开始经营" end
    if self.page=="menu" then out.notice,out.conditions,out.feed="","","" end
    -- While Tab is open the clock runs. Retain the active Slate drag target and
    -- its opaque Lua handles during minute ticks. Actions revalidate live stock.
    out.keepPanel=cmd=="tick" and out.liveBag and previous==self.page
    if not out.keepPanel then self:render() end
    if self.page=="layout" and self.preview then
        local p=self.preview
        local x,y=W.spot(p)
        out.preview={p.x,p.y,x,y}
        if Room.enabled(s) then out.preview[5],out.preview[6]=self.layoutValid==true,p.id end
    end
    out.rows=self.rows
    return out
end
return function(campaign,enableOpening)
    local u=setmetatable({campaign=campaign==true,enableOpening=enableOpening,profile={glow=true,hints=true},qty=1,price=C.goods[1].base,item=C.goods[1].id,channel="official",
        actions={},handle=0,stack={},speed=1,workers={}},U)
    u:clearTrade()
    return function(cmd,arg,focus,bag,world,dev,debugFile,profile,manual)
        if dev then return require("Harbor.DevPanel").route(u,cmd,arg,focus,bag,world,debugFile,profile,manual) end
        return u:call(cmd,arg,focus,bag,world)
    end
end
