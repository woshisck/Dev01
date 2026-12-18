local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local P=require("Harbor.People")
local W=require("Harbor.Workshop")
local V={}
local roles={candidate="求职者",merchant="街市商人",customer="顾客",resident="邻居",visitor="夜间收购商"}
local function time(u,t) return u.time(t):sub(-5) end
local function talk(u,label,work)
    u:act(label,work,function(result) u.message=result end)
end
local function person(u,i)
    u.person=i
    u:go("person")
end
local function summary(w)
    local rough=w.skill>=15 and "熟手" or w.skill>=8 and "有经验" or "入门"
    return w.name.." · "..C.jobs[w.main].." "..rough.." · "..w.wage.." CP / 日"
end
local function intel(u,s,p)
    if not p.intel then return end
    local m=p.intel
    u:head("货源消息 · "..P.name(m.source).." · "..(s.now>=m.expires and "已过期" or m.confirmed and "已核实" or "待核实"))
    u:text(u.time(m.at).." 收到 · 有效至 "..u.time(m.expires))
    u:text(m.text)
end
function V.people(u,s)
    local c=P.init(s)
    u:head("常来往的人")
    u:text("当面可交谈和交易。远程询问只提供消息，实际价格以成交时为准。")
    for i,p in ipairs(c.people) do
        if p.met or i==6 or s.staff[i] then
            local role=s.staff[i] and "员工" or roles[p.kind]
            u:button(p.name.." · "..role.." · "..P.stance(P.trust(s,i))..(p.intel and p.intel.expires>s.now and " · 有消息" or ""),
                function() person(u,i) end)
        end
    end
    u:head("团体态度")
    for _,group in ipairs(A.keys(c.groups)) do
        local g=c.groups[group]
        local cause
        for _,event in ipairs(g.echoes) do
            if g.score*event.value>=0 and (not cause or math.abs(event.value)>=math.abs(cause.value)) then
                cause=event
            end
        end
        u:text(group.." · "..P.stance(g.score).." · "..(cause and cause.text.."，影响至 "..u.time(cause.expires) or "近期无公开事件"))
    end
    u:button("本区招工",function() u:go("recruitment") end)
    u:act("街头人群与散步 · "..(c.walking and "开启" or "关闭"),function(x)
        x.community.walking=not c.walking
        x.community.initialized=false
    end)
    u:text("关闭后保留顾客、商人、求职者、员工和夜间收购商，顾客照常逛摊。")
end
local function sign(u,s,i)
    local c=C.candidates[i]
    if P.accepting(s,i) then
        u:act("签约  "..summary(c),function(x)
            assert(P.accepting(x,i),"候选已经离开，请刷新")
            W.hire(x,i)
        end,function()
            u.person=i
            u.message=c.name.." 已入职，可在员工页调整分工"
        end)
    elseif not s.staff[i] then u:text(c.name.." 已收工，明天开市后再联系") end
