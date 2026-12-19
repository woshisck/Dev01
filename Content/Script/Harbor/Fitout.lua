-- Optional table construction and unattended smoking in the new opening.
-- Jobs and energy live in the wake snapshot. Power loss does not stop a fuel rack.
local A=require("Harbor.Accounts")
local Meal=require("Harbor.Meal")
local T=require("Harbor.OpeningPlan")
local F={}
local C={
    max=100,hunger=18,thirst=12,low=25,fatiguePercent=25,
    nap=30,napRecovery=35,minutesPerPoint=40,
    build={minutes=40,scrap=2,parts=1,energy=20},
    vent={minutes=25,scrap=0,parts=1,energy=15},
    knife={minutes=25,scrap=0,parts=1,energy=18,saved=2},
    filter={minutes=15,scrap=1,parts=0,energy=10,gain=60},
    normal=60,vented=40,damp=30,wind=20,fuel=1,loading=5,
    help={day=1,start=10*60,stop=13*60},
    tide={day=2,start=10*60,stop=14*60},
    breeze={day=3,start=14*60,stop=17*60}
}
F.config=C
local function active(s)
    return s.opening and s.opening.rules==4 and not s.opening.free
end
local function data(s)
    local o=s.opening
    o.fitout=o.fitout or {spent=0}
    return o.fitout
