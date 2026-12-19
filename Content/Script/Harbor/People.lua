local Cast=require("Harbor.Cast")
-- Characters and their relationships belong to the run, never to a pawn or a contract.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local P={}
P.rules={
    warning=30, intelMinutes=180, qualificationMinutes=3*1440,rotationMinutes=60,
    home="下城区", price=C.goal, follower=12, capacity=5, terms=1,
    learning={base=100,pointsPerBonus=25,teacherGap=5,stressWeight=1,fatigueWeight=1},
    roster={
        -- id = stable position (1..5 also index Config.candidates)
        {kind="candidate",x=-2,y=3,group="工友",nature="热心"},
        {kind="candidate",x=0,y=2,group="街坊",nature="逐利"},
        {kind="candidate",x=-2,y=4,group="工友",nature="谨慎"},
        {kind="candidate",x=0,y=4,group="工友",nature="热心"},
        {kind="candidate",x=-4,y=3,group="街坊",nature="谨慎"},
        {name=Cast.merchant,kind="merchant",x=4,y=3,group="商会",nature="逐利"},
        {name=Cast.resident,kind="resident",x=2,y=4,group="街坊",nature="谨慎"},
        {name=Cast.dockhand,kind="resident",x=-3,y=4,group="工友",nature="热心"},
        {name=Cast.buyer,kind="customer",x=1,y=4,group="街坊",nature="逐利"},
        {name=Cast.trader,kind="customer",x=2,y=2,group="商会",nature="谨慎"},
        {name=Cast.clerk,kind="customer",x=2,y=3,group="商会",nature="热心"},
        {name=Cast.runner,kind="customer",x=4,y=4,group="街坊",nature="逐利"},
        {name=Cast.visitor,kind="visitor",x=1,y=3,group="商会",nature="谨慎"}
    }
}
local R=P.rules
function P.name(i)
    return (C.candidates[i] or R.roster[i]).name
end
function P.init(s,mode)
    s.mode=mode or s.mode or "savings"
    if s.community then return s.community end
    local c={people={},memory={},groups={},events={},walking=true,parties={},documents={},version=1,
        region="贫民区",home="棚屋",houseId="home/1",seed=s.seed or C.seed}
    s.community=c
    for i,def in ipairs(R.roster) do
        c.people[i]={name=P.name(i),x=def.x,y=def.y,private=0,credit=0,history={},
            tint=C.candidates[i] and i or (c.seed+11*i)%7+1,group=def.group,nature=def.nature,kind=def.kind}
        c.groups[def.group]=c.groups[def.group] or {score=0,echoes={}}
    end
    -- Accept old wake files keyed by contract. Newly learned steps always use employee IDs.
    for i,w in pairs(s.staff or {}) do
        for _,r in ipairs(C.recipes) do
            local old=s.taught[r.id..":"..w.contract]
            if old then s.taught[(r.step or r.id)..":"..i]=old end
        end
        c.people[i].met=true
    end
    return c
end
function P.person(s,i)
    return assert(P.init(s).people[i],"联系人已离开")
end
function P.trust(s,i)
    local p=P.person(s,i)
    return p.private+p.credit
end
function P.stance(level)
    return level>=8 and "亲近" or level>=3 and "友好" or level<=-5 and "疏远" or level<0 and "观望" or "平常"
end
-- Personal interactions stay private unless a group witnessed the actual event.
function P.record(s,i,reason,change,id,group,personal)
    local c=P.init(s)
    local p=P.person(s,i)
    local key=i.."/"..assert(id,"缺少往来编号")
    -- Two witnesses can report the same delivery. A public consequence belongs
    -- to the event, not to the NPC who happened to report it first.
    local broadcast=group and change~=0 and "团体/"..id
    if c.events[key] or (broadcast and c.events[broadcast]) then return false end
    local g=broadcast and assert(c.groups[group],"团体不存在")
    c.events[key]=true
    local axis=personal and "private" or "credit"
    p[axis]=p[axis]+change
    p.met=true
    table.insert(p.history,{id=id,at=s.now,text=reason,change=change,axis=axis})
    if #p.history>10 then table.remove(p.history,1) end
    if g then
        c.events[broadcast]=true
        local duration=math.abs(change)>=3 and 5*1440 or 1440
        table.insert(g.echoes,{value=change,expires=s.now+duration,text=reason})
        g.score=g.score+change
    end
    return true
