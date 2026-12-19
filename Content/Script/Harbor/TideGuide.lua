local Cast=require("Harbor.Cast")
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local P=require("Harbor.People")
local W=require("Harbor.Workshop")
local M=require("Harbor.Market")
local D=require("Harbor.Day")
local J=require("Harbor.TideStory")
local Plan=require("Harbor.TidePlan")
local V=require("Harbor.CommerceView")
local G={}
local time,H=J.clock,C.day
local function room(s,k) return A.count(s,k,"room") end
local function close(u)
    u.page,u.stack,u.message,u.bagOpen=nil,{},nil,nil
end
local function leave(u)
    return function() close(u) end
end
function G.origin(u)
    u:head("第七码头    /    一张铺契")
    u:text("驳船卸完最后一箱货，领班说，明天不用再来了。")
    u:text(J.name.."借给你一间铺子。屋里能住，门前能摆摊。")
    u:text("每天 "..time(H.ticketAt).." 扣 "..C.costs.ticket.." CP 船票。睡醒自动保存。")
    u:text(u.nextMode=="move" and "这次想带人搬出去。攒钱、取得资格，再到手环里办迁居。" or
        "这次想留下来。把可用存款攒到 "..C.goal.." CP，就能在手环结算。")
    u:head("你以前在哪干活？    选一份带上岸的物资")
    for i,k in ipairs(Plan.kits) do
        u:button(k.name.."    "..A.goods[k.item].name.." × "..k.n.."     "..k.tip,function()
            u:start(nil,u.nextMode,i)
        end,"choice",k.item)
    end
    u:text("WASD 走动，E 交谈，滚轮切换附近目标。按 T 看下一步，也可以关掉引导。")
end
function G.hud(s,out)
    local q=J.task(s)
    local d=Plan.days[A.day(s)]
    out.guideStage=string.format("潮巷  /  %s",d and d.title or "独当一面")
    if not s.lane.hidden and not s.sleepUntil and not s.ending then
        out.guideTitle,out.guideHint,out.guideTarget=q.title,q.hint,q.target
    end
end
function G.match(u,s,id)
    if not s.lane or s.lane.hidden and id~=J.npc then return false end
    local q=J.task(s)
    return id==q.target or (q.target=="shop" and id=="npc6")
end
local function normal(u,target)
    local id=target==J.npc and "person" or target=="hire" and "staff" or target
    u:button("打开常规操作    ›",function()
        u.stack={}
        if id=="person" then u.person=Plan.neighbor end
        if id=="shop" then u:clearTrade() u.partner=nil u.channel="official" end
        if id=="stall" then u.stallId=nil end
        u.page=id
    end)
end
local function walk(u,s,target,label)
    u:button(label,function()
        assert(not s.playerTask and not s.carry and not u.walk,"请先结束手头工作")
        close(u)
        u.destination=target
    end)
end
local function wait(u,s,label,at)
    u:act(label,function(x)
        assert(not u.walk and not u.destination,"正在带路，到达后再等候")
        J.wait(x,at)
    end,leave(u))