end
local function clock(m) return ("%02d:%02d"):format(m%1440//60,m%60) end
local function inSlot(s,slot)
    return A.day(s)==slot.day and s.now%1440>=slot.start and s.now%1440<slot.stop
end
local function unlocked(s)
    return active(s) and s.opening.gift and (s.opening.log.breakfast or A.day(s)>1)
end
local function idle(s)
    assert(unlocked(s) and not s.opening.outside,"回店后再操作")
    assert(not (s.opening.alarm and s.opening.window.open),"请先去营业窗关窗避险")
    assert(not s.playerTask and not s.carry and not s.game and not s.queue[1] and not s.sleepUntil and not s.skipTo,"请先结束手头的事")
end
function F.energy(s)
    local f=s.opening.fitout
    local meal=s.opening.meals[A.day(s)] or {}
    local elapsed=(s.now-360)%1440
    local penalty=(meal.Food and 0 or C.hunger)+(meal.CleanWater and 0 or C.thirst)
    return math.max(0,C.max-penalty-elapsed//C.minutesPerPoint-(f and f.spent or 0))
end
function F.minutes(s,m,station)
    if not active(s) then return m end
    local f=s.opening.fitout
    if station=="kitchen" and f and f.knife then m=math.max(1,m-C.knife.saved) end
    if F.energy(s)<C.low then return math.ceil(m*(100+C.fatiguePercent)/100) end
    return m
end
function F.labor(s)
    if active(s) then
        local f=data(s)
        f.spent=math.min(C.max,f.spent+1)
    end
end

-- A timed action advances the same world clock as walking. If an alarm,
-- ticket or customer interrupts the wait, only elapsed minutes are credited.
local function duration(s,kind)
    local minutes=C[kind].minutes
    if kind=="build" and inSlot(s,C.help) then minutes=minutes//2 end
    return F.minutes(s,minutes)
end
-- Save a partially finished job on the correct bench. Only warehouse
-- materials are available for these jobs. Customer and feed bins are private.
local function begin(s,f,slot,kind)
    local cost=C[kind]
    if not f[slot] then
        assert(F.energy(s)>=cost.energy,"精力不足，先到床边小憩")
        assert(Meal.stock(s,"Scrap","room")>=cost.scrap and Meal.stock(s,"SpareParts","room")>=cost.parts,
            "请补齐储物箱里的废料或零件")
        if cost.scrap>0 then A.move(s,"Scrap",cost.scrap,"room",nil) end
        if cost.parts>0 then A.move(s,"SpareParts",cost.parts,"room",nil) end
        f[slot]={kind=kind,left=duration(s,kind)}
        f.spent=f.spent+cost.energy
    end
    assert(kind==f[slot].kind,"请先做完上次的活")
    s.skipTo=s.now+f[slot].left
    f.working,f.slot=s.skipTo,slot
end
function F.construct(s)
    idle(s)
    local f=data(s)
    assert(not f.vent and not f.finish and not f.tray,"清空架子再改装")
    local kind=f.built and "vent" or "build"
    assert(kind=="build" or A.day(s)>=2,"第二天可装风管")
    begin(s,f,"pending",kind)
end
local function toolsReady(s)
    if not unlocked(s) or not s.opening.cabinet or s.commission or s.opening.pump then return false end
    for _,t in ipairs(s.work) do
        if t.station=="repair" and not t.closed then return false end
    end
    return true
end
function F.craft(s,kind)
    idle(s)
    assert(toolsReady(s),"先取出工具并交还客户的原件")
    local f=data(s)
    if kind=="knife" then
        assert(not f.knife,"分鱼刀已装好")
    else
        assert(kind=="filter" and s.stations.filter,"需要净水机")
        assert((s.stations.filter.life or 0)<=A.recipes.filter.life,"已有备用滤芯，先用掉一些")
    end
    begin(s,f,"crafting",kind)
end
local function finish(s,f,kind)
    if kind=="build" then
        f.built=true
        A.note(s,"熏鱼架搭好了 · 到餐桌放入生鱼")
    elseif kind=="vent" then
        f.vent=true
        A.note(s,"风管装好 · 熏制不再怕返潮")
    elseif kind=="knife" then
        f.knife=true
        A.note(s,"分鱼刀装好了 · 亲自做鱼每份省 "..C.knife.saved.." 分")
    elseif kind=="filter" then
        local m=s.stations.filter
        m.life=(m.life or 0)+C.filter.gain
        A.note(s,"装好备用滤芯 · 净水机还可用 "..m.life.." 分")
    end
end
function F.rest(s)
    idle(s)
    local f=data(s)
    assert(f.spent>0,"还有力气，饥渴需要吃饭和喝水")
    local t=s.now%1440
    assert(t>=360 and t+C.nap<=1320,"请直接就寝")
    f.restStart=s.now
    s.skipTo=s.now+C.nap
    f.napping=s.skipTo
end

local function timeNeeded(s,f)
    if f.vent then return C.vented end
    return C.normal+(inSlot(s,C.tide) and C.damp or 0)-(inSlot(s,C.breeze) and C.wind or 0)
end
function F.start(s,n,bag)
    idle(s)
    local f=data(s)
    assert(f.built and not f.pending and not f.finish and not f.tray,"架上还有活")
    assert(n==1 or n==2,"一炉最多两条")
    local room=math.min(n,Meal.stock(s,"Minnow","room"))
    assert(room+Meal.stock(s,"Minnow")>=n,"生鱼不足，先查储物箱和随身物品")
    assert(F.energy(s)>=C.loading,"先到床边歇一会儿")
    assert(Meal.stock(s,"Gas","room")>=C.fuel,"请往储物箱补燃料")
    A.move(s,"Gas",C.fuel,"room",nil)
    if room>0 then A.move(s,"Minnow",room,"room",nil) end
    f.finish,f.count=s.now+timeNeeded(s,f),n
    f.spent=f.spent+C.loading
    -- Last step, so no later validation can strand a removed native item.
    if room<n then Meal.transfer(s,"Minnow",n-room,nil,bag) end
    A.note(s,clock(f.finish).." 熏好 · 现在可以离开餐桌")
end
function F.collect(s)
    idle(s)
    local f=data(s)
    local b=assert(A.findBatch(s,f.tray),"架子已空")
    assert(b.bin=="buffer熏鱼架" and b.owner=="self","架上物品已动过")
    local spoiled=b.item=="Waste" or b.expires and b.expires<=s.now
    A.move(s,b.item,b.n,b.bin,not spoiled and "room" or nil,b.id)
    f.tray=nil
    A.note(s,spoiled and "清理了变质的鱼干" or "鱼干已入箱 ×"..b.n.." · 可自用或陈列")
end
function F.minute(s)
    if not active(s) then return end
    local f=s.opening.fitout
    if not f then return end
    if f.finish and s.now>=f.finish then
        local batch=A.add(s,"Food",f.count,"buffer熏鱼架")
        batch.dryFish=true
        f.tray,f.finish,f.count=batch.id,nil,nil
        A.note(s,"鱼干熏好了 · 回餐桌领取")
    end
    if f.working then
        if s.skipTo~=f.working then f.working,f.slot=nil,nil
        else
            local job=f[f.slot]
            job.left=job.left-1
            if job.left<=0 then
                finish(s,f,job.kind)
                f[f.slot]=nil
                f.working,f.slot=nil,nil
            end
        end
    end
    if f.napping then
        if s.skipTo==f.napping then
            local elapsed=s.now-f.restStart
            local gain=elapsed*C.napRecovery//C.nap-(elapsed-1)*C.napRecovery//C.nap
            f.spent=math.max(0,f.spent-gain)
            if s.now==f.napping then A.note(s,"小憩后精力 "..F.energy(s)) end
        end
        if s.skipTo~=f.napping or s.now>=f.napping then f.napping,f.restStart=nil,nil end
    end
end

-- Release the association with the cancelled wait immediately. Another
-- action can legitimately choose the same ending minute before the next tick.
function F.interrupt(s)
    local f=s.opening and s.opening.fitout
    if f then f.working,f.slot,f.napping,f.restStart=nil,nil,nil,nil end
end
local function news(s,f)
    if inSlot(s,C.help) and not f.built then return clock(C.help.stop).." 前有帮工 · 搭架工时减半" end
    if inSlot(s,C.tide) and not f.vent then return "海潮返湿 · 普通架加时 "..C.damp.." 分" end
    if inSlot(s,C.breeze) and not f.vent then return "海风正好 · 普通架省 "..C.wind.." 分" end
    if A.day(s)==4 and s.now%1440<T.shiftFrom then return "赶班客 "..clock(T.shiftFrom).." 到 · 可先熏鱼" end
end
function F.hud(u,s,out)
    local f=s.opening.fitout or {}
    out.rackBuilt,out.rackLoaded,out.rackDone,out.rackUpgraded=f.built,f.finish~=nil,f.tray~=nil,f.vent
    local energy=F.energy(s)
    out.hud=out.hud.."    精力 "..energy
    if u.page or s.skipTo or s.sleepUntil or s.opening.seated or s.opening.alarm or out.bubble or out.pinnedTask or not unlocked(s) then return end
    if f.tray then out.pinnedTask="熏鱼架 · 回餐桌收取"
    elseif energy<C.low then out.pinnedTask="精力低 · 床边可小憩"
    elseif f.crafting and toolsReady(s) then out.pinnedTask="工装余 "..f.crafting.left.." 分 · 回维修台继续"
    elseif f.pending then out.pinnedTask="搭架余 "..f.pending.left.." 分 · 回餐桌继续"
    elseif f.finish then out.pinnedTask=clock(f.finish).." 取鱼干 · 餐桌"
    elseif u.profile and u.profile.hints then
        local event=news(s,f)
        if event then out.pinnedTask=event.."  T"
        elseif not f.built and A.day(s)==1 and s.opening.window.sold>0 then out.pinnedTask="餐桌可搭熏鱼架 · T" end
    end
end
function F.guide(u,s,walk,repairListed)
    if not unlocked(s) then return end
    local f=s.opening.fitout or {}
    local state=f.tray and "待收取" or f.finish and clock(f.finish).." 熏好" or f.pending and "继续搭建"
        or not f.built and "可搭建" or not f.vent and A.day(s)>1 and "可改装" or "放入生鱼"
    u:button("餐桌旁的熏鱼架 · "..state,function() walk(u,s,"table") end,"choice")
    if not repairListed and toolsReady(s) then
        u:button(f.crafting and "维修台 · 继续做工装" or "维修台 · 分鱼刀与备用滤芯",function() walk(u,s,"repair") end,"choice")
    end
    if u.profile and u.profile.hints then
        if A.day(s)==1 then u:text("按 B 摆出净水机、拆解台，就能手压慢滤、挑拆零件。")
        elseif A.day(s)==2 and not f.vent then u:text("海潮返湿前，给熏鱼架加装风管可缩短工时。") end
    end
    if F.energy(s)<C.low then
        u:button("精力低 · 去床边小憩",function() walk(u,s,"bed") end)
    end
end
function F.table(u,s,go)
    if unlocked(s) then go(u,"熏鱼架 · 建设与生产","openRack") end
end
function F.panel(u,s,primary,action)
    if not unlocked(s) then return end
    local f=s.opening.fitout or {}
    local message=news(s,f)
    if message then u:text(message) end
    if f.tray then
        local b=A.findBatch(s,f.tray)
        if b then
            if b.item=="Waste" then primary(u,"清理变质鱼干",F.collect)
            else primary(u,"取下鱼干 ×"..b.n.." · 放进储物箱",F.collect,"Food") end
        end
        return
    end
    if f.finish then
        u:head("架上 ×"..f.count.."    "..clock(f.finish).." 可取")
        u:text("离开也能熏制。架上鱼干会随时间变质。")
        return primary(u,"守到熏好",function(x) idle(x) x.skipTo=x.opening.fitout.finish end)
    end
    if f.pending then return primary(u,"继续搭建 · 余 "..f.pending.left.." 分",F.construct) end
    local function construct(kind,name,button)
        local c=C[kind]
        u:head(name.." · "..duration(s,kind).." 分    精力 −"..c.energy)
        u:text(("储物箱    废料 %d/%d    零件 %d/%d"):format(Meal.stock(s,"Scrap","room"),c.scrap,Meal.stock(s,"SpareParts","room"),c.parts))
        button(u,"开始"..name,F.construct,"SpareParts")
    end
    if not f.built then
        u:text("一炉燃料换一轮慢火。挂一两条鱼，腾出手去守窗。","speech")
        return construct("build","搭建熏鱼架",primary)
    end
    u:head((f.vent and "通风架" or "普通架").." · 每炉 "..timeNeeded(s,f).." 分    精力 −"..C.loading)
    u:text("生鱼 ×"..(Meal.stock(s,"Minnow","room")+Meal.stock(s,"Minnow")).."    箱内燃料 ×"..Meal.stock(s,"Gas","room").."    每炉用 "..C.fuel)
    primary(u,"熏制一条",function(x) F.start(x,1,u.bag) end,"Minnow")
    action(u,"熏制两条",function(x) F.start(x,2,u.bag) end,"Minnow")
    if not f.vent and A.day(s)>=2 then
        u:text("加装后不受潮气影响，每炉只要 "..C.vented.." 分。")
        construct("vent","加装风管",action)
    end
end
function F.gear(u,s,primary,action)
    if not toolsReady(s) then return u:text("先取出工具并交还客户的原件。") end
    local f=s.opening.fitout or {}
    local remaining=s.stations.filter.life or 0
    u:text("储物箱    零件 ×"..Meal.stock(s,"SpareParts","room").."    废料 ×"..Meal.stock(s,"Scrap","room"))
    if f.crafting then
        local job=f.crafting
        local title=job.kind=="knife" and "分鱼刀" or "备用滤芯"
        return primary(u,"继续做"..title.." · 余 "..job.left.." 分",function(x) F.craft(x,job.kind) end)
    end
    u:head("分鱼刀 · 亲自做鱼每份省 "..C.knife.saved.." 分")
    if f.knife then u:text("已装在食品台")
    else
        action(u,("打造分鱼刀 · 零件 ×%d   %d 分   精力 −%d"):format(C.knife.parts,duration(s,"knife"),C.knife.energy),
            function(x) F.craft(x,"knife") end,"SpareParts")
    end
    u:head("净水机 · 滤芯余 "..remaining.." 分")
    if remaining>A.recipes.filter.life then
        u:text("已装备用滤芯")
    else
        u:text("装入备用滤芯可多净化 "..C.filter.gain.." 分钟。")
        action(u,("制作备用滤芯 · 废料 ×%d   %d 分   精力 −%d"):format(C.filter.scrap,duration(s,"filter"),C.filter.energy),
            function(x) F.craft(x,"filter") end,"Scrap")
    end
end
function F.tools(u,s,go)
    if toolsReady(s) then go(u,"自用工装 · 分鱼刀与备用滤芯","openGear") end
end
function F.bed(u,s,action)
    local f=s.opening.fitout
    if not f or f.spent==0 or not unlocked(s) or s.now%1440<360 or s.now%1440+C.nap>1320 then return end
    action(u,"小憩 "..C.nap.." 分 · 最多恢复 "..math.min(f.spent,C.napRecovery).." 精力",F.rest)
    u:text("精力低于 "..C.low.." 时，新工序多用 "..C.fatiguePercent.."% 时间。吃饭和饮水另计。")
end
return F
