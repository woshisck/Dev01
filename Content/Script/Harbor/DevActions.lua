-- Pages opened from the GM overlay only. These functions never receive a
-- reference to the player's bag, trading draft or save path.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local M=require("Harbor.Market")
local W=require("Harbor.Workshop")
local D=require("Harbor.Day")
local P=require("Harbor.DevProfile")
local L=require("Harbor.DevLab")
local V={}

local function adjust(v,g)
    v:head("数量 / 金额   "..g.qty)
    v:input("数量 / 金额",g.qty,function(value) g.qty=A.int(tonumber(value),10000) end)
    for _,n in ipairs({-10,-1,1,10,100}) do
        v:button(("数量 %+d"):format(n),function() g.qty=math.max(1,math.min(10000,g.qty+n)) end)
    end
end
local function goods(v,g,s)
    local item=C.goods[g.goods]
    v:button("物品 "..item.name.." × "..A.count(s,item.id,"room").."  ›",function() g.goods=g.goods%#C.goods+1 end)
    return item.id
end
local function person(v,g)
    local c=C.candidates[g.person]
    v:button("员工 "..g.person.." · "..c.name.."  ›",function() g.person=g.person%#C.candidates+1 end)
    return g.person
end
local function recipe(v,g)
    local r=C.recipes[g.recipe]
    v:button("工位 "..r.name.."  ›",function() g.recipe=g.recipe%#C.recipes+1 end)
    return r.id
end
local function edit(v,g,change,label,fn,id)
    v:button(label,function() change(g,label,fn,id) end)
end
function V.inject(v,g,s,change)
    local k=goods(v,g,s)
    adjust(v,g)
    local n=g.qty
    v:head("调试发放 · 不进入经营收入与成交行情")
    local function cash(x,amount)
        local id=A.id(x,"GM款")
        A.money(x,"调试发放",amount,id,false)
        return id.."   "..A.balance(s).." → "..A.balance(x).." CP",id
    end
    edit(v,g,change,"增加 "..n.." CP",function(x) return cash(x,n) end)
    edit(v,g,change,"减少 "..n.." CP",function(x) return cash(x,-n) end)
    for _,amount in ipairs({0,29,50,80,C.goal-1}) do
        edit(v,g,change,"可用余额整数部分设为 "..amount.." CP",function(x) return cash(x,amount-x.cash) end)
    end
    local key=g.grant or "test-01"
    v:input("防重请求号",key,function(value)
        assert(#value<=48 and value:match("^[%w._-]+$"),"用字母、数字、点、横线或下划线")
        g.grant=value
    end)
    local ref="GM-grant-"..key
    edit(v,g,change,"按请求号发放 "..n.." CP",function(x)
        local duplicate=x.receipts[ref]~=nil
        local ok,paid=A.commit(x,ref,function(draft)
            A.money(draft,"调试发放",n,ref,false)
            return n
        end)
        assert(ok,paid)
        return ref..(duplicate and " 重复拦截 · 首次已发 " or " 首次执行 · 发放 ")..paid.." CP"
    end,ref)
    local function give(x,expiry)
        local space=math.max(0,A.space(x))
        local accepted=math.min(space,n)
        local id
        if accepted>0 then
            local b=A.add(x,k,accepted,"room",100,expiry)
            b.source="GM"
            id=b.id
        end
        return A.goods[k].name.." 入库 "..accepted.." 件 · 未入库 "..(n-accepted).." 件   "..(id or "仓库已满"),id
    end
    edit(v,g,change,"发放 "..n.." 件测试物资",function(x) return give(x) end)
    edit(v,g,change,"发放临期品 · 10 分钟",function(x) return give(x,x.now+10) end)
    edit(v,g,change,"移除 "..n.." 件可用库存",function(x) A.move(x,k,n,"room",nil) end)
    v:head("商行市场状态")
    local m=s.merchants.official
    v:text("库存 "..m.stock[k].."    需求 "..m.need[k].."    预算 "..m.cash)
    edit(v,g,change,"商行补货 +"..n,function(x) x.merchants.official.stock[k]=m.stock[k]+n x.revision=x.revision+1 end)
    edit(v,g,change,"商行需求改为 "..n,function(x) x.merchants.official.need[k]=n x.revision=x.revision+1 end)
    edit(v,g,change,"商行预算改为 "..n,function(x) x.merchants.official.cash=n x.revision=x.revision+1 end)
    for _,side in ipairs({"buy","sell"}) do
        edit(v,g,change,(side=="buy" and "实际采购 " or "实际售出 ")..n.." 件",function(x)
            local d=M.quote(x,"official",side=="buy" and {[k]=n} or {},side=="sell" and {[k]=n} or {})
            local id=A.id(x,"模拟交易")
            local ok,r=A.commit(x,id,function(a) return M.confirm(a,d) end)
            assert(ok,r)
            return id.." · 净支付 "..d.net.." CP，按实际交割采样",id
        end)
    end
end

function V.crew(v,g,s,change)
    local i=person(v,g)
    local station=recipe(v,g)
    local w=s.staff[i]
    local r,m=A.recipes[station],s.stations[station]
    adjust(v,g)
    local n=g.qty
    if not w then
        edit(v,g,change,"生成并签约 "..C.candidates[i].name,function(x)
            W.hire(x,i)
            return x.staff[i].contract,x.staff[i].contract
        end)
    else
        v:head(w.name.."  "..w.contract.."  "..(W.on(s,w) and "在岗" or "下班"))
        v:text(C.jobs[w.main].." / "..C.jobs[w.second].."  技能 "..w.skill.." 工资 "..w.wage.."  欠薪 "..w.debt)
        edit(v,g,change,"技能 +"..n,function(x)
            local member=x.staff[i]
            local old=member.skill
            member.skill=old+n
            if member.skills then member.skills[station]=(member.skills[station] or old)+n end
        end)
        edit(v,g,change,"主岗改为 "..C.jobs[r.job],function(x)
            local member=x.staff[i]
            if member.second==r.job then member.second=member.main end
            member.main=r.job
        end)
        edit(v,g,change,"切换销售代理 · "..(w.trade and "开" or "关"),function(x)
            x.staff[i].trade=not w.trade
            x.staff[i].authority.trade=not w.trade
        end)
        edit(v,g,change,"搬运授权 · "..(w.carry and "开" or "关"),function(x)
            x.staff[i].carry=not w.carry
            x.staff[i].authority.carry=not w.carry
        end)
        local function enqueue(x,option)
            local task=W.queue(x,station,n,i,false,nil,nil,option)
            return task.id.." · "..task.step.."  单份 "..task.baseMinutes.." 分钟",task.id
        end
        edit(v,g,change,"实际加入队列 "..n.." 份",function(x) return enqueue(x) end)
        local variants={bench={"quick","fine"},kitchen={"smoke"},filter={"pure"}}
        for _,option in ipairs(variants[station] or {}) do
            local cfg=require("Harbor.Production").recipe(s,station,option)
            edit(v,g,change,"工艺试做 · "..cfg.name.."  "..n.." 份",function(x) return enqueue(x,option) end)
        end
        if W.overtime then
            edit(v,g,change,"请求加班 "..n.." 分钟",function(x) W.overtime(x,i,n) end)
        end
        local people=package.loaded["Harbor.People"]
        if people and people.record then
            v:text("个人关系 "..people.trust(s,i))
            for _,delta in ipairs({-n,n}) do
                edit(v,g,change,("关系 %+d"):format(delta),function(x) people.record(x,i,"调试",delta,A.id(x,"GM关系")) end)
            end
        end
    end
    v:head("设备 · "..r.name)
    v:text("占用 "..(m.task or "空闲").."    耗材 "..(m.life or "无"))
    edit(v,g,change,"设备开关 · "..(m.on and "开" or "关"),function(x) x.stations[station].on=not m.on end)
    v:text("储能 "..(s.battery or 0).."/"..C.light.battery.."  灯油 "..(s.oil or 0).."/"..C.light.oilCapacity
        .." 分钟   半径 "..C.light.radius.." 格")
    for _,pair in ipairs({{"battery","打开储能灯"},{"oil","点油灯"},{"refill","补油"},{"off","熄灯"}}) do
        edit(v,g,change,r.name.." · "..pair[2],function(x)
            require("Harbor.Production").light(x,station,pair[1])
            return "储能 "..(x.battery or 0).."  灯油 "..(x.oil or 0)
        end)
    end
    if r.cartridge then
        edit(v,g,change,"耗材用尽",function(x) x.stations[station].life=0 end)
        edit(v,g,change,"强制检查并更换耗材",function(x) W.replace(x,station) end)
    end
    for _,t in ipairs(s.work) do
        if not t.closed and t.station==station then
            v:text(t.id.."  "..(t.blocked or "工作中").."  "..t.progress.."/"..(t.minutes or t.baseMinutes or r.minutes).." 分")
        end
    end
end
function V.events(v,g,s,change)
    v:head("事件调度 · 使用正常触发与撤回入口")
    v:text("区域 "..g.profile.run.district.."  种子 "..g.originSeed.."  生效来源 "..#A.keys(s.hazards or {}))
    v:text(("每日 %02d:%02d 来访 · 停留 %d 分钟"):format(C.visitors.at//60,C.visitors.at%60,C.visitors.duration))
    for _,e in ipairs(s.events) do
        v:text(e.id.."   "..e.text.."  截止 "..v.time(e.deadline))
    end
    v:text("潮汐 "..(s.tide or 0).."  货运 "..(s.lateShipment or "正常").."  冲突 "..(s.conflict and "生效" or "无"))
    for _,e in ipairs(C.events) do
        local h=s.hazards and s.hazards[e.id]
        if h then
            v:text(h.id.." "..h.source.." · 第 "..h.phase.." 阶段  "..v.time(h.start).."  "..h.devVersion)
            v:text("阶段时长 "..h.stage.." 分钟  效果 "..e.kind.."  关联人 "..require("Harbor.People").name(e.id=="tide" and 7 or e.id=="raid" and 6 or 8))
        end
        edit(v,g,change,"触发 "..e.name,function(x)
            local id=D.trigger(x,e.id,"GM")
            return id.." · "..e.name,id
        end,h and h.id)
        edit(v,g,change,"撤回 "..e.name,function(x)
            D.endEvent(x,e.id,"GM")
            return "撤回 "..h.id
        end,h and h.id)
    end
    if s.queue[1] then
        local q=s.queue[1]
        v:text(q.id.." · "..q.text)
        for _,action in ipairs(q.amount and {"pay","defer"} or {"help","alone"}) do
            edit(v,g,change,"测试选择 "..action,function(x)
                D.decide(x,q.id,action)
                return q.text.." · "..action.."  剩余欠票 "..(x.debt or 0)
            end,q.id)
        end
    end
    v:head("状态和机制")
    for _,pair in ipairs({{"tired","通宵疲劳"},{"history","行情服务"},{"permit","黑市准入"},{"disableIncidents","关闭事件调度"}}) do
        local k,name=table.unpack(pair)
        edit(v,g,change,name.." · "..(s[k] and "开" or "关"),function(x) x[k]=not x[k] end)
    end
    if s.community then
        edit(v,g,change,"NPC 漫游 · "..(s.community.walking and "开" or "关"),function(x)
            x.community.walking=not x.community.walking
        end)
        edit(v,g,change,"迁居资格 · "..(s.community.qualification and "有" or "无"),function(x)
            if x.community.qualification then x.community.qualification=false
            else require("Harbor.People").apply(x) end
        end)
    end
    for i=#s.messages,math.max(1,#s.messages-8),-1 do
        local m=s.messages[i]
        v:text(v.time(m.at).."  "..m.body)
    end
end

local function samples(v,s,k)
    local q=s.quotes[k]
    v:head("行情计算")
    v:text("估价 "..q.q.."  参考 "..q.ref.."  中位 "..(q.median or "不足").."  速率 "..(q.alpha or "—"))
    v:text("需求 "..(q.demand or "—").."  供给 "..(q.supply or "—").."  窗口记录 "..#q.window)
    for _,map in ipairs({s.samples,s.excluded or {}}) do
        for _,id in ipairs(A.keys(map)) do
            local a=map[id]
            if type(a)=="table" and a.item==k then
                v:text(id.." · "..v.time(a.at).." "..tostring(a.seller).." → "..tostring(a.buyer).."   "
                    ..tostring(a.n).."×"..tostring(a.price).."   "..(a.reason or "有效交割"))
            end
        end
    end
end
local function ledgerText(e,i)
    local before=A.round((e.balance-L.cashDelta(e))*100)/100
    return "#"..i.."  "..e.id.."  "..e.kind.."  "..e.delta.." CP   "..before.." → "..e.balance
        ..(e.details and e.details.escrow and " · 托管支付" or e.report and "" or " · 不计报表")
end

-- Read-only joins by source number. A miss is not evidence of a failed payment.
local function trace(v,g,s,key)
    local count=0
    local function hit(line)
        count=count+1
        if count<=g.profile.run.capacity then v:text(line) end
    end
    local function match(id) return id and tostring(id):find(key,1,true) end
    for i,e in ipairs(s.ledger) do
        if match(e.id) then
            hit(v.time(e.at).." · "..(e.devVersion or "base-"..C.version).."   "..ledgerText(e,i))
            if e.watts then hit(e.watts.." W × "..(e.minutes or e.untilAt-e.at).." 分钟   "..e.cents.." 分") end
            for _,line in ipairs(e.details and e.details.lines or {}) do
                hit((line.buy and "买 " or "卖 ")..line.item.." × "..line.n.." @ "..line.price.."   "..(line.batch or "商户标准品"))
            end
        end
    end
    for _,b in ipairs(s.batches) do
        if match(b.id) or match(b.origin) or match(b.bin) then
            local available=b.bin=="room" and b.owner=="self" and (not b.expires or b.expires>s.now)
            hit(b.id.." · "..b.item.." × "..b.n.."   可取 "..(available and b.n or 0).."   "..b.bin.." / "
                ..(b.source or b.owner).." · "..(b.devVersion or C.version))
        end
    end
    for _,t in ipairs(s.work) do
        local linked=match(t.id) or match(t.order)
        for _,b in pairs(t.batches or {}) do linked=linked or match(b) end
        if linked then
            hit(t.id.." · "..t.step.."   "..(t.closed and "已完结" or t.blocked or "工作中").."   执行人 "
                ..t.worker.."   "..(t.devVersion or C.version).." · 剩余 "..t.left)
        end
    end
    for _,o in ipairs(s.orders) do
        if match(o.id) or match(o.buyId) or match(o.sellId) then
            hit(o.id.."  "..o.status.."  "..o.item.." "..o.arrived.."/"..o.n.."  托管 "..o.held.."  "..(o.devVersion or C.version))
        end
    end
    for _,w in pairs(s.staff) do
        if match(w.contract) then hit(w.contract.."   "..w.name.."   日薪 "..w.wage.."  欠薪 "..w.debt.."  "..(w.devVersion or C.version)) end
    end
    for _,b in ipairs(s.bills) do
        if match(b.id) or match(b.contract) then hit(b.id.."   "..b.contract.."  "..b.amount.." CP  "..(b.paid and "已发" or "未发")) end
    end
    for _,map in ipairs({s.samples,s.excluded or {}}) do
        for _,id in ipairs(A.keys(map)) do
            local a=map[id]
            if type(a)=="table" and match(id) then
                hit(id.."   "..a.item.."  "..tostring(a.n).."×"..tostring(a.price).."  "..(a.reason or "已采样"))
            end
        end
    end
    for _,e in ipairs(s.queue) do
        if match(e.id) then hit(e.id.."   "..e.text.." · 等待决策") end
    end
    if g.test then
        for _,e in ipairs(g.logs) do
            if match(e.id) or match(e.result) then
                hit(e.id.." · "..e.version.." · "..v.time(e.at).."   "..e.label.."   "..e.result)
            end
        end
    end
    if s.receipts[key] then hit(key.."  已保存防重回执") end
    if count==0 then v:text("未找到记录 · 请检查编号、当前局或记录保留范围")
    elseif count>g.profile.run.capacity then v:text("共 "..count.." 行，缩小范围查看更多") end
end
local function inspect(v,g,s)
    v:input("业务、批次或任务编号",g.lookup,function(value)
        assert(#value<=100,"编号过长")
        g.lookup=value:match("^%s*(.-)%s*$")
    end)
    if g.lookup and g.lookup~="" then
        v:button("清空检索",function() g.lookup=nil end)
        trace(v,g,s,g.lookup)
        return
    end
    if g.filter==1 then
        v:head("资金与账单")
        v:text("可用 "..A.balance(s).."  冻结 "..s.frozen.."  托管 "..s.escrow.."  欠票 "..(s.debt or 0))
        v:text("今日船票 "..C.costs.ticket.." + 欠费 "..(s.debt or 0).." = "..(C.costs.ticket+(s.debt or 0)).." CP    收票 "..v.time((A.day(s)-1)*1440+C.day.ticketAt))
        v:text("宽限 "..(s.grace and "已用" or "可用").." · 罚金 "..tostring(C.costs.fine or "未配置").." · 暂停 GM"..(s.queue[1] and " + "..s.queue[1].id or ""))
        for i=#s.ledger,math.max(1,#s.ledger-g.profile.run.capacity+1),-1 do
            local e=s.ledger[i]
            v:text(v.time(e.at).."  "..ledgerText(e,i))
        end
    elseif g.filter==2 then
        local k=goods(v,g,s)
        v:text("可用 "..A.count(s,k,"room").."  全部 "..A.count(s,k).."  仓库空位 "..A.space(s))
        for _,b in ipairs(s.batches) do
            if b.item==k then
                v:text(b.id.." ×"..b.n.."  "..b.bin.."  "..(b.source or b.owner)
                    .."  品质 "..b.quality..(b.expires and "  到期 "..v.time(b.expires) or ""))
            end
        end
        for _,o in ipairs(s.orders) do
            if o.item==k then v:text(o.id.."  "..o.status.."  已送 "..o.arrived.."/"..o.n.."  托管 "..o.held) end
        end
        samples(v,s,k)
        v:head("开发专用 · 商家隐含约束")
        for _,id in ipairs(A.keys(s.merchants)) do
            local m=s.merchants[id]
            v:text(id.."  预算 "..m.cash.."  库存 "..m.stock[k].."  原始需求 "..m.need[k])
        end
    elseif g.filter==3 then
        for i,c in ipairs(C.candidates) do
            local w=s.staff[i]
            v:head("模板 "..i.." · "..c.name.."    入职技能 "..c.skill)
            if w then
                v:text(w.contract.."   "..w.wage.." CP / 日  欠薪 "..w.debt.."  上限 "..w.limit.."  "..(w.devVersion or C.version))
                v:text("承诺 "..(not w.promise and "无" or w.promise.kept and "已履行" or "待履行")
                    .."   代售 "..(w.trade and "允许" or "禁止").."   搬运 "..(w.carry and "允许" or "禁止"))
                v:text("任务 "..(w.activeTask or w.busy or w.haul or "空闲").."  技能 "..w.skill.."  位置 "..w.x..","..w.y)
                for _,key in ipairs(A.keys(w.skills or {})) do v:text(key.."  "..w.skills[key]) end
            else v:text("未签约") end
        end
        for _,t in ipairs(s.work) do
            if not t.closed then
                v:text(t.id.."  "..t.station.."  "..t.worker.."  "..(t.blocked or "工作中").."  开单工时 "..(t.baseMinutes or t.minutes or "—").."  "..(t.devVersion or "原始配置"))
            end
        end
    else
        -- Show exactly the public fields of each progressively unlocked information tier.
        local k=goods(v,g,s)
        local q=s.quotes[k]
        v:text("A · 官价 "..A.goods[k].ask.." / "..A.goods[k].bid)
        v:text("B · 街市估价 "..q.q.." CP")
        v:text(s.history and "C · 历史参考 "..q.ref.."  窗口 "..#q.history or "C · 行情未开通")
    end
end
function V.inspect(v,g,s)
    for i,label in ipairs({"钱包","批次与交割","人员与生产","手环权限预览"}) do
        v:button((g.filter==i and "◆ " or "")..label,function() g.filter=i end)
    end
    local ok,err=pcall(P.with,g.test and g.profile or nil,L.check,s)
    v:text(ok and "库存、合同和资金检查正常" or "检查失败 · "..tostring(err))
    if g.test then P.with(g.profile,inspect,v,g,s) else inspect(v,g,s) end
end

function V.profile(v,g,s,change,audit)
    v:head("Saved/HarborQA/Profile.csv")
    v:text("只影响测试局。用 F9 重新打开面板以读取新文件。")
    v:text("当前 "..g.profile.version.."   上一版 "..(g.previous and g.previous.version or "无"))
    local function apply(candidate)
        P.transition(g.profile,candidate,g.test and s or nil)
        local from=g.profile.version
        g.previous,g.profile=g.profile,candidate
        g.seed=candidate.run.seed
        g.message="生效 "..candidate.version.." · 开局参数在重置后采用"
        audit(g,"配置",from.." → "..candidate.version)
    end
    if g.csv and g.csv~="" then
        local ok,candidate=pcall(P.load,g.csv)
        if ok then
            v:head("候选 "..candidate.version.." · "..#candidate.edits.." 项规则变化")
            for _,e in ipairs(candidate.edits) do v:text(e.name.."  "..tostring(e.object[e.field]).." → "..tostring(e.value).."   "..e.note) end
            v:button("采用候选配置",function() apply(candidate) end)
        else v:text("拒绝 · "..candidate) end
    else v:text("没有外部配置，仍可试用下方预设") end
    v:button("试用 · 食品台改为 5 分钟",function()
        apply(P.load(P.header.."\nfast,recipes,kitchen,minutes,5,快速烹饪\n"))
    end)
    v:button("验证无效引用保护",function() apply(P.load(P.header.."\nbad,run,-,target,missing,故障演练\n")) end)
    if g.previous then v:button("回滚到 "..g.previous.version,function() apply(g.previous) end) end
    v:button("恢复正式参数",function() apply(P.load("")) end)
end

local function trend(rows,key)
    local max=1
    for _,r in ipairs(rows) do max=math.max(max,r[key]) end
    local bars={"·","▁","▂","▃","▄","▅","▆","▇","█"}
    local line={}
    for _,r in ipairs(rows) do line[#line+1]=bars[1+math.floor(8*math.max(0,r[key])/max)] end
    return table.concat(line)
end
function V.lab(v,g,s,change,audit)
    v:head("同种子 "..g.seed.." · 独立推演")
    v:text("测试推演共用实际的日程、交割与员工规则。长周期批量运行可使用命令行。")
    v:button("对比三条路线 · 1 天",function()
        g.compare=L.compare(g.profile,g.seed,1)
        g.showRoute=nil
        audit(g,"经营对比",g.seed)
    end)
    if g.compare then
        local a,b,c=table.unpack(g.compare)
        v:head("同一时点 · "..a.version.." · "..a.seed)
        v:text("          商行快售      加工摆摊      雇员加工")
        for _,pair in ipairs({{"净额","delta"},{"实收","income"},{"支出","expense"},{"未售","stock"}}) do
            local key=pair[2]
            v:text(("%s      %9.2f      %9.2f      %9.2f"):format(pair[1],a[key],b[key],c[key]))
        end
    end
    for _,r in ipairs(g.compare or {}) do
        v:head(L.names[r.route].." · 净 "..r.delta.." CP")
        v:text("实收 "..r.income.."  支出 "..r.expense.."  其中工资 "..r.wages.."  未售 "..r.stock)
        v:text("产量 "..r.production.."  有效劳动 "..r.labour.." 分钟  "..r.outcome)
        v:text((r.firstSale and "首笔回款 "..v.time(r.firstSale) or "暂无回款").."   "..(r.soldOut and "售罄 "..v.time(r.soldOut) or "未售罄"))
        local show=g.showRoute==r.route
        v:button((show and "收起" or "展开")..L.names[r.route].."流水",function()
            if show then g.showRoute=nil else g.showRoute=r.route end
        end)
        if show then
            for i,e in ipairs(r.ledger) do v:text(v.time(e.at).."  "..ledgerText(e,i)) end
        end
    end
    local i=g.scenario or 1
    local id=L.cases[i]
    if g.job then
        v:button(g.paused and "继续推演" or "暂停推演",function() g.paused=not g.paused end)
        v:button("停止本批次 · 保留上次完整结果",function() g.job=nil end)
    else
        v:button("市场场景  "..L.names[id].."   ›",function() g.scenario=i%#L.cases+1 end)
        v:button("运行市场对照 · "..g.profile.run.days.." 天",function()
            g.paused=false
            g.job=L.job(g.profile,id,g.seed)
            audit(g,"市场对照",id.." / "..g.seed)
        end)
    end
    if g.baseline and g.intervention then
        local a,b=g.baseline,g.intervention
        v:head("干预减基准 · "..b.version.." · "..b.seed)
        v:text(("现金 %+.2f   实际成交 %+d   期间支出 %+.2f"):format(b.cash-a.cash,b.traded-a.traded,b.expense-a.expense))
    end
    for _,r in ipairs({g.baseline,g.intervention}) do
        v:head(L.names[r.scenario].." · 实际成交 "..r.traded.." 件")
        for _,pair in ipairs({{"估价","price"},{"成交","volume"},{"库存","stock"},{"需求","demand"},{"资金","cash"},{"产能","capacity"}}) do
            v:text(pair[1].."  "..trend(r.rows,pair[2]))
        end
    end
end
function V.history(v,g,s)
    v:button("调试记录 · "..(g.tracing and "开" or "关"),function() g.tracing=not g.tracing end)
    v:button("导出调试与试验记录",function()
        local lines={P.row("类型","编号","时点","配置","输入","结果","原值","现值","种子")}
        for _,e in ipairs(g.logs) do
            lines[#lines+1]=P.row("GM",e.id,e.at,e.version,e.label,e.result,e.before or "",e.after or "",e.seed)
        end
        if s then
            for _,e in ipairs(s.ledger) do
                lines[#lines+1]=P.row(g.test and "测试账" or "正式账",e.id,e.at,e.devVersion or C.version,e.kind,e.delta,
                    A.round((e.balance-L.cashDelta(e))*100)/100,e.balance,g.test and g.originSeed or C.seed)
            end
            for _,map in ipairs({s.samples,s.excluded or {}}) do
                for _,id in ipairs(A.keys(map)) do
                    local row=map[id]
                    if type(row)=="table" then
                        lines[#lines+1]=P.row(row.reason or "交割",id,row.at,row.devVersion or C.version,row.item,
                            tostring(row.n).."×"..tostring(row.price),row.seller or "",row.buyer or "",g.test and g.originSeed or C.seed)
                    end
                end
            end
            for _,item in ipairs(A.keys(s.quotes)) do
                local q=s.quotes[item]
                lines[#lines+1]=P.row("行情",item,s.now,g.test and g.profile.version or C.version,
                    "需求"..(q.demand or "-").." 供给"..(q.supply or "-"),"估价"..q.q.." 速率"..(q.alpha or "-"),
                    q.median or "",q.ref,g.test and g.originSeed or C.seed)
            end
        end
        for _,r in ipairs(g.compare or {}) do
            lines[#lines+1]=P.row("经营对照",r.route,r.at,r.version,"支出"..r.expense.." 含工资"..r.wages,
                "实收"..r.income.." 余货"..r.stock,r.cash-r.delta,r.cash,r.seed)
            for _,e in ipairs(r.ledger) do
                lines[#lines+1]=P.row(r.route,e.id,e.at,r.version,e.kind,e.delta,
                    A.round((e.balance-L.cashDelta(e))*100)/100,e.balance,r.seed)
            end
        end
        for _,r in ipairs({g.baseline,g.intervention}) do
            for _,d in ipairs(r.rows) do
                lines[#lines+1]=P.row("市场对照",r.scenario,d.day,r.version,"产能"..d.capacity.." 需求"..d.demand,
                    "报价"..d.price.." 成交"..d.volume.." 库存"..d.stock.." "..d.reason,d.cash-d.delta,d.cash,r.seed)
            end
        end
        g.export=table.concat(lines,"\r\n").."\r\n"
    end)
    v:button("清理调试列表 · 保留业务流水",function() g.logs={} end)
    for i=#g.logs,1,-1 do
        local e=g.logs[i]
        v:text(e.id.." · "..e.version.." · "..v.time(e.at).."  "..e.label.."  "..e.result
            ..(e.before and "  "..e.before.." → "..e.after or ""))
    end
end
local fields={"记录号","用例","工作包","构建号","配置版本","种子","场景","前置条件与步骤","预期","实际结果","业务编号","证据链接","执行人","执行日期","复测关联","缺陷编号"}
function V.qa(v,g,s)
    g.qa=g.qa or {["配置版本"]=g.test and g.profile.version or "base-"..C.version,
        ["种子"]=tostring(g.test and g.originSeed or C.seed),["状态"]="未执行"}
    local q=g.qa
    v:head((q["构建号"] or "待填写构建号").."    "..q["状态"])
    v:text("回车提交每项。记录原始输入及实际结果，UE 联调与模拟分开记录。")
    for _,label in ipairs(fields) do
        v:input(label,q[label],function(value)
            value=tostring(value):match("^%s*(.-)%s*$")
            assert(#value<=1024 and not value:find("^[=+@%-]"),"输入过长或疑似公式")
            q[label]=value
        end)
    end
    for _,status in ipairs({"通过","失败","阻塞"}) do
        v:button("选择 · "..status,function()
            if status=="通过" then assert((q["证据链接"] or "")~="","缺少证据链接") end
            q["状态"]=status
        end)
    end
    v:button("导出本条验收 CSV",function()
        assert(q["状态"]~="未执行","先选择结果")
        local keys,values={},{}
        for i,key in ipairs(fields) do
            local value=q[key] or ""
            if i<=14 then assert(value~="","缺少"..key) end
            keys[i],values[i]=key,value
        end
        assert(q["用例"]:match("^QA%-%d+$"),"用例格式如 QA-155")
        local seed=tonumber(q["种子"])
        assert(math.type(seed)=="integer" and seed>=0 and seed<=4294967295,"种子需要 32 位无符号整数")
        assert(q["状态"]~="通过" or not ({["QA-30"]=true,["QA-95"]=true})[q["用例"]],"正式候选包请用独立环境留证")
        assert(q["复测关联"]~=q["记录号"],"不能关联自身")
        assert(not g.lastRecord or g.lastRecord~=q["记录号"],"请使用新的记录号")
        keys[#keys+1],values[#values+1]="状态",q["状态"]
        keys[#keys+1],values[#values+1]="环境",g.test and "UE · GM 测试局" or "UE · 开发包"
        g.export=P.row(table.unpack(keys)).."\r\n"..P.row(table.unpack(values)).."\r\n"
        g.pendingRecord=q["记录号"]
    end)
    if g.lastRecord then
        v:button("复测 "..g.lastRecord,function()
            q["复测关联"]=g.lastRecord
            for _,k in ipairs({"记录号","实际结果","业务编号","证据链接","执行日期","缺陷编号"}) do q[k]=nil end
            q["状态"]="未执行"
        end)
    end
end
return V
