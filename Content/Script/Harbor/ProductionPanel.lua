local A=require("Harbor.Accounts")
local P=require("Harbor.Production")
local C=require("Harbor.Config")
local Plans=require("Harbor.StationPlans")
local V={}
local function inspection(u,s)
    local o=s.commission
    if not o then
        u:head("客户待检 · 检查免费，拒绝不收件")
        u:button("来源   "..C.repair.sources[u.origin or 1].."   ›",function() u.origin=(u.origin or 1)%#C.repair.sources+1 end)
        u:button("检查人   "..(s.staff[u.inspector] and s.staff[u.inspector].name or "自己").."   ›",function()
            u.inspector=u:nextStaff(s,u.inspector)
        end)
        u:act("免费检查",function(x) P.commission(x,"mixed",u.origin,u.inspector) end)
        return nil,true
    end
    u:head(o.id.."   "..o.object.."   "..(o.held and "代管中" or "待确认"))
    u:text("委托人 "..require("Harbor.People").name(o.client or C.repair.clients[o.source or 1]).." · "..C.repair.sources[o.source or 1])
    u:text(o.inspector.." · "..o.diagnosis)
    u:text("客户准备的部件由客户持有，接单后单独代管。")
    for _,k in ipairs(A.keys(A.recipes.repair.input)) do
        u:text(A.goods[k].name.."   "..(o.input[k] and "工坊出料 "..C.repair.parts[k].." CP" or "客户来料"))
    end
    local at=math.max(s.now,o.pickup or s.now)
    local fee,materials,net=P.settlement(o,at)
    u:text("报价 "..o.fee.." CP    材料 "..materials.." CP    扣料后 "..net.." CP")
    if o.rework then u:text("含返工前损耗 "..(o.rework*o.cost).." CP，每次用料 "..o.cost.." CP") end
    if o.accepted and fee~=o.fee then u:text("交付将逾期 · 预计实收 "..fee.." CP") end
    u:text("期限 "..u.time(o.due).." · 逾期减收 "..(100-C.repair.latePercent).."%")
    if not o.accepted then
        local function terms(x,source,delta,extend)
            P.terms(x,source,o.fee+delta,o.due-x.now+extend)
        end
        for _,pair in ipairs({{"customer","客户供料"},{"room","工坊供料"},{"mixed","分项分担"},{"provided","来料加工"}}) do
            u:act((pair[1]==o.supply and "● " or "")..pair[2],function(x) terms(x,pair[1],0,0) end)
        end
        for _,n in ipairs({-10,10}) do
            u:act("报价 "..string.format("%+d",n),function(x) terms(x,o.supply,n,0) end)
            u:act("交期 "..string.format("%+d",n*6).." 分钟",function(x) terms(x,o.supply,0,n*6) end)
        end
        if not o.haggled then u:act("听取客户还价",function(x) P.answer(x,"counter") end) end
        u:act("接受报价并代管原件",function(x) P.answer(x,"accept") end)
        u:act("拒绝委托",function(x) P.answer(x,"reject") end)
        return nil,true
    end
    if o.done then
        if not o.pickup then
            u:act("通知客户取货",function(x) P.notify(x,o.id) end)
        elseif o.pickup>s.now then u:text("客户预计 "..u.time(o.pickup).." 到达")
        elseif u:near("repair") then u:act("交还原件并收款",function(x) P.deliver(x,o.id) end)
        else u:text("客户已到，请在维修台交还原件") end
        return nil,true
    end
    if o.rework then u:head("返工 "..o.rework.." 次 · 补充工坊材料后重试") end
end
function V.options(u,s,id)
    if id=="repair" then return inspection(u,s) end
    local list=Plans.list(s,id)
    if list then
        -- Keep selections on the panel. Port clears these fields on new/load.
        local key=id=="filter" and "pure" or "fine"
        local selected=list[u[key]] or list[1]
        for i,plan in ipairs(list) do
            u:button((plan==selected and "● " or "")..plan.name,function() u[key]=i end,"app")
        end
        u:text(selected.hint)
        return selected.option,false,selected
    end
    if id=="filter" then
        u:button(u.pure and "深度净化 · 切回普通" or "普通净化 · 切换深度净化",function() u.pure=not u.pure end)
        return u.pure and "pure" or nil
    end
    if id=="bench" then
        u:button(u.fine and "精拆 · 切换到快拆" or "快拆 · 切换到精拆",function() u.fine=not u.fine end)
        u:text("每次拆一件，精拆时间较长，熟练度影响回收。")
        return u.fine and "fine" or "quick"
    elseif id=="kitchen" then
        u:button(u.smoke and "烟熏鱼 · 切回盐渍" or "盐渍鱼 · 切换烟熏",function() u.smoke=not u.smoke end)
        return u.smoke and "smoke" or nil
    end
end
function V.receipt(u,s,t,report)
    if report and report.station=="bench" then
        u:head("实际回收")
        if t and t.recipe and t.recipe.recover then
            u:text(t.recipe.name.." · "..report.minutes.." 分钟"..
                (report.failed and " · 分拣失手，只保住原件" or (report.score and " · "..math.floor(report.score).." 分" or "")))
        end
        for _,id in ipairs(A.keys(report.items)) do u:text(A.goods[id].name.." × "..report.items[id]) end
        return true
    end
end
return V
