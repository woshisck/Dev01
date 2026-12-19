local Cast=require("Harbor.Cast")
local C=require("Harbor.Config")
local A=require("Harbor.Accounts")
local M=require("Harbor.Market")
local W=require("Harbor.Workshop")
local P=require("Harbor.Production")
local O=require("Harbor.Opening")
local T=require("Harbor.OpeningPlan")
local G=require("Harbor.OpeningGuide")
local Sh=require("Harbor.Shutter")
local Window=require("Harbor.ShutterPanel")
local Meal=require("Harbor.Meal")
local Fitout=require("Harbor.Fitout")
local ToolJobs=require("Harbor.ToolJobs")
local V={}
V.names={broadcast="第七码头    /    清晨广播",openWindow="临街营业窗",openTable="餐桌",openGuide="今日安排",
    openDoor="屋门",openRisk="窗还开着",openNeighbor=Cast.neighborSign,openSide="街边货摊",
    openCabinet="维修台 · 工具柜",openBook="水泵检修 · "..Cast.guardian.."批注",openCook="食品台",openShop="商行 · "..Cast.merchant,
    openSupply="窗口订货",openBed="床边",openPump="送修 · 水泵",openMap="第七码头 · 地图"}
local pages={rod="openRod",stall="openWindow",table="openTable",shelf="openShelf",door="openDoor",returnDoor="openDoor",guide="openGuide",
    neighbor="openNeighbor",sideStall="openSide",repair="openCabinet",kitchen="openCook",shop="openShop",bed="openBed"}
-- Recheck at dispatch. Focus can change between drawing a button and a mouse or E event.
local target={openPrep="kitchen",openRod="rod",openProcesses="repair",openGear="repair",openRack="table",openShelf="shelf", openWindow="stall", openCabinet="repair", openTable="table", openCook="kitchen",
    openNeighbor="neighbor", openSupply="stall", openBed="bed", openRisk="door", openShop="shop", openSide="sideStall"}
function V.checkReach(u,s)
    local page,o=u.page,s.opening
    local point=target[page]
    if page=="openDoor" then point=o.outside and "returnDoor" or "door" end
    if page=="openPump" then point=s.commission and "repair" or "stall" end
    if point then
        if point=="kitchen" then assert(not W.place(s,point).stowed,"请按 B 先放回食品台") end
        assert(u:near(point) and (not not T.street[point])==(not not o.outside),"已离开交互点，请走近再试")
    end
end
local function done(u)
    u.page,u.stack,u.message,u.bagOpen=nil,{},nil,nil
end
local function action(u,text,fn,icon,after)
    u:act(text,fn,function(v)
        u.message=nil
        if after then after(v) else done(u) end
    end,icon and "batch" or "choice",icon)
end
local function stay() end
local function go(u,text,page)
    u:button(text,function() u.message=nil u:go(page) end,"choice")
end
-- The same primary action is used by the highlighted button and the E key.
local function primary(u,text,fn,icon,after)
    u:act(text,fn,function(value)
        u.message=nil
        if after then after(value) else done(u) end
    end,"primary",icon)
end
function V.match(u,s,arg)
    local p=pages[arg]
    if not p then return end
    local o=s.opening
    if arg=="neighbor" then u.answered,u.neighborChoice=nil,nil end
    if arg=="stall" then
        u.windowQty,u.windowSign,u.shutterStep,u.openNotice=nil,nil,nil,nil
        if o.rules==4 then
            -- Opening a panel is not a physical change to the counter.
        elseif o.alarm and o.window.open then
            Sh.open(s,false)
            done(u)
            return
        elseif not o.alarm and not o.window.open then
            Sh.open(s,true)
        end
    elseif arg=="kitchen" then u.cookQty=nil
    elseif arg=="shop" and o.outside and A.open(s) then
        u.channel,u.shopPage,u.qty,u.pickup="official",1,1,o.rules==4
        p="shop"
    end
    local q=G.task(s)
    local tip=arg==q.target and q.tip or (arg=="table" and "table")
    u.firstTip=nil
    if tip and u.profile.hints and not o.tips[tip] then
        u.firstTip,u.tipPage=T.tips[tip],p
        o.tips[tip]=true
    end
    u.page=p
end
function V.settings(u)
    local p=u.profile
    for _,pair in ipairs({{"glow","目标高亮"},{"hints","首次说明"}}) do
        local key=pair[1]
        u:button(pair[2].."    "..(p[key] and "开" or "关"),function() p[key]=not p[key] u.profileChanged=true end)
    end
end
function V.ready(u,s)
    done(u)
    s.opening.seated=true
    u.knock=true