end
function P.response(s,i,benefit)
    local p=P.person(s,i)
    local group=s.community.groups[p.group]
    local personal=P.trust(s,i)
    local desire=p.nature=="逐利" and 2 or 1
    local caution=p.nature=="谨慎" and 3 or p.nature=="热心" and 1 or 2
    local ok=personal+group.score+(benefit or 0)*desire>=caution
    local result=ok and "愿意帮忙" or "暂时不接"
    local cause=ok and ((benefit or 0)>1 and "条件合适" or "信得过你")
        or (p.nature=="谨慎" and "不想冒险" or "交情和收益还不够")
    return ok,p.name.." · "..result.."，"..cause
end
function P.greet(s,i)
    local p=P.person(s,i)
    if p.lastChat==A.day(s) then return "今天聊过了，明天再见。" end
    p.lastChat=A.day(s)
    P.record(s,i,"街头闲聊",1,"交谈"..A.day(s),nil,true)
    if s.staff[i] then
        local w=s.staff[i]
        return w.debt>0 and "上次的工钱还没结，麻烦你查一下。" or
            (w.activeTask and "我正在做 "..w.activeTask.."，完工后跟你说。" or "今天的"..C.jobs[w.main].."交给我吧。")
    end
    if p.kind=="candidate" then return "这里有活做吗？我擅长"..C.jobs[C.candidates[i].main].."。" end
    return p.nature=="热心" and "街坊互相照顾，遇事尽管来找我。"
        or p.nature=="谨慎" and "最近码头不太平，囤点净水总没错。" or "进货也得算上电费和船票，别亏了本。"
end
-- Market has already made the only purchase decision. A pedestrian may describe
-- that receipt, but approaching or talking to the model never settles it again.
function P.visit(s,i,outcome,item,receipt)
    if i<9 or i>12 then return end
    local p=P.person(s,i)
    local state=outcome=="sold" and "买到" or outcome=="request" and "询价" or "还价"
    p.visit={at=s.now,text=state.." · "..A.goods[item].name,id=receipt}
    p.action=state
end
function P.ask(s,i,kind)
    local p=P.person(s,i)
    local intro=kind=="intro"
    local ok,why=P.response(s,i,intro and 0 or 1)
    p.met=true
    if not ok then return why end
    if intro then
        local target=i==6 and 7 or 6
        local other=P.person(s,target)
        other.met=true
        other.introducer=i
        P.record(s,target,p.name.." 引荐",1,"引荐/"..i,nil,true)
        return "已引荐 "..other.name.."，可在联系人查看，现场交易仍需核对许可。"
    end
    local text,confirmed
    if s.conflict then text="街口临时封锁，官方商行仍可采购" confirmed=true
    elseif s.lateShipment then text="商行到货延误，可向街边摊贩另购，原补货安排仍保留" confirmed=true
    elseif s.tide then text="海潮期间净水需求升高" confirmed=true
    else
        for _,event in ipairs(C.events) do
            local at=(event.day-1)*1440+event.at
            if at>s.now and at-s.now<=1440 then
                text="一天内可能发生"..event.name.."，留意街区通知"
                break
            end
        end
        if not text then
            text="商行现有鲜鱼 "..s.merchants.official.stock.Minnow.." 条，库存随交易变化"
            confirmed=i==6
        end
    end
    p.intel={source=i,at=s.now,expires=s.now+R.intelMinutes,text=text,confirmed=confirmed or false}
    A.note(s,p.name.." 来讯 · "..text)
    return text
end
function P.accepting(s,i)
    local p=P.person(s,i)
    return p.kind=="candidate" and not p.departed and not s.staff[i] and A.open(s)
end
function P.forecast(s,i)
    local w=s.staff[i]
    if not w then return end
    local offset=w.extra==A.day(s) and (w.overtime or C.shift.extra) or 0
    return C.shift.to+offset
