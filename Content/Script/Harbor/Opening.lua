local Cast=require("Harbor.Cast")
-- HUX 开局。所有进度随本局存储；可选说明和剧本解锁在独立档案中。
local C=require("Harbor.Config")
local A=require("Harbor.Accounts")
local W=require("Harbor.Workshop")
local P=require("Harbor.Production")
local M=require("Harbor.Market")
local Sh=require("Harbor.Shutter")
local T=require("Harbor.OpeningPlan")
local O={}
local function record(s,key,value)
    local r=s.opening.log
    if not r[key] then r[key]={at=s.now,value=value or true} end
    return r[key]
end
function O.start(s,free)
    local o={free=free,log={},meals={},tips={},wakeDay=1,box={id=A.id(s,"饭盒")},outside=false}
    s.opening=o
    if not free then o.rules=T.rules end
    s.pinned=false
    if free then
        o.gift,o.cabinet,o.parcel,o.awake,o.released=true,true,true,true,true
        A.add(s,"Minnow",T.fish)
    elseif o.rules==4 then
        s.cash,s.cashCents=T.dayOneCash,0
        s.stations.kitchen.on=true
        -- Only on a new story. Resuming or waking never rewrites the layout.
        for _,id in ipairs(T.stowed) do W.place(s,id).stowed=true end
        A.add(s,"CleanWater",T.initialWater)
        for k,n in pairs({RawWater=4,Scrap=2}) do A.add(s,k,n) end
        Sh.init(s)
        o.box.fromDay=-1
        return
    else
        s.cash=T.wallet
    end
    for _,k in ipairs(A.keys(T.breakfast)) do A.add(s,k,T.breakfast[k]) end
    Sh.init(s)
end
function O.pickup(s)
    local o=s.opening
    assert(o.window.open and not o.outside and not o.alarm,"请先支起木盖板")
    if o.gift then return end
    if not o.log.cash then
        local n=(o.rules==4 and T.ticket or C.costs.ticket)*T.ticketDays
        A.money(s,"先遣队代发",n,"opening/cash",false)
        record(s,"cash",n)
    end
    local amount=o.rules==4 and T.fishCount or T.fish
    if not o.log.fish then
        if o.rules==4 and A.space(s)<amount then
            A.note(s,"钱已到账 · 储物箱还差 "..(amount-A.space(s)).." 格，鲜鱼留在窗口")
            return "full"
        end
        local b=A.add(s,"Minnow",amount,"room",100,o.rules==4 and s.now+T.grantLife or nil)
        record(s,"fish",b.id)
    end
    o.gift=true
    A.note(s,"已签收 · "..o.log.cash.value.." CP   鲜鱼 ×"..amount)
end
function O.parcel(s)
    local o=s.opening
    assert(o.wakeDay>=T.parcelDay and o.gift and o.window.open and not o.alarm and not o.outside,"遗物尚未送到")
    if o.parcel then return end
    if o.rules==4 then
        assert(A.freeHands(s)>0,"双手已满，包裹留在窗口")
        o.key={id=A.id(s,"钥匙"),location="hand"}
        o.book={id=A.id(s,"书"),location="shelf"}
    end
    o.parcel=true
    record(s,"parcel",o.key and o.key.id or A.id(s,"钥匙"))
    A.note(s,"工具柜钥匙和《水泵检修》已收到")
end
function O.unlock(s)
    local o=s.opening
    assert(o.parcel and not o.outside,"柜门上锁 · 需要维修台钥匙")
    if not o.cabinet then
        if o.rules==4 then
            if o.unlocked then return end
            assert(o.key and o.key.location=="hand","需要对应钥匙")
            o.key.location="lock"
            o.unlocked=true
            return
        end
        o.cabinet=true
        record(s,"tools",A.id(s,"扳手"))
    end
end
function O.tool(s)
    local o=s.opening
    assert(o.unlocked and not o.outside,"先打开下柜")
    if o.cabinet then return end
    assert(A.freeHands(s)>0,"双手占用 · 暂时留在下柜")
    o.tool={id=A.id(s,"工具"),location="repair"}
    o.cabinet=true
    record(s,"tools",o.tool.id)
end
function O.meal(s)
    local o,d=s.opening,A.day(s)
    o.meals[d]=o.meals[d] or {}
    return o.meals[d]