end
function V.stand(u,s)
    s.opening.seated=nil
    s.opening.awake=true
    u.knock=nil
end
function V.wrist(u,s)
    local o,m=s.opening,O.meal(s)
    local amount=math.max(0,A.balance(s)-(s.debt or 0))
    local due,estimate=require("Harbor.Electricity").totals(s)
    local day=A.day(s)
    local left=5-day-(o.ticketDay==day and 1 or 0)
    local shortage=math.max(0,math.max(1,left)*T.ticket-amount)
    u:text(("现款可付 %d 张票    %s还差 %s CP"):format(amount//T.ticket,left>0 and "第四张" or "下一张",
        require("Harbor.CommerceView").amount(shortage)))
    if due+estimate>0 then u:text(("留足电费后 %.2f CP"):format(amount-(due+estimate)/100)) end
    u:text((m.Food and "已吃饭" or "未进食").."    "..(m.CleanWater and "已喝水" or "未饮水"))
    if o.log.cash then u:button("理事会通知 · "..Cast.guardian.."  "..Cast.guardianNo,function() u:go("openLetter") end) end
    if o.log.shift and s.now<3*1440+T.shiftFrom then u:text("换班消息 · 第四天八点赶班客会路过") end
end
V.names.openLetter="理事会通知    /    "..Cast.guardianNo
function V.openLetter(u,s)
    u:head("大陆登陆先遣拾荒队 · 队员逾期未归")
    u:text("登记监护人    "..Cast.guardian.."    拾荒编号 "..Cast.guardianNo)
    u:text("海上搜寻暂缓，临街经营资格保留。每天 18 点收到船票，请在弹窗确认缴费。","speech")
    u:text(("临时补助 %d CP    生鱼 ×%d    每日船票 %d CP"):format(T.ticketDays*T.ticket,T.fishCount,T.ticket))
    if s.opening.gift then u:text("本人已签收 · 仅此一次") end
end
function V.broadcast(u)
    if u.s.opening.rules==4 then
        u:text("方舟理事会通告    /    外围辐射仍高，未经许可不得离舟。","speech")
        u:text("今日 18:00    船票 10 CP","speech")
        u:button("跳过广播",function() V.ready(u,u.s) end,"primary")
        return
    end
    u:text("第七码头全体住户请注意。","speech")
    u:text("外勤先遣队失去联络。街区临时管制，请留在屋内，等候窗口派送。","speech")
    u:text("WASD 移动     E 互动     T 今日安排")
    primary(u,"起身",function(x) x.opening.awake=true end,nil,function()
        done(u)
        u.knock=true
    end)
end
local function walk(u,s,id)
    assert(not s.playerTask and not u.walk and not s.carry,"请先结束手头工作")
    local street=T.street[id] or id:match("^npc")~=nil
    if street and not s.opening.released then error("街区管制中 · 第"..T.streetDay.."天睡醒后解封") end
    if street~=s.opening.outside then id=street and "door" or "returnDoor" end
    done(u)
    u.destination=id
end
local function wait(u,s,secondary)
    local stamp=G.nextTime(s)
    if s.playerTask then
        for _,t in ipairs(s.work) do
            if t.id==s.playerTask and not t.blocked then
                local waitAction=secondary and action or primary
                waitAction(u,"等候生产 · 做完当前批次",function(x)
                    x.skipTo=x.now+(t.minutes or t.baseMinutes)*t.left-t.progress
                    x.opening.waitJob=t.id
                end)
            end
        end
    elseif stamp then
        local waitAction=secondary and action or primary
        waitAction(u,"等到 "..G.hm(stamp),function(x)
            assert(not u.walk and not u.destination,"请先走到目的地")
            x.skipTo=stamp
        end)
    end
