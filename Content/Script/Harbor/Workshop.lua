local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local People=require("Harbor.People")
local Production=require("Harbor.Production")
local Storage=require("Harbor.Storage")
local Meal=require("Harbor.Meal")
local Fitout=require("Harbor.Fitout")
local W={}
local dirs={{0,1},{1,0},{0,-1},{-1,0}}
function W.place(s,id)
    for _,p in ipairs(s.places) do if p.id==id then return p end end
end
function W.spot(p)
    local v=dirs[p.face or 1]
    return p.x+v[1],p.y+v[2]
end
local function inside(x,y)
    return x>=-C.room.width//2 and x<C.room.width//2 and y>=-C.room.depth//2 and y<C.room.depth//2
end
-- Find a complete route before taking a step. A newly blocked segment leaves the
-- worker and the carried batch in place for the next attempt.
local function approach(s,w,x,y,world)
    local lane=C.lane
    w.x,w.y=w.x or lane.doorX,w.y or lane.doorY
    local failed=w.noPath
    if world and failed and failed.x==x and failed.y==y and failed.retry>s.now
        and failed.fromX==w.x and failed.fromY==w.y then return "路径受阻" end
    w.noPath=nil
    if w.x==x and w.y==y then
        if world and not world:CanWalkHarborCell(x,y,x,y) then return "操作位被占用" end
        return
    end
    local function key(a,b) return a.."/"..b end
    local blocked={[key(w.x,w.y)]=true}
    for _,p in ipairs(s.places) do
        if not p.stowed then blocked[key(p.x,p.y)]=true end
    end
    local q={{w.x,w.y}}
    local i=1
    while q[i] do
        local cell=q[i]
        for _,d in ipairs(dirs) do
            local a,b=cell[1]+d[1],cell[2]+d[2]
            if inside(a,b) and not blocked[key(a,b)] and (not world or world:CanWalkHarborCell(cell[1],cell[2],a,b)) then
                blocked[key(a,b)]=true
                local nextCell={a,b,cell[3] or {a,b}}
                if a==x and b==y then
                    w.x,w.y=nextCell[3][1],nextCell[3][2]
                    return "前往操作位"
                end
                q[#q+1]=nextCell
            end
        end
        i=i+1
    end
    -- Only one bounded traversal per attempt. Back off on a persistently
    -- closed passage. The employee page can request an immediate retry.
    local tries=failed and failed.x==x and failed.y==y and failed.tries+1 or 1
    w.noPath={fromX=w.x,fromY=w.y,x=x,y=y,tries=tries,retry=s.now+math.min(15,3*tries)}
    return "路径受阻"
end
W.approach=approach
local function layoutKey(x,y) return x..","..y end
function W.validate(places,checkBed)
    local used,spots={},{}
    local key=layoutKey
    local bed
    for _,p in ipairs(places) do
        if not p.stowed then
            local cell=key(p.x,p.y)
            assert(not used[cell],"格位被占用")
            used[cell]=true
            if checkBed and p.id=="bed" then bed=key(W.spot(p)) end
            if p.face then
                local x,y=W.spot(p)
                assert(inside(p.x,p.y) and inside(x,y),"工位或操作点越界")
                assert(not spots[key(x,y)],"操作点冲突")
                spots[key(x,y)]=true
            end
        end
    end
    -- Flood from the doorway to every operator cell before applying a layout.
    local open,seen={{C.lane.doorX,C.lane.doorY}},{}
    while #open>0 do
        local cell=table.remove(open)
        local x,y=cell[1],cell[2]
        local k=key(x,y)
        if inside(x,y) and not used[k] and not seen[k] then
            seen[k]=true
            for _,d in ipairs(dirs) do table.insert(open,{x+d[1],y+d[2]}) end
        end
    end
    for k in pairs(spots) do assert(seen[k],"操作点不可达") end
    if checkBed then assert(seen[bed],"住处操作位不可达") end
    assert(seen[key(C.lane.storeX,C.lane.storeY)] and seen[key(C.lane.stallX,C.lane.stallY)],"货运通道不可达")
    assert(seen[key(-3,1)],"码头通道不可达")
    return seen
end
local function checkExits(s,seen,x,y,world)
    -- Compare against the old path set. A worker outside, or already cut
    -- off in a legacy layout, must not prevent repairs elsewhere in the room.
    local before=W.validate(s.places)
    for _,w in pairs(s.staff) do
        if w.x and w.y and inside(w.x,w.y) then
            local k=layoutKey(w.x,w.y)
            assert(not before[k] or seen[k],"会堵住"..(w.name or "员工").."的通路")
        end
    end
    if not world then return end
    for row=-C.room.depth//2,C.room.depth//2-1 do
        for col=-C.room.width//2,C.room.width//2-1 do
            local k=layoutKey(col,row)
            if before[k] and not seen[k] and (col~=x or row~=y) then
                -- Only newly isolated empty cells need a probe. The operator
                -- test ignores the player capsule, the prop test includes it.
                assert(world:CanPlaceHarborCell(col,row,false) or not world:CanPlaceHarborCell(col,row,true),
                    "会堵住主角的通路")
            end
        end
    end
end
function W.layout(s,id,x,y,face,stowed,world)
    local p=assert(W.place(s,id))
    if s.opening then
        assert(id~="repair","维修台与工具柜固定相连")
        -- Older saves allowed prep on a separate board with the stove packed.
        -- Let the player put it back once, then lock it until prep finishes.
        if id=="kitchen" and (stowed or not p.stowed) then
            local job=s.opening.fishing or s.game
            assert(not job or job.field~="prep","请先完成备菜台上的分切")
        end
        if not stowed then
            local function reserved(a,b)
                return a==-3 and b==0 or a==-1 and b==1 or a==2 and (b==0 or b==1)
            end
            assert(not reserved(x,y) and not reserved(W.spot({x=x,y=y,face=face})), "留出餐桌、书架、屋门和营业窗")
            assert(not (x==-1 and y==0),"请留出屋门通道")
        end
    end
    assert(p.face and dirs[face] and (id=="crate" or s.stations[id] and not s.stations[id].task),"工位使用中")
    for _,t in ipairs(s.work) do assert(t.station~=id or t.closed,"请先处理排队任务") end
    for _,w in pairs(s.staff) do assert(stowed or w.x~=x or w.y~=y,"员工正在此处") end
    local proposal={places=A.copy(s.places)}
    local target=W.place(proposal,id)
    target.x,target.y,target.face,target.stowed=x,y,face,stowed
    -- Older saves can contain an obstructed bed. Loading and removing props
    -- must remain possible so players can restore the path from the doorway.
    local seen=W.validate(proposal.places,not stowed)
    if not stowed then checkExits(s,seen,x,y,world) end
    if id=="crate" and stowed and not p.stowed then Storage.stow(s) end
    p.x,p.y,p.face,p.stowed=x,y,face,stowed
end
function W.init(s)
    W.validate(s.places,true)
    for _,r in ipairs(C.recipes) do
        s.stations[r.id]={on=true,auto=true,refill=true,life=r.life,preferStore=not r.buffer,notify=true}
    end
end
local function entrance(s)
    local occupied={}
    local function key(x,y) return x.."/"..y end
    for _,p in ipairs(s.places) do if not p.stowed then occupied[key(p.x,p.y)]="prop" end end
    for _,w in pairs(s.staff) do occupied[key(w.x,w.y)]=true end
    local q={{C.lane.doorX,C.lane.doorY}}
    for i=1,C.room.width*C.room.depth*4 do
        local cell=q[i]
        if not cell then break end
        local x,y=cell[1],cell[2]
        if inside(x,y) then
            local k=key(x,y)
            if not occupied[k] then return x,y end
            if occupied[k]==true then
                occupied[k]="seen"
                for _,d in ipairs(dirs) do q[#q+1]={x+d[1],y+d[2]} end
            end
        end
    end
    return C.lane.doorX,C.lane.doorY
end
function W.hire(s,i)
    assert(#A.keys(s.staff)<C.staffLimit and not s.staff[i],"名额已满或已签约")
    local c=People.init(s)
    local w=A.copy(assert(C.candidates[i],"候选人已离开"))
    assert(not c.people[i].departed,"候选人已离开")
    local memo=c.memory[i] or {}
    w.joined=s.now
    w.contract=A.id(s,"合同")
    w.trade=w.main=="stall"
    w.carry,w.secondary=true,true
    w.debt=0
    w.baseSkill=memo.baseSkill or w.skill
    w.skills,w.practice,w.departments=A.copy(memo.skills or {}),A.copy(memo.practice or {}),A.copy(memo.departments or {})
    w.skill=memo.skill or w.skill
    w.x,w.y=entrance(s)
    w.authority={trade=w.trade,limit=w.limit,carry=w.carry,floor=0}
    s.staff[i]=w
    People.record(s,i,"签订雇佣合同",0,w.contract)
end
function W.skill(w,step)
    if not w then return 0 end
    return (w.skills and w.skills[step]) or w.baseSkill or w.skill or 0
end
function W.taught(s,i,step)
    local w=s.staff[i]
    return s.taught[step..":"..i] or (w and s.taught[step..":"..w.contract])
end
function W.on(s,w)
    return w and not w.suspended and A.between(s.now,C.shift.from,C.shift.to+
        (w.extra==A.day(s) and (w.overtime or C.shift.extra) or 0))
end
function W.extraPay(s,w)
    if w.extra~=A.day(s) then return 0 end
    local minutes=math.max(0,math.min(s.now%1440-C.shift.to,w.overtime or C.shift.extra))
    return math.ceil(w.wage*minutes/(2*math.max(1,C.shift.extra)))
end
function W.overtime(s,i,minutes)
    local w=assert(s.staff[i],"员工已离职")
    assert(w.extra~=A.day(s),"已同意本班加班，不会重复延长")
    assert(not w.suspended and w.debt==0 and s.now%1440<C.shift.to,"已到下班时间或仍有欠薪")
    local p=People.person(s,i)
    assert((p.strain or 0)<75 and People.trust(s,i)>-3,"员工因疲劳或信任不足拒绝加班")
    w.overtime=A.int(minutes,C.shift.extra)
    w.extra=A.day(s)
    w.reminder=nil
    A.note(s,w.name.." 同意加班 "..minutes.." 分钟")
end
function W.leave(s,i)
    local w=assert(s.staff[i],"该员工已离职")
    assert(not w.busy and not w.haul and w.debt==0,"在途或欠薪，请先完成交接")
    assert(not w.promise or w.promise.kept,"请先履行津贴承诺")
    for _,t in ipairs(s.work) do
        if not t.closed then
            assert(not t.pending or (t.pending.worker~=i and t.pending.pupil~=i),"请先腾出仓位结算已完成的工序")
            if t.worker==i then
                assert((not t.picked or t.staged) and not t.supplying,"请先处理在途原料")
                t.worker="pool"
                t.blocked="等待接班"
                Production.handover(s,t,i,"pool")
            end
            if t.pupil==i then t.pupil,t.waitPupil=nil,nil end
            if t.resume and t.resume.worker==i then t.resume.worker="pool" end
        end
    end
    for _,l in ipairs(s.stalls) do
        if l.keeper==i then l.keeper,l.active,l.request=nil,false,nil end
    end
    local c=People.init(s)
    c.memory[i]=A.copy({baseSkill=w.baseSkill,skill=w.skill,skills=w.skills,practice=w.practice,departments=w.departments})
    c.parties[i],c.documents[i]=nil,nil
    People.record(s,i,"结清合同并交接",0,w.contract.."/离职")
    s.staff[i]=nil
end
function W.commission(s,...)
    return Production.commission(s,...)
end
local function checkPupil(s,pupil,step,worker)
    local w=s.staff[pupil]
    assert(worker=="player" and W.on(s,w) and not w.busy and not w.haul and not w.activeTask,"学员无法参加")
    for _,other in ipairs(s.work) do assert(other.closed or other.pupil~=pupil,"学员已有示范任务") end
    assert(not W.taught(s,pupil,step),"本工序已示范")
end
function W.recipe(t)
    return t.recipe or A.recipes[t.station]
end
local function releaseActor(s,t,i)
    local w=s.staff[i]
    if w and w.activeTask==t.id then w.activeTask=nil end
end
function W.queue(s,id,n,worker,game,pupil,due,option)
    if id=="kitchen" and s.opening and s.opening.rules==4 then
        local job=s.opening.fishing or s.game
        assert(not job or job.field~="prep","请先完成食品台上的分切")
    end
    local tool=require("Harbor.ToolJobs").recipe(s,id,option)
    if id=="repair" and s.opening and not tool then assert(s.opening.cabinet,"维修台工具柜尚未打开") end
    local r=tool or assert(Production.recipe(s,id,option),"未知设备")
    local storyCook=id=="kitchen" and Meal.enabled(s) and option~="smoke"
    if storyCook and A.day(s)==1 and not s.opening.log.breakfast then
        assert(n==1 and worker=="player","先给自己做一份早饭")
    end
    if r.failureQuality then A.int(r.failureQuality,100) end
    assert(worker~="player" or not s.playerTask,"主角正在忙，请先接管移动或完成当前任务")
    assert(not W.place(s,id).stowed,"设备已收起")
    assert(worker=="player" or worker=="pool" or s.staff[worker],"未指定有效执行人")
    assert(not game or (r.game and r.game~="" and worker=="player"),"该工序未配置小游戏")
    local step=r.step or id
    if pupil then
        assert(not r.automatic,"自动工序不需要示范")
        checkPupil(s,pupil,step,worker)
        for _,other in ipairs(s.work) do
            assert(other.closed or other.station~=id,"请先完成队首任务，或对该任务示范")
        end
        n=1
    end
    local t={id=A.id(s,"工"),seq=s.serial,station=id,left=A.int(n,100),worker=worker,portion=1,
        progress=0,due=due,game=game,pupil=pupil,blocked="等待到达",input=A.copy(r.input or {}),
        recipe=A.copy(r),step=step,batches=A.copy(s.source or {}),baseMinutes=r.minutes,follow=true,version=C.version}
    Production.queue(s,t,r,option)
    if storyCook then t.storyCook=true end
    if pupil then s.staff[pupil].activeTask=t.id end
    t.blocked=W.ready(s,t,true) or (worker=="player" and "等待主角到位" or "等候补料或到位")
    s.stations[id].last=worker
    table.insert(s.work,t)
    return t
end
function W.teachTask(s,t,i,play)
    local r=W.recipe(t)
    assert(not t.closed and not t.pupil and not t.loaded and not t.picked and not t.supplying and not r.automatic,
        "仅未开工的人工任务可示范")
    checkPupil(s,i,t.step or t.station,"player")
    assert(not s.playerTask and not s.game,"主角正在忙")
    t.resume={worker=t.worker,game=t.game}
    t.pupil,t.worker,t.game=i,"player",play~=false and r.game~=nil and r.game~=""
    s.staff[i].activeTask=t.id
end
local function first(s,t)
    for _,other in ipairs(s.work) do
        if not other.closed and other.station==t.station then return other==t end
    end
end
function W.skip(s,t)
    assert(first(s,t) and not t.loaded and not t.picked and not t.supplying and not s.stations[t.station].paused,
        "只能跳过队首未开工任务")
    local nextTask=false
    for _,other in ipairs(s.work) do
        if other~=t and not other.closed and other.station==t.station then nextTask=true break end
    end
    assert(nextTask,"队列里没有下一条任务")
    if s.playerTask==t.id then W.takeover(s) end
    if t.pupil then W.stopWalk(s,t.id) end
    for i,other in ipairs(s.work) do if other==t then table.remove(s.work,i) break end end
    t.blocked="已移至队尾"
    table.insert(s.work,t)
end
-- A worker collects only the missing part of a portion; the machine and
-- in-transit goods have separate custody. A queue entry alone takes nothing.
local function stock(s,t,k)
    local bin="feed"..t.station
    local batch=t.batches and t.batches[k]
    if t.storyCook and t.worker=="player" then
        return Meal.stock(s,k,bin),Meal.stock(s,k,"room",batch)+Meal.stock(s,k),
            A.count(s,k,"work"..t.id),batch
    end
    return A.count(s,k,bin),A.count(s,k,"room",batch),A.count(s,k,"work"..t.id),batch
end
function W.contents(s,id,k)
    local fed=A.count(s,k,"feed"..id)
    local held=0
    for _,t in ipairs(s.work) do
        if t.station==id and not t.closed and (t.loaded or t.staged) and not t.pending then
            held=held+A.count(s,k,"work"..t.id)
        end
    end
    return fed,held
end
function W.shortage(s,t,k)
    if t.loaded then return 0,0 end
    local fed,_,carried=stock(s,t,k)
    local delivered=t.staged and carried or 0
    return math.max(0,t.input[k]-fed-delivered),carried-delivered
end
local function ready(s,t,delivery)
    local m,r=s.stations[t.station],W.recipe(t)
    if t.pending then return end
    local target=W.place(s,t.station)
    if not target or target.stowed then return "工位已移除" end
    if not m.on or m.paused then return "已停机" end
    if r.service and s.opening and s.opening.rules==4 then
        local o=s.commission
        if not o or t.order~=o.id then return "维修委托已变更" end
        local issue=Production.supplyIssue(s,o)
        if issue then return issue end
    end
    if not delivery then
        if m.task and m.task~=t.id then return "工位占用" end
        if not first(s,t) then return "等待前序任务" end
        if r.power and not A.power(s) then return "等待供电" end
        if r.power and s.unpaid then return "电费逾期" end
        if not r.power and not Production.lit(s,t.station) then return "需要点灯" end
        if r.cartridge and (m.life or 0)<=0 and (not t.loaded or t.progress<t.minutes)
            and not t.supplying and (not m.refill or A.count(s,r.cartridge,"room")==0) then return "需要更换滤芯" end
        if t.pupil and not W.on(s,s.staff[t.pupil]) then return "学员不在岗" end
    end
    if not t.loaded then
        for _,k in ipairs(A.keys(t.input)) do
            local fed,room,carried,batch=stock(s,t,k)
            if fed+room+carried<t.input[k] then return "缺少"..A.goods[k].name..(batch and " · 检查指定批次" or "") end
            if t.storyCook and s.playerTask==t.id and fed+carried<t.input[k] then
                return "锅中缺料，暂离后继续取鱼"
            end
        end
    end
end
W.ready=ready
function W.status(s,id)
    local m=s.stations[id]
    local p=W.place(s,id)
    if not p or p.stowed then return "已收起" end
    if id=="kitchen" and Meal.enabled(s) and Meal.stock(s,"Food","bufferkitchen")>0 then
        return "熟鱼 ×"..Meal.stock(s,"Food","bufferkitchen").." · 可领取"
    end
    if not m.on then return "已关机" end
    if m.paused then return "已暂停" end
    local r=A.recipes[id]
    for _,t in ipairs(s.work) do
        if not t.closed and t.station==id then
            local reason=ready(s,t)
            if reason then return reason end
            if t.blocked=="等待供电" or t.blocked=="需要点灯" or t.blocked=="电费逾期" or t.blocked=="已停机" then
                return "条件已恢复，等待复工"
            end
            return t.blocked or ("制作中 "..t.progress.."/"..(t.minutes or r.minutes))
        end
    end
    if r.power and not A.power(s) then return "停电" end
    if r.power and s.unpaid then return "电费逾期" end
    return A.count(s,nil,"buffer"..id)>0 and "等待取货" or "空闲"
end
local function fetch(s,t)
    local bin="work"..t.id
    for _,k in ipairs(A.keys(t.input)) do
        local fed,_,carried,batch=stock(s,t,k)
        local n=t.input[k]-fed-carried
        if n>0 then
            assert(not (t.storyCook and t.worker=="player"),"先到储物箱取鱼，再回食品台放入锅里")
            A.move(s,k,n,"room",bin,batch)
        end
    end
    t.picked=true
end
-- A player's delivery is a real two-leg walk. The trip never reserves a
-- duplicate batch in the box. Interruption after pickup leaves it on the actor.
local function stillNeeded(s,t)
    if not t.storyCook or t.worker~="player" or t.loaded or t.pending then return 0 end
    local k=next(t.input)
    local fed,_,carried=stock(s,t,k)
    return math.max(0,t.left*t.input[k]-fed-carried)
end
function W.walkTarget(s,t)
    local k=t.storyCook and next(t.input)
    if t.storyCook and not t.returnToStove and stillNeeded(s,t)>Meal.stock(s,k) then return "store" end
    return t.station
end
function W.walkArrive(s,t,world,bag)
    if not t.storyCook then return W.arrive(s,t,world) end
    assert(not t.closed and t.worker=="player" and not s.game and not s.sleepUntil and not s.carry,"无法操作")
    local why=ready(s,t)
    assert(not why,why)
    local k=next(t.input)
    local need=stillNeeded(s,t)
    if need>0 then
        assert(not s.opening.outside and not s.playerTask,"请先回到店内或结束当前工作")
        local quantity=Meal.stock(s,k)
        if W.walkTarget(s,t)=="store" then
            local chosen=t.batches[k]
            local batch=Meal.first(s,k,"room",chosen)
            if batch and (Meal.handSpace(s)>0 or bag and not s.packOff and bag:GetSpaceFor(k)>0) then
                local room=Meal.handSpace(s)
                local n=math.min(need-quantity,batch.n,room>0 and room or bag:GetSpaceFor(k))
                Meal.take(s,batch.id,n,bag)
                A.note(s,"取出"..Meal.name(s,k).." ×"..n.."　·　送到食品台")
            elseif quantity==0 then
                assert(batch,"原料已移走或变质，请重新选料")
                error("双手和背包已满，腾出一格再继续")
            end
            t.returnToStove=true
            return true
        end
        t.returnToStove=nil
        local n=math.min(need,quantity)
        if n>0 then Meal.transfer(s,k,n,"feedkitchen",bag) end
        if stillNeeded(s,t)>0 then
            assert(Meal.first(s,k,"room",t.batches[k]),"原料不足，已放入的原料留在食品台")
            return true
        end
    end
    W.arrive(s,t,world)
end
-- Preview and actual load must round the same way. Once loaded, keep t.minutes.
function W.duration(s,t)
    local r=W.recipe(t)
    local minutes=t.baseMinutes or r.minutes
    local tired=t.worker=="player" and s.tired or false
    if tired and not r.automatic then
        minutes=math.ceil(minutes*100/(100-C.day.workLoss))
    elseif s.staff[t.worker] and not r.automatic then
        local skill=W.skill(s.staff[t.worker],t.step or t.station)
        minutes=math.max(1,math.ceil(minutes*(100-math.min(35,skill//5))/100))
    end
    if s.opening and t.worker=="player" and not r.automatic then
        local meal=s.opening.meals[A.day(s)] or {}
        local loss=((meal.Food and 0 or 1)+(meal.CleanWater and 0 or 1))*require("Harbor.OpeningPlan").missingLoss
        minutes=math.ceil(minutes*100/(100-loss))
        minutes=Fitout.minutes(s,minutes,t.station)
    end
    return minutes
end
local function load(s,t)
    local m,r=s.stations[t.station],W.recipe(t)
    -- Another portion may have consumed shared feeder stock while this
    -- delivery was staged. Recheck the remaining deficit before committing.
    fetch(s,t)
    for _,k in ipairs(A.keys(t.input)) do
        local need=t.input[k]-A.count(s,k,"work"..t.id)
        if need>0 then A.move(s,k,need,"feed"..t.station,"work"..t.id) end
    end
    Production.prepare(s,t,r)
    t.staged,t.picked=nil,nil
    t.loaded=true
    m.task=t.id
    t.minutes=W.duration(s,t)
    t.tired=t.worker=="player" and s.tired or false
    if t.game then s.game={task=t.id,portion=t.portion,pupil=t.pupil,path=r.game} end
end
function W.arrive(s,t,world)
    assert(not t.closed and t.worker=="player" and not s.game and not s.sleepUntil and not s.carry,"无法操作")
    local why=ready(s,t)
    if not why and world and world.CanWalkHarborCell then
        local x,y=W.spot(W.place(s,t.station))
        if not world:CanWalkHarborCell(x,y,x,y) then why="到达时操作位已被占用" end
    end
    if why and t.pupil then W.stopWalk(s,t.id) end
    assert(not why,why)
    assert(not t.pending,"请移走暂存成品或腾出货架")
    if t.pupil then
        local w=s.staff[t.pupil]
        assert(not w.haul and not w.busy and (not w.activeTask or w.activeTask==t.id),"学员正在工作")
    end
    assert(not s.playerTask or s.playerTask==t.id,"主角正在忙")
    t.waitPupil=t.pupil and world~=nil
    if not t.loaded and not t.waitPupil then load(s,t) end
    if not W.recipe(t).automatic then s.playerTask=t.id end
    t.blocked=t.waitPupil and "等待学员到位" or nil
end
local function release(s,t)
    local bin="work"..t.id
    local space=A.space(s)
    for _,b in ipairs(s.batches) do
        if b.bin==bin then
            if space>=b.n then b.bin="room" space=space-b.n
            else b.bin="feed"..t.station end
        end
    end
    t.picked,t.staged,t.loaded,t.supplying=nil,nil,nil,nil
    if s.stations[t.station].task==t.id then s.stations[t.station].task=nil end
end
function W.stopWalk(s,id)
    if not id then return end
    for _,t in ipairs(s.work) do
        if t.id==id and not t.closed then
            releaseActor(s,t,t.pupil)
            t.pupil,t.waitPupil,t.returnToStove=nil,nil,nil
            t.blocked="已中断，等待重新指派"
            if t.resume then t.worker,t.game,t.resume=t.resume.worker,t.resume.game,nil end
            return
        end
    end
end
function W.takeover(s)
    for _,t in ipairs(s.work) do
        if s.playerTask==t.id then
            W.stopWalk(s,t.id)
            if not s.opening and t.progress==0 and not t.score and not W.recipe(t).automatic then release(s,t) end
            if s.game and s.game.task==t.id then s.game=nil end
            s.playerTask=nil
            s.skipTo=nil
        end
    end
end
function W.cancel(s,t)
    assert(not t.closed,"任务已经结束")
    assert(not t.pending,"已完成一份，请先腾出仓位")
    if s.playerTask==t.id then W.takeover(s) end
    if s.game and s.game.task==t.id then s.game=nil end
    releaseActor(s,t,t.worker)
    releaseActor(s,t,t.pupil)
    release(s,t)
    Production.cancel(s,t)
    t.closed,t.blocked=true,"已取消"
end
function W.reassign(s,t,n,worker)
    assert(not t.closed and not t.pupil and not t.pending and not s.game,"当前任务无法改派")
    assert(worker=="player" or worker=="pool" or s.staff[worker],"执行人失效")
    assert(not t.loaded or not W.recipe(t).automatic,"独立运行中")
    if s.playerTask==t.id then W.takeover(s) end
    if (t.picked or t.supplying) and t.worker~=worker then
        assert(not t.loaded,"请等待滤芯交接")
        release(s,t)
    end
    local before=t.worker
    if worker~=before then releaseActor(s,t,before) end
    t.worker,t.left=worker,t.station=="repair" and 1 or A.int(n,100)
    if worker~="player" then t.game=false end
    s.stations[t.station].last=worker
    Production.handover(s,t,before,worker)
end
function W.spoilage(s,affected)
    for _,t in ipairs(s.work) do
        if not t.closed and (affected[t.id] or (affected[t.station] and first(s,t) and not t.loaded)) then
            W.cancel(s,t)
            affected[t.station]=nil
            local body=t.id.." 原料腐坏，已取消剩余工序。已完成 "..(t.portion-1).." 份，成品保留。"
            s.workAlert=s.workAlert or {}
            table.insert(s.workAlert,{id=t.id,station=t.station,body=body})
            A.note(s,body,"workshop",t.id)
        end
    end
end
function W.replace(s,id)
    local m,r=s.stations[id],A.recipes[id]
    assert(r.cartridge and (m.life or 0)<=0,"滤芯尚可使用")
    for _,t in ipairs(s.work) do assert(t.station~=id or not t.supplying,"滤芯已在路上") end
    A.move(s,r.cartridge,1,"room",nil)
    m.life=r.life
end
function W.score(s,task,portion,pupil,outcome,score)
    local g=s.game
    assert(g and g.task==task and g.portion==portion and g.pupil==pupil,"本份小游戏已经结束")
    assert(outcome=="win" or outcome=="fail" or outcome=="cancel","小游戏结果无效")
    assert(outcome=="cancel" or (type(score)=="number" and math.abs(score)<math.huge),"小游戏分数无效")
    for _,t in ipairs(s.work) do
        if t.id==task and t.portion==portion and not t.closed and t.loaded and t.pupil==pupil then
            s.game=nil
            local recipe=W.recipe(t)
            if outcome=="cancel" and (recipe.game=="panFish" or recipe.game=="fryFish" or recipe.game=="gearPolish") then
                -- The current fish is already on the board. Complete it normally;
                -- later portions still offer their own game.
                t.score,t.failed=nil,false
                s.skipTo=s.now+t.minutes-t.progress
                A.note(s,"转为普通生产 · "..recipe.name)
            elseif outcome=="cancel" then
                releaseActor(s,t,t.pupil)
                t.pupil,t.waitPupil=nil,nil
            else
                t.failed=outcome=="fail"
                t.score=math.max(0,math.min(100,score))
                if not t.failed and recipe.game=="panFish" and t.score>=recipe.threshold then
                    t.minutes=math.max(t.progress+1,t.minutes-recipe.saveMinutes)
                end
                s.skipTo=s.now+t.minutes-t.progress
            end
            return
        end
    end
    error("工序失效")
end
-- A fractional bonus carries to the next successful portion, keeping the
-- fatigue penalty visible even for one-item bonuses without fractional goods.
local function result(s,t,r)
    local actor=s.staff[t.worker]
    local skill=W.skill(actor,t.step or t.station)
    local output=Production.output(s,t,r,skill) or (t.failed and r.failure or r.output) or {}
    local items=A.copy(output)
    if r.game=="fryFish" and t.score and not t.failed then items.FishOil=1 end
    local bonus,carry=0,nil
    if not t.failed and t.score and t.score>=(r.threshold or 100) then
        bonus=r.bonus or 0
        if t.tired and bonus>0 then
            local numerator=bonus*(100-C.day.bonusLoss)+((s.bonusRemainder or {})[t.step or t.station] or 0)
            bonus,carry=numerator//100,numerator%100
        end
    end
    local n=0
    for k,value in pairs(items) do
        items[k]=value+bonus
        n=n+items[k]
    end
    return {id=t.id.."/"..t.portion,at=s.now+1,station=t.station,step=t.step or t.station,automatic=r.automatic,
        minutes=t.minutes,score=t.score,quality=t.failed and r.failureQuality or nil,worker=t.worker,operator=actor and actor.contract,
        pupil=t.pupil,output=n,items=items,skill=skill,failed=t.failed,carry=carry}
end
local function grow(s,report)
    if report.failed then return end
    local pupil,step=report.pupil,report.step
    if report.worker=="player" and not report.automatic then
        s.proficiency=s.proficiency or {}
        s.proficiency[step]=(s.proficiency[step] or 0)+1
    end
    local i=pupil or report.worker
    local w=s.staff[i]
    if not w or report.operator and report.operator~=w.contract then return end
    if pupil then
        if W.taught(s,pupil,step) then return end
        s.taught[step..":"..pupil]=report.id
    end
    local old=W.skill(w,step)
    local gain=People.trainingGain(s,w,report,old)
    w.skills,w.practice,w.departments=w.skills or {},w.practice or {},w.departments or {}
    w.baseSkill=w.baseSkill or w.skill
    w.skill=old+gain
    w.skills[step]=w.skill
    w.practice[step]=(w.practice[step] or 0)+1
    w.departments[step]=report.station
    report.skill,report.gain,report.after=old,gain,w.skill
    People.record(s,i,pupil and "工序示范" or "完成生产",pupil and 1 or 0,report.id,nil,true)
end
local function finish(s,t)
    local r,m=W.recipe(t),s.stations[t.station]
    local bin="work"..t.id
    local report=t.pending or result(s,t,r)
    if not t.pending then
        releaseActor(s,t,t.pupil)
        releaseActor(s,t,t.worker)
        -- The completed portion has already consumed its ingredients. A
        -- pending result cannot spoil as raw fish or refund on cancellation.
        for _,k in ipairs(A.keys(t.input)) do A.move(s,k,t.input[k],bin,nil) end
    end
    local buffer="buffer"..t.station
    local inRoom=m.preferStore
    if inRoom==nil then inRoom=not r.buffer end
    inRoom=inRoom and report.output<=A.space(s) and not (t.storyCook and t.worker=="player")
    if not inRoom and report.output+A.count(s,nil,buffer)>(m.capacity or r.buffer or 8) then
        t.pending=report
        t.blocked="成品空间不足"
        return
    end
    t.pending=nil
    if report.carry then
        s.bonusRemainder=s.bonusRemainder or {}
        s.bonusRemainder[report.step]=report.carry
    end
    for _,k in ipairs(A.keys(report.items)) do
        local b=A.add(s,k,report.items[k],inRoom and "room" or buffer,report.quality)
        if t.storyCook and k=="Food" and r.energy=="manual" then b.dryFish=true end
        if t.storyCook and k=="Food" and (r.game=="panFish" or r.game=="fryFish") then b.panFish=true end
    end
    grow(s,report)
    Production.finish(s,t,r,report)
    s.reports[report.id]=report
    if s.opening and report.station=="kitchen" then
        t.foodMade=(t.foodMade or 0)+(report.items.Food or 0)
        if report.worker=="player" and not report.failed and (report.items.Food or 0)>0 and not s.opening.log.cooked then
            s.opening.log.cooked={at=report.at,value=report.id}
        end
    end
    m.task,m.receipt=nil,report.id
    t.portion,t.left,t.loaded,t.progress=t.portion+1,t.left-1,nil,0
    t.closed=t.left==0
    t.score,t.failed,t.blocked,t.pupil,t.waitPupil=nil,nil,nil,nil,nil
    if s.playerTask==t.id and (t.closed or t.resume) then s.playerTask=nil end
    if t.resume then t.worker,t.game,t.resume=t.resume.worker,t.resume.game,nil end
    if t.closed and t.follow~=false and m.notify~=false then
        local extra=report.gain and " · "..s.staff[report.pupil or report.worker].name.." 熟练度 +"..report.gain or ""
        if s.opening and report.station=="kitchen" then
            local line=t.foodMade>0 and ((t.storyCook and r.energy=="manual" and "鱼干" or Meal.name(s,"Food")).."已做好　×"..t.foodMade) or "这批鱼没做好"
            if r.game=="fryFish" then
                line=report.failed and "煎过头了，仍可吃 · 没收集到油" or report.items.FishOil and "美味煎鱼和精炼鱼油已做好" or "美味煎鱼已做好"
            elseif r.step=="glue" or r.step=="soup" then
                line=r.name.."已做好"
            elseif r.game=="panFish" then
                line=(report.failed and "火候没掌握好，仍可食用" or "香煎鱼出锅").." ×"..t.foodMade..
                    (report.score and ("　"..math.floor(report.score).." 分") or "　普通煎制")
            end
            A.note(s,line..extra,"workshop",t.id)
        elseif s.opening and report.station=="repair" and r.service then
            if not report.failed then A.note(s,"水泵已修好　请通知顾客"..extra,"workshop",t.id) end
        else
            A.note(s,r.name.." 完成 · "..report.id..extra,"workshop",t.id)
        end
    end
end
local function cargo(s,t)
    for k,n in pairs(t.input) do
        local fed,_,carried=stock(s,t,k)
        if fed+carried<n then return true end
    end
    return false
end
local function reachWork(s,t,w,world)
    local m,r=s.stations[t.station],W.recipe(t)
    local active=first(s,t)
    local cartridge=active and r.cartridge and (m.life or 0)<=0 and m.refill and (not t.loaded or t.progress<t.minutes)
    if cartridge and not t.supplying then
        local why=approach(s,w,C.lane.storeX,C.lane.storeY,world)
        if why then return why end
        A.move(s,r.cartridge,1,"room","work"..t.id)
        t.supplying=true
    end
    if not t.loaded and cargo(s,t) then
        local why=approach(s,w,C.lane.storeX,C.lane.storeY,world)
        if why then return why end
        fetch(s,t)
        if active then m.task=t.id end
    end
    local x,y=W.spot(W.place(s,t.station))
    local why=approach(s,w,x,y,world)
    if why then return why end
    if t.supplying then
        A.move(s,r.cartridge,1,"work"..t.id,nil)
        m.life=r.life
        t.supplying=nil
    end
    if not active then
        -- An advance delivery stays with its specific queued job.
        t.staged=true
        return "等待前序任务"
    end
    if not t.loaded then load(s,t) end
end
function W.collect(s,bin)
    assert(bin~="buffer熏鱼架","请到餐桌取鱼干")
    if Meal.enabled(s) and bin=="bufferkitchen" then
        assert(s.opening.log.collected,"请到食品台亲自领取第一份熟鱼")
    end
    local space=A.space(s)
    local moved=0
    for _,g in ipairs(C.goods) do
        local n=math.min(space,A.count(s,g.id,bin))
        if n>0 then
            A.move(s,g.id,n,bin,"room")
            moved,space=moved+n,space-n
        end
    end
    return moved
end
local function keeper(s,i,w)
    if not w.trade or not A.open(s) then return false end
    for _,l in ipairs(s.stalls) do if l.keeper==i and l.active and l.left>0 then return true end end
    return false
end
local function attend(s,i,w,busy,world)
    local reason=approach(s,w,C.lane.stallX,C.lane.stallY,world)
    if reason then busy[i]=true end
    w.serving=not reason
end
local function byDeadline(a,b)
    if a.due~=b.due then return (a.due or math.huge)<(b.due or math.huge) end
    return a.seq<b.seq
end
function W.priority(s)
    local sorted={}
    for _,t in ipairs(s.work) do if not t.closed then sorted[#sorted+1]=t end end
    table.sort(sorted,byDeadline)
    return sorted
end
local function assign(s,world)
    local busy,sorted={},W.priority(s)
    local carrying={}
    for _,t in ipairs(sorted) do
        if t.pupil and not t.pending and (s.playerTask==t.id or first(s,t)) then
            local w=s.staff[t.pupil]
            busy[t.pupil]=t.id
            if t.waitPupil and s.playerTask==t.id and W.on(s,w) then
                local x,y=W.spot(W.place(s,t.station))
                t.waitPupil=approach(s,w,x,y,world)~=nil
            end
        end
        if (t.picked and not t.staged) or t.supplying then carrying[t.worker]=t.id end
    end
    for _,i in ipairs(A.keys(s.staff)) do
        local w=s.staff[i]
        w.activeTask,w.serving=busy[i],nil
        if W.on(s,w) and w.haul then
            busy[i]=true
            if not approach(s,w,C.lane.storeX,C.lane.storeY,world) then
                W.collect(s,w.haul)
                if A.count(s,nil,w.haul)==0 then w.haul=nil end
            end
        end
        if W.on(s,w) and not w.busy and not busy[i] then
            for priority=1,4 do
                if priority==2 and not carrying[i] and w.main=="stall" and keeper(s,i,w) then
                    attend(s,i,w,busy,world)
                    break
                end
                for _,t in ipairs(sorted) do
                    local r=W.recipe(t)
                    local head=first(s,t)
                    local direct=priority==1 and t.worker==i and head
                    local pool=t.worker=="pool" and head and
                        ((priority==2 and r.job==w.main) or (priority==3 and w.secondary~=false and r.job==w.second))
                    local before=priority==4 and not head and t.worker==i and not t.staged and not t.loaded
                        and (t.picked or cargo(s,t))
                    local independent=t.pending or (t.loaded and r.automatic and not t.supplying and
                        (not r.cartridge or (s.stations[t.station].life or 0)>0))
                    if (direct or pool or before) and not independent and (not carrying[i] or carrying[i]==t.id) then
                        t.blocked=ready(s,t,before)
                        if not t.blocked then
                            local reason=reachWork(s,t,w,world)
                            t.blocked=reason
                            if not reason or reason=="前往操作位" or t.picked or t.supplying or t.staged then
                                t.worker=i
                                w.activeTask=t.id
                                busy[i]=not reason and t.id or true
                                break
                            end
                        end
                    end
                end
                if busy[i] then break end
            end
        end
    end
    return busy
end
function W.nextPortion(s)
    if s.game or not s.playerTask or s.queue[1] or s.ending then return end
    for _,t in ipairs(s.work) do
        if s.playerTask==t.id and t.game and not t.loaded and not t.waitPupil and not ready(s,t) then
            load(s,t)
            return
        end
    end
end
local function evacuate(s,busy,world)
    for _,r in ipairs(C.recipes) do
        local bin="buffer"..r.id
        local reserve=r.id=="kitchen" and Meal.enabled(s) and not s.opening.log.collected
        if not reserve and s.stations[r.id].auto and A.count(s,nil,bin)>0 and A.space(s)>0 then
            for _,i in ipairs(A.keys(s.staff)) do
                local w=s.staff[i]
                if not busy[i] and not w.busy and not w.serving and w.carry and W.on(s,w)
                    and (w.main=="carry" or (w.secondary~=false and w.second=="carry")) then
                    local x,y=W.spot(W.place(s,r.id))
                    if not approach(s,w,x,y,world) then
                        w.haul=A.id(s,"搬运")
                        local capacity=math.min(C.handCapacity,A.space(s))
                        for _,g in ipairs(C.goods) do
                            local n=math.min(capacity,A.count(s,g.id,bin))
                            if n>0 then A.move(s,g.id,n,bin,w.haul) capacity=capacity-n end
                        end
                    end
                    busy[i]=true
                    break
                end
            end
        end
    end
    for _,i in ipairs(A.keys(s.staff)) do
        local w=s.staff[i]
        if not w.serving and not busy[i] and not w.busy and W.on(s,w) and keeper(s,i,w) then
            if w.main=="stall" or (w.secondary~=false and w.second=="stall") then attend(s,i,w,busy,world)
            else busy[i]=true end
        end
    end
end
function W.tick(s,world)
    local busy=assign(s,world)
    local running={}
    for _,t in ipairs(s.work) do
        if not t.closed then
            local r=W.recipe(t)
            local player=s.playerTask==t.id
            local machine=s.stations[t.station]
            local automatic=r.automatic and t.loaded
            local runningHere=t.pending or player or automatic or busy[t.worker]==t.id
            local why=ready(s,t)
            if t.waitPupil then why="等待学员到位" end
            if not why and (player or (r.automatic and t.worker=="player" and t.portion>1)) and not t.loaded then
                load(s,t)
                runningHere=true
            end
            if not why and r.cartridge and (machine.life or 0)<=0 and t.progress<(t.minutes or r.minutes) then
                if t.worker=="player" and machine.refill and not t.supplying then
                    W.replace(s,t.station)
                else why="等待负责人送达滤芯" end
            end
            if not why and not runningHere then
                why=t.worker=="player" and "等待主角到位" or
                    (s.staff[t.worker] and not W.on(s,s.staff[t.worker])) and "原员工已下班" or
                    t.blocked or "等待原员工或接单"
            end
            t.blocked=why
            if not why and t.loaded and t.progress<t.minutes then
                running[t.station]=r.power and r or "manual"
            end
        end
    end
    Production.power(s,running)
    for _,t in ipairs(s.work) do
        if not t.closed then
            local r=W.recipe(t)
            if s.unpaid and r.power and not t.pending then t.blocked="电费逾期" end
            if not t.blocked and t.loaded and not (s.game and s.game.task==t.id) then
                if r.cartridge and t.progress<t.minutes then
                    local machine=s.stations[t.station]
                    machine.life=machine.life-1
                end
                if s.playerTask==t.id and not r.automatic and t.progress<t.minutes then Fitout.labor(s) end
                t.progress=math.min(t.minutes,t.progress+1)
                if t.progress>=t.minutes then finish(s,t) end
            end
        end
    end
    evacuate(s,busy,world)
    return busy
end
return W