end
-- The minimum gain is one for any completed work. Fatigue and learning
-- speed affect the demonstrated bonus, never access to the operation.
function P.trainingGain(s,w,report,old)
    if not report.pupil then return 1 end
    local rule=R.learning
    local p=P.person(s,report.pupil)
    local teaching=(s.proficiency or {})[report.step] or 0
    local gap=math.max(-30,math.min(30,(teaching-old)//rule.teacherGap))
    local stress=(s.stress or 0)+(w.debt>0 and 10 or 0)
    local fatigue=(s.fatigue or 0)+(p.strain or 0)
    local speed=(w.learning or rule.base)+gap-stress*rule.stressWeight-fatigue*rule.fatigueWeight
    local bonus=(report.score or 0)//rule.pointsPerBonus
    return 1+math.floor((bonus*math.max(0,speed)+50)/100)
end

local function listed(s,p,i)
    if p.departed or s.staff[i] then return false end
    if p.kind=="visitor" then return s.visitor and s.visitUntil and s.visitUntil>s.now and not A.open(s) end
    if p.kind=="merchant" then return A.open(s) end
    if not A.open(s) then return false end
    if s.lane and s.lane.host==i then return true end
    -- Only passers-by depend on the crowd switch. A buyer stays through
    -- the last checkout in their shift and leaves on the following minute.
    local slot=math.max(0,s.now%1440-C.day.open-1)//R.rotationMinutes
    if p.kind=="candidate" then return (i-1-2*slot)%#C.candidates<2 end
    if p.kind=="resident" then return s.community.walking and (i-7-slot)%2==0 end
    return p.kind=="customer" and (i-9-2*slot)%4<2
end
function P.shopping(s,i)
    local p=P.init(s).people[i]
    return p and p.kind=="customer" and listed(s,p,i)
end
function P.customers(s)
    local out={}
    for i,p in ipairs(P.init(s).people) do
        if p.kind=="customer" and listed(s,p,i) then out[#out+1]=i end
    end
    return out
end
function P.actors(s)
    local out={}
    for i,p in ipairs(P.init(s).people) do
        if listed(s,p,i) then
            out[#out+1]={-i,p.x,p.y,p.name,p.kind,"npc"..i,p.tint,p.action}
        end
    end
    return out
end
-- A separate seeded stream keeps changing crowd density independent from business RNG.
local function draw(c,n)
    c.seed=(1664525*c.seed+1013904223)%4294967296
    return 1+c.seed%n
end
local function cell(x,y) return y*32+x end
local function walkStreet(s,world)
    local c=s.community
    local used={}
    for _,q in ipairs(s.places) do
        if not q.stowed then
            used[cell(q.x,q.y)]=true
            -- Street facilities face south. Leave the guided interaction
            -- squares free even when no pawn is currently standing there.
            if not q.face then used[cell(q.x,q.y+1)]=true end
        end
    end
    local function legal(x,y)
        return x>=-4 and x<=4 and y>=2 and y<=4 and not used[cell(x,y)]
    end
    local function free(x,y)
        return not world or not world.CanPlaceHarborCell or world:CanPlaceHarborCell(x,y,false)
    end
    for i,p in ipairs(c.people) do
        if listed(s,p,i) then
            if not p.placed or not legal(p.x,p.y) then
                local function valid(x,y)
                    return legal(x,y) and (i==6 or free(x,y)) and (not world or world:CanWalkHarborCell(x,y,x,y))
                end
                if i==6 then p.x,p.y=R.roster[i].x,R.roster[i].y end
                if not valid(p.x,p.y) then
                    local best=math.huge
                    for y=2,4 do
                        for x=-4,4 do
                            local d=math.abs(R.roster[i].x-x)+math.abs(R.roster[i].y-y)
                            if d<best and valid(x,y) then p.x,p.y,best=x,y,d end
                        end
                    end
                end
                p.placed=true
            end
            used[cell(p.x,p.y)]=true
        else p.placed=nil end
    end
    local directions={{1,0},{-1,0},{0,1},{0,-1}}
    -- The booth's own interaction square is reserved for the player. Search
    -- the small street for the nearest reachable viewing spot on either side.
    -- A direct downhill step gets trapped behind the recruitment sign.
    local function approach(p,start)
        local queue={{x=p.x,y=p.y}}
        local seen={[cell(p.x,p.y)]=true}
        local best,score=queue[1],math.abs(p.x-C.lane.stallX)+p.y-2
        if not free(p.x,p.y) then score=math.huge end
        local head=1
        while head<=#queue and score>1 do
            local at=queue[head]
            head=head+1
            for k=0,3 do
                local d=directions[(start+k)%4+1]
                local x,y=at.x+d[1],at.y+d[2]
                local key=cell(x,y)
                if not seen[key] and legal(x,y) and free(x,y) and
                    (not world or world:CanWalkHarborCell(at.x,at.y,x,y)) then
                    seen[key]=true
                    local step={x=x,y=y,firstX=at.firstX or x,firstY=at.firstY or y}
                    queue[#queue+1]=step
                    local dist=math.abs(x-C.lane.stallX)+y-2
                    if dist<score then best,score=step,dist end
                end
            end
        end
        return best.firstX,best.firstY
    end
    local phase=s.now%C.market.visit
    for i,p in ipairs(c.people) do
        local purchase=p.kind=="customer" and (phase==0 or phase>=math.max(0,C.market.visit-11))
        local roaming=p.kind=="customer" or c.walking and (p.kind=="candidate" or p.kind=="resident")
        if p.placed and roaming and not (s.lane and s.lane.host==i)
            and (purchase or (p.nextStep or 0)<=s.now or not free(p.x,p.y)) then
            local home=p.kind=="candidate" and (s.now%1440<C.day.open+30 or s.now%1440>=C.day.close-30)
            local dest=home and R.roster[i] or nil
            local start=draw(c,4)
            local X,Y,best=nil,nil,math.huge
            if purchase then
                X,Y=approach(p,start)
            else
                if dest and free(p.x,p.y) then best=math.abs(dest.x-p.x)+math.abs(dest.y-p.y) end
                for k=0,3 do
                    local d=directions[(start+k)%4+1]
                    local x,y=p.x+d[1],p.y+d[2]
                    local score=dest and (math.abs(dest.x-x)+math.abs(dest.y-y)) or k
                    if score<best and legal(x,y) and free(x,y) and (not world or world:CanWalkHarborCell(p.x,p.y,x,y)) then
                        X,Y,best=x,y,score
                    end
                end
            end
            if X then
                -- Keep both endpoints reserved during this animation step.
                p.x,p.y=X,Y
                used[cell(X,Y)]=true
            end
            p.action=purchase and "看货" or home and "等工" or X and "散步" or "歇脚"
            if p.kind=="customer" and phase>0 and phase<=2 then p.action="离摊" end
            p.nextStep=s.now+(purchase and 1 or 3+draw(c,8))
        end
    end
end
local function tickStaff(s,i,w)
    local t=s.now%1440
    local p=P.person(s,i)
    local finish=P.forecast(s,i)
    local key=A.day(s)*1440+finish
    if w.warned~=key and t>=finish-R.warning and t<finish then
        w.warned=key
        local description="本班即将结束"
        for _,task in ipairs(s.work) do
            if task.worker==i and not task.closed then
                description=A.recipes[task.station].name.." 已完成 "..(task.portion-1).." 份，剩 "..task.left.." 份"
                break
            end
        end
        w.reminder={untilAt=s.now+finish-t,body=description}
        A.note(s,w.name.." 还有 "..(finish-t).." 分钟下班 · "..description)
    end
    if (w.trackedDebt or 0)~=w.debt then
        local owed=w.debt>(w.trackedDebt or 0)
        P.record(s,i,owed and "未足额发薪" or "补发工资",owed and -2 or 1,A.id(s,"工资往来"))
        w.trackedDebt=w.debt
    end
    if w.billed==A.day(s) and w.debt==0 then
        P.record(s,i,"当日工资已付",1,w.contract.."/薪/"..w.billed)
    end
    if t==finish then
        p.strain=math.min(100,(p.strain or 0)+(w.extra==A.day(s) and 25 or 10))
    elseif t==C.shift.from then
        p.strain=math.max(0,(p.strain or 0)-15)
    end
    if w.promise and not w.promise.kept and not w.promise.late and s.now>w.promise.due then
        w.promise.late=true
        P.record(s,i,"承诺的津贴逾期",-2,w.promise.id)
        A.note(s,w.name.." 的津贴已逾期，可在员工页补付")
    end
end
function P.tick(s,world)
    local c=P.init(s)
    if s.ending then return end
    if s.conflict and not c.sawConflict then
        c.sawConflict=s.now
        for _,i in ipairs({6,7}) do
            local p=P.person(s,i)
            if p.met then
                local _,reply=P.response(s,i,1)
                p.intel={source=i,at=s.now,expires=s.now+R.intelMinutes,confirmed=true,text="街区封锁 · "..reply}
            end
        end
    elseif not s.conflict then c.sawConflict=nil end
    for _,i in ipairs(A.keys(s.staff)) do tickStaff(s,i,s.staff[i]) end
    for _,g in pairs(c.groups) do
        for j=#g.echoes,1,-1 do
            local e=g.echoes[j]
            if e.expires<=s.now then
                g.score=g.score-e.value
                table.remove(g.echoes,j)
            end
        end
    end
    if c.qualification and c.validUntil and s.now>=c.validUntil then
        c.qualification=false
        A.note(s,"迁居资格已过期，身份页可重新申请")
    end
    walkStreet(s,world)
    c.initialized=true
end

-- Relocation is a separate scenario. A quote is a read-only review of today's
-- household and contracts, with an explicit second check in the commit draft.
function P.goal(s)
    return "迁居"..R.home.." · 房款 "..R.price.." CP · "..(P.init(s).qualification and "已获资格" or "未申请")
end
function P.apply(s)
    assert(s.mode=="move" and not s.ending,"本局不开放迁居")
    assert(not s.debt,"请先结清欠票")
    local c=P.init(s)
    c.qualification=true
    c.validUntil=s.now+R.qualificationMinutes
    c.certificate=A.id(s,"资格")
    c.destination=R.home
end
function P.follow(s,i,yes)
    local c=P.init(s)
    local w=assert(s.staff[i],"员工已经离职")
    assert(s.mode=="move" and not s.ending,"本局不开放随行")
    if yes then
        local ok,why=P.response(s,i,2)
        assert(ok,why)
        c.parties[i]=w.contract
        c.documents[i]={contract=w.contract,destination=R.home,pass=true,hire=true,trade=w.trade}
    else c.parties[i],c.documents[i]=nil,nil end
end
function P.quote(s)
    local c=P.init(s)
    local q={house=R.price,total=R.price,extra=0,count=0,staff={},reasons={},region=R.home}
    local parts={R.terms,R.price,R.follower,R.home,c.houseId,c.certificate or "-",s.cash,s.cashCents or 0}
    local function block(reason) q.reasons[#q.reasons+1]=reason end
    if s.mode~="move" or s.ending then block("本局不开放迁居") end
    if not c.qualification or c.destination and c.destination~=R.home or c.validUntil and s.now>=c.validUntil then block("购置资格无效") end
    if s.debt then block("尚有欠票") end
    if s.playerTask or s.carry or s.sleepUntil or s.game or s.queue[1] then block("请先完成手头工作和到期结算") end
    if s.commission and s.commission.accepted then block("维修委托尚未交付") end
    for _,o in ipairs(s.orders) do if o.status=="履约中" then block(o.id.." 仍待履约") end end
    for _,t in ipairs(s.work) do if not t.closed then block(t.id.." 请完成或取消") end end
    for _,i in ipairs(A.keys(s.staff)) do
        local w=s.staff[i]
        local joining=c.parties[i]==w.contract
        local doc=c.documents[i]
        if joining then
            q.count=q.count+1
            q.extra=q.extra+R.follower
            if not doc or doc.contract~=w.contract or doc.destination~=R.home or not doc.pass or not doc.hire
                or (w.trade and not doc.trade) then block(w.name.." 请重办通行、用工或销售许可") end
        end
        if w.busy or w.haul then block(w.name.." 有在途货物") end
        if w.debt>0 or (w.promise and not w.promise.kept) then block(w.name.." 需结清欠薪与承诺") end
        if s.now%1440>C.shift.from and w.joined<(A.day(s)-1)*1440+C.shift.to
            and w.billed~=A.day(s) and s.now>w.joined then block(w.name.." 当日工资尚未结算") end
        table.insert(q.staff,{id=i,contract=w.contract,joining=joining,name=w.name})
        parts[#parts+1]=w.contract..(joining and "+" or "-")
    end
    if q.count>R.capacity then block("超出新居用工容量") end
    q.total=q.house+q.extra
    -- Power bills can leave a fractional credit. Compare in cents so the
    -- displayed shortfall and the amount retained on settlement agree.
    local cents=math.max(0,(q.total-s.cash)*100-(s.cashCents or 0))
    q.short=cents%100==0 and cents//100 or cents/100
    if cents>0 then
        local missing=cents%100==0 and tostring(q.short) or string.format("%.2f",q.short)
        block("可用余额还差 "..missing.." CP")
    end
    q.key=table.concat(parts,"/")
    return q
end
-- Called by u:act inside A.commit. A rejected/stale confirmation discards
-- every write, including released jobs, money, registration and final outcome.
function P.move(s,quote)
    local q=P.quote(s)
    assert(not q.reasons[1],q.reasons[1])
    assert(quote and q.key==quote.key and q.total==quote.total,"报价或名单已变化，请重新核对")
    local c=s.community
    local id=A.id(s,"迁居")
    A.money(s,"迁居房款",-q.house,id)
    if q.extra>0 then A.money(s,"随行登记",-q.extra,id) end
    for _,row in ipairs(q.staff) do
        if not row.joining then require("Harbor.Workshop").leave(s,row.id) end
    end
    c.registration={id=id,returned=c.houseId,refund=0,at=s.now,total=q.total,staff=q.staff}
    c.home,c.houseId,c.region,c.qualification="单房",id,q.region,false
    A.note(s,"迁居登记完成 · "..q.region.." · 随行 "..q.count.." 人")
    require("Harbor.Day").finish(s,"成功迁居")
    s.ending.destination=q.region
    s.ending.followers=q.count
    s.ending.total=q.total
    return id
end
return P
