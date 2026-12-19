local Cast=require("Harbor.Cast")
-- The contract is local to the save. Production, sales, reputation and time all
-- come from the ordinary simulation, including when the guide is switched off.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local P=require("Harbor.People")
local W=require("Harbor.Workshop")
local Plan=require("Harbor.TidePlan")
local J={}
local H=C.day
local function room(s,k) return A.count(s,k,"room") end
local function clock(t) return ("%02d:%02d"):format(t//60%24,t%60) end
J.clock=clock
J.npc="npc"..Plan.neighbor
J.name=P.name(Plan.neighbor)
function J.start(s,kit)
    local pick=assert(Plan.kits[kit],"请选择一份旧行当")
    assert(not s.lane,"开局物资已领取")
    A.add(s,pick.item,pick.n)
    s.lane={kit=kit,host=Plan.neighbor,days={},delivered=0,earned=0,lastLedger=0}
    local p=P.person(s,Plan.neighbor)
    p.x,p.y,p.action=2,3,"等你回话"
    A.note(s,"街口的"..J.name.."正朝你招手。按 T 看路线，E 与她交谈。")
end
local function day(s)
    local n=A.day(s)
    return n,Plan.days[n],s.lane.days[n]
end
-- Track actual units sold, including sales made outside the guided panels.
local function sold(j,item,n,income,at)
    local b=j.batch
    if not b or item~=b.item then return end
    local used=math.min(n,b.left)
    b.left=b.left-used
    b.take=b.take+math.floor(income*used/n)
    if b.left==0 then
        b.at=at
        j.last=b
        j.rounds=(j.rounds or 0)+1
        j.batch=nil
    end
end
function J.observe(s)
    local j=s.lane
    if not j or s.ending then return end
    local today=A.day(s)
    for i=j.lastLedger+1,#s.ledger do
        local e=s.ledger[i]
        if e.kind=="当面交易" and e.details then
            j.traded=true
            for _,line in ipairs(e.details.lines) do
                if not line.buy then sold(j,line.item,line.n,line.price*line.n,e.at) end
            end
        end
        if e.kind=="摆摊" and e.details and e.delta>0 then
            j.sold=(j.sold or 0)+e.details.n
            j.stallIncome=(j.stallIncome or 0)+e.delta
            sold(j,e.details.item,e.details.n,e.delta,e.at)
        end
        if e.kind=="船票" then j.paid=e.at end
    end
    j.lastLedger=#s.ledger
    if j.today~=today then
        j.today,j.opening=today,A.balance(s)
    end
    for i,d in ipairs(Plan.days) do
        local row=j.days[i]
        if not row and i==today then
            row={state="offer"}
            j.days[i]=row
            if i>1 then A.note(s,J.name.."留了话 · "..d.title.."    按 T 查看") end
        end
        if row and (row.state=="open" or row.state=="offer") and s.now>=(i-1)*1440+H.ticketAt then
            if row.state=="open" then
                P.record(s,Plan.neighbor,"错过约定 · "..d.title,-1,"潮巷/"..i,nil,true)
                row.state="late"
                A.note(s,"船铃响了，"..J.name.."另找了人。货仍归你，明天还能接她的活。")
            else row.state="missed" end
        end
    end
    local r=j.days[today]
    local p=P.person(s,Plan.neighbor)
    p.action=r and ((r.state=="offer" and "有事相托") or (r.state=="open" and "等你交货")) or "街坊"
end
function J.answer(s,accept)
    local n,d,r=day(s)
    assert(d and r.state=="offer" and A.open(s) and s.now%1440<H.ticketAt,"这趟活已经有人接了")
    if n==1 then A.add(s,"Minnow",accept and Plan.gift or Plan.noPromise) end
    r.state=accept and "open" or "passed"
    P.person(s,Plan.neighbor).met=true
    A.note(s,accept and ("已约好 · "..clock(H.ticketAt).." 前给"..J.name..A.goods[d.item].name.." × "..d.n)
        or "今天就做自己的生意，明早再问问街坊。")
end
function J.deliver(s)
    local n,d,r=day(s)
    assert(d and r.state=="open" and A.open(s) and s.now%1440<H.ticketAt,"约定已经结束")
    A.move(s,d.item,d.n,"room",nil)
    local receipt="潮巷/"..n
    A.money(s,"街坊交货",d.reward,receipt,true,{item=d.item,n=d.n,net=d.reward})
    P.record(s,Plan.neighbor,d.title,Plan.trust,receipt,nil,true)
    r.state,r.at="done",s.now
    s.lane.delivered=s.lane.delivered+1
    s.lane.earned=s.lane.earned+d.reward
    A.note(s,J.name.."收货 · "..d.reward.." CP 到账。"..d.thanks)
end
function J.shelf(s,item)
    for _,l in ipairs(s.stalls) do
        if l.active and l.left>0 and (not item or l.item==item) and not l.keeper and not l.consign and not l.lease then return l end
    end
end
local function step(id,title,hint,target)
    return {id=id,title=title,hint=hint,target=target}
end
local function shortage(s,recipe,batches)
    local missing={}
    for k,units in pairs(recipe.input) do
        local need=units*batches-room(s,k)
        if need>0 then missing[k]=need end
    end
    if recipe.cartridge and recipe.life and batches>0 then
        local remaining=s.stations[recipe.id].life or 0
        local changes=math.ceil((batches*recipe.minutes-remaining)/recipe.life)
        local lack=changes-room(s,recipe.cartridge)
        if lack>0 then missing[recipe.cartridge]=lack end
    end
    return missing
end
function J.reserve(s)
    local t=s.now%1440
    local amount=C.costs.ticket+(s.debt or 0)
    if A.day(s)%7==0 then
        if t<H.taxAt then amount=amount+C.costs.tax end
        if t<H.turfAt then amount=amount+C.costs.turf end
    end
    return amount
end
function J.plan(s,d,n)
    local recipe=A.recipes[d.station]
    local units=recipe.output[d.item]*n
    local make=math.max(0,math.ceil((units-room(s,d.item))/recipe.output[d.item]))
    local buy=shortage(s,recipe,make)
    local cost=0
    for k,count in pairs(buy) do cost=cost+count*A.goods[k].ask end
    return {item=d.item,station=d.station,hint=d.hint,left=units,goal=units,take=0},
        {cost=cost,minutes=recipe.minutes*make,income=units*A.goods[d.item].bid}
end
local function production(s,d,wanted)
    local id,item=d.station,d.item
    local machine=W.place(s,id)
    local recipe=A.recipes[id]
    if machine.stowed then return step("layout","先放回"..machine.name,"按 B 选设备与格位，留出操作位。") end
    if A.count(s,item,"buffer"..id)>0 then
        return step("collect","收回"..A.goods[item].name,"成品在出料格。到设备旁收回仓库。",id)
    end
    local t
    for _,job in ipairs(s.work) do
        if job.station==id and not job.closed then t=job break end
    end
    local batches=math.ceil(wanted/(recipe.output[item] or 1))
    local missing=shortage(s,recipe,batches)
    if t and (t.loaded or t.supplying or t.picked or t.staged or not next(missing)) then
        local q=step("finish",machine.name.." · 还剩 "..t.left.." 份",t.blocked or "生产中，按 T 等这一批做完。",id)
        q.job=t
        return q
    end
    if next(missing) then
        local need={}
        for _,k in ipairs(A.keys(missing)) do need[#need+1]=A.goods[k].name.." × "..missing[k] end
        local q=step("supply","向"..Cast.merchant.."补料","还差"..table.concat(need,"、").."。采购后回"..machine.name.."。","shop")
        q.buy=missing
        return q
    end
    local q=step("make",machine.name.." · 做 "..batches.." 份",d.hint,id)
    q.qty=batches
    return q
end
function J.task(s)
    local j=s.lane
    local n,d,r=day(s)
    local time=s.now%1440
    if s.mode~="move" and s.cash>=C.goal and not j.batch then
        return step("end","存款已经够了","按 T 核对存款，选择何时结束经营。")
    end
    if not A.power(s) then return step("sleep","回床边睡一觉","停电了。睡到恢复供电，醒来自动存档。","bed") end
    if time<H.open then return step("morning","天亮了 · 准备开街",d and d.title.."。可以先开工，按 T 等开市。" or "趁早做货。按 T 等街坊出门。") end
    local b=j.batch
    if time>=H.ticketAt and not b then
        return step("night",s.debt and "明天要补缴船票" or "收摊前算一笔账","可以继续经营。按 T 看夜账，等停电后睡觉。")
    end
    if r and r.state=="offer" then
        return step("meet","找"..J.name.." · "..d.title,n==1 and "WASD 走到街口，按 E 交谈。T 可带路。" or "开市了，去街口问问今天缺什么。",J.npc)
    end
    if n==1 and not j.traded and not j.kept and not j.sold and not next(s.reports) then
        return step("trade","去商行看鲜鱼报价","红棚是商行。现卖换钱，也能留鱼加工。","shop")
    end
    if r and r.state=="open" then
        local have=room(s,d.item)
        if have>=d.n then
            return step("deliver","给"..J.name.."送"..A.goods[d.item].name,clock(H.ticketAt).." 前当面交 "..d.n.." 份，实收 "..d.reward.." CP。",J.npc)
        end
        local extra=n==1 and not j.sold and not J.shelf(s) and Plan.extraPortions or 0
        if room(s,"Minnow")<d.n-have+extra then extra=0 end
        return production(s,d,d.n-have+extra)
    end
    if b then
        local l=J.shelf(s,b.item)
        if l then return step("watch","守摊 · "..A.goods[b.item].name.."还差 "..b.left.." 件","按 T 等客、调价。常规操作可撤回余货。","stall") end
        local need=b.left-room(s,b.item)
        if need>0 then return production(s,b,need) end
        if b.stall then return step("list","把这批货摆上摊","定价越高，周转越慢。可随时改变计划。","stall") end
        return step("cash","找"..Cast.merchant.."卖出 "..b.left.." 件","按收购价换现钱，或改到门口自己报价。","shop")
    end
    if not j.sold and n<=#Plan.days and not j.skipStall then
        local l=J.shelf(s)
        if l then return step("watch","守摊等第一位买家","留在摊位旁，按 T 等客。无人问津可降价。","stall") end
        if room(s,"Food")>0 then return step("list","到门口摆一份盐渍鱼","走到青白棚下，按 E 选售价。上架后要守摊。","stall") end
        return production(s,Plan.days[1],1)
    end
    if s.mode=="move" and s.cash>=P.rules.price then return step("end","准备迁居","先结清账单。按 T 核对资格、随行和登记。") end
    if n==2 and not next(s.staff) and not j.solo then
        return step("hire","要不要找个帮手？","街口能看合同。按 T 也可选择自己经营。","hire")
    end
    return step("run",j.last and j.last.at and j.last.at//1440==s.now//1440 and "这批卖完了 · "..j.last.take.." CP" or
        n==1 and j.sold and "第一笔摊款到了" or "经营自己的铺子",
        "留 "..J.reserve(s).." CP 付"..(n%7==0 and "船票和周费" or "船票").."。按 T 计划下一批。")
end
function J.wait(s,at)
    assert(at>s.now and not s.sleepUntil and not s.game and not s.carry,"现在无法等候")
    local t=s.now//1440*1440
    -- End a wait at the first deadline, including the two weekly bills.
    local function boundary(v)
        local stamp=t+v
        if stamp>s.now and stamp<at then at=stamp end
    end
    for _,v in ipairs({H.open,H.ticketAt,H.powerOff}) do boundary(v) end
    if next(s.staff) then boundary(H.wageAt) end
    if A.day(s)%7==0 then boundary(H.taxAt) boundary(H.turfAt) end
    for _,e in ipairs(C.events) do if e.day==A.day(s) then boundary(e.at) end end
    s.skipTo=at
end
return J
