-- Metered minutes, issued invoices, and wallet receipts are separate lifetimes.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local E={}
local cfg=C.electricity

local function cash(s) return s.cash*100+(s.cashCents or 0) end
function E.totals(s)
    local due=0
    for _,b in ipairs(s.powerDue or {}) do due=due+b.cents end
    return due,s.powerBill and s.powerBill.cents or 0
end

function E.find(s,id)
    for _,b in ipairs(s.powerDue or {}) do if b.id==id then return b end end
end

-- A credit or a new hour cannot reconnect a suspended workshop. Only a
-- successful payment (or a rule change) clears the overdue reason.
local function refresh(s)
    local overdue=0
    for _,b in ipairs(s.powerDue or {}) do
        if s.now>=b.dueAt then
            overdue=overdue+b.cents
            if not b.reminded then
                b.reminded=true
                A.note(s,("电费 %.2f CP 到期 · 手环查看账单"):format(b.cents/100),"energy",b.id)
            end
        end
    end
    s.unpaid=cfg.suspendOverdue and overdue>0 or false
end

local function issue(s,b,legacy)
    s.powerBill=nil
    if b.cents==0 then return end
    local nextDue=(cfg.dueAt-s.now)%1440
    b.id,b.issuer,b.payer=A.id(s,"电"),"电力局","self"
    b.at,b.untilAt,b.state=s.now,b.last+1,"due"
    b.dueAt=legacy and s.now or s.now+(nextDue==0 and 1440 or nextDue)
    b.remainder=s.powerCarry or 0
    s.powerDue=s.powerDue or {}
    table.insert(s.powerDue,b)
    A.note(s,("收到电费账单 %.2f CP · H 查看，尚未扣款"):format(b.cents/100),"energy",b.id)
end

function E.boundary(s)
    if s.now%1440==cfg.issueAt and s.powerClosedAt~=s.now then
        s.powerClosedAt=s.now
        if s.powerBill then issue(s,s.powerBill) end
    end
    if s.powerDue and #s.powerDue>0 then refresh(s) end
end

-- Legacy hourly receipts are already paid. The saved open interval is the
-- sole bridge to the first new invoice. Never recreate energy from history.
function E.restore(s)
    local b=s.powerBill
    if b and not b.segments then
        local overlap=not (b.from and b.last and b.minutes and b.wattMinutes and b.cents)
        for _,e in ipairs(s.ledger) do
            if e.kind=="设备用电" and (not e.untilAt or not b.from or e.untilAt>b.from) then overlap=true end
        end
        if overlap then
            s.powerDisputed,s.powerBill=b,nil
            A.note(s,"旧电表与已付记录无法核对 · 这段读数已保留，不重复收费","energy")
        else
            b.segments={{name="旧档未结",from=b.from,untilAt=b.last+1,minutes=b.minutes,
                wattMinutes=b.wattMinutes,legacyCents=b.cents}}
            if b.overdue then issue(s,b,true) end
        end
    end
    if s.unpaid or s.powerDue then refresh(s) end
    s.stillNeededCents=nil
end

local function record(b,station,r,at,watts,active)
    local line
    for i=#b.segments,1,-1 do
        local row=b.segments[i]
        if row.station==station then
            if row.untilAt==at and row.watts==watts and row.active==active and row.tariff==cfg.cpPerKwh then line=row end
            break
        end
    end
    if not line then
        line={station=station,name=r.name,from=at,watts=watts,tariff=cfg.cpPerKwh,
            active=active,minutes=0,wattMinutes=0}
        table.insert(b.segments,line)
    end
    line.untilAt,line.minutes,line.wattMinutes=at+1,line.minutes+1,line.wattMinutes+watts
end

-- The panel and the meter use one conversion for running and idle demand.
function E.watts(s,p,run)
    local m=s.stations[p.id]
    local r=type(run)=="table" and run or A.recipes[p.id]
    if not m or not m.on or p.stowed or not r or not r.power or run=="manual" then return 0 end
    return run and (r.watts or cfg.watts) or (r.standbyWatts or cfg.standbyWatts),r
end

-- Each minute contributes integer watt-minutes times CP/kWh. 600 units
-- equal a cent. Fractions are carried across rate changes and day boundaries.
function E.meter(s,running)
    if s.unpaid or not A.power(s) then return end
    local b=s.powerBill
    if b and b.last==s.now then return end
    local total=0
    for _,p in ipairs(s.places) do
        local run=running[p.id]
        local watts,r=E.watts(s,p,run)
        if watts>0 then
            b=b or {from=s.now,minutes=0,wattMinutes=0,cents=0,brought=s.powerCarry or 0,segments={}}
            record(b,p.id,r,s.now,watts,not not run)
            total=total+watts
        end
    end
    if total==0 then return end
    local units=(s.powerCarry or 0)+total*cfg.cpPerKwh
    s.powerCarry=units%600
    b.last,b.minutes,b.wattMinutes=s.now,b.minutes+1,b.wattMinutes+total
    b.cents=b.cents+units//600
    s.powerBill=b
end

function E.pay(s,id,expected)
    assert(type(id)=="string","请重新打开待缴账单")
    local ok,receipt=A.commit(s,"pay-power/"..id,function(x)
        assert(not x.queue[1] and not x.ending,"请先处理到期事件")
        local b=assert(E.find(x,id),"账单状态已变化，请重新查看")
        assert(b.state=="due" and b.cents==expected and math.type(expected)=="integer" and expected>0,
            "金额已变化，请重新核对电费")
        local remaining=cash(x)-expected
        assert(remaining>=0,("还差 %.2f CP，账单保留"):format(-remaining/100))
        x.cash,x.cashCents=remaining//100,remaining%100
        b.state,b.paidAt="paid",x.now
        for i,row in ipairs(x.powerDue) do if row==b then table.remove(x.powerDue,i) break end end
        table.insert(x.ledger,{id=id,at=x.now,kind="设备用电",report=true,delta=-expected/100,balance=remaining/100,
            cents=expected,watts=A.round(b.wattMinutes/b.minutes),minutes=b.minutes,wattMinutes=b.wattMinutes,
            from=b.from,untilAt=b.untilAt,energy=b})
        refresh(x)
        A.note(x,("已缴电费 %.2f CP · %s"):format(expected/100,id),"statement",id)
        return #x.ledger
    end)
    assert(ok,receipt)
    return receipt
end
return E
