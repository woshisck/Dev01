-- The top of the repair bench is usable before the key to the lower cabinet
-- arrives. These are ordinary single-portion production jobs, never commissions.
local A=require("Harbor.Accounts")
local J={}
local plans={
    grindScale={
        id="repair",toolJob=true,name="研磨鱼鳞",step="grindScale",job="repair",minutes=8,
        input={FishScale=1},output={GrindingPowder=1},energy="manual"
    },
    gearPolish={
        id="repair",toolJob=true,name="抛光齿轮",step="gearPolish",job="repair",minutes=15,
        input={RustGear=1,Polish=1},output={NewGear=1},failure={RustGear=1},
        game="gearPolish",bonus=0,energy="electric",power=1,watts=120
    }
}
local function enabled(s)
    return s.opening and s.opening.rules==4 and not s.opening.free and s.opening.gift
end
local function current(s)
    for _,t in ipairs(s.work) do
        if not t.closed and t.station=="repair" then return t end
    end
end
local function customer(s) return s.commission or s.opening.pump end
function J.recipe(s,id,option)
    if id~="repair" or not plans[option] then return end
    assert(enabled(s) and not s.opening.outside,"请回店内维修台")
    assert(not customer(s) and not current(s),"维修台已占用，请先处理手头的原件")
    return A.copy(plans[option])
end
function J.work(s,option)
    local W=require("Harbor.Workshop")
    assert(enabled(s) and not s.opening.outside and not s.playerTask and not s.carry,"请先回维修台并腾出手")
    local plan=assert(plans[option],"没有这项工序")
    local t=current(s)
    if not t then
        t=W.queue(s,"repair",1,"player",plan.game~=nil,nil,nil,option)
    end
    assert(t.option==option and t.worker=="player" and t.recipe.toolJob,"维修台已有其他安排")
    local why=W.ready(s,t)
    assert(not why,why)
    return t.id
end
function J.entry(u,s,go)
    if not enabled(s) then return end
    local t=current(s)
    if t and t.recipe and t.recipe.toolJob then
        go(u,"继续处理 · "..t.recipe.name,"openProcesses")
        if customer(s) then u:text("请先腾出工作台，再处理顾客的水泵。") end
        return true
    end
    if not t and not customer(s) then go(u,"材料加工 · 研磨鱼鳞与抛光齿轮","openProcesses") end
end
local function stock(s,k) return A.count(s,k,"room")+A.count(s,k,"feedrepair") end
function J.guide(u,s,walk)
    if not enabled(s) then return end
    local t=current(s)
    local resume=t and t.recipe and t.recipe.toolJob
    local materials=stock(s,"FishScale")>0 or stock(s,"RustGear")>0 or A.count(s,nil,"bufferrepair")>0
    if resume or (not t and not customer(s) and materials) then
        u:button("维修台 · 研磨鱼鳞与抛光齿轮",function() walk(u,s,"repair") end,"choice")
        return true
    end
end
function J.panel(u,s,action,primary,wait,done)
    if not enabled(s) then return end
    local W=require("Harbor.Workshop")
    local t=current(s)
    local function run(button,text,option)
        button(u,text,function(x) return J.work(x,option) end,nil,function(id) done(u) u.walk=id end)
    end
    if A.count(s,nil,"bufferrepair")>0 then
        action(u,"把暂存成品放进储物箱",function(x)
            assert(W.collect(x,"bufferrepair")>0,"储物箱已满")
        end)
    end
    if t then
        assert(t.recipe and t.recipe.toolJob,"正在处理客户的原件")
        if t.pending then return u:text("成品待取，先腾出一格储物空间。") end
        if t.id==s.playerTask then return wait(u,s) end
        local minutes=t.minutes or W.duration(s,t)
        run(primary,"继续"..t.recipe.name.." · 余 "..(minutes-t.progress).." 分",t.option)
        action(u,"撤单并退回原料",function(x)
            local job=current(x)
            assert(job and job.id==t.id and job.recipe.toolJob,"工单已变更")
            W.cancel(x,job)
        end)
        return
    end
    if customer(s) then return u:text("请先交还送修件。") end
    local function minutes(option)
        return W.duration(s,{worker="player",station="repair",recipe=plans[option]})
    end
    u:text(("箱内与台上    鱼鳞 ×%d    生锈齿轮 ×%d    抛光剂 ×%d"):format(stock(s,"FishScale"),stock(s,"RustGear"),stock(s,"Polish")))
    u:head("鱼鳞 ×1 → 研磨粉 ×1")
    local canGrind=stock(s,"FishScale")>0
    local canPolish=stock(s,"RustGear")>0 and stock(s,"Polish")>0
    run(canGrind and primary or action,"研磨鱼鳞 · "..minutes("grindScale").." 分","grindScale")
    u:head("生锈齿轮 ×1 ＋ 抛光剂 ×1 → 崭新齿轮 ×1")
    run(canPolish and not canGrind and primary or action,"亲手抛光齿轮 · "..minutes("gearPolish").." 分","gearPolish")
    u:text("先涂抛光剂。按住左键打磨，松开让齿轮降温。")
end
return J
