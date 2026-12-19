local Cast=require("Harbor.Cast")
local C=require("Harbor.Config")
local A=require("Harbor.Accounts")
local Sh=require("Harbor.Shutter")
local O=require("Harbor.Opening")
local T=require("Harbor.OpeningPlan")
local Meal=require("Harbor.Meal")
local Fitout=require("Harbor.Fitout")
local G={}
local function goal(target,title,hint,tip)
    return {target=target,title=title,hint=hint,tip=tip}
end
local function hm(m) return ("%02d:%02d"):format(m%1440//60,m%60) end
G.hm=hm
function G.nextTime(s)
    local o=s.opening
    if s.sleepUntil or s.carry or s.game or s.queue[1] or s.playerTask then return end
    local t=s.now%1440
    if o.alarm and o.window.open then return end
    if o.window.request then return end
    local at
    local function consider(stamp)
        if stamp and stamp>s.now and (not at or stamp<at) then at=stamp end
    end
    if not o.free then
        consider(T.alarmAt)
        if o.alarm then consider(T.allClear) end
    end
    if o.rules==4 then consider(Sh.nextTime(s)) end
    if s.commission then consider(s.commission.pickup) end
    if o.window.trading then consider(o.window.nextVisit) end
    for _,m in ipairs({C.day.open,C.day.ticketAt,C.day.powerOff}) do consider(s.now-t+m) end
    return at
end
-- A completed portion, a sale and a returned commission are independent milestones.
function G.cooked(s)
    local o=s.opening
    if o.log.cooked then return true end
    -- Wake saves written before the cooking milestone still contain portion receipts.
    for _,r in pairs(s.reports) do
        if r.station=="kitchen" and r.worker=="player" and not r.failed and (r.items.Food or 0)>0 then return true end
    end
    return false
end
local function task(s)
    local o=s.opening
    local w,b,c=o.window,o.box,s.commission
    local l=Sh.current(s)
    local function atHome(id,title,hint,tip)
        if o.outside then return goal("returnDoor","回到店里","进屋") end
        return goal(id,title,hint,tip)
    end
    local function window(title,hint,tip)
        return atHome("stall",title,w.open and hint or "支起木盖板",tip)
    end
    if o.seated then return goal(nil,"按住 W，从床边起身") end
    if not o.awake then return goal(nil,"清晨广播") end
    if o.alarm then
        if w.open then return goal("stall","警报！快去柜台关窗","放下木盖板") end
        return goal(nil,"留在屋内避险   ·   T 等到 "..hm(T.allClear))
    end
    if not A.power(s) then return atHome("bed","停电了，回床边休息","准备就寝") end
    if s.playerTask then
        local t
        for _,v in ipairs(s.work) do if v.id==s.playerTask then t=v break end end
        if w.request then return goal(nil,"窗前有人等候   ·   WASD 暂停做工") end
        if t and t.blocked then return goal(nil,t.blocked.."   ·   WASD 暂离") end
        local label=t and t.station=="repair" and "正在检修" or "正在做工"
        if t and t.recipe and t.recipe.toolJob then label=t.recipe.name end
        return goal(nil,label.."   ·   T 等候   WASD 暂离")
    end
    if o.rules==4 then
        if not o.gift then return window(w.open and "看看理事会的通知" or "有人敲窗，去柜台看看","查看通知","window") end
        local day=A.day(s)
        if o.fishing and o.fishing.field=="prep" and not s.skipTo then
            local done=o.fishing.left==0
            return atHome("kitchen",done and "回食品台收取分切好的鱼" or "回食品台继续分切","继续处理")
        end
        local meal=O.meal(s)
        if day==1 and not w.request and w.sold==0 then
            local ready=Meal.first(s,"Food","bufferkitchen")
            if ready then return goal("kitchen","去食品台领取"..Meal.name(s,"Food",ready),"领取"..Meal.name(s,"Food",ready)) end
            if not meal.Food then
                if Meal.first(s,"Food") then return goal(nil,"Tab 打开背包，吃掉刚做的鱼") end
                if O.job(s,"kitchen") then return goal("kitchen","回食品台继续早饭","继续制作") end
                return goal("kitchen","去食品台做早饭 · 可亲自杀鱼、煎鱼","查看做法","cook")
            elseif not meal.CleanWater then
                if Meal.first(s,"CleanWater") then return goal(nil,"Tab 打开背包，喝水") end
                return goal("store","到储物箱取饮用水","取出饮用水")
            end
            if not (l and l.left>0) and Sh.available(s)==0 then
                if O.job(s,"kitchen") then return goal("kitchen","接着做下一份鱼","继续制作") end
                if Meal.stock(s,"Minnow","room")+Meal.stock(s,"Minnow","feedkitchen")+Meal.stock(s,"Minnow")==0 then return window("去柜台补一条鲜鱼","窗口订货") end
                return goal("kitchen","再做一份，挣出第四张船票","制作熟鱼")
            end
            -- A food licence also requires a deployed stove, even with cooked stock.
            if require("Harbor.Workshop").place(s,"kitchen").stowed then
                return {title="按 B 放回食品台，才能挂证营业",layout="kitchen"}
            end
            if not w.trading then return window("卖出一份，给第四天留船费","准备营业","sell") end
            return window("守在窗前，等第一位顾客","管理营业窗")
        end
        if day>=2 and not o.parcel and not o.outside then
            return window("又有人敲窗，听听来意","签收找回的物品")
        end
        if o.parcel and not o.cabinet and day==2 then return atHome("repair","看看钥匙能打开什么","查看维修台","repair") end
        if o.pump and not o.outside then
            local at=o.pump.location
            if not c and at=="stall" then return window("带上客户的水泵","拿取原件") end
            if not c or not c.accepted then return atHome("repair","到维修台检查漏点","检查和报价","repair") end
            if c.done and at=="bench" then return atHome("repair","取回修好的原件","取回水泵") end
        end
        if day==2 and not c and not o.pump and not o.log.service and not w.request then
            if not A.open(s) then return goal("stall","开市后可换牌，也能继续卖饭","查看柜台") end
            if w.trading then return window(w.sign=="repair" and "留在柜台等人送修" or "熟食店正在营业","查看来客") end
            return window("挂上扳手标识，试试接修","准备营业")
        end
    end
    if not o.gift then return window(w.open and "去柜台领取先遣队包裹" or "有人敲窗，去柜台看看","查看包裹","window") end
    if o.released and not o.free and not o.log.street and not o.outside and not c and not o.pump then
        return goal("door","街区解封，出门去商行","查看屋门","street")
    end
    if not o.parcel and o.wakeDay>=T.parcelDay and not o.outside then
        return window("去柜台取回"..Cast.guardian.."的东西","查看来件","window")
    end
    if not o.cabinet and o.parcel and not o.outside and (o.rules~=4 or o.wakeDay==2) then return atHome("repair","去维修台打开工具柜","查看工具柜","repair") end
    if c or o.pump then
        if not c or not c.accepted then return window("到柜台检查水泵","检查与报价","repair") end
        if c.done then
            if not c.pickup then return window("水泵修好了，去柜台通知顾客","联系顾客") end
            if c.pickup>s.now then return goal(nil,"等顾客取件   ·   T 等到 "..hm(c.pickup)) end
            return window("去柜台交还水泵收款","核对取件")
        end
        local k=O.missing(s)
        if k then return window("去柜台补齐"..A.goods[k].name,"查看订货") end
        return atHome("repair","去维修台修好水泵","检修水泵")
    end
    if w.request and not o.outside then return window("顾客正在等，回柜台看看","查看来客") end
    if o.free then return goal(nil,"自由经营") end
    if o.released then
        if o.outside then
            if b.carried and not b.returned and not o.later then return goal("neighbor","把饭盒送到隔壁"..Cast.netShop,"拜访邻居") end
            if not o.log.shopping then return goal("shop","去商行找"..Cast.merchant.."补货",A.open(s) and "选购原料" or "查看开市时间") end
            return goal("returnDoor","进货完毕，回家开店","进屋")
        end
        if not o.log.shopping then return goal("door","去街市商行","查看屋门","street") end
        if o.rules==4 and not o.log.stocked and o.log.shopping then return goal("door","货还在商行地面","回街上拾取") end
        return goal(nil,"自己经营这间铺子")
    end
    if o.wakeDay>=T.parcelDay and not o.log.service then
        if not A.open(s) then return window("等待开市   ·   T 等到 "..hm(C.day.open),"查看营业窗") end
        if w.trading and w.sign=="repair" then return window("留在柜台等人送修","管理营业窗") end
        return window("去柜台挂维修牌接单","准备接修","repair")
    end
    local job=O.job(s,"kitchen")
    if job and job.worker=="player" and not G.cooked(s) then return goal("kitchen","回食品台接着做鱼","继续制作") end
    if o.wakeDay==1 and (not G.cooked(s) or w.sold==0) then
        local listed=l and l.left>0
        if not G.cooked(s) or not listed and Sh.available(s)==0 then
            if job then return goal("kitchen","回食品台接着做鱼","继续制作") end
            if A.count(s,"Minnow","room")==0 then return window("去柜台补一条鲜鱼","查看订货") end
            return goal("kitchen","去食品台做盐渍鱼","查看做法","cook")
        end
        if w.trading and w.sign=="food" then return window("留在柜台等第一位顾客","管理营业窗") end
        return window("把做好的盐渍鱼摆到柜台","选数量和标价","sell")
    end
    if s.now<T.alarmAt then return goal(nil,"第一笔钱到账了   ·   T 查看安排") end
    if s.now%1440<C.day.ticketAt then return goal(nil,"留好 "..require("Harbor.Day").ticket(s).." CP 船票   ·   18:00 缴费") end
    return goal("bed","回床边休息   ·   22:00 停电","查看就寝时间")
end
function G.task(s)
    local q=task(s)
    if q.target=="kitchen" and s.opening.rules==4 and require("Harbor.Workshop").place(s,"kitchen").stowed then
        return {title="按 B 放回食品台，再继续做饭",layout="kitchen"}
    end
    return q
end
function G.hud(u,s,out)
    local o,w=s.opening,s.opening.window
    local m,q=O.meal(s),G.task(s)
    out.opening,out.outside=true,o.outside
    out.package=not o.gift or o.wakeDay>=T.parcelDay and not o.parcel
    out.seated=o.seated==true
    out.knock=u.knock or o.pendingKnock
    o.pendingKnock=nil
    u.knock=nil
    out.hungry,out.thirsty=not m.Food,not m.CleanWater
    out.shutter,out.selling,out.sign=w.open,w.trading,w.sign or ""
    out.alarm,out.lunchbox,out.unlockedCabinet=o.alarm,not o.box.returned and not o.box.carried,o.cabinet
    local l=Sh.current(s)
    out.tray,out.customer=l and l.left or 0,w.request~=nil or (s.commission and s.commission.pickup and s.commission.pickup<=s.now) or false
    if not u.page and not out.game then
        local text,id=Sh.bubble(s,u:near("stall"))
        out.bubble,out.offerId=text,id and tostring(id)
    end
    local status=out.power and (w.trading and "营业中" or "未营业") or "停电"
    if o.rules==4 and out.power then
        if w.trading then
            status=not Sh.guarded(s,u:near("stall")) and "无人看守" or w.sign=="food" and "熟食营业中" or "维修营业中"
        elseif w.open and w.sign=="food" and w.lastSale and w.lastSale.left==0
            and s.now-w.lastSale.at<30 and (not l or l.left==0) then status="已售罄"
        elseif w.open and w.sign and s.now%1440<C.day.open then status=hm(C.day.open).." 开市" end
    end
    out.hud=u.time(s.now).."     "..require("Harbor.CommerceView").amount(A.balance(s)).." CP     "..status
    if u.page=="menu" or u.stack[1]=="menu" then return end
    out.guideTitle,out.guideHint,out.actionTarget=q.title,q.hint,q.target
    if out.bubble or not q.target and not s.playerTask and (o.free or o.released and o.log.shopping) then
        out.guideTitle,out.guideHint,out.actionTarget="","",nil
    end
    out.guideStage=o.free and "自由经营" or o.released and "街区开放" or o.parcel and "工具柜" or "开张"
    if u.profile.glow then out.guideTarget=out.bubble and not o.outside and 'stall' or out.actionTarget end
    if o.rules==4 then
        local d=A.day(s)
        out.customer=out.customer or out.package
        out.neighborAnswered=u.page=="openNeighbor" and u.answered and O.neighborHome(s) or false
        out.bookOnShelf=o.book and o.book.location=="shelf" or false
        out.plate=Meal.stock(s,"Food","bufferkitchen")>0
        if not o.seated and not o.alarm and not s.playerTask and not out.bubble and out.power then
            if d>=3 and not (o.pump and d==3 and not o.log.service) then
                out.guideTarget,out.actionTarget=nil,nil
                out.guideTitle=d==3 and not o.log.street and s.now%1440<370 and "内街已恢复通行" or ""
            elseif d==2 and not o.parcel and s.now-(o.arrival or 0)<T.recallAfter then
                out.guideTarget,out.actionTarget,out.guideTitle=nil,nil,""
            elseif d==1 and w.sold>0 and s.now<T.alarmAt then
                out.guideTitle=""
            end
            if o.log.breakfast and s.now-o.log.breakfast.at<T.firstLessonMinutes and w.sold==0 then
                out.guideTitle,out.guideTarget,out.actionTarget="赶班工人  ·  有现成的热饭吗？",nil,nil
            end
        end
        if o.pinned then out.pinnedTask=q.title end
        if o.pinBox and not o.box.returned then
            out.pinnedTask=(o.released and "给"..Cast.neighbor.."还饭盒" or "解封后还饭盒")..(o.box.carried and " · 随身" or " · 餐桌")
        end
        if o.seated then
            out.guideTitle="W A S D   从床边起身"
            out.guideTarget,out.actionTarget=nil,nil
        end
        if u.page==nil and not out.game and not out.bubble and not s.playerTask and not o.alarm and not o.seated then
            if s.unpaid then out.pinnedTask="电费已逾期 · H 查看账单"
            elseif not out.power and require("Harbor.Electricity").totals(s)>0 then out.pinnedTask="已收到电费账单 · H 查看" end
        end
        Sh.hud(u,s,out)
        Fitout.hud(u,s,out)
        if q.layout and not out.bubble then
            out.guideTitle,out.guideTarget,out.actionTarget=q.title,nil,nil
        elseif o.fishing and not o.alarm and not o.seated and not s.skipTo and not out.bubble and not s.playerTask and out.power then
            local job=o.fishing
            local here=o.outside==(job.field=="rod")
            local destination=here and (job.field=="prep" and "kitchen" or job.field) or (o.outside and "returnDoor" or "door")
            out.guideTitle=(job.field=="rod" and "回码头钓位" or "回备菜台")..(job.left==0 and "收货" or "继续")
            out.actionTarget=destination
            if u.profile.glow then out.guideTarget=destination end
        end
        local focus={openPrep="kitchen",openRod="rod",openRack="table",openProcesses="repair",openGear="repair",openCook="kitchen"}
        if u.profile.glow and focus[u.page] then out.guideTarget=focus[u.page] end
    end
end
function G.places(out)
    for _,p in ipairs(out.places) do
        if p[1]=="stall" then p[2],p[3],p[4],p[5],p[6]="营业窗",2,0,1,0
        elseif p[1]=="store" then p[5],p[6]=-2,0 end
    end
    -- The preparation board is part of the kitchen. A second target here
    -- would steal focus and leave a stationary blocker after moving the stove.
    for _,p in ipairs(T.points) do table.insert(out.places,p) end
end
return G