end
function V.openGuide(u,s)
    local o=s.opening
    local q=G.task(s)
    u:head(q.title)
    local repairListed=ToolJobs.guide(u,s,walk)
    Fitout.guide(u,s,walk,repairListed)
    if o.rules==4 then
        u:button(o.pinned and "取消固定" or "固定到右侧",function() o.pinned=not o.pinned o.pinBox=nil end,"choice")
        if o.log.shift and s.now<3*1440+T.shiftFrom then u:text("第四天 08:00 · 换班工人经过家门") end
        if o.log.breakfast and not o.box.returned then
            u:button((o.pinBox and "取消固定" or "固定").." · 还饭盒给"..Cast.neighbor,function()
                o.pinBox=not o.pinBox
                if o.pinBox then o.pinned=false end
            end,"choice")
            u:text((o.box.carried and "空盒在身上" or "空盒在餐桌").." · 等内街解封，可捎一份自己做的饭")
        end
        if o.wakeDay==2 and s.now%1440>=C.day.ticketAt then u:text("广播 · 明早恢复内街通行，记得隔壁的旧饭盒") end
    end
    if q.tip and u.profile.hints then u:text(T.tips[q.tip]) end
    -- Route to a real action before suggesting a time skip. Waiting is
    -- primary only while working, before opening hours or after closing.
    local travelFirst=q.target and not (q.target=="bed" and A.power(s))
        and not (q.target=="shop" and not A.open(s))
        and not (q.target=="stall" and o.parcel and o.cabinet and not A.open(s))
    if q.layout then
        u:button("摆放食品台 · B",function() require("Harbor.RoomLayout").open(u,s,q.layout) end,"primary")
    elseif q.target then
        local here=u:near(q.target)
        u:button("带我过去",function() walk(u,s,q.target) end,travelFirst and not here and "primary" or "choice")
        if here then u:button("就近操作",function() done(u) V.match(u,s,q.target) end,travelFirst and "primary" or "choice") end
    end
    wait(u,s,travelFirst or q.layout)
    if not o.outside and not o.free and not o.box.returned and not o.box.carried and not o.alarm then
        local canPack=o.rules~=4 and A.count(s,nil,o.box.id)==0 and Sh.available(s)>1 and o.gift
        if canPack or o.released then
            u:button(o.released and "去餐桌带上饭盒" or "去餐桌留一份回礼",function() walk(u,s,"table") end,"batch","Food")
        end
    end
    go(u,"地图 · 选择地点","openMap")
    if not o.free then
        u:head("开张记录")
        for _,r in ipairs({{o.gift,"签收"},{G.cooked(s),"做鱼"},{o.window.sold>0,"首单"},{o.cabinet,"开柜"},{o.log.contract,"接修"},{o.log.service,"交还水泵"},{o.released,"解封"},{o.log.shopping,"街市采购"},{o.log.stocked,"回店"}}) do
            u:text(r[2],"milestone",r[1] and "done" or "todo")
        end
        u:text(o.box.returned and "回礼 · 已还饭盒" or "回礼 · 可选")
        if o.rules==4 then
            
            Window.plans(u,s)
        elseif o.log.shopping and not o.outside then
            u:text("接下来可雇人守窗，自己去做工。攒到 "..C.goal.." CP 后可在手环结算。")
        end
    end
    if o.parcel and (o.rules~=4 or u:near("repair") or o.book and o.book.location=="bag") then go(u,"翻阅《水泵检修》","openBook") end
end
function V.openMap(u,s)
    local o=s.opening
    u:head(o.outside and "街区" or "家里")
    local function point(id,name)
        u:button(name,function() walk(u,s,id) end)
    end
    for _,e in ipairs(T.points) do if (T.street[e[1]] or false)==o.outside then point(e[1],e[2]) end end
    for _,p in ipairs(s.places) do
        if not p.stowed and (T.street[p.id] or false)==o.outside then
            point(p.id,p.id=="stall" and "营业窗" or p.name)
            if p.id=="kitchen" and o.rules==4 then point("kitchen","备菜台 · 杀鱼") end
        end
    end
    if not o.outside and o.rules==4 then
        for _,p in ipairs(s.places) do
            if p.stowed then
                u:button(p.name.." · 已收纳，按 B 摆放",function()
                    require("Harbor.RoomLayout").open(u,s,p.id)
                end,"choice")
            end
        end
    end
    if not o.outside then
        u:head(o.released and "街区 · 先到屋门" or "街区 · 管制中")
        point("shop","前往商行")
        point("neighbor",Cast.neighborSign)
        if o.released then point("rod","去码头钓鱼") end
    end
