-- Per-instance salvage, customer custody and metered electricity.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local Plans=require("Harbor.StationPlans")
local P={}
local R=C.repair
local function point(s,id)
    for _,p in ipairs(s.places) do if p.id==id and not p.stowed then return p end end
    error("请选择现场工位")
end
function P.lit(s,id)
    if A.power(s) then return true end
    if not s.lamp or s.lamp<=s.now then return false end
    if not s.lampX then return true end
    local p=point(s,id)
    return (p.x-s.lampX)^2+(p.y-s.lampY)^2<=C.light.radius^2
end
function P.light(s,id,mode)
    local p=point(s,id)
    if mode=="refill" or (s.opening and s.opening.rules==4 and (mode=="Kerosene" or mode=="FishOil")) then
        assert((s.oil or 0)+C.costs.lampMinutes<=C.light.oilCapacity,"油灯容量不足")
        A.move(s,mode=="refill" and "Gas" or mode,1,"room",nil)
        s.oil=(s.oil or 0)+C.costs.lampMinutes
        if s.light=="oil" then s.lamp=s.now+s.oil end
        return
    end
    if mode=="off" then s.lamp,s.light=nil,nil return end
    assert(not A.power(s),"白天已接通市电")
    assert(mode=="battery" or mode=="oil","灯具类型错误")
    assert((s[mode] or 0)>0,"灯具已耗尽，请补油或更换灯具")
    s.light,s.lamp,s.lampX,s.lampY=mode,s.now+s[mode],p.x,p.y
end
function P.burn(s)
    if s.light then
        s[s.light]=math.max(0,(s[s.light] or 0)-1)
        if s[s.light]==0 then s.light=nil end
    end
    if A.power(s) then
        s.battery=math.min(C.light.battery,(s.battery or 0)+1)
        s.lamp,s.light=nil,nil
    end
end
function P.recipe(s,id,option)
    local r=A.copy(assert(A.recipes[id],"未知工位"))
    local plan=Plans.find(s,id,option)
    if plan then
        r.name,r.step,r.minutes=plan.name,plan.step,plan.minutes
        r.input,r.output,r.failure=A.copy(plan.input),A.copy(plan.output or {}),A.copy(plan.failure)
        r.game,r.automatic,r.threshold="timing",false,C.game.bonusAt
        if plan.manual then r.energy,r.power="manual",nil else r.watts=plan.watts end
        if plan.recover then
            -- The salvage bonus is one hidden component, not +1 to every stack.
            r.mode,r.recover,r.hiddenOutput,r.bonus=option,plan.recover,true,0
        else r.bonus=1 end
    elseif id=="bench" and (option=="quick" or option=="fine") then
        r.step="scrap."..option
        r.name=option=="fine" and "精拆" or "快拆"
        r.minutes=option=="fine" and 22 or 8
        r.input,r.output,r.failure={Scrap=1},{},{SpareParts=1}
        r.game,r.bonus,r.hiddenOutput,r.mode="timing",0,true,option
        if option=="quick" then r.energy,r.power="manual",nil end
    elseif id=="kitchen" and option=="smoke" then
        r.name,r.step,r.minutes="烟熏鱼","smoke",16
        r.input,r.output={Minnow=2,Gas=1},{Food=3}
        r.energy="fuel"
    elseif id=="kitchen" and require("Harbor.Meal").enabled(s) then
        require("Harbor.Meal").recipe(r,option)
    elseif id=="filter" and option=="pure" then
        r.name,r.step,r.minutes="深度净化","pure",45
        r.input,r.output={RawWater=3,Gas=1},{CleanWater=3}
    elseif id=="repair" then r.energy="light" end
    r.step=r.step or id
    return r
end
local function parts(o,supply)
    o.input,o.customer,o.cost,o.supply={},{},0,supply
    for k,n in pairs(A.recipes.repair.input) do
        if supply=="room" or (supply=="mixed" and k=="SpareParts") then
            o.input[k]=n
            local unit=o.estimate and o.estimate.unit[k] or R.parts[k]
            o.cost=o.cost+unit*n
        else o.customer[k]=n end
    end
end
function P.commission(s,supply,source,inspector)
    assert(not s.commission,"已有委托，请先处理")
    local r=A.recipes.repair
    local w=s.staff[inspector]
    local skill=w and w.skill or 10
    local o={id=A.id(s,"customer"),object=A.id(s,"原件"),at=s.now,source=source or 1,
        diagnosis=skill>=15 and "传动轴偏磨 · 检查轴套与密封圈" or skill>=8 and "传动轴异常 · 需要两个部件" or "有异响 · 需进一步排查",
        inspector=w and w.name or "自己",client=assert(R.clients[source or 1],"客户来源未登记"),
        fee=R.quote,due=s.now+r.deadline}
    if s.opening and s.opening.rules==4 then
        -- Freeze the official replacement prices shown at inspection. Valuing
        -- existing stock does not charge cash, or change if the market moves.
        local market=require("Harbor.Market")
        o.estimate={at=s.now,channel="official",unit={}}
        for k in pairs(r.input) do
            o.estimate.unit[k]=market.price(s,"official",k,true)
        end
    end
    parts(o,supply or "mixed")
    s.commission=o
    return o.id
end
function P.terms(s,supply,price,deadline)
    local o=assert(s.commission)
    assert(not o.accepted,"合约已签订")
    assert(supply=="customer" or supply=="room" or supply=="mixed" or supply=="provided","供料不明")
    parts(o,supply)
    o.fee=A.int(price,10000)
    o.due=s.now+A.int(deadline,2880)
