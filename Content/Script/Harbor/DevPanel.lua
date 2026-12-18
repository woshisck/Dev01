-- Required only by the Development branch of Harbor.Port. The official controller
-- and GM controller never share a model, inventory, saved blob or pending actions.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local D=require("Harbor.Day")
local W=require("Harbor.Workshop")
local S=require("Harbor.Snapshot")
local P=require("Harbor.DevProfile")
local L=require("Harbor.DevLab")
local V={}

local function audit(g,label,result,from,to,id)
    if not g.tracing then return end
    local s=g.test and g.test.s
    g.serial=g.serial+1
    table.insert(g.logs,{no=g.serial,at=s and s.now or 0,version=g.profile.version,seed=g.originSeed or g.seed,
        id=id or "GM-"..g.serial,label=label,result=tostring(result),before=from,after=to})
    while #g.logs>g.profile.run.capacity do table.remove(g.logs,1) end
end

local function tag(s,version)
    for _,rows in ipairs({s.work,s.batches,s.staff,s.orders,s.bills,s.queue,s.samples,s.hazards or {},s.excluded or {}}) do
        for _,row in pairs(rows) do row.devVersion=row.devVersion or version end
    end
    for i=#s.ledger,1,-1 do
        local row=s.ledger[i]
        if row.devVersion then break end
        row.devVersion=version
    end
end
local function choose(g,s)
    if not g.test then g.playerPause=g.manual end
    local test=setmetatable({s=s,qty=1,price=C.goods[1].base,item=C.goods[1].id,channel="official",
        stack={},speed=1,workers={},actions={},handle=g.nextHandle+1000000},g.meta)
    s.debug=true
    test:clearTrade()
    g.test=test
    g.restore=s.now
    g.page="main"
end
local function newTest(g,copy)
    local s=copy and A.copy(copy) or P.new(g.profile,g.seed)
    if copy then
        local base=P.load("")
        P.transition(base,g.profile,s)
        tag(s,base.version)
    end
    choose(g,s)
    g.originSeed=s.community and s.community.seed or s.seed
    audit(g,copy and "复制当前局" or "固定种子新局",g.originSeed,0,s.cash)
