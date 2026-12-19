local A=require("Harbor.Accounts")
local M=require("Harbor.Market")
local O=require("Harbor.Orders")
local W=require("Harbor.Workshop")
local C=require("Harbor.Config")
local People=require("Harbor.People")
local Production=require("Harbor.Production")
local Opening=require("Harbor.Opening")
local Shutter=require("Harbor.Shutter")
local Fitout=require("Harbor.Fitout")
local D={}
local H,K=C.day,C.costs
local Plan=require("Harbor.OpeningPlan")
function D.ticket(s)
    if s.opening and s.opening.rules==4 then return Plan.ticket end
    return K.ticket
end
function D.fine(s)
    if s.opening and s.opening.rules==4 then return Plan.fine end
    return K.fine
end
function D.new(mode)
    local s=A.new()
    M.init(s)
    W.init(s)
    if mode=="opening" then
        for _,r in ipairs(C.recipes) do
            if r.power then s.stations[r.id].on=false end
        end
    end
    People.init(s,mode)
    s.battery,s.oil=C.light.battery,0
    return s
end
function D.stop(s) return s.ending or s.game or s.queue[1] end
function D.finish(s,outcome)
    if s.ending then return end
    s.ending={outcome=outcome,at=s.now,cash=s.cash,days=A.day(s),id=A.id(s,"结算")}
    s.sleepUntil,s.skipTo=nil,nil
end
function D.win(s)
    assert(s.mode~="move","本局请完成迁居")
    assert(not D.stop(s) and s.cash>=C.goal,"可用存款尚未达标或有待处理事项")
    D.finish(s,"存款达标")
end
local function enqueue(s,kind,text,amount,deadline)
    local q={id=A.id(s,"事件"),kind=kind,text=text,amount=amount,deadline=deadline}
    if deadline then
        if not s.ignored[kind] then
            table.insert(s.events,q)
            table.sort(s.events,function(a,b)
                if a.deadline==b.deadline then return tonumber(a.id:match("%d+$"))<tonumber(b.id:match("%d+$")) end
                return a.deadline<b.deadline
            end)
        else
            s.dismissed=(s.dismissed or 0)+1
            return
        end
    else table.insert(s.queue,q) end
    A.note(s,text)
end
local function automatic(s)
    while not s.ending and s.queue[1] and s.queue[1].kind=="wage" do
        table.remove(s.queue,1)
        for _,i in ipairs(A.keys(s.staff)) do D.settleShift(s,i) end
    end
end
function D.decide(s,id,action)
    assert(not s.ending,"本局已结算")
    local q=s.queue[1]
    assert(q and q.id==id,"该事件已经处理")
    if q.kind=="ticket" then
        assert(math.type(D.fine(s))=="integer" and D.fine(s)>=0,"未配置有效的船票罚金，账单已保留")
        if action=="pay" then
            A.money(s,"船票",-q.amount,id)
            s.debt,s.debtFine=nil,nil
        else
            assert(s.cash<q.amount,"余额充足，请缴费")
            if s.grace then D.finish(s,"再次欠票") else
                s.debt=D.ticket(s)+D.fine(s)
                s.debtFine=D.fine(s)
                s.grace=true
                A.note(s,"获得一次宽限，明日 18:00 合缴 "..(s.debt+D.ticket(s)).." CP")
            end
        end
        -- Ticket confirmation has priority at the same hour. The clock is
        -- paused while the decision is pending, so this is still the due time.
        if not s.ending then
            Production.settlePower(s)
            if s.opening then
                s.opening.ticketDay=A.day(s)
                Opening.settle(s)
            end
        end
    elseif q.kind=="meal" then
        if action=="eat" then
            for _,k in ipairs({"Food","CleanWater"}) do
                if not Opening.meal(s)[k] and Opening.portion(s,k) then Opening.eat(s,k,nil,nil,true) end
            end
        end
        local m=Opening.meal(s)
        if not m.Food or not m.CleanWater then A.note(s,"吃喝还未补全 · 本人做工变慢") end
    elseif q.kind=="alarm" then
        assert(action=="ack","请确认避险")
        if s.playerTask then W.takeover(s) end
    elseif q.kind=="tax" then
        if s.cash<q.amount then D.finish(s,"单房地税不足")
        else A.money(s,"地税",-q.amount,id) end
    elseif q.kind=="turf" then
        if action=="pay" then A.money(s,"地盘费",-q.amount,id)
        else
            s.trust=s.trust-2
            enqueue(s,"visit","街坊上门交涉 · 可托人说情或自行解释",0,s.now+120)
        end
    else
        local help=action=="help"
        local ok,why=People.response(s,q.contact or 7,1)
        ok=help and (ok or s.trust+q.personality>=1)
        s.trust=s.trust+(help and 1 or -1)
        People.record(s,q.contact or 7,help and "共同应对" or "独自应对",help and 1 or -1,id)
        if ok then
            if q.kind=="raid" and s.lateShipment then s.lateShipment=math.max(s.now+1,s.lateShipment-30) end
            if q.kind=="conflict" then s.passage=true end
            if q.kind=="tide" then s.relief=true end
        end
        A.note(s,ok and "街坊愿意协助" or (help and why or "自行应对，维持当前路线"))
    end
    table.remove(s.queue,1)
    automatic(s)
    W.nextPortion(s)