end
local function shortage(u,s,msg)
    u:text(msg)
    local arrival=math.max(s.now//1440*1440+C.market.restockAt,s.lateShipment or 0)
    if s.now<arrival and arrival%1440<H.powerOff and arrival//1440==s.now//1440 then
        wait(u,s,"等商行补货 · "..time(arrival).." 再问价",arrival)
    else
        u:text("商行一般在 "..time(C.market.restockAt).." 补货。可以先做别的，或去街坊那边问价。")
    end
    if s.lane.batch then
        u:button("改做小批 · 重选计划",function() u:go("business") end)
    end
end
local function storeOrder(u,s,label,buy,sell)
    local ok,d=pcall(M.quote,s,"official",buy,sell)
    if not ok then return shortage(u,s,V.error(d)) end
    if s.cash<d.net then
        u:text("进货还差 "..V.cp(d.net-A.balance(s)).."。可以先卖存货，或改做小批。")
        if s.lane.batch then u:button("改做小批 · 重选计划",function() u:go("business") end) end
        return
    end
    local m=s.merchants.official
    if m.cash+d.net<d.fee then return shortage(u,s,"商行收不下这么多。可以分批卖，或到摊位零售。") end
    for k,n in pairs(sell) do
        if m.need[k]<n then return shortage(u,s,"商行还收 "..m.need[k].." 件。可去常规交易分批卖，或到摊位零售。") end
    end
    if d.net>0 and s.now%1440<H.ticketAt and s.cash-d.net<J.reserve(s) then
        u:text("买完会动用今天的缴费钱。请在下一次扣费前卖货。")
    end
    local text=label.."    "..(d.net>0 and "付 "..V.cp(d.net) or "收 "..V.cp(-d.net))
    u:act(text,function(x)
        assert(u:near("shop"),"请回到商行")
        M.confirm(x,d)
        A.note(x,Cast.merchant.." · "..text.."。钱货已交清。")
    end,leave(u))
end
local function ask(u,s,d,n)
    u:head(J.name.."    /    "..d.title)
    u:text("“"..d.line.."”","speech")
    u:text(time(H.ticketAt).." 前当面交 "..A.goods[d.item].name.." × "..d.n.."    报酬 "..V.cp(d.reward))
    if n==1 then u:text("她把一盆鱼推过来。“没空也没事，拿两条开张吧。”") end
    u:act(n==1 and "接下夜班饭 · 收下 "..Plan.gift.." 条鲜鱼" or "接下委托 · "..d.title,function(x)
        assert(u:near(J.npc),"请当面答复")
        J.answer(x,true)
    end,leave(u),"choice")
    u:act(n==1 and "只领 "..Plan.noPromise.." 条鱼，今天自己做主" or "婉拒 · 保留自己的安排",function(x)
        assert(u:near(J.npc),"请当面答复")
        J.answer(x,false)
    end,leave(u))
end
local function produce(u,s,q)
    local r=A.recipes[q.target]
    local parts={}
    for _,k in ipairs(A.keys(r.input)) do parts[#parts+1]=A.goods[k].name.." × "..r.input[k]*q.qty end
    u:text(table.concat(parts,"、").."     每份 "..r.minutes.." 分钟")
    u:text(r.automatic and "开机后自动生产。没电时先补电费，没滤芯就用零件替换。" or
        "自己接手。按 WASD 可以中断，回到设备继续未完成的份数。")
    u:act("开工 · "..q.qty.." 份普通生产",function(x)
        assert(u:near(q.target) and not u.walk,"请先到设备旁")
        local task=W.queue(x,q.target,q.qty,"player",false)
        return task.id
    end,function(id)
        close(u)
        u.walk,u.destination=id,nil
    end)
end
local function priceList(u,s)
    local b=s.lane.batch
    local item,qty=b and b.item or "Food",b and b.left or 1
    local base=s.quotes[item].q
    u:text("上架只占用现货。每 "..C.market.visit.." 分钟来一批客人，要在摊边才卖得出去。")
    for _,offer in ipairs({{"街坊价",.82},{"照行情",1},{"试试高价",1.24}}) do
        local price=math.max(1,A.round(base*offer[2]))
        u:act("上架"..A.goods[item].name.." × "..qty.." · "..offer[1].."    每件 "..V.cp(price),function(x)
            assert(u:near("stall"),"请回到摊位")
            M.listStall(x,item,qty,price)
            A.note(x,"货摆好了。守在摊边，按 T 等客。")
        end,leave(u))
    end
end
local function action(u,s,q)
    local n=A.day(s)
    local d=Plan.days[n]
    local id=q.id
    if id=="meet" then ask(u,s,d,n)
    elseif id=="deliver" then
        u:text("“正等你呢。货我带走，钱现在结。”","speech")
        u:act("当面交货 · "..A.goods[d.item].name.." × "..d.n.."    收 "..V.cp(d.reward),function(x)
            assert(u:near(J.npc),"请到街坊身边交货")
            J.deliver(x)
        end,function()
            u.page,u.stack,u.message="thanks",{},nil
        end)
    elseif id=="trade" then
        local have=room(s,"Minnow")
        u:head(Cast.merchant.."    /    鲜货不等人")
        u:text("“收现钱，还是留着腌？明天这个时候，今天的鲜鱼可就坏了。”","speech")
        u:text("仓库有 "..have.." 条鲜鱼。现卖按报价入账，自己腌每条做一份。")
        local reserved=s.lane.days[1].state=="open" and d.n or 0
        if have>reserved then storeOrder(u,s,"卖一条鲜鱼",{}, {Minnow=1}) end
        storeOrder(u,s,"买一条鲜鱼入库",{Minnow=1},{})
        u:act("先留着 · 回家加工",function(x) x.lane.kept=true end,leave(u))
    elseif id=="supply" then
        u:text("按仓库缺口进货。别把今晚的船票也花了。")
        storeOrder(u,s,"补齐原料入库",q.buy,{})
    elseif id=="cash" then
        local b=s.lane.batch
        u:text("商行收现货，省下守摊的时间。自己摆摊有机会卖出高价，也可能等不到客人。")
        storeOrder(u,s,"卖给"..Cast.merchant.." · "..A.goods[b.item].name.." × "..b.left,{}, {[b.item]=b.left})
        u:act("改去门口摆摊",function(x) x.lane.batch.stall=true end,leave(u))
    elseif id=="make" then produce(u,s,q)
    elseif id=="finish" then
        local t=q.job
        if t.worker=="player" and not (t.loaded and W.recipe(t).automatic) and not s.playerTask and not u.walk then
            u:button("回到操作位继续",function() close(u) u.walk=t.id end)
        elseif not u.walk then
            local left=(t.minutes or t.baseMinutes)*t.left-t.progress
            wait(u,s,"等候生产 · 最多 "..left.." 分钟",s.now+math.max(1,left))
        else u:text("正在走向操作位，关掉面板就会继续。") end
        u:text("若设备暂停、没电或堵料，请打开常规操作排查。")
    elseif id=="collect" then
        u:act("把出料格收回仓库",function(x)
            assert(u:near(q.target) and W.collect(x,"buffer"..q.target)>0,"请先腾出仓库空间")
        end,leave(u))
    elseif id=="list" then priceList(u,s)
    elseif id=="watch" then
        local l=J.shelf(s,s.lane.batch and s.lane.batch.item)
        u:text(A.goods[l.item].name.." × "..l.left.."    单价 "..V.cp(l.price).."    已看货 "..(l.visits or 0).." 次")
        local nextTime=s.now+C.market.visit-s.now%C.market.visit
        wait(u,s,"守摊到 "..time(nextTime).." · 等下一批客人",nextTime)
        if l.left>1 then wait(u,s,"守摊两小时 · 遇到大事会停",s.now+120) end
        local low=math.max(1,A.round(s.quotes[l.item].q*.75))
        if l.price>low then
            u:act("改成薄利价 · "..V.cp(low),function(x)
                local shelf=J.shelf(x,l.item)
                assert(u:near("stall") and shelf and shelf.id==l.id and not shelf.request,"这批货的状态变了")
                shelf.price,shelf.counter=low,nil
            end)
        end
    elseif id=="sleep" then
        u:text("睡醒时才写入存档。中途退出将回到上次睡醒，首次睡醒前没有可续进度。")
        u:act("就寝至 "..time(H.powerOn).." · 醒来自动保存",function(x)
            assert(u:near("bed"),"请回到床边")
            D.sleep(x)
        end,leave(u))
    elseif id=="hire" then
        u:text("帮手可以做饭、搬运或看摊。上过班就要发工资，别只算船票。")
        u:button("查看本区候选和合同",function() s.hireKnown=true u:go("recruitment") end)
    end
end
local function journal(u,s)
    local j=s.lane
    u:head("潮巷账簿    /    "..Plan.kits[j.kit].name)
    u:text("委托收入 "..V.cp(j.earned).."    摊位到账 "..V.cp(j.stallIncome or 0).."    睡醒 "..s.wakes.." 次")
    if j.last then
        u:text("已卖完 "..j.rounds.." 批    最近一批 "..A.goods[j.last.item].name.." × "..j.last.goal.."    货款 "..V.cp(j.last.take))
    end
    local states={done="已交付",open="待交付",offer="等你答复",late="逾期",passed="婉拒",missed="错过"}
    for i,d in ipairs(Plan.days) do
        local r=j.days[i]
        if r then u:text("第 "..i.." 天    "..d.title.."    "..states[r.state]..(r.at and " · "..time(r.at) or "")) end
    end
end
function G.business(u,s)
    local reserve=J.reserve(s)
    local free=A.balance(s)-reserve
    u:head("预留缴费 "..V.cp(reserve).."    还能拿出 "..V.cp(math.max(0,free)))
    u:text("进货只补仓库缺口。卖价按整批的商行基价估算，没扣电费和工资。")
    for _,d in ipairs(Plan.routes) do
        for _,n in ipairs(d.sizes) do
            local b,p=J.plan(s,d,n)
            local note=p.cost>s.cash and " · 钱不够" or p.cost>free and " · 动用预留" or ""
            local label=("%s × %d    进货 %d    卖价 %d    %d 分钟%s"):format(
                A.goods[b.item].name,b.goal,p.cost,p.income,p.minutes,note)
            u:act(label,function(x)
                assert(x.cash>=p.cost,"先卖些存货，或选择小批量。")
                x.lane.batch=J.plan(x,d,n)
                A.note(x,"记下了。按 T 查看要补的料和接下来的工序。")
            end,leave(u),"batch",b.item)
        end
    end
    u:text("选好后按 T 跟着做。记下计划不会自动花钱，成品也可以自己定价摆摊。")
    walk(u,s,"repair","去维修台 · 先检查旧物，再报价接单")
end
function G.book(u,s)
    journal(u,s)
    u:head("从交货到自己做主")
    u:text("开街后去红棚找"..Cast.merchant.."。常规交易的买卖可以抵扣，记得确认报价。")
    u:text("食品台腌鱼，净水机灌水，拆解台回收铁锭和零件，维修台先检查再报价。")
    u:text("青白棚下上架，留人看摊。行情好可以等，想周转就让点价。")
    u:text("H 查看手环和待办，Tab 看背包，B 挪工位。空格暂停，数字 1 到 5 调速。")
    u:text("每天 "..time(H.ticketAt).." 缴 "..C.costs.ticket.." CP。首欠罚 "..C.costs.fine.." CP，次日合缴，再欠即结束。第七天另有地税和地盘费。")
    u:text("夜里 "..time(H.powerOff).." 停电。走到床边按 E 就寝，睡醒存档。")
    u:button("打开街区导览",function() u:go("route") end)
    u:button("查看本局目标",function() u:go("goals") end)
end
function G.thanks(u,s)
    local d=Plan.days[A.day(s)]
    u:head(J.name.."    /    "..d.title)
    u:text("“"..d.thanks.."”","speech")
    u:text("收到 "..V.cp(d.reward).."    私交 +"..Plan.trust.."    可用 "..V.cp(A.balance(s)))
    u:button("回到街上",leave(u))
    u:button("看看接下来做什么",function() u.page="guide" end)
end
function G.guide(u,s)
    local q=J.task(s)
    local j=s.lane
    local n=A.day(s)
    local d=Plan.days[n]
    local r=j.days[n]
    local midnight=s.now//1440*1440
    local id=q.id
    if id~="meet" or not u:near(q.target) then
        u:head(q.title)
        u:text(q.hint)
    end
    if r and r.state=="open" and id~="deliver" then
        u:text("约定    "..A.goods[d.item].name.."   "..room(s,d.item).." / "..d.n.."    截止 "..time(H.ticketAt).."    报酬 "..V.cp(d.reward))
    end
    if q.target then
        if not u:near(q.target) then
            if not u.walk and not s.playerTask then
                walk(u,s,q.target,"带我过去    ›    "..(q.target==J.npc and J.name or W.place(s,q.target).name))
                u:text("到达后按 E。按 WASD 可随时接管，目标重叠时滚轮切换。")
            else u:text("先完成手上这份工作，或按 WASD 接管。") end
        else
            action(u,s,q)
            normal(u,q.target)
        end
    elseif id=="morning" then
        if d then u:text(J.name.."的便条    “"..d.line.."”","speech") end
        if n%7==0 then
            u:text("今天收周费。"..time(H.taxAt).." 地税 "..V.cp(C.costs.tax).."，"..time(H.turfAt).." 地盘费 "..V.cp(C.costs.turf).."。")
        elseif n==#Plan.days+1 then
            u:text("“这几天多亏了你。今天轮到你自己挑货了。先算算六份鱼要花多少本钱？”","speech")
        end
        wait(u,s,"等到 "..time(H.open).." 开市",midnight+H.open)
    elseif id=="night" then
        u:text("可用 "..V.cp(A.balance(s)).."    今日增减 "..V.cp(A.balance(s)-j.opening).."    明日船票 "..V.cp(C.costs.ticket+(s.debt or 0)))
        if n==1 then u:text("明天有辐射海潮。原水、燃料和备用滤芯可以今晚就买好。") end
        if next(s.staff) and s.now%1440<H.wageAt then
            wait(u,s,"等到 "..time(H.wageAt).." 结算工资",midnight+H.wageAt)
        else wait(u,s,"等到 "..time(H.powerOff).." 停电",midnight+H.powerOff) end
        u:button("查看今日流水",function() u:go("wallet") end)
    elseif id=="end" then
        if s.mode=="move" then
            u:text("房款 "..V.cp(P.rules.price).."，随行每人另付 "..V.cp(P.rules.follower).."。资格有时限，临行再申请。")
        end
        u:button("核对目标与结算",function() u:go("goals") end)
        u:button("安排下一批 · 继续攒钱",function() u:go("business") end)
    elseif id=="layout" then u:button("布置工坊",function() u:go("layout") end)
    else
        if n==#Plan.days+1 and not j.last then
            u:text("先从六份盐渍鱼试起。看进货要占多少本钱，再看卖价够不够缴费。","speech")
        end
        u:text("今天资金增减 "..V.cp(A.balance(s)-j.opening).."    累计摊款 "..V.cp(j.stallIncome or 0))
        u:button("安排下一批 · 选货与估算本钱",function() u:go("business") end,"choice")
        u:button("看行情与订单",function() u:go("market") end)
        u:button("安排工位与帮手",function() u:go("workshop") end)
        u:button("查看存款或迁居进度",function() u:go("goals") end)
    end
    if id=="hire" then u:act("暂时单干",function(x) x.lane.solo=true end,leave(u)) end
    if j.batch then
        local b=j.batch
        u:text("自营    "..A.goods[b.item].name.."    已卖 "..(b.goal-b.left).." / "..b.goal.."    货款 "..V.cp(b.take))
        if id=="list" then u:act("改卖给商行",function(x) x.lane.batch.stall=nil end,leave(u)) end
        u:act("取消备货提醒 · 保留货物和生产队列",function(x) x.lane.batch=nil end,leave(u))
        if s.now%1440>=H.ticketAt and A.power(s) and not s.playerTask and not u.walk then
            wait(u,s,"明天再做 · 等到停电",midnight+H.powerOff)
        end
    elseif id=="list" or id=="watch" then
        u:act("稍后自己摆摊",function(x) x.lane.skipStall=true end,leave(u))
    end
    if s.now%1440>=H.open and s.now%1440<H.ticketAt and not s.playerTask and not u.walk and not u.destination then
        if r and r.state=="open" then
            u:button("放弃今天的约定并等缴费…",function() u:go("passTime") end)
        elseif id=="run" or id=="hire" or id=="end" then
            wait(u,s,"等到船票结算 · 途中遇事会停",midnight+H.ticketAt)
        end
    end
    u:button("翻开经营手册 · 历程和操作",function() u:go("book") end)
    u:button(j.hidden and "恢复屏幕引导" or "收起屏幕引导 · T 可随时打开",function() j.hidden=not j.hidden close(u) end)
end
function G.passTime(u,s)
    u:head("交货截止在 "..time(H.ticketAt))
    u:text("跳到缴费时，未完成的约定会逾期，货仍归你。遇到街区事件会停下，可以继续经营。")
    wait(u,s,"确认等到缴费",s.now//1440*1440+H.ticketAt)
end
function G.ending(u,s)
    local n=s.lane.delivered
    if s.ending.destination then u:text("钥匙交回街坊手里。船靠岸了，下一间铺子等着你。")
    elseif s.ending.outcome=="存款达标" then
        u:text(n>0 and Cast.resident.."敲了敲门框。“明早还开门吧？街坊们等着呢。”" or "收摊时，你终于能把明天的货款单独放进抽屉。")
    else u:text("炉子熄了。下次开张，先把船票钱放进抽屉。") end
    journal(u,s)
end
return G
