local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local O=require("Harbor.Orders")
local View=require("Harbor.CommerceView")
local cp=View.cp
local V={}
local D=require("Harbor.Day")
local E=require("Harbor.Electricity")
local function fee(cents) return ("%.2f CP"):format(cents/100) end
local function hm(minute) return ("%02d:%02d"):format(minute%1440//60,minute%60) end
local function details(u,b)
    u:head("用电明细    "..(b.id or "本期"))
    View.page(u,"powerDetails",b.segments,function(line)
        local when=hm(line.from).."–"..hm(line.untilAt)
        local desc=line.legacyCents and ("待结 "..fee(line.legacyCents)) or
            (line.active and "运行 " or "待机 ")..line.watts.." W    "..line.tariff.." CP/度"
        u:text(when.."    "..line.name.." · "..desc)
        u:text(("%d 分钟    %.4f kWh"):format(line.minutes,line.wattMinutes/60000))
    end,4)
    if (b.brought or 0)>0 then u:text(("上期余数    %.5f CP"):format(b.brought/60000)) end
    if (b.remainder or 0)>0 then u:text(("结转下期    %.5f CP"):format(b.remainder/60000)) end
end
local function preview(u,s,b)
    u:head(("电力局    第%d天    %s    %s"):format(b.at//1440+1,b.id,s.now>=b.dueAt and "逾期" or "待缴"))
    u:text(("%.3f kWh    %s 到期"):format(b.wattMinutes/60000,u.time(b.dueAt)))
    local balance=s.cash*100+(s.cashCents or 0)
    local remain=balance-b.cents
    u:text("应付  "..fee(b.cents).."    可用  "..fee(balance))
    u:text(remain<0 and ("还差  "..fee(-remain).."    补足后再缴") or ("支付后  "..fee(remain)))
    return remain>=0
end
local function nowPower(u,s)
    local meter,total,rows=s.powerBill,0,{}
    if A.power(s) and not s.unpaid then
        -- A just-loaded task has no meter segment yet. A completed task may
        -- have the latest segment but no longer draws its operating wattage.
        local W=require("Harbor.Workshop")
        local running={}
        for _,t in ipairs(s.work) do
            if t.loaded and not t.closed and t.progress<t.minutes and not t.waitPupil and not W.ready(s,t) then
                local r,worker=W.recipe(t),s.staff[t.worker]
                if r.automatic or s.playerTask==t.id or W.on(s,worker) and worker.activeTask==t.id then
                    running[t.station]=r.power and r or "manual"
                end
            end
        end
        for _,p in ipairs(s.places) do
            local active=running[p.id]
            local watts,r=E.watts(s,p,active)
            if watts>0 then
                total=total+watts
                table.insert(rows,r.name.."    "..(active and "运行" or "待机").."  "..watts.." W")
            end
        end
    end
    u:head(("本期用电    %.3f kWh    预计 %s"):format((meter and meter.wattMinutes or 0)/60000,fee(meter and meter.cents or 0)))
    u:text((s.unpaid and "逾期停供" or not A.power(s) and "停电" or total.." W").."    "..hm(C.electricity.issueAt).." 出单    仅确认后付款")
    for _,line in ipairs(rows) do u:text(line) end
    if meter then
        u:button(u.showMeter and "收起本期明细" or "查看本期明细",function() u.showMeter,u.powerDetails=not u.showMeter,1 end)
        if u.showMeter then details(u,meter) end
    end
end
function V.energy(u,s)
    local due=s.powerDue or {}
    local b=E.find(s,u.powerPick) or due[1]
    if b then
        if #due>1 then
            u:text(("共 %d 张未付    合计 %s"):format(#due,fee(E.totals(s))))
            u:button("切换待缴账单",function()
                for i,entry in ipairs(due) do
                    if entry.id==b.id then u.powerPick,u.powerDetails=due[i%#due+1].id,1 break end
                end
            end)
        end
        local enough=preview(u,s,b)
        if enough then
            u:button("缴纳电费    "..fee(b.cents),function()
                u.powerPick,u.powerQuoted=b.id,b.cents
                u:go("powerConfirm")
            end,"primary")
        end
        u:button("稍后处理",function() u.page=table.remove(u.stack) end)
        u:button(u.showInvoice and "收起明细" or "查看明细",function()
            u.showInvoice,u.powerDetails=not u.showInvoice,1
        end)
        if u.showInvoice then details(u,b) end
    else u:head("电力局    暂无待缴账单") end
    nowPower(u,s)
    if s.powerDisputed then u:text("旧电表读数待核实，未重复计费") end
    for i=#s.ledger,1,-1 do
        local e=s.ledger[i]
        if e.kind=="设备用电" then
            u:button("最近已缴    "..cp(-e.delta).."    查看回执",function() u.receiptIndex=i u:go("receipt") end)
            break
        end
    end
end
function V.powerConfirm(u,s)
    local id,expected=u.powerPick,u.powerQuoted
    local b=E.find(s,id)
    if not b or b.cents~=expected then return u:text("账单已变化，请返回后重新核对") end
    if preview(u,s,b) then
        u:button("确认缴费    "..fee(expected),function()
            u.receiptIndex=E.pay(s,id,expected)
            u.powerDetails,u.page,u.message=1,"receipt",nil
        end,"primary")
    end
    u:button("取消并返回",function() u.page=table.remove(u.stack) end)
end


local authorities={["船票"]="管理局",["地税"]="税务所",["地盘费"]="帮派",["合同工资"]="员工",["加班费"]="员工",["设备用电"]="电力局"}
local function billList(s)
    local rows={}
    local function add(at,kind,amount,risk,id,paid)
        rows[#rows+1]={at=at,kind=kind,amount=amount,risk=risk,id=id,paid=paid,issuer=authorities[kind]}
    end
    local day=s.now//1440
    local week=day//7
    local function deadline(when,weekly)
        local due=(weekly and week*7+6 or day)*1440+when
        return due<=s.now and due+(weekly and 10080 or 1440) or due
    end
    add(deadline(C.day.ticketAt),"船票",D.ticket(s)+(s.debt or 0),s.grace and 4 or 3,"票")
    add(deadline(C.day.taxAt,true),"地税",C.costs.tax,4,"税")
    add(deadline(C.day.turfAt,true),"地盘费",C.costs.turf,1,"街")
    for _,w in pairs(s.staff) do
        local due=deadline(C.day.wageAt)
        if w.joined>=due-C.day.wageAt+C.shift.to then due=due+1440 end
        add(due,"合同工资",w.wage,2,w.name)
    end
    for _,b in ipairs(s.bills) do
        if not b.paid then add(b.at,b.extra and "加班费" or "合同工资",b.amount,3,b.id) end
    end
    for _,b in ipairs(s.powerDue or {}) do
        add(b.dueAt,"设备用电",b.cents/100,2,b.id)
    end
    for i,e in ipairs(s.ledger) do
        if authorities[e.kind] then add(e.at,e.kind,-e.delta,0,tostring(e.id),i) end
    end
    return rows
end
local function cycle(u,key,label,values)
    local current=u[key] or values[1]
    u:button(label.."   "..current.."   ›",function()
        for i,v in ipairs(values) do
            if current==v then u[key]=values[i%#values+1] break end
        end
        u.billPage=1
    end)
    return current
end
function V.bills(u,s)
    local payee=cycle(u,"payee","收费方",{"全部","管理局","税务所","帮派","员工","电力局"})
    local status=cycle(u,"billState","状态",{"待缴","已付","全部"})
    local period=cycle(u,"billPeriod","期限",{"不限","今天","本周","已过期"})
    u:button((u.byTime and "时间优先" or "风险优先").." · 切换排序",function() u.byTime=not u.byTime u.billPage=1 end)
    u:button(u.reverse and "反向 · 切换" or "默认顺序 · 切换",function() u.reverse=not u.reverse u.billPage=1 end)
    u:button(u.grouped and "取消收费方分组" or "按收费方分组",function() u.grouped=not u.grouped u.billPage=1 end)
    u:button("清除筛选",function() u.payee,u.billState,u.billPeriod,u.billPage="全部","全部","不限",1 end)
    local function overdue(b)
        return not b.paid and (b.at<s.now or b.kind=="设备用电" and b.at==s.now)
    end
    local rows={}
    for _,b in ipairs(billList(s)) do
        if (payee=="全部" or payee==b.issuer) and (status=="全部" or (b.paid and "已付" or "待缴")==status)
            and (period=="不限" or period=="今天" and b.at//1440==s.now//1440
             or period=="本周" and b.at//10080==s.now//10080 or period=="已过期" and overdue(b)) then
            rows[#rows+1]=b
        end
    end
    local function before(a,b)
        if not u.byTime and a.risk~=b.risk then return a.risk>b.risk end
        if a.at~=b.at then return a.at<b.at end
        return a.id<b.id
    end
    table.sort(rows,function(a,b)
        if u.grouped and a.issuer~=b.issuer then return a.issuer<b.issuer end
        if u.reverse then return before(b,a) end
        return before(a,b)
    end)
    if #rows==0 then u:text("无匹配账单，可清除筛选。") end
    local issuer
    View.page(u,"billPage",rows,function(b)
        if u.grouped and b.issuer~=issuer then issuer=b.issuer u:head(issuer) end
        local statusText=b.paid and "已付" or overdue(b) and "逾期" or "待缴"
        local label=u.time(b.at).."  "..b.kind.."  "..cp(b.amount).."  "..statusText.."  "..b.id
        if b.paid then u:button(label,function() u.receiptIndex=b.paid u:go("receipt") end)
        elseif b.kind=="设备用电" then
            u:button(label,function() u.powerPick,u.powerDetails=b.id,1 u:go("energy") end)
        else u:text(label) end
          if b.kind=="船票" and not b.paid and s.debt then
              local old=s.debtFine and ("上次票款 "..(s.debt-s.debtFine).." + 罚金 "..s.debtFine) or ("上次欠款含罚金 "..s.debt)
              u:text("上次余额不足，已用宽限 · "..old.." + 本次票款 "..D.ticket(s).." CP")
              u:text("到点在缴费提示中合缴 "..cp(b.amount).."，再欠一次将结束本局。")
          end
    end)
end

function V.wallet(u,s)
    u:section("left","我的钱包")
    local total=0
    for _,n in pairs(s.pending) do total=total+n end
    u:text("当前可用 "..cp(A.balance(s)),"amount",cp(A.balance(s)))
    u:text("押金占用 "..cp(s.frozen),"metric",cp(s.frozen))
    u:text("预付托管 "..cp(s.escrow),"metric",cp(s.escrow))
    u:text("另有待领 "..cp(total),"metric",cp(total))
    u:button("电费账单    待缴 "..fee(E.totals(s)),function() u:go("energy") end)
    u:button("账单与筛选",function() u:go("bills") end)
    u:button("查看全部流水",function() u.week,u.ledgerPage=nil,1 u:go("statement") end)
    if s.frozen>0 then u:act("关闭求购并退押金",O.closeAccount) end
    u:section("right","回款列表")
    if total>0 then
        u:head("领取后可用    "..cp(A.balance(s)+total))
        u:act("全部领取   "..cp(total),function(x) A.claim(x) end)
        View.page(u,"claimPage",A.keys(s.pending),function(id)
            local info=s.payouts and s.payouts[id]
            local desc=info and info.item and A.goods[info.item].name.." × "..info.n or ""
            u:act("领取 "..id.."   "..desc.."   +"..cp(s.pending[id]),function(x) A.claim(x,id) end)
        end,4)
    else
        u:head("暂无待领货款")
        u:text("寄售和订单的款项在验收后列入这里。领取前不会计入可用余额。")
        u:button("查看履约进度    ›",function() u:go("orders") end)
    end
    u:section("left","我的钱包")
    u:head("按实收实付统计")
    local weeks={}
    for week=s.now//10080+1,1,-1 do weeks[#weeks+1]=week end
    View.page(u,"weeksPage",weeks,function(week)
        local summary=s.weekly and s.weekly[week]
        local income,expense=A.report(s,week)
        local balance=A.round((income-expense)*100)/100
        u:button("第 "..week.." 周   实收 +"..View.amount(income).."  支出 −"..View.amount(expense)..
            "  结余 "..cp(balance)..(summary and "   周末待领 "..cp(summary.pending) or ""),
            function() u.week,u.ledgerPage=week,1 u:go("statement") end)
    end,4)
end
function V.statement(u,s)
    u:head(u.week and "第 "..u.week.." 周 · 实收实付" or "全部资金变动")
    local rows={}
    for i=#s.ledger,1,-1 do
        local e=s.ledger[i]
        if not u.week or e.report and e.at//10080+1==u.week then rows[#rows+1]=i end
    end
    if #rows==0 then return u:text("暂无记录") end
    View.page(u,"ledgerPage",rows,function(i)
        local e=s.ledger[i]
        u:button(u.time(e.at).."   "..e.kind.."  "..(e.delta>0 and "+" or "")..cp(e.delta).."   "..tostring(e.id),
            function() u.receiptIndex=i u:go("receipt") end)
    end)
    if s.opening and s.opening.rules==4 then require("Harbor.ShutterPanel").math(u,s) end
end
function V.receipt(u,s)
    local e=s.ledger[u.receiptIndex]
    if not e then return u:text("该笔流水不在本局") end
    local info=e.details or {}
    u:head(e.kind.."   "..cp(e.delta).."    "..tostring(e.id))
    u:text(u.time(e.at).."   可用余额 "..cp(e.balance)..(e.report and "" or "   占用变动，不计收支"))
    if e.energy then
        u:head("已缴电费    "..fee(e.cents))
        details(u,e.energy)
    end
    if e.watts then u:text("用电 "..e.watts.." W    截止 "..u.time(e.untilAt or e.at)) end
    if info.channel then u:text("交易对象 · "..View.channel(info.channel)) end
    if info.item then u:text((info.itemName or A.goods[info.item].name).." × "..info.n..(info.price and "  @ "..cp(info.price) or "")) end
    if info.proxy then u:text("经手人 · "..C.candidates[info.proxy].name) end
    if info.packed then u:text("当时入包 "..info.packed.." 件    留在街面 "..info.floor.." 件") end
    for _,line in ipairs(info.lines or {}) do u:text(View.line(line)) end
    if info.gross then u:text("合同或销售总额 "..cp(info.gross)) end
    if info.first then u:text("已发首款 "..cp(info.first)) end
    if e.fee or info.fee then u:text("佣金与费用 "..cp(e.fee or info.fee).."   损失 "..cp(info.loss or 0).."   已计入") end
    if info.escrow then u:text("已从预付托管扣除") end
    if info.order then u:button("查看合同 "..info.order,function() u:go("orders",info.order) end) end
    if info.stall then u:button("查看摊位 "..info.stall,function() u.stallId=info.stall u:go("stall") end) end
end
return V