end
local function save(g)
    local s=g.test.s
    assert(not s.game and not g.test.walk,"到位或结束小游戏后再存")
    local blob="GM1"..S.pack({version=C.version,profile=g.profile.source,s=s,seed=g.originSeed,manual=g.manual})
    assert(#blob<=16777216,"测试快照超过 16 MiB")
    g.writing=blob
    g.message="正在写入独立测试快照"
end
local function restore(g)
    assert(g.snapshot:sub(1,3)=="GM1","没有有效测试快照")
    local state=S.unpack(g.snapshot:sub(4))
    local s=state.s
    assert(state.version==C.version and s.debug and s.version==C.version and not s.game,"测试档版本或状态不符")
    W.validate(s.places)
    local profile=P.load(state.profile)
    P.with(profile,L.check,s)
    g.previous,g.profile=g.profile,profile
    choose(g,s)
    g.resumeManual=state.manual==true
    g.seed,g.originSeed=state.seed,state.seed
    audit(g,"恢复测试档",s.now,nil,s.cash)
end
local function change(g,label,fn,id)
    local t=g.test
    local s=t.s
    assert(s.debug and not s.ending,"本次测试已结束，请重置")
    local before=A.balance(s)
    local x=A.copy(s)
    local ok,result,source=pcall(P.with,g.profile,fn,x)
    if not ok then
        audit(g,label,result,before,before,id)
        error(result,0)
    end
    t.s=x
    g.message=result or "已执行 · "..label
    audit(g,label,g.message,before,A.balance(x),source or id)
    if s.now~=x.now then g.restore=x.now end
end
local function step(g,minutes)
    change(g,"推进 "..minutes.." 分钟",function(s)
        local start=s.now
        for _=1,minutes do
            if D.stop(s) then break end
            D.minute(s,s.now+1,false,nil,g.world)
        end
        return "推进 "..(s.now-start).." 分钟"..(D.stop(s) and " · 关闭 GM 处理当前事件" or "")
    end)
end

local function main(v,g,u)
    local test=g.test
    local s=test and test.s or u.s
    if test then
        v:button("返回正式局 · 丢弃未存测试进度",function()
            g.test,g.page,g.restore=nil,nil,u.s and u.s.now or nil
            g.resumeManual,g.playerPause=g.playerPause,nil
            g.message=nil
        end)
    elseif u.s and not u.s.game then
        v:button("复制当前局到独立测试区",function() newTest(g,u.s) end)
    end
    v:button("新建 / 重置测试局 · 种子 "..g.seed,function() newTest(g) end)
    v:input("下次开局种子",g.seed,function(value)
        local n=tonumber(value)
        assert(math.type(n)=="integer" and n>=0 and n<=4294967295,"需要 0 至 4294967295 的整数")
        g.seed=n
    end)
    for _,delta in ipairs({1,100,10000}) do
        v:button("种子 +"..delta,function() g.seed=(g.seed+delta)%4294967296 end)
    end
    v:button("恢复配置种子",function() g.seed=g.profile.run.seed end)
    if g.snapshot~="" then v:button("读取测试快照",function() restore(g) end) end
    if test then
        v:button("写入测试快照",function() save(g) end)
        v:head("时间 · 面板内暂停")
        for _,n in ipairs({1,10,C.market.period,1440}) do
            v:button("单步 "..n.." 分钟",function() step(g,n) end)
        end
        v:button("推进至下一次收票",function()
            local delta=(C.day.ticketAt-s.now)%1440
            step(g,delta==0 and 1440 or delta)
        end)
    end
    v:head("开发工具")
    for _,pair in ipairs({{"inject","资金与物资"},{"crew","人员、技能与计划"},{"events","事件与机制"},
        {"inspect","状态与交易追踪"},{"profile","配置校验与回滚"},{"lab","联合沙盒"},{"history","记录与导出"},{"qa","验收记录"}}) do
        if test or pair[1]=="profile" or pair[1]=="lab" or pair[1]=="history" or pair[1]=="qa" or (s and pair[1]=="inspect") then
            v:button(pair[2].."    ›",function() g.page=pair[1] end)
        end
    end
end

local function draw(g,u)
    local v=setmetatable({rows={},actions={},handle=g.nextHandle,qty=g.qty,item=C.goods[g.goods].id},g.meta)
    g.view=v
    local s=g.test and g.test.s or u.s
    v:head((g.test and "测试局 · 独立存档" or "正式局 · 只读").."    "..g.profile.version)
    if s then v:text(v.time(s.now).."    "..A.balance(s).." CP    随机状态 "..s.seed) end
    if g.page~="main" then v:button("‹  GM 主页",function() g.page="main" end) end
    v:button("关闭 GM    F9",function() g.page=nil end)
    if g.message then v:text(tostring(g.message)) end
    if g.page=="main" then main(v,g,u)
    else
        local ok,err=pcall(function()
            local fn=require("Harbor.DevActions")[g.page]
            local active=g.page=="events" or g.page=="inject" or g.page=="crew"
            P.with(active and g.profile or nil,fn,v,g,s,change,audit)
        end)
        if not ok then v:text("工具不可用 · "..tostring(err)) end
    end
    g.nextHandle=v.handle
    return v.rows
end

local function underlying(u,g,cmd,arg,focus,bag,world)
    if not g.test then
        local out=u:call(cmd,arg,focus,bag,world)
        if out.page=="home" or out.page=="menu" then
            table.insert(out.rows,{"开发工具    F9","dev:menu"})
        end
        out.hud=(out.hud or "").."   [F9] GM"
        return out
    end
    local t=g.test
    local before=A.balance(t.s)
    local prior=t.s
    local queued=prior.queue[1]
    local label
    if cmd:match("^do") then
        for _,r in ipairs(t.rows or {}) do if r[2]==cmd then label=r[1] break end end
    end
    local out=P.with(g.profile,t.call,t,cmd,arg,focus,nil,world)
    if t.s~=prior then
        t.s=P.new(g.profile,g.seed,t.s.mode)
        g.originSeed=g.seed
        out=P.with(g.profile,t.call,t,"dev:paint","",focus,nil,world)
        g.restore=t.s.now
    end
    tag(t.s,g.profile.version)
    -- Never let a new-game, menu or wake callback switch save namespaces.
    t.s.debug=true
    out.save=nil
    out.dev=true
    out.hud="[GM 测试局]   "..(out.hud or "").."   [F9] GM"
    if cmd=="tick" and t.s.wake==arg and not g.writing then
        local ok,err=pcall(save,g)
        if not ok then out.notice="测试快照未保存 · "..tostring(err) end
    end
    if cmd~="dev:paint" and (cmd~="tick" or before~=A.balance(t.s) or D.stop(t.s)) then
        local latest=t.s.ledger[#t.s.ledger]
        local q=queued or t.s.queue[1]
        local key=q and q.id or latest and before~=A.balance(t.s) and latest.id
        audit(g,label or cmd,t.message or out.notice or arg,before,A.balance(t.s),key)
    end
    return out
end

function V.route(u,cmd,arg,focus,bag,world,debugFile,profile,manual)
    if not u.devPanel then
        local p=P.load("")
        u.devPanel={meta=getmetatable(u),seed=p.run.seed,profile=p,snapshot=debugFile or "",
            logs={},serial=0,tracing=true,nextHandle=100000000,qty=1,goods=1,person=1,recipe=1,filter=1}
    end
    local g=u.devPanel
    g.manual=manual==true
    g.world=world
    if profile and (cmd=="init" or cmd=="gm" or cmd=="dev:menu") then g.csv=profile end
    if cmd=="gmSaved" then
        if arg==1 then
            if g.writing then g.snapshot=g.writing end
            if g.pendingRecord then g.lastRecord=g.pendingRecord end
            g.message="已写入 Saved/HarborQA"
        else g.message="写入失败，检查 Saved/HarborQA 权限" end
        g.writing,g.export,g.pendingRecord=nil,nil,nil
        cmd="dev:paint"
    elseif cmd=="gmStep" then
        if g.job and not g.paused then
            local ok,done,a,b=pcall(g.job)
            if not ok then
                g.job=nil
                g.message="推演终止 · "..tostring(done)
                audit(g,"市场对照",g.message)
            elseif done then
                g.baseline,g.intervention,g.job=a,b,nil
                g.message="推演完成 · "..L.names[b.scenario]
                audit(g,"市场对照",g.message)
            else g.message=L.names[b].." · 第 "..a.." / "..g.profile.run.days.." 天" end
        end
        cmd="dev:paint"
    elseif cmd=="gm" or cmd=="dev:menu" then
        if g.page then g.page=nil
        elseif not (g.test or u).s or not (g.test or u).s.game then g.page="main" end
        cmd="dev:paint"
    elseif g.page then
        if cmd=="open" then g.page=nil
        elseif g.view and g.view.actions[cmd] then
            local fn=g.view.actions[cmd]
            g.message=nil
            local ok,err=pcall(fn,arg)
            if not ok then
                g.message=tostring(err):gsub("^.-:%d+: ","")
                audit(g,"拒绝",g.message)
            end
        end
        cmd="dev:paint"
    end
    local out=underlying(u,g,cmd,arg,focus,bag,world)
    if g.page then
        out.rows=draw(g,u)
        out.title,out.page,out.wide="GM  /  开发专用","dev-"..g.page,true
        out.skip,out.game=nil,nil
    else g.view=nil end
    if g.restore then out.restore=g.restore g.restore=nil end
    if g.resumeManual~=nil then
        out.manualRestore=g.resumeManual and "paused" or "running"
        g.resumeManual=nil
    end
    if g.page~="lab" then g.job,g.paused=nil,nil end
    out.devStep=g.job~=nil and not g.paused
    out.devSave,out.devLog=g.writing,g.export
    return out
end
return V