end
function D.minor(s,id,action)
    for i,q in ipairs(s.events) do
        if q.id==id then
            if action=="ignore" then s.ignored[q.kind]=true
            else
                local ok=s.trust+A.draw(s,5)>=2
                s.trust=s.trust+(ok and 2 or 1)
                A.note(s,ok and "交涉成功，街坊关系好转" or "对方仍然存疑")
            end
            table.remove(s.events,i)
            return
        end
    end
    error("来客已离开")
end
function D.payWages(s,i)
    local w=s.staff[i]
    for _,b in ipairs(s.bills) do
        if b.contract==w.contract and not b.paid and s.cash>=b.amount then
            A.money(s,b.extra and "加班费" or "合同工资",-b.amount,b.id)
            b.paid=true
            w.debt=w.debt-b.amount
        end
    end
    w.suspended=w.debt>=w.wage*C.shift.arrears
end
function D.settleShift(s,i)
    local w=s.staff[i]
    local day=A.day(s)
    local start=(day-1)*1440
    if w.billed==day or w.joined>=start+C.shift.to or s.now<=start+C.shift.from then return end
    local function bill(amount,extra)
        table.insert(s.bills,{contract=w.contract,id=A.id(s,"薪"),at=s.now,amount=amount,extra=extra})
        w.debt=w.debt+amount
    end
    bill(w.wage,false)
    if w.extra==day and W.extraPay(s,w)>0 then bill(W.extraPay(s,w),true) end
    w.billed=day
    D.payWages(s,i)
    if w.debt>0 then A.note(s,w.name.." 尚欠 "..w.debt.." CP") end
end
function D.depart(s,i)
    D.settleShift(s,i)
    W.leave(s,i)
end
local function eventDef(id)
    for _,e in ipairs(C.events) do if e.id==id then return e end end
    error("未知地区事件")