end
function O.portion(s,k,bin)
    for _,b in ipairs(s.batches) do
        if b.item==k and b.bin==(bin or "room") and b.owner=="self" and b.n>0 and b.quality>0
            and (not b.expires or b.expires>s.now) then return b end
    end
end
local Meal=require("Harbor.Meal")
function O.eat(s,k,id,bag,allowRoom)
    local slot=Meal.enabled(s) and A.goods[k] and A.goods[k].meal or k
    assert(slot=="Food" or slot=="CleanWater")
    local m=O.meal(s)
    if m[slot] then return end
    local b
    if Meal.enabled(s) then
        if allowRoom then b=Meal.first(s,k,"room",id) end
        b=b or Meal.first(s,k,nil,id)
        assert(b,"随身没有可用的"..Meal.name(s,k).."，请先取出")
        if b.bin=="room" then A.move(s,k,1,b.bin,nil,b.id)
        else Meal.transfer(s,k,1,nil,bag,b.id) end
    else
        b=assert(O.portion(s,k),"没有可用的"..A.goods[k].name.." · 请检查库存、锁定和陈列")
        A.move(s,k,1,"room",nil,b.id)
    end
    m[slot]=b.id
    record(s,"meal/"..A.day(s).."/"..slot,b.id)
    if Meal.enabled(s) then
        A.note(s,slot=="Food" and "吃完一份"..Meal.name(s,k) or "喝了一份饮用水")
        if m.Food and m.CleanWater then record(s,"breakfast") end
    end
end
function O.settle(s)
    local o,m=s.opening,O.meal(s)
    if m.checked then return end
    m.checked=true
    if o.autoMeal then
        for _,k in ipairs({"Food","CleanWater"}) do
            if not m[k] and O.portion(s,k) then O.eat(s,k,nil,nil,true) end
        end
    end
    if not m.Food or not m.CleanWater then
        local missing=(m.Food and "" or "食物 ")..(m.CleanWater and "" or "净水")
        if o.autoMeal then A.note(s,"今日缺 "..missing.." · 本人做工变慢")
        else table.insert(s.queue,{kind="meal",id=A.id(s,"吃喝"),text="今日还缺 "..missing.." · 仅取用仓库可用份数"}) end
    end
end
function O.hint(s,source)
    assert(s.opening.outside and A.day(s)==3,"消息已过期")
    record(s,"shift",source)
end
function O.neighborHome(s)
    return s.opening.outside and A.between(s.now,T.neighborFrom,T.neighborTo)
end
function O.box(s,act,id,bag)
    local o=s.opening
    local box=o.box
    if box.returned then return end
    assert(not s.queue[1],"请先处理紧急事项")
    if o.rules==4 then
        if act=="carry" then
            assert(not o.outside and not box.carried,"需到桌边拿取")
            if A.freeHands(s)==0 then
                -- The box occupies a hand. Only an entire personal lot can free
                -- one; never stow a contract, the pump, or the cabinet key.
                local hands,stow=A.hands(s)
                if bag and not s.packOff then
                    for slot=2,1,-1 do
                        local b=hands[slot]
                        if b and b.owner=="self" and (not stow or b.n<stow.n)
                            and bag:GetSpaceFor(b.item)>=b.n then stow=b end
                    end
                end
                assert(stow,"空盒还在桌上 · 请先腾一只手或整理背包")
                local hand=stow.hand
                A.move(s,stow.item,stow.n,"hand","bag",stow.id)
                local left=A.freeHands(s)>0 and bag:AddItem(stow.item,stow.n) or stow.n
                if left>0 then
                    stow.bin,stow.hand="hand",hand
                    if left<stow.n then bag:RemoveItem(stow.item,stow.n-left) end
                    error("背包空间已变化 · 空盒还在桌上")
                end
                A.note(s,Meal.name(s,stow.item,stow).." ×"..stow.n.." 已放入背包 · 拿起空饭盒")
            end
            box.carried=true
            record(s,"tookBox",box.id)
        elseif act=="empty" or act=="give" then
            assert(o.released and box.carried and O.neighborHome(s),"请带饭盒来隔壁，白天再敲窗")
            if act=="give" then
                local b=A.findBatch(s,id)
                assert(b and (b.bin=="bag" or b.bin=="hand") and b.item=="Food" and b.owner=="self" and b.n>0
                    and b.quality>0 and (not b.expires or b.expires>s.now),"选中的饭已变质或不在身上，可只还盒")
                require("Harbor.Meal").transfer(s,"Food",1,nil,bag,id)
                box.sent=id
            end
            box.returned,box.carried,o.pinBox=s.now,false,nil
            record(s,"neighbor",box.sent or "空盒")
            A.note(s,box.sent and Cast.neighbor.."接过了饭，留给夜班的孩子" or "已归还空饭盒")
        else error("饭和盒子分开携带，见到"..Cast.neighbor.."再交") end
        return
    end
    local bin=box.id
    if act=="empty" or act=="give" then
        assert(o.outside and box.carried and o.released,"先从餐桌带上饭盒")
        if act=="give" then
            local food=assert(O.portion(s,"Food",bin),"饭盒里没有新鲜食物")
            box.sent=food.id
            A.move(s,"Food",1,bin,nil,food.id)
        else
            for _,k in ipairs({"Food","Waste"}) do
                if A.count(s,k,bin)>0 then A.move(s,k,1,bin,"room") end
            end
        end
        box.returned,box.carried,o.pinBox=s.now,false,nil
        record(s,"neighbor",box.sent or "空盒")
        A.note(s,box.sent and Cast.neighbor.."收下了回礼" or "已归还空饭盒")
        return
    end
    assert(not o.outside,"回餐桌处理饭盒")
    if act=="carry" then
        assert(o.released,"门禁解除后再带出门")
        box.carried=true
    elseif act=="pack" then
        assert(A.count(s,nil,bin)==0,"饭盒已满")
        local b=assert(O.portion(s,"Food"),"需要一份新鲜成品")
        A.move(s,"Food",1,"room",bin,b.id)
    elseif act=="unpack" then
        local k=A.count(s,"Waste",bin)>0 and "Waste" or "Food"
        A.move(s,k,1,bin,"room")
    end