end
V.names.openPrep="备菜台 · 杀鱼"
V.names.openRod="码头钓位 · 钓鱼"
function V.openPrep(u,s) require("Harbor.Fishery").open(u,s,"prep") end
function V.openRod(u,s) require("Harbor.Fishery").open(u,s,"rod") end
V.names.openRack="餐桌旁的熏鱼架"
function V.openRack(u,s) Fitout.panel(u,s,primary,action) end
function V.openTable(u,s)
    Fitout.table(u,s,go)
    local o,m=s.opening,O.meal(s)
    if require("Harbor.Meal").enabled(s) then
        u:text((m.Food and "已进食" or "还没吃饭").."　·　"..(m.CleanWater and "已饮水" or "还没喝水"))
        if not m.Food or not m.CleanWater then go(u,"打开随身物品","inventory") end
    else
        for _,pair in ipairs({{"Food","吃盐渍鱼"},{"CleanWater","喝净水"}}) do
            local k=pair[1]
            if not m[k] then
                local eat=(k=="Food" or m.Food) and primary or action
                eat(u,pair[2].."   ×1",function(x) O.eat(x,k) end,k,stay)
            else u:text("已用 · "..A.goods[k].name) end
        end
        if not m.Food or not m.CleanWater then action(u,"稍后再吃",function(x) x.opening.skipMeal=true end) end
    end
    if o.wakeDay>=T.autoMealDay or o.free then
        action(u,"18:00 自动取用    "..(o.autoMeal and "开" or "关"),function(x) x.opening.autoMeal=not x.opening.autoMeal end,nil,stay)
    end
    local b=o.box
    if b.returned then return u:text("饭盒已归还") end
    if o.rules==4 then
        u:head(b.carried and "空饭盒 · 已随身携带" or "桌上的空饭盒")
        u:text("前些天"..Cast.neighbor.."送来的饭早吃完了。盒底刻着「隔壁"..Cast.netShop.."」。","speech")
        if not b.carried then
            primary(u,"带上饭盒",function(x) O.box(x,"carry",nil,u.bag) end,nil,stay)
            u:button("先放着",function() done(u) end)
        end
        if not o.released then u:text("内街解封后可以还给她。") end
        if o.released then
            u:text("饭和盒子分开拿。随身熟鱼 ×"..Meal.stock(s,"Food"))
            if Meal.first(s,"Food","room") then action(u,"再拿一份熟鱼",function(x)
                Meal.take(x,assert(Meal.first(x,"Food","room")).id,1,u.bag) end,"Food",stay) end
        end
        return
    end
    u:head(Cast.neighbor.."的饭盒    "..(b.carried and "随身" or "桌上"))
    if A.count(s,nil,b.id)==0 then
        action(u,"装一份回礼",function(x) O.box(x,"pack") end,"Food",stay)
    else
        local f=O.portion(s,"Food",b.id)
        local text=f and ("取回盐渍鱼 · 还能放 "..((f.expires-s.now)//60).." 小时") or "取出变质食物"
        action(u,text,function(x) O.box(x,"unpack") end,f and "Food" or "Waste",stay)
    end
    if o.released and not b.carried then action(u,"带上饭盒",function(x) O.box(x,"carry") end) end
end
local function work(u,s,id,n,label,icon)
    local t=O.job(s,id)
    if t and s.playerTask==t.id then return wait(u,s) end
    if t then label="继续第 "..t.portion.." 份 · "..t.progress.."/"..(t.minutes or t.baseMinutes).." 分" end
    primary(u,label,function(x) return O.work(x,id,n) end,icon,function(job) done(u) u.walk=job end)
end
function V.openCook(u,s)
    if require("Harbor.Meal").enabled(s) then
        local o=s.opening
        if o.fishing and o.fishing.field=="prep" then
            return u:button("备菜台 · 继续处理",function() u:go("openPrep") end,"primary")
        end
        if not O.job(s,"kitchen") and (o.log.breakfast or A.day(s)>1) then
            go(u,"备菜台 · 亲手杀鱼","openPrep")
        end
        require("Harbor.MealPanel").cook(u,s,wait)
        if not o.log.breakfast and A.day(s)==1 then
            u:text(Cast.guardian.."当年办熟食证时，把另一张工具台改成了这张食品台。","speech")
        end
        if s.opening.log.breakfast or A.day(s)>1 or s.unpaid then go(u,"其他工序与排单","kitchen") end
        return
    end
    local available=A.count(s,"Minnow","room")
    local job=O.job(s,"kitchen")
    u:text("仓库    鲜鱼 ×"..available.."      盐渍鱼 ×"..Sh.available(s))
    if job then
        u:head("已做 "..(job.portion-1).." 份    待做 "..job.left.." 份")
        if job.worker=="player" then work(u,s,"kitchen",job.left,"继续制作","Food")
        else u:text("员工正在使用食品台") end
    elseif available>0 then
        local n=math.min(u.cookQty or T.kitchenBatch,available)
        local per=W.duration(s,{station="kitchen",worker="player"})
        u:text("鲜鱼 ×"..n.."  →  盐渍鱼 ×"..n,"recipe",tostring(n))
        u:stepper("制作份数",n.." 份",n>1 and function() u.cookQty=n-1 end or nil,
            n<available and function() u.cookQty=n+1 end or nil)
        u:text("剩余鲜鱼 "..(available-n).." 条     预计 "..(n*per).." 分钟")
        local meal=O.meal(s)
        if not meal.Food or not meal.CleanWater then
            u:button("先去餐桌吃喝，做工更快",function() walk(u,s,"table") end,"batch","CleanWater")
        end
        work(u,s,"kitchen",n,"开始制作","Food")
    else u:text("鲜鱼不足，去营业窗订货") end
    go(u,"其他工序与排单","kitchen")
end
V.names.openShelf="书架    /    机械维修手册"
function V.openShelf(u,s)
    local book=s.opening.book
    if not book then return u:text("架上空了一本。木签上写着「水泵检修」。") end
    if book.location=="bag" then u:text("检修手册在随身物品里。") end
    u:button("翻阅《水泵检修》 · 水泵漏水",function() u:go("openBook") end,"primary")
end
function V.openBook(u)
    if u.s.opening.rules==4 then
        u:head("维修台 · 下柜  ▣  钥匙 "..Cast.guardianNo)
        u:text("进水管 ── 泵体 ── ◉ 出水口","speech")
        u:text("出水口渗水，先查密封圈；转轴异响，再查接头。")
        u:text("先检查 → 选供料 → 报服务费。对方同意后再拆换。")
        u:text("通知取件前，把同一件原件带回窗口。")
        local b=u.s.opening.book
        if b and (u:near("repair") or u:near("shelf")) then action(u,b.location=="shelf" and "从书架带走" or "放回书架",function(x)
            assert(not x.opening.outside and (u:near("repair") or u:near("shelf")),"请回维修台或书架操作")
            local book=x.opening.book
            book.location=book.location=="shelf" and "bag" or "shelf"
        end,nil,stay) end
        return
    end
    u:head("01   接件")
    u:text("开柜取扳手，挂维修牌营业。应下需求，检查原件，谈好料钱和工期。","speech")
    u:head("02   检修")
    u:text("这台泵传动轴有异响。核对零件和铁锭，从维修台开工。离开后回原台续做。")
    u:head("03   交还")
    u:text("回营业窗通知取件。把同一台泵交到顾客手里，再收服务费。")
end
V.names.openProcesses="维修台 · 材料加工"
function V.openProcesses(u,s) ToolJobs.panel(u,s,action,primary,wait,done) end
V.names.openGear="维修台 · 自用工装"
function V.openGear(u,s) Fitout.gear(u,s,primary,action) end
function V.openCabinet(u,s)
    local o,c=s.opening,s.commission
    if o.rules==4 and not o.outside then
        assert(u:near("repair"),"已离开维修台")
        if ToolJobs.entry(u,s,go) then return end
        if not o.cabinet then
            if o.unlocked then primary(u,"取出工具 · 扳手",O.tool,"SpareParts",stay)
            elseif o.parcel then primary(u,"用钥匙打开下柜",O.unlock,"SpareParts",stay)
            else u:text("下柜锁着 · 锁孔边刻有 "..Cast.guardianNo) end
        elseif o.pump and not c then
            if o.pump.location=="hand" then
                primary(u,"检查水泵 · 寻找漏点",O.inspect,"SpareParts",function() u.pumpFee=T.fee u:go("openPump") end)
            else u:text("请先到柜台拿上原件") end
        elseif c and not c.accepted then
            u:button("继续报价",function() u:go("openPump") end,"primary")
        elseif c and c.done and o.pump and o.pump.location=="bench" then
            primary(u,"取回修好的原件",O.lift,"SpareParts")
        elseif c and not c.done then
            local t=O.job(s,"repair")
            local missing=O.missing(s)
            local why=P.supplyIssue(s,c) or (t and W.ready(s,t))
            if t and t.progress>0 and not s.playerTask and t.worker=="player" then
                u:head("暂停 · 已完成 "..t.progress.." 分    还需 "..(t.minutes-t.progress).." 分")
            end
            if missing then
                u:text("还缺"..A.goods[missing].name.." · 可去商行，或在窗口订货")
            elseif why then u:text(why)
            else
                work(u,s,"repair",1,"开工 · 检修水泵","SpareParts")
                local game=A.recipes.repair.game
                if not t and game and game~="" then
                    action(u,"亲自操作 · 校准水泵",function(x) return O.work(x,"repair",1,true) end,
                        "SpareParts",function(job) done(u) u.walk=job end)
                end
            end
            if t and not t.pending and not s.playerTask and t.worker=="player" then
                action(u,"取消排单，保留维修委托",function(x)
                    local job=O.job(x,"repair")
                    assert(job and job.id==t.id,"当前维修任务已变化")
                    W.cancel(x,job)
                end,nil,stay)
            end
        else u:text(c and "带回营业窗，通知顾客" or "工具齐全 · 可挂维修标识接件") end
        Fitout.tools(u,s,go)
        if o.parcel then go(u,"翻阅《水泵检修》","openBook") end
        return
    end
    if not o.cabinet then
        if o.parcel then primary(u,"用钥匙打开工具柜",O.unlock,"SpareParts",stay)
        else u:text("柜门上锁 · 需要维修台钥匙") end
    else
        if c and c.accepted and not c.done then
            local missing=O.missing(s)
            if missing then u:text("缺少"..A.goods[missing].name.." · 到窗口订货") end
            work(u,s,"repair",1,"开工 · 检修水泵","SpareParts")
        else u:text(c and c.done and "已修好 · 到窗口交件" or "工具齐全 · 在窗口挂维修标识接件") end
    end
    if o.parcel then go(u,"翻阅《水泵检修》","openBook") end
end
function V.openPump(u,s)
    local c=s.commission
    if s.opening.rules==4 then
        local p=s.opening.pump
        if not p then return u:text("原件不在店里") end
        u:head("客户原件    "..p.object)
        if not c then
            u:text("水泵漏水。先检查，谈妥价钱再修。","speech")
            primary(u,"带到维修台",function(x) assert(u:near("stall"),"请回窗口取件") O.lift(x) end,"SpareParts")
            action(u,"退还未修原件",O.reject)
        else
            assert(u:near("repair"),"请到维修台检查")
            u:text(c.diagnosis)
            u:text("预计 "..W.duration(s,{station="repair",worker="player"}).." 分    "..(T.pumpDue//60).." 小时内交还")
            local unit=c.estimate and c.estimate.unit or C.repair.parts
            local materials={}
            for _,k in ipairs({"SpareParts","IronIngot"}) do
                local n=A.recipes.repair.input[k] or 0
                local short=n-A.count(s,k,"room")-A.count(s,k,"feedrepair")
                local label=("%s ×%d  %d CP"):format(A.goods[k].name,n,unit[k]*n)
                materials[#materials+1]=label..(short>0 and "  缺"..short or "")
            end
            u:text((c.estimate and "商行估价  " or "材料估价  ")..table.concat(materials,"    "))
            u:text("密封圈用零件，接头用铁锭。选供料方提交报价。")
            local fee=u.pumpFee or T.fee
            u:stepper("服务费",fee.." CP",fee>1 and function() u.pumpFee=fee-1 end or nil,function() u.pumpFee=fee+1 end)
            u:input("输入报价",fee,function(v) u.pumpFee=A.int(tonumber(v),9999) end)
            for _,pair in ipairs({{"customer","客户备齐材料"},{"mixed","客户带铁锭"},{"room","店里出料"}}) do
                local copy={commission=A.copy(c),now=s.now}
                P.terms(copy,pair[1],fee,T.pumpDue)
                local choose=pair[1]=="customer" and primary or action
                local cost=copy.commission.cost
                local label=("%s · 料 %d  估余 %d CP"):format(pair[2],cost,fee-cost)
                choose(u,label,function(x) O.sign(x,pair[1],fee) end,"SpareParts")
            end
            u:text("客户不接受时可改价，也可回柜台退件。")
        end
        return
    end
    if not c then
        primary(u,"检查原件 · 水泵",O.inspect,"SpareParts",stay)
    else
        u:head(c.diagnosis)
        u:text("零件 ×1    铁锭 ×1     /     "..(T.pumpDue%60==0 and (T.pumpDue//60).." 小时" or T.pumpDue.." 分钟").."内交还")
        u:text("服务费 "..T.pumpFee.." CP    ·    逾期按约折价")
        for _,pair in ipairs({{"mixed","客户带铁锭"},{"room","店里出料"},{"customer","客户备齐材料"}}) do
            local choose=pair[1]=="mixed" and primary or action
            choose(u,pair[2],function(x) O.sign(x,pair[1]) end,"SpareParts")
        end
    end
end
function V.openWindow(u,s)
    local o=s.opening
    local w,c=o.window,s.commission
    if not u:near("stall") or o.outside then return u:text("请到营业窗前") end
    if o.rules==4 then
        if o.alarm then
            if w.open then primary(u,"暂停营业并关窗",function(x) Sh.open(x,false) end)
            else u:text("门闩已落下，等待解除警报") end
            return
        end
        if not w.open then
            return primary(u,"支起盖板",function(x) Sh.open(x,true) end,nil,stay)
        end
        if not o.gift then
            if not u.openNotice then
                u:text("理事会递件员    ·    这是"..Cast.guardian.."家吧？队里有份通知。","speech")
                return u:button("查看通知",function() u.openNotice=true end,"primary")
            end
            V.openLetter(u,s)
            return primary(u,o.log.cash and "领取暂存的鲜鱼" or "签收补助与生鱼",O.pickup,"Minnow",function(result)
                if result=="full" then u.message=s.notice else done(u) end
            end)
        end
        if o.wakeDay>=T.parcelDay and not o.parcel then
            u:text("搜救队    ·    "..Cast.guardian.."的包找到了，编号 "..Cast.guardianNo.."。人还没消息。","speech")
            u:head("钥匙  ▣  维修台下柜     《水泵检修》")
            return primary(u,"签收找回的钥匙和书",O.parcel,"SpareParts")
        end
        local pumpAction=false
        if o.pump then
            if not c and o.pump.location=="stall" then
                u:button("查看原件",function() u:go("openPump") end,"primary")
                pumpAction=true
            elseif not c or not c.accepted then
                u:text("待检查或报价 · "..o.pump.object)
                action(u,"退还未修原件",O.reject)
            elseif c.done and o.pump.location=="hand" then
                if not c.pickup then primary(u,"通知顾客取件",function(x) P.notify(x,c.id) end)
                elseif c.pickup>s.now then u:text("顾客 "..G.hm(c.pickup).." 到窗") wait(u,s)
                else primary(u,"交还水泵 · "..P.settlement(c,s.now).." CP",function(x) O.deliver(x,c.id) end,"SpareParts") end
                pumpAction=true
            elseif c.done then u:text("先到维修台取回原件") end
        end
        Window.draw(u,s,pumpAction)
        if not A.open(s) then wait(u,s,true) end
        go(u,"窗口订货","openSupply")
        go(u,"重读理事会通知","openLetter")
        return
    end
    if w.open and not o.alarm then
        if not o.gift then
            u:text("收养你的"..Cast.guardian.."随先遣队出海后失联。这是他托我们带回来的。","speech")
            u:head("鲜鱼 ×"..T.fish.."       ＋"..(T.ticketDays*C.costs.ticket).." CP")
            u:text("够付 "..T.ticketDays.." 天船票，每天 18:00 缴 "..C.costs.ticket.." CP。")
            return primary(u,"签收包裹",O.pickup,"Minnow")
        elseif o.wakeDay>=T.parcelDay and not o.parcel then
            u:text("搜救队找到了"..Cast.guardian.."的工具柜钥匙和一本检修手册。","speech")
            return primary(u,"签收找回的钥匙和书",O.parcel,"SpareParts")
        elseif o.pump then
            if not c or not c.accepted then
                return u:button("检查与报价",function() u:go("openPump") end,"primary")
            elseif c.done then
                if not c.pickup then return primary(u,"通知顾客取件",function(x) P.notify(x,c.id) end)
                elseif c.pickup>s.now then u:text("顾客 "..G.hm(c.pickup).." 到窗") return wait(u,s)
                else return primary(u,"交还水泵 · "..P.settlement(c,s.now).." CP",function(x) O.deliver(x,c.id) end,"SpareParts") end
            elseif O.missing(s) then
                return u:button("补齐"..A.goods[O.missing(s)].name,function() u:go("openSupply") end,"primary")
            end
        end
        if not A.open(s) then wait(u,s) end
    end
    Window.draw(u,s,false)
    if w.open and o.gift and not o.alarm then go(u,"窗口订货","openSupply") end
end
local function buy(u,s)
    if not A.open(s) then u:text(G.hm(C.day.open).." 开市") return wait(u,s) end
    u:text("采购一份    /    "..require("Harbor.CommerceView").amount(A.balance(s)).." CP    ·    "..G.hm(C.market.restockAt).." 补货")
    for _,k in ipairs(T.supplies) do
        if not (s.opening.rules==4 and A.day(s)==1 and k=="Food") then
        local ok,quote=pcall(M.quote,s,"official",{[k]=1},{})
        if ok then
            action(u,"买"..A.goods[k].name.." ×1    "..quote.net.." CP",function(x) O.buy(x,k,quote) end,k)
        else u:text(A.goods[k].name.." · 暂缺") end
        end
    end
end
V.openSupply=buy
function V.openShop(u,s)
    if not A.open(s) then u:text(G.hm(C.day.open).." 开市") return wait(u,s) end
    go(u,"进入商行","shop")
end
local function travel(u,out,choice)
    local choose=choice and action or primary
    choose(u,choice=="disable" and "不再提醒，仍然外出" or choice and "仍然外出" or out and "出门去街上" or "进屋",
        function(x) return O.travel(x,out,choice) end,nil,function(result)
            if result=="risk" then u:go("openRisk") else done(u) u.destination=nil end
        end)
end
function V.openDoor(u,s)
    if not s.opening.released then return u:text("街区管制中 · 第"..T.streetDay.."天睡醒后解封") end
    travel(u,not s.opening.outside)
end
function V.openRisk(u)
    u:text("窗前没有人看守，陈列的货可能被拿走。","speech")
    u:button("返回处理",function() done(u) end,"primary")
    travel(u,true,"continue")
    travel(u,true,"disable")
end
function V.openNeighbor(u,s)
    local b=s.opening.box
    if s.opening.rules==4 then
        if not u:near("neighbor") or not s.opening.outside then return u:text("请到隔壁木窗前") end
        if not u.answered then
            u:head("隔壁  ·  "..Cast.netShop)
            return u:button("敲窗",function() u.answered=true u.knock=true end,"primary")
        end
        if not O.neighborHome(s) then return u:text("窗子里没人应声。白天再来，或先去商行。") end
        if b.returned then
            u:text(b.sent and "饭收到了！给上夜班的孩子留着。" or "正好，待会儿装饭还用得上。","speech")
        elseif not b.carried then u:text("那只空饭盒还在你家桌上吧？不着急。","speech")
        elseif u.neighborChoice then
            local id=u.neighborChoice
            u:head(id=="empty" and "只交饭盒，其他物品留在身上" or "空饭盒 ×1   ＋   熟鱼 ×1    "..id)
            primary(u,"确认交给"..Cast.neighbor,function(x)
                assert(u:near("neighbor"),"已离开窗口")
                O.box(x,id=="empty" and "empty" or "give",id,u.bag)
            end,nil,function() u.neighborChoice=nil end)
            u:button("重新选",function() u.neighborChoice=nil end,"choice")
            return
        else
            u:text("刚把渔网摊开，手上都是线。前几天的饭还吃得惯吗？","speech")
            for _,lot in ipairs(s.batches) do
                if Meal.first(s,"Food",nil,lot.id) then
                    u:button("送上饭盒和一份熟鱼 · "..lot.id.."  "..A.freshness(s,lot).."%",function() u.neighborChoice=lot.id end,"batch","Food")
                end
            end
            u:button("只还空盒",function() u.neighborChoice="empty" end,"choice")
            action(u,"稍后再来",function(x) x.opening.later=true end)
        end
        if A.day(s)==3 then
            if s.opening.log.shift then u:text("明早八点换班，他们只来得及买现成的热饭。","speech")
            else primary(u,"打听街上的事",function(x) O.hint(x,"邻居") end,nil,stay) end
        end
        return
    end
    if b.returned then return u:text("饭盒收到了，改天来吃饭。","speech") end
    if not b.carried then return u:text("昨晚的饭盒还在家里，别着急。","speech") end
    if O.portion(s,"Food",b.id) then
        action(u,"送上饭盒和一份盐渍鱼",function(x) O.box(x,"give") end,"Food")
    elseif A.count(s,"Waste",b.id)>0 then u:text("食物已变质，可回家换一份。") end
    action(u,"只还空盒 · 内容物退回仓库",function(x) O.box(x,"empty") end)
    action(u,"稍后再来",function(x) x.opening.later=true end)
end
function V.openSide(u,s)
    local id=Sh.theftId(s)
    if id then action(u,"顺走一条鲜鱼 · 可能被发现",function(x) return Sh.steal(x,id) end,"Minnow",function(msg)
        done(u) A.note(s,msg)
    end)
    else u:text(A.open(s) and "摊主正在忙" or "街摊休市") end
end
function V.openBed(u,s)
    Fitout.bed(u,s,action)
    if s.opening.rules==4 then
        local due,est=require("Harbor.Electricity").totals(s)
        u:text(("次晨 06:00 醒来    电费待缴 %.2f    预计 %.2f"):format(due/100,est/100))
        if A.day(s)==1 then u:text("窗外 · 这台水泵漏了一路水，明天得找个人看看。","speech")
        elseif A.day(s)==2 then u:text("广播 · 明早恢复内街通行。可以去隔壁还饭盒了。")
        elseif s.opening.log.shift and A.day(s)==3 then u:text("换班工人明早八点路过。") end
        if s.opening.ticketDay==A.day(s) and A.power(s) then
            action(u,"提前休息到早晨",function(x) require("Harbor.Day").sleep(x) end)
        end
    end
    if A.power(s) then u:text(G.hm(C.day.powerOff).." 停电后可睡觉") wait(u,s)
    else
        primary(u,"就寝 · 睡醒时保存",function(x)
            assert(not x.opening.outside and u:near("bed"),"请回到床边")
            require("Harbor.Day").sleep(x)
        end)
        go(u,"夜间照明","bed")
    end
end
return V