end
function D.trigger(s,id,source)
    assert(not s.ending,"已经结算")
    local def=eventDef(id)
    s.hazards=s.hazards or {}
    assert(not s.hazards[id],"事件正在生效")
    local owner=source or "schedule"
    local h={start=s.now,stage=def.stage,source=owner,phase=1}
    s.hazards[id]=h
    local advice
    if id=="raid" then
        local eta=s.now+(C.market.restockAt-s.now%1440)%1440
        if eta<=s.now+def.stage then s.lateShipment=s.now+def.stage end
        advice="商行到货可能延迟，可到街贩另购"
    elseif id=="conflict" then
        s.conflict=true
        advice="线上与黑市暂停，争取通行后可在订单内改道"
    else
        advice="高峰前请备足原水和净水"
    end
    enqueue(s,id,def.name.." · "..advice)
    local q=s.queue[#s.queue]
    h.id=q.id
    q.personality=A.draw(s,5)-3
    q.contact=id=="tide" and 7 or id=="raid" and 6 or 8
    return h.id
end
function D.endEvent(s,id,source)
    local h=s.hazards and s.hazards[id]
    assert(h and (not source or source==h.source),"事件未生效或来源不同")
    if id=="raid" and s.lateShipment then
        if s.lateShipment>s.now and h.start+(C.market.restockAt-h.start%1440)%1440<=s.now then M.restock(s,true) end
        s.lateShipment=nil
    elseif id=="tide" then s.tide,s.relief=nil,nil
    elseif id=="conflict" then s.conflict,s.passage=nil,nil end
    for i=#s.queue,1,-1 do if s.queue[i].id==h.id then table.remove(s.queue,i) end end
    s.hazards[id]=nil
    A.note(s,id=="tide" and not source and "海潮解除 · 恢复常规补给" or (eventDef(id).name.." 已结束 · 渠道与供给恢复"))
end
function D.conditions(s)
    local labels={}
    local h=s.hazards or {}
    if h.tide then labels[#labels+1]=({"海潮预警","海潮高峰","海潮回落"})[h.tide.phase] end
    if h.raid then labels[#labels+1]="异兽袭击 · 补货受阻" end
    if h.conflict then labels[#labels+1]="街区冲突 · 渠道受限" end
    return table.concat(labels,"    ")
end
local function incidents(s)
    local changed=false
    s.hazards=s.hazards or {}
    for _,e in ipairs(C.events) do
        if s.now==(e.day-1)*1440+e.at and not s.hazards[e.id] and not s.disableIncidents then
            D.trigger(s,e.id)
            changed=true
        end
        local h=s.hazards[e.id]
        if h then
            local t=s.now-h.start
            if e.id=="tide" and t==h.stage then
                s.tide,h.phase=s.relief and 1 or 2,2
                A.note(s,"海潮高峰 · 净水需求增加")
                changed=true
            elseif e.id=="tide" and t==2*h.stage then
                s.tide,h.phase=1,3
                A.note(s,"海潮正在回落")
                changed=true
            elseif t>=(e.id=="tide" and 3 or 1)*h.stage or (e.id=="raid" and s.now==s.lateShipment) then
                if e.id=="raid" and s.lateShipment==s.now then M.restock(s) end
                D.endEvent(s,e.id)
                changed=true
            end
        end
    end
    for i=#s.events,1,-1 do
        if s.events[i].deadline<=s.now then
            table.remove(s.events,i)
            s.trust=s.trust-1
        end
    end
    return changed
end
function D.sleep(s)
    assert(not s.playerTask and not s.carry and not D.stop(s),"请先结束手头工作")
    local t=s.now%1440
    local early=s.opening and s.opening.rules==4 and s.opening.ticketDay==A.day(s)
    assert(early or not A.between(t,H.powerOn,H.powerOff),"交完今天的船票后可以休息")
    s.sleepUntil=s.now+(H.powerOn-t)%1440
end
-- Work over [now,now+1) uses the power and shift state at the start of the minute.
function D.minute(s,minute,atStall,bag,world)
    assert(minute==s.now+1 and not D.stop(s),"时间边界错误")
    local busy=W.tick(s,world)
    Production.burn(s)
    s.now=minute
    local t,day=minute%1440,A.day(s)
    W.spoilage(s,A.expire(s,bag))
    Fitout.minute(s)
    if s.opening and s.opening.rules==4 then require("Harbor.Fishery").tick(s) end
    if s.opening and Opening.alarmMinute(s)=="alarm" then
        if s.opening.rules==4 and not s.opening.window.open then
            A.note(s,"辐射兽警报 · 已闭窗，留在屋内避险")
        else
            enqueue(s,"alarm",s.opening.window.open and "辐射兽警报 · 请马上放下木盖板" or "辐射兽警报 · 保持闭窗")
        end
    end
    local shock=incidents(s)
    if t==C.market.restockAt or s.lateShipment==minute then
        M.restock(s)
        shock=true
    end
    O.tick(s,world)
    People.tick(s,world)
    if shock or minute%C.market.period==0 then
        M.tick(s)
        O.liquidity(s)
    end
    local waiting=s.opening and s.opening.window.request
    if s.opening then
        if s.commission then Opening.repairMinute(s) end
        Shutter.tick(s,atStall)
    end
    if minute%C.market.visit==0 then
        M.visit(s,atStall and not s.playerTask and not s.sleepUntil,function(w,i)
            return W.on(s,w) and w.serving and not busy[i] and not w.busy and (w.main=="stall" or w.second=="stall")
        end)
    end
    if t==C.visitors.at and not s.disableIncidents and (not s.opening or s.opening.released) then
        enqueue(s,"visit","码头街坊来访 · 在手环消息中答复",0,s.now+C.visitors.duration)
    end
    if t==H.wageAt or t==H.ticketAt or day%7==0 and (t==H.taxAt or t==H.turfAt) then
        -- Automatic market proceeds have settled. Unclaimed payouts remain separate.
        -- Snapshot the order now so answering a prompt never reschedules today's fees.
        local due={}
        for index,kind in ipairs({"wage","ticket","tax","turf"}) do
            if t==H[kind.."At"] and (index<=2 or day%7==0) then
                due[#due+1]={kind=kind,priority=C.priority[kind],index=index}
            end
        end
        table.sort(due,function(a,b)
            if a.priority==b.priority then return a.index<b.index end
            return a.priority<b.priority
        end)
        for _,event in ipairs(due) do
            local kind=event.kind
            if kind=="wage" then table.insert(s.queue,{kind="wage"})
            elseif kind=="ticket" then
                local total=D.ticket(s)+(s.debt or 0)
                local text="当日船票 "..D.ticket(s)
                if s.debt then
                    local fine=s.debtFine
                    text=text..(fine and (" + 欠票 "..(s.debt-fine).." + 罚金 "..fine)
                        or (" + 旧欠含罚金 "..s.debt))
                end
                if math.type(D.fine(s))~="integer" or D.fine(s)<0 then
                    text=text.." · 未配置有效的船票罚金，账单已保留"
                end
                enqueue(s,"ticket",text,total)
            elseif kind=="tax" then enqueue(s,"tax","单房地税",K.tax)
            else enqueue(s,"turf","本周地盘费",K.turf) end
        end
        automatic(s)
    end
    if t~=H.ticketAt then Production.settlePower(s) end
    if s.lamp==minute and not A.power(s) then A.note(s,"灯已熄灭 · 手工暂停，可补油或就寝") end
    if s.commission and s.commission.pickup==minute then A.note(s,s.opening and "客户已到窗口，等待取货" or "客户已到维修台，等待取货") end
    if t==H.powerOff then
        s.visitor=s.permit and not s.conflict
        s.visitUntil=minute+K.visit
        if s.visitor then A.note(s,"夜间收购商上门 · 手环联系人可处理","contacts") end
    end
    if t==H.powerOn then
        s.lamp,s.light=nil,nil
        local slept=s.sleepUntil==minute
        if slept then
            s.sleepUntil,s.tired,s.fatigue,s.stress=nil,false,0,math.max(0,s.stress-H.stress)
            s.wakes=s.wakes+1
            s.wake=minute
            if s.opening and s.opening.fitout then s.opening.fitout.spent=0 end
            A.note(s,s.unpaid and "电费逾期 · 手环查看待缴账单" or "早安 · 工坊恢复供电")
        else
            s.tired=true
            s.stress,s.fatigue=s.stress+H.stress,s.fatigue+H.fatigue
            A.note(s,"整夜未睡 · 本人劳动与交易受影响")
        end
        if s.opening then Opening.wake(s,not slept) end
    end
    if s.opening then
        local o=s.opening
        local request=o.window.request
        local newRequest=request and (not waiting or request.id~=waiting.id)
        if s.queue[1] or t==H.powerOff or newRequest or o.window.streetStop==s.now or
            (o.waitJob and (o.waitJob~=s.playerTask or not s.skipTo)) then s.skipTo,o.waitJob=nil,nil end
    end
    if s.skipTo and minute>=s.skipTo then s.skipTo=nil end
    if not s.skipTo then
        Fitout.interrupt(s)
        if s.opening and s.opening.fishing then s.opening.fishing.untilAt=nil end
    end
    W.nextPortion(s)
end
return D
