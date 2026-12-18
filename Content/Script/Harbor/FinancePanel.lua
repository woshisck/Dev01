local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local O=require("Harbor.Orders")
local View=require("Harbor.CommerceView")
local cp=View.cp
local V={}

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
    add(deadline(C.day.ticketAt),"船票",C.costs.ticket+(s.debt or 0),s.grace and 4 or 3,"票")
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
    local rows={}
    for _,b in ipairs(billList(s)) do
        if (payee=="全部" or payee==b.issuer) and (status=="全部" or (b.paid and "已付" or "待缴")==status)
            and (period=="不限" or period=="今天" and b.at//1440==s.now//1440
             or period=="本周" and b.at//10080==s.now//10080 or period=="已过期" and b.at<s.now and not b.paid) then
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
        local statusText=b.paid and "已付" or b.at<s.now and "逾期" or "待缴"
        local label=u.time(b.at).."  "..b.kind.."  "..cp(b.amount).."  "..statusText.."  "..b.id
        if b.paid then u:button(label,function() u.receiptIndex=b.paid u:go("receipt") end)
        else u:text(label) end
          if b.kind=="船票" and not b.paid and s.debt then
              local old=s.debtFine and ("上次票款 "..(s.debt-s.debtFine).." + 罚金 "..s.debtFine) or ("上次欠款含罚金 "..s.debt)
              u:text("上次余额不足，已用宽限 · "..old.." + 本次票款 "..C.costs.ticket.." CP")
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
end
function V.receipt(u,s)
    local e=s.ledger[u.receiptIndex]
    if not e then return u:text("该笔流水不在本局") end
    local info=e.details or {}
    u:head(e.kind.."   "..cp(e.delta).."    "..tostring(e.id))
    u:text(u.time(e.at).."   可用余额 "..cp(e.balance)..(e.report and "" or "   占用变动，不计收支"))
    if e.watts then u:text("用电 "..e.watts.." W    截止 "..u.time(e.untilAt or e.at)) end
    if info.channel then u:text("交易对象 · "..View.channel(info.channel)) end
    if info.item then u:text(A.goods[info.item].name.." × "..info.n..(info.price and "  @ "..cp(info.price) or "")) end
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