end
function O.alarmMinute(s)
    local o=s.opening
    if o.free then return end
    if s.now==T.alarmAt and not o.log.alarm then
        record(s,"alarm")
        o.alarm=true
        Sh.alarm(s)
        s.skipTo=nil
        return "alarm"
    end
    if o.alarm and not o.window.open and s.now>=T.allClear then
        o.alarm=false
        record(s,"clear")
        s.skipTo=nil
        A.note(s,"警报解除 · 可以重新支窗")
    end
end
function O.wake(s,notSleeping)
    local o=s.opening
    local changed=o.wakeDay~=A.day(s)
    o.wakeDay=A.day(s)
    if changed and o.rules==4 then
        o.arrival=s.now
        o.pendingKnock=o.wakeDay==T.parcelDay and not o.parcel
        if not notSleeping then o.seated=true end
        if o.wakeDay==T.streetDay then A.note(s,"理事会通告 · 内街已恢复通行") end
    end
    if o.wakeDay>=T.streetDay then o.released=true end
    if not notSleeping then record(s,"wake/"..o.wakeDay) end
end
function O.travel(s,street,choice)
    local o=s.opening
    assert(not s.playerTask and not s.game and not s.carry and not s.sleepUntil,"先结束手头的事")
    assert(o.released,"街区管制中 · 第"..T.streetDay.."天睡醒后解封")
    if street and o.window.open and not Sh.guarded(s,false) and not o.noReminder then
        if not choice then return "risk" end
        if choice=="disable" then o.noReminder=true end
    end
    s.skipTo=nil
    o.outside=street
    record(s,street and "street" or "returned")
    if not street and o.log.shopping and not o.log.stocked and not o.free then
        if o.rules==4 then
            local brought
            for _,b in ipairs(s.batches) do
                if b.purchase and (b.bin=="hand" or b.bin=="bag") and b.owner=="self" and b.item~="Waste" then brought=b.purchase break end
            end
            if not brought then A.note(s,"没有带回货物 · 查看商行地面") return "ok" end
            record(s,"cargo",brought)
        end
        record(s,"stocked")
        A.note(s,"补货完成，接下来自己经营   ·   T 查看安排")
    end
    return "ok"
end
function O.buy(s,k,quote)
    local o=s.opening
    assert(o.outside or o.window.open and not o.alarm,"请先开窗")
    assert(quote.buy[k]==1 and quote.channel=="official")
    M.confirm(s,quote)
    if o.outside then record(s,"shopping",k) end
    A.note(s,A.goods[k].name.." ×1 已入库")