end
function V.recruitment(u,s)
    u:head("本区候选 · 在职 "..#A.keys(s.staff).." / "..C.staffLimit)
    u:text("班次 "..time(u,C.shift.from).." – "..time(u,C.shift.to).."   每日 "..time(u,C.day.wageAt).." 发薪")
    u:text("有上岗就计当班工资，签约不预扣。加班、津贴需单独协商。")
    u:text("街面轮流等工。本区开市后，所有候选都可从此页签约。")
    for i,c in ipairs(C.candidates) do
        if not s.staff[i] then
            local available=P.accepting(s,i)
            u:button(summary(c).." · "..(available and "查看合同" or "已离开"),function() person(u,i) end)
        end
    end
end
function V.person(u,s)
    local i=u.person
    local c=P.init(s)
    local p=c.people[i]
    if not p then return u:text("当前联系人已离开") end
    local w=s.staff[i]
    local present=u:near("npc"..i)
    u:head(p.name.." · "..(w and "工坊员工" or roles[p.kind]).." · "..p.group)
    u:text((present and "当面交谈" or "手环联络").." · "..p.nature.." · 交情 "..P.stance(p.private).." · 信用 "..P.stance(p.credit))
    if p.introducer then u:text("介绍人 · "..P.name(p.introducer)) end
    if p.visit then u:text(u.time(p.visit.at).." 经过摊位 · "..p.visit.text) end
    if present then
        talk(u,"打个招呼",function(x) return P.greet(x,i) end)
        if i>=6 and i<=12 then
            u:button(i==6 and "查看商行 · 买入与卖出" or "当面交易",function()
                u:clearTrade()
                u.partner=i~=6 and i or nil
                u.channel=i==6 and "official" or "personal"
                u:go("shop")
            end)
        elseif i==13 then u:button("查看夜间买断报价",function() u:go("contacts") end) end
    end
    if w then
        u:text((W.on(s,w) and "在岗" or "休息").." · "..C.jobs[w.main].." / "..C.jobs[w.second].." · "..(w.busy or w.haul or w.activeTask or "暂无任务"))
        u:button("分工、补薪和交接",function() u:go("staff") end)
        u:button("查看培养记录",function() u:go("training") end)
    elseif C.candidates[i] then
        u:head("确认用工条件")
        u:text("优先 "..C.jobs[C.candidates[i].main].." · 可兼 "..C.jobs[C.candidates[i].second]..
            " · "..time(u,C.shift.from).." – "..time(u,C.shift.to).." · "..time(u,C.day.wageAt).." 按日结算")
        sign(u,s,i)
    end
    talk(u,"打听货源",function(x)
        local result=P.ask(x,i,"stock")
        return result
    end)
    talk(u,"请托引荐",function(x) return P.ask(x,i,"intro") end)
    if p.introducer then
        local ok,why=P.response(s,i,2)
        u:text("合作意愿 · "..why)
        if ok and present and i==6 then
            u:button("洽谈大宗采购",function() u:clearTrade() u.channel="street" u.partner=nil u:go("shop") end)
        end
    end
    intel(u,s,p)
    u:head("最近往来")
    if #p.history==0 then u:text("暂时没有往来记录") end
    for j=#p.history,math.max(1,#p.history-4),-1 do
        local h=p.history[j]
        local change=h.change==0 and "" or " · "..(h.axis=="private" and "交情" or "信用")..(h.change>0 and "好转" or "下降")
        u:text(u.time(h.at).."   "..h.text..change)
    end
end
function V.training(u,s)
    local i=u.person
    local w=s.staff[i]
    if not w then return u:text("该员工目前不在岗") end
    local p=P.person(s,i)
    u:head(w.name.." · "..p.nature.." · 在职 "..(A.day(s)-w.joined//1440).." 天")
    u:text("疲劳 "..(p.strain or 0).." · 压力 "..(w.debt>0 and "工资未结清" or "正常"))
    for _,r in ipairs(C.recipes) do
        local step=r.step or r.id
        local skill=W.skill(w,step)
        local taught=W.taught(s,i,step)
        u:head(r.name.." · 熟练度 "..skill)
        u:text((taught and "已教学，继续工作可提高熟练度" or r.automatic and "独立运行，按完成记录成长" or "到设备面板示范一份")..
            " · 已完成 "..((w.practice or {})[step] or 0).." 次")
        for _,name in ipairs(A.keys(w.skills or {})) do
            if name~=step and (w.departments or {})[name]==r.id then
                u:text(name.."   熟练度 "..w.skills[name].."   "..(W.taught(s,i,name) and "已教学" or "可示范"))
            end
        end
    end
    u:text("有效作业完成后增长。不同工种分别累计，跨岗不清零。")
end
function V.goal(u,s)
    u:head(P.goal(s))
    u:button("复核资格与随行",function() u:go("relocation") end)
end
function V.relocation(u,s)
    if s.mode~="move" then return u:text("本局按存款结算") end
    local c=P.init(s)
    local q=P.quote(s)
    u:head(c.region.." · "..c.home.." → "..q.region.." · 单房")
    u:text("登记后立即结束本局，旧房无偿收回。未列入随行的员工解除合同。")
    u:text("资格要求 · 无欠票   "..(s.debt and "请等到缴票时间一并结清" or "已满足"))
    if c.qualification then
        u:text("已获购置资格"..(c.validUntil and " · 有效至 "..u.time(c.validUntil) or ""))
    end
    u:act(c.qualification and "重新申请资格" or "申请购置资格",P.apply)
    for _,row in ipairs(q.staff) do
        u:act(row.name.." · "..(row.joining and "已选随行，取消" or "申请随行，核对个人证件").." · "..P.rules.follower.." CP",
            function(x) P.follow(x,row.id,not row.joining) end)
        if row.joining then
            local doc=c.documents[row.id]
            u:text(doc and doc.pass and doc.hire and (not s.staff[row.id].trade or doc.trade) and "通行、用工与岗位许可已核实" or "需重新检查证件")
        end
    end
    u:head("房款 "..q.house.." + 随行 "..q.extra.." = "..q.total.." CP")
    local available=(s.cashCents or 0)>0 and string.format("%.2f",A.balance(s)) or tostring(s.cash)
    u:text("可用 "..available.." CP · 仅计算可用余额")
    for _,reason in ipairs(q.reasons) do u:text(reason) end
    if not q.reasons[1] then
        if u.movePreview==q.key then
            u:act("确定扣款并登记，结束本局",function(x) return P.move(x,q) end,
                function() u.movePreview=nil end)
            u:button("暂不搬迁",function() u.movePreview=nil end)
        else u:button("复核名单与总额",function() u.movePreview=q.key end) end
    end
end
return V