end
function P.answer(s,action)
    local o=assert(s.commission)
    assert(not o.accepted,"不能重复签约")
    if action=="reject" then s.commission=nil return end
    if action=="counter" then
        assert(not o.haggled,"已还价")
        o.fee,o.haggled=math.min(R.counter,o.fee),true
        return
    end
    assert(action=="accept" and o.fee<=R.quote and o.due>s.now,"客户拒绝报价或期限已过")
    o.accepted,o.held=true,true
    for _,k in ipairs(A.keys(o.customer)) do A.add(s,k,o.customer[k],o.id,nil,nil,"customer") end
    A.note(s,o.id.." 已托管客户原件，待开工")
end
function P.supplyIssue(s,o)
    if not o or not o.estimate or not o.accepted then return end
    if not o.held then return "客户原件不在店里" end
    for _,k in ipairs(A.keys(o.customer)) do
        local need=o.customer[k]
        for _,b in ipairs(s.batches) do
            if b.bin==o.id and b.item==k and b.owner=="customer" and b.quality>0
                and (not b.expires or b.expires>s.now) then need=need-b.n end
        end
        if need>0 then return "客户供料失效 · 缺"..A.goods[k].name.." ×"..need end
    end
end
function P.queue(s,t,r,option)
    t.option=option
    if r.service then
        local o=s.commission
        assert(o and o.accepted and not o.task and not o.done,"请先检查并接受维修报价")
        t.input,t.left,t.due,t.order=A.copy(o.input),1,o.due,o.id
        o.task=t.id
    end
end
-- Identity is derived from the original stack and offset, never from who opened
-- the panel, the chosen method, or the number of retries.
function P.prepare(s,t,r)
    if not r.mode then return end
    local b
    for _,lot in ipairs(s.batches) do
        if lot.item=="Scrap" and lot.bin=="work"..t.id then b=lot break end
        if lot.item=="Scrap" and (lot.bin=="feed"..t.station or lot.bin=="room") and
            (not t.batches or not t.batches.Scrap or t.batches.Scrap==lot.id)
            and (not b or lot.bin=="feed"..t.station) then b=lot end
    end
    if not b then return end
    local serial=(b.origin or b.id).."/"..((b.offset or 0)+(b.bin=="work"..t.id and 0 or b.n-1))
    local h=0
    for i=1,#serial do h=(h*31+serial:byte(i))%104729 end
    t.salvage={instance=serial,grade=h%100,inside=h%2==0 and "SpareParts" or "IronIngot"}
end
function P.output(s,t,r,skill)
    if r.service then return {} end
    if not r.mode then return end
    local item=assert(t.salvage,"待拆原件失效")
    if r.recover then
        -- A failed sort preserves just the original component. A good sort
        -- recovers the chosen material. Only an excellent cut keeps both.
        local out={[t.failed and item.inside or r.recover]=1}
        if not t.failed and t.score and t.score>=r.threshold then
            out[item.inside]=(out[item.inside] or 0)+1
        end
        return out
    end
    if t.failed then return {SpareParts=1} end
    local out={[item.inside]=1}
    if r.mode=="fine" then
        out.SpareParts=(out.SpareParts or 0)+1
        if item.grade<math.min(100,15+(skill or 0)*2) then out.IronIngot=(out.IronIngot or 0)+1 end
    end
    return out
end
function P.finish(s,t,r,report)
    if r.mode then
        report.salvage=t.salvage
        t.salvage=nil
    elseif r.service then
        local o=s.commission
        assert(o and o.id==t.order and o.task==t.id)
        o.task=nil
        if t.failed then
            o.rework=(o.rework or 0)+1
            s.trust=s.trust-1
            A.note(s,"维修失败 · 需要补料返工")
        else
            o.done=s.now+1
            A.note(s,"维修完成 · 请通知客户取回")
        end
    end
end
function P.cancel(s,t)
    local o=s.commission
    if o and o.task==t.id then o.task=nil end
end
function P.handover(s,t,before,after)
    if s.commission and s.commission.task==t.id then s.commission.assignee=after end
end
function P.notify(s,id)
    local o=s.commission
    assert(o and o.id==id and o.done and not o.pickup,"未完工或已通知")
    o.pickup=s.now+R.pickup
end
-- The quoted cost is for one attempt. Every failed attempt consumed its
-- workshop material. Reuse the saved rework count for older active contracts.
-- The net is informational: material was paid for when acquired.
function P.settlement(o,at)
    local late=at>o.due
    local fee=late and o.fee*R.latePercent//100 or o.fee
    local materials=o.cost*(1+(o.rework or 0))
    return fee,materials,fee-materials,late
end
function P.deliver(s,id)
    local o=s.commission
    assert(o and o.id==id and o.pickup and o.pickup<=s.now and o.held,"客户尚未到场或已交还")
    local issue=P.supplyIssue(s,o)
    assert(not issue,issue)
    for k,n in pairs(o.customer) do A.move(s,k,n,id,nil) end
    local actual,materials,net,late=P.settlement(o,s.now)
    A.money(s,late and "逾期维修" or "维修服务",actual,id)
    s.trust=s.trust+(late and -1 or 1)
    require("Harbor.People").record(s,o.client or R.clients[o.source or 1],
        late and "维修迟交" or "按期交还",late and -1 or 1,id.."/交付",nil,true)
    o.held,o.returned,o.actual=false,s.now,actual
    o.materials,o.net=materials,net
    s.serviceReceipts=s.serviceReceipts or {}
    s.serviceReceipts[id]=o
    s.commission=nil
    local label=o.estimate and "扣料后估余 " or "料后 "
    A.note(s,"交还 "..o.object.." · 实收 "..actual.." CP · "..label..net.." CP")
    return id
end
local Electricity=require("Harbor.Electricity")
P.power=Electricity.meter
P.settlePower=Electricity.boundary
return P