end
function O.reply(s,id,yes,near)
    local o=s.opening
    local result=Sh.answer(s,id,yes,near)
    if result=="repair" then
        assert(o.cabinet and not o.pump and not o.outside and near,"回窗边检查原件")
        o.pump={visit=id}
        if o.rules==4 then
            o.pump.object=A.id(s,"原件")
            o.pump.location="stall"
            o.pump.held=true
        end
        return result
    end
    return result
end
function O.inspect(s)
    local pump=s.opening.pump
    assert(pump and not pump.id and s.opening.window.open,"请先在窗口响应维修需求")
    if s.opening.rules==4 then
        assert(pump.location=="hand" and not s.opening.outside,"请先将原件带到维修台")
        pump.location="bench"
    end
    pump.id=P.commission(s,"room",1)
    if s.opening.rules==4 then
        local c=s.commission
        c.object,c.held,c.diagnosis=pump.object,true,"壳体完整 · 出水口渗漏 · 密封圈磨损"
        P.terms(s,"customer",T.fee,T.pumpDue)
        return
    end
    pump.object=s.commission.object
    P.terms(s,"room",T.pumpFee,T.pumpDue)
end
function O.lift(s)
    local o=s.opening
    assert(not o.outside and o.pump and (o.pump.location=="stall" or (o.pump.location=="bench" and s.commission and s.commission.done)),"原件位置已改变")
    assert(A.freeHands(s)>0,"双手占用，先存放物品")
    o.pump.location="hand"
end
function O.reject(s)
    local o=s.opening
    assert(o.window.open and not o.outside and o.pump and (not s.commission or not s.commission.accepted),"无法退件")
    if s.commission then P.answer(s,"reject") end
    record(s,"return/"..o.pump.visit,o.pump.object)
    o.pump=nil
    A.note(s,"原件已退回，未收维修费")
end
function O.sign(s,supply,fee)
    local o=s.opening
    assert(s.commission and s.commission.id==o.pump.id and o.window.open,"原件已变更")
    if o.rules==4 then
        assert(o.pump.location=="bench" and not o.outside,"原件已离开维修台")
        fee=A.int(fee or T.fee,10000)
        assert(fee<=T.maxFee,"客户摇头 · 预算不足，请改价或回窗口退件")
    end
    P.terms(s,supply,fee or T.pumpFee,T.pumpDue)
    P.answer(s,"accept")
    record(s,"contract",o.pump.id)
end
function O.deliver(s,id)
    local o=s.opening
    if s.serviceReceipts and s.serviceReceipts[id] then return end
    assert(not o.outside and o.window.open and not o.alarm and o.pump and o.pump.id==id,"请在窗口交还原件")
    assert(s.commission and s.commission.object==o.pump.object,"原件不符")
    assert(o.rules~=4 or o.pump.location=="hand","请先取回修好的原件")
    P.deliver(s,id)
    record(s,"service",id)
    o.pump=nil
end
function O.missing(s)
    if not s.commission then return end
    local c=s.commission
    if c.task or c.done then return end
    for _,k in ipairs(A.keys(c.input)) do
        if A.count(s,k,"room")+A.count(s,k,"feedrepair")<c.input[k] then return k end
    end
end
function O.job(s,id)
    for _,t in ipairs(s.work) do if not t.closed and t.station==id then return t end end
end
-- This is an ambient cue. It never takes control, pauses an ordinary repair
-- or creates a second order. Save it on the commission, not the current task,
-- so walking away, reloading or reassigning cannot repeat it.
function O.repairMinute(s)
    local o,c=s.opening,s.commission
    if o.rules~=4 or not o.pump or not c or c.id~=o.pump.id or c.knockAt or c.done
        or not s.playerTask or c.task~=s.playerTask then return end
    local t=O.job(s,"repair")
    if t and t.id==c.task and not t.blocked and t.loaded and t.progress*2>=t.minutes then
        c.knockAt,o.pendingKnock,o.window.tapUntil=s.now,true,s.now+5
    end
end
function O.work(s,id,n,game)
    local t=O.job(s,id)
    if not t then t=W.queue(s,id,n,"player",game or false) end
    assert(t.worker=="player" and not s.playerTask,"当前工序已有人负责")
    local why=W.ready(s,t)
    assert(not why,why)
    return t.id
end
return O
