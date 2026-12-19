local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local W=require("Harbor.Workshop")
local D=require("Harbor.Day")
local V={}
local jobs={"cook","water","scrap","repair","stall","carry"}
local function nextJob(current,skip)
    for i,k in ipairs(jobs) do
        if current==k then
            local j=jobs[i%#jobs+1]
            return j==skip and jobs[(i+1)%#jobs+1] or j
        end
    end
end
local function name(s,i)
    return i=="pool" and "自动派工" or s.staff[i] and s.staff[i].name or "自己"
end
local People=require("Harbor.People")
local Production=require("Harbor.Production")
local Options=require("Harbor.ProductionPanel")
local function enabled(b) return b and "开" or "关" end
local function temporary(u,s,w,key,label,limit)
    u:input(label,w[key] or 0,function(str)
        local value=tonumber(str)
        assert(value and math.type(value)=="integer" and value>=0 and value<=limit,"请输入 0 至 "..limit.." 的整数")
        local ok,msg=A.commit(s,"授权"..(s.serial+1),function(x)
            x.serial=x.serial+1
            local owner=assert(x.staff[u.person],"该员工已离职")
            assert(owner.contract==w.contract,"合同已变化")
            owner[key]=value
        end)
        assert(ok,msg)
        u.message=label.." 已调整，未修改授权模板"
    end)
end
local function contract(u,s,i,w)
    local untilAt=People.forecast(s,i)
    local time=u.time(untilAt):sub(-5)
    local activity=w.busy or w.haul or w.activeTask or (w.serving and "看摊") or "无任务"
    u:head(w.name.." · "..(W.on(s,w) and "在岗" or "休息").." · "..w.wage.." CP / 日")
    u:text(w.contract.." · 入职 "..u.time(w.joined).." · 当班至 "..time.." · "..activity)
    if w.noPath then
        u:text("路径受阻 · 计划 "..u.time(w.noPath.retry).." 重试。请检查通道。")
        u:act("立即重新找路",function(x) x.staff[i].noPath=nil end)
    end
    for _,t in ipairs(s.work) do
        if not t.closed and t.worker==i and t.blocked then
            u:button(t.id.." · "..W.recipe(t).name.." · "..t.blocked,function() u.workers[t.station]=nil u:go(t.station) end)
        end
    end
    if w.reminder and w.reminder.untilAt>s.now then u:text(w.reminder.body) end
    u:button("特长与培养记录",function() u:go("training") end)
    u:button("谈话与交往记录",function() u:go("person") end)
    u:act("主岗 "..C.jobs[w.main].."   ›",function(x) x.staff[i].main=nextJob(w.main,w.second) end)
    u:act("副岗 "..C.jobs[w.second].."   ›",function(x) x.staff[i].second=nextJob(w.second,w.main) end)
    u:act("允许副岗补位 · "..enabled(w.secondary~=false),function(x) x.staff[i].secondary=w.secondary==false end)
    u:act("允许搬运 · "..enabled(w.carry),function(x) x.staff[i].carry=not w.carry end)
    u:act("销售代理 · "..enabled(w.trade),function(x) x.staff[i].trade=not w.trade end)
    temporary(u,s,w,"limit","单笔含费上限",99999)
    temporary(u,s,w,"floor","销售底价",9999)
    if s.opening and s.opening.rules==4 then
        local item=w.windowItem or "Food"
        u:act("营业窗授权 · "..(item=="Food" and "可售熟食" or "仅值守").."  ›",function(x)
            local p=assert(x.staff[i],"员工已离开")
            assert(p.contract==w.contract,"合同已变化")
            p.windowItem=item=="Food" and "none" or "Food"
        end)
        temporary(u,s,w,"windowUnits","每单最多份数",9999)
        if not w.windowUnits then u:text("当前不限份数。填 0 暂停普通授权。") end
        u:act(("确认当班看窗    %02d:%02d 至 %02d:%02d"):format(C.shift.from//60,C.shift.from%60,
            C.shift.to//60,C.shift.to%60),function(x)
            assert(x.staff[i] and x.staff[i].contract==w.contract,"合同已变化")
            require("Harbor.Shutter").assign(x,i)
        end)
    end
    u:act("保存当前授权为个人模板",function(x)
        x.staff[i].authority={floor=w.floor or 0,limit=w.limit,trade=w.trade,carry=w.carry,
            windowItem=w.windowItem,windowUnits=w.windowUnits}
    end)
    u:act("恢复个人授权模板",function(x)
        local template=w.authority or {floor=0,limit=C.candidates[i].limit,trade=C.candidates[i].main=="stall",carry=true}
        x.staff[i].windowItem,x.staff[i].windowUnits=template.windowItem,template.windowUnits
        for k,v in pairs(template) do x.staff[i][k]=v end
    end)
    if w.debt>0 then u:act("补发欠薪 "..w.debt.." CP",function(x) D.payWages(x,i) end) end
    u:head("工时与约定")
    if w.extra==A.day(s) then u:text("同意延长本班至 "..time)
    elseif s.now%1440<C.shift.to then
        local minutes=math.min(u.more or C.shift.extra,C.shift.extra)
        u:input("加班分钟",minutes,function(str) u.more=A.int(tonumber(str),C.shift.extra) end)
        u:act("申请延至 "..u.time(C.shift.to+minutes):sub(-5).." · 最多 "..math.ceil(w.wage*minutes/(2*C.shift.extra)).." CP",
            function(x) W.overtime(x,i,minutes) end)
    end
    if not w.promise or w.promise.kept then
        u:act("承诺发放 5 CP 津贴 · 一日内兑现",function(x)
            x.staff[i].promise={id=A.id(x,"津贴"),amount=5,due=x.now+1440}
        end)
    else
        local p=w.promise
        u:act("支付津贴 "..p.amount.." CP · 截止 "..u.time(p.due),function(x)
            A.money(x,"员工津贴",-p.amount,p.id)
            x.staff[i].promise.kept=true
            People.record(x,i,"兑现津贴",1,p.id.."/付")
        end)
    end
    for j=#s.bills,math.max(1,#s.bills-12),-1 do
        local b=s.bills[j]
        if b.contract==w.contract then
            u:text(u.time(b.at).." · "..(b.extra and "加班" or "工资").." "..b.amount.." CP · "..(b.paid and "已付" or "待补发"))
        end
    end
    u:act("结清当班工资并解除合同",function(x) D.depart(x,i) end,function() u.person=nil end)
end
function V.staff(u,s)
    if u.section then u:section("left","候选与签约") end
    u:head("已签约 "..#A.keys(s.staff).." / "..C.staffLimit.."    "..u.time(C.shift.from):sub(-5).." – "..u.time(C.shift.to):sub(-5))
    u:button("本区候选 · 查看合同",function() u:go("recruitment") end)
    if u:near("hire") then
        u:text("当班按日计薪，每日 "..u.time(C.day.wageAt):sub(-5).." 结算。")
        for i,c in ipairs(C.candidates) do
            if People.accepting(s,i) then
                local label=c.name.." · "..C.jobs[c.main].."   "..(c.skill>=15 and "熟手" or c.skill>=8 and "有经验" or "入门").."   "..c.wage.." CP / 日"
                u:act("签约  "..label,function(x)
                    assert(People.accepting(x,i) and u:near("hire"),"已离开招工现场")
                    W.hire(x,i)
                end,function() u.person=i end)
            end
        end
    end
    if u.section then u:section("right","合同与授权") end
    local ids=A.keys(s.staff)
    if #ids==0 then
        u:head("暂无员工")
        u:text("开市后可在左侧查看本区候选，点击姓名核对工钱与班次后签约。")
        u:text("员工入职后，在这里调整主副岗、搬运和交易权限。到设备旁可示范工序。")
    end
    if not s.staff[u.person] then u.person=ids[1] end
    for _,i in ipairs(ids) do
        local w=s.staff[i]
        u:button((u.person==i and "● " or "")..w.name.." · "..C.jobs[w.main].." / "..C.jobs[w.second].."   "..(W.on(s,w) and "在岗" or "休息"),
            function() u.person=i end)
    end
    if u.person then contract(u,s,u.person,s.staff[u.person]) end
end
function V.workAlert(u,s)
    for _,row in ipairs(s.workAlert or {}) do
        u:head(A.recipes[row.station].name.." · "..row.id)
        u:text(row.body)
    end
    u:text("请检查库存保鲜时间，补充新原料后再派工。")
    u:act("查看工坊",function(x) x.workAlert=nil end,function() u.page="workshop" end)
    u:act("知道了",function(x) x.workAlert=nil end,function() u.page=nil end)
end
function V.workshop(u,s)
    local due,estimate=require("Harbor.Electricity").totals(s)
    u:text("供电 "..(not A.power(s) and "中断" or s.unpaid and "停供" or "正常").."    "..(s.unpaid and "电费逾期" or "电费按表累计"))
    u:button(("电费账单   待缴 %.2f CP    本期预计 %.2f CP"):format(due/100,estimate/100),function() u:go("energy") end)
    if s.unpaid then
        u:text("请结清逾期电费后复机。手动关闭的设备会保持关闭。")
        if s.opening and s.opening.rules==4 then u:text("可先在食品台手工腌鱼，或继续接修。") end
    end
    for _,r in ipairs(C.recipes) do
        u:button(r.name.."    "..W.status(s,r.id),function() u.workers[r.id]=nil u:go(r.id) end)
    end
    u:button("门口摊位",function() u:go("stall") end)
    if u:near("store") or u:near("bed") or u:near("kitchen") or u:near("bench") or u:near("filter") or u:near("repair") then
        u:button("调整室内布局",function() u:go("layout") end)
    end
    u:head("派工顺序 · 同级按交期和登记时间")
    for _,t in ipairs(W.priority(s)) do
        u:button(t.id.."   "..W.recipe(t).name.." · "..name(s,t.worker).." · "..(t.blocked or "执行中")..
            (t.due and " · 截止 "..u.time(t.due) or ""),function() u.workers[t.station]=nil u:go(t.station) end)
    end
end
function V.layout(u,s)
    local Room=require("Harbor.RoomLayout")
    if Room.enabled(s) then return Room.render(u,s) end
    local function outside()
        return u.world and u.world.IsHarborStreet and u.world:IsHarborStreet()
    end
    if outside() then
        u.preview=nil
        u:text("请回到棚屋内调整布局。可通过手环导览前往住处，再按 B。")
        return
    end
    local id=u.layoutId or "kitchen"
    local crate=W.place(s,"crate")
    if crate then
        u:button((id=="crate" and "● " or "")..crate.name..(crate.stowed and " · 已收起" or " · 已摆放"),
            function() u.layoutId="crate" u.preview=nil end)
    end
    for _,r in ipairs(C.recipes) do
        u:button((id==r.id and "● " or "")..r.name,function() u.layoutId=r.id u.preview=nil end)
    end
    local p=u.preview or A.copy(W.place(s,id))
    u.preview=p
    local x,y=W.spot(p)
    local function place(a)
        assert(not outside(),"请回到棚屋内调整布局")
        W.layout(a,id,p.x,p.y,p.face,false,u.world)
        if u.world then
            assert(u.world:CanPlaceHarborCell(p.x,p.y,false) and u.world:CanPlaceHarborCell(x,y,true),"现场被占用或地面不平")
        end
    end
    local ok,reason=pcall(place,A.copy(s))
    u:head("格位 "..p.x..","..p.y.."    操作位 "..x..","..y.."    "..(ok and "可放置" or "不可放置"))
    if not ok then u:text(tostring(reason):gsub("^.-:%d+: ","")) end
    for row=-C.room.depth//2,C.room.depth//2-1 do
        local cells={}
        for col=-C.room.width//2,C.room.width//2-1 do
            local cell=" · "
            for _,q in ipairs(s.places) do
                if q.id~=id and not q.stowed and q.x==col and q.y==row then cell=" ■ " end
            end
            if x==col and y==row then cell=" ◎ " end
            if p.x==col and p.y==row then cell=" ◆ " end
            table.insert(cells,cell)
        end
        u:text(table.concat(cells,"     "))
    end
    for _,v in ipairs({{"上",0,-1},{"下",0,1},{"左",-1,0},{"右",1,0}}) do
        u:button(v[1].."移一格",function() p.x=p.x+v[2] p.y=p.y+v[3] end)
    end
    u:button("旋转 90°",function() p.face=p.face%4+1 end)
    u:button("取消预览",function() u.preview=nil end)
    if ok then u:act("确认摆放",place,function() u.preview=nil end) end
    if id=="crate" then
        local Storage=require("Harbor.Storage")
        local stored=0
        for _,b in ipairs(s.batches) do if Storage.box(b)=="box3" then stored=stored+b.n end end
        u:text("箱内 "..stored.." 件 · 拆箱先落地，私人地面还可放 "..math.max(0,Storage.rules.floorUnits-A.count(s,nil,"floor")).." 件，超出部分暂停处理。")
    end
    u:act(id=="crate" and "收起箱子 · 先放私人地面" or "收起设备",function(a)
        assert(not outside(),"请回到棚屋内调整布局")
        local q=W.place(a,id)
        W.layout(a,id,q.x,q.y,q.face,true)
    end,function()
        u.preview=nil
        if s.crateOverflow then u.page="crateOverflow" u.stack={} u.forfeit=nil end
    end)
end
local function walk(u,id)
    -- Called only after the new job has been accepted. A replaced teaching
    -- walk must release its pupil, and a guide route must never resume on arrival.
    if u.walk and u.walk~=id then W.stopWalk(u.s,u.walk) end
    u.destination=nil
    u.walk=id
    u.page=nil
    u.workers={}
end
local function materials(u,s,r,input,n)
    local max,supplied=100,100
    for _,k in ipairs(A.keys(input)) do
        local room=A.count(s,k,"room",s.source and s.source[k])
        local fed,held=W.contents(s,r.id,k)
        local need=input[k]*n
        u:text(A.goods[k].name.." · 需 "..need.."   机内 "..(fed+held).."   占用 "..held.."   缺 "..math.max(0,need-fed))
        local source=s.source and s.source[k]
        u:text((source and "指定批次 "..source or "仓库").." 可补 "..room.."   补后仍缺 "..math.max(0,need-fed-room))
        max=math.min(max,fed//input[k])
        supplied=math.min(supplied,(room+fed)//input[k])
    end
    if not r.hiddenOutput then
        for _,k in ipairs(A.keys(r.output)) do u:text("产出  "..A.goods[k].name.." × "..(r.output[k]*n)) end
    end
    if not r.service then
        u:input("制作份数",u.qty,function(str) u.qty=A.int(tonumber(str),100) end)
        if max>0 then u:button("按机内可用最大份数 · "..max,function() u.qty=max end)
        else u:text("机内最大 0 份 · 需先补料") end
        if supplied>max then u:button("按仓库补足后最大份数 · "..supplied,function() u.qty=supplied end) end
    end
end
local function receipt(u,s,m)
    local report=s.reports[m.receipt]
    if not report then return end
    local t
    for _,job in ipairs(s.work) do if job.id==report.id:match("^(.-)/") then t=job break end end
    if Options.receipt and Options.receipt(u,s,t,report) then return end
    u:head("最近完成 · "..report.id)
    u:text(report.minutes.." 分钟 · "..(report.failed and "失败" or "完成")..
        (report.score and " · 评分 "..math.floor(report.score) or ""))
    for _,k in ipairs(A.keys(report.items)) do
        u:text(A.goods[k].name.." × "..report.items[k]..(report.quality and " · 品质 "..report.quality or ""))
    end
    if report.gain then
        local i=report.pupil or report.worker
        u:text(People.name(i).." 熟练度 "..report.skill.." → "..report.after.."   +"..report.gain)
    end
end
local function teaching(u,s,r,callback)
    if r.automatic then return end
    if not u:near(r.id) then u:text("走到设备旁才能示范") return end
    local play=r.game~=nil and r.game~=""
    u:text("主角示范 · 本工序熟练度 "..((s.proficiency or {})[r.step or r.id] or 0).." · 每人每工序限一次")
    for _,i in ipairs(A.keys(s.staff)) do
        local w=s.staff[i]
        if W.taught(s,i,r.step or r.id) then
            u:text(w.name.." 已教学，继续工作可提高熟练度")
        else
            local function offer(label,game)
                u:act(label,function(x)
                    assert(u:near(r.id),"请回到设备旁")
                    return callback(x,i,game)
                end,function(result) walk(u,result) end)
            end
            offer("向 "..w.name.." 示范一份 · "..r.name..(play and " · 小游戏" or ""),play)
            if play then offer("普通示范 · "..w.name.." · "..r.name,false) end
        end
    end
end
local function tasks(u,s,id,worker)
    local first=true
    for i,t in ipairs(s.work) do
        if not t.closed and t.station==id then
            local r=W.recipe(t)
            u:head(t.id.." · "..r.name.." · "..name(s,t.worker).."   剩 "..t.left.." 份")
            u:text((t.blocked or "运行中").." · "..t.progress.."/"..(t.minutes or t.baseMinutes or r.minutes).." 分 · 完成 "..(t.portion-1))
            local total=(t.minutes or t.baseMinutes or r.minutes)-t.progress+(t.left-1)*(t.baseMinutes or r.minutes)
            u:text("余下工时约 "..total.." 分"..(t.due and " · 截止 "..u.time(t.due) or " · 无交期"))
            if t.pending then
                u:text("已完工，等待入库。请收取本机暂存成品，或腾出货架。")
            else
                for _,k in ipairs(A.keys(t.input)) do
                    local need,carried=W.shortage(s,t,k)
                    u:text(A.goods[k].name.." · 本份需 "..t.input[k].."   到机缺 "..need.."   在途 "..carried)
                end
            end
            if t.worker=="player" and s.playerTask~=t.id and not t.pending and not (r.automatic and t.loaded) and first then
                u:button("前往操作位续作",function()
                    assert(not s.playerTask,"主角正在忙")
                    walk(u,t.id)
                end)
            end
            if first and not t.loaded and not t.picked then
                u:act("未开工，移至队尾",function(x) W.skip(x,x.work[i]) end)
                if not t.pupil and not r.automatic and next(s.staff) then
                    u:head("按任务示范 · "..t.id)
                    teaching(u,s,r,function(x,pupil,game)
                        W.teachTask(x,x.work[i],pupil,game)
                        return t.id
                    end)
                end
            end
            if not t.order then
                u:act(t.due and "清除交期" or "设定交期 · 两小时后",function(x) x.work[i].due=not t.due and x.now+120 or nil end)
                u:input("剩余交期分钟",t.due and math.max(0,t.due-s.now) or "",function(v)
                    t.due=s.now+A.int(tonumber(v),10080)
                end)
            end
            u:act("关注整单 · "..enabled(t.follow~=false),function(x) x.work[i].follow=t.follow==false end)
            if not t.pupil and not t.pending and not (t.loaded and r.automatic) then
                local n=t.order and 1 or u.qty
                u:act("改派给 "..name(s,worker).." · 剩余改为 "..n.." 份",function(x)
                    assert(worker~="player" or not x.playerTask or x.playerTask==t.id,"主角正在忙")
                    W.reassign(x,x.work[i],n,worker)
                    return t.id
                end,function(result) if worker=="player" then walk(u,result) end end)
            end
            if not t.pending then u:act("取消剩余任务",function(x) W.cancel(x,x.work[i]) end) end
            first=false
        end
    end
end
local function settings(u,s,r,m,input,plan)
    local id=r.id
    u:head("供能与仓储")
    if r.power then
        local watts=r.standbyWatts or C.electricity.standbyWatts
        u:text(("待机 %d W    电表累计 · 看手环缴费"):format(watts))
    end
    if not plan or m.on then u:act(m.on and "关机" or "开机",function(x) x.stations[id].on=not m.on end) end
    if not plan or not m.paused then u:act(m.paused and "恢复工位" or "暂停工位",function(x) x.stations[id].paused=not m.paused end) end
    if r.cartridge then
        u:text("滤芯可用 "..(m.life or 0).." 分钟    更换消耗 "..A.goods[r.cartridge].name.." × 1")
        u:act("自动补充 "..enabled(m.refill),function(x) x.stations[id].refill=not m.refill end)
        if u:near(id) then u:act("手动换滤芯",function(x) W.replace(x,id) end) end
    end
    if not r.power and u:near(id) then u:lamp(s) end
    if not r.service then
        local bin="buffer"..id
        local feed="feed"..id
        local preferred=m.preferStore
        if preferred==nil then preferred=not r.buffer end
        u:text("机内暂存 "..A.count(s,nil,bin).." / "..(m.capacity or r.buffer or 8).." 件")
        u:act("成品优先入库 · "..enabled(preferred),function(x) x.stations[id].preferStore=not preferred end)
        u:act("自动搬运 · "..enabled(m.auto),function(x) x.stations[id].auto=not m.auto end)
        if u:near(id) then
            if A.count(s,nil,bin)>0 then
                u:act("收取暂存成品",function(x) assert(W.collect(x,bin)>0,"仓库已满") end)
            end
            for _,k in ipairs(A.keys(input)) do
                local n=u.qty*input[k]
                u:act("从仓库预放 "..A.goods[k].name.." × "..n,function(x)
                    A.move(x,k,n,"room",feed,x.source and x.source[k])
                end)
            end
            if A.count(s,nil,feed)>0 then
                u:act("取回机内余料",function(x)
                    for _,t in ipairs(x.work) do
                        assert(t.station~=id or t.closed or not t.picked,"等候当前转运完成")
                    end
                    assert(W.collect(x,feed)>0,"仓库已满")
                end)
            end
        end
    end
    u:act("完工提醒 · "..enabled(m.notify~=false),function(x) x.stations[id].notify=m.notify==false end)
end
function V.station(u,s)
    local id=u.page
    local m=s.stations[id]
    if W.place(s,id).stowed then u:text("设备已收起，请回工坊摆放") return end
    u:head(W.status(s,id))
    local option,inspect,plan=Options.options(u,s,id)
    if inspect then return end
    local r=Production.recipe(s,id,option)
    local input=r.service and s.commission and s.commission.input or r.input
    local n=r.service and 1 or u.qty
    local energy=({fuel="燃料",light="照明",manual="手工"})[r.energy] or (r.power and "用电" or "手工")
    local worker=u.workers[id] or m.last or "player"
    if type(worker)=="number" and not s.staff[worker] then
        u:text("上次负责人已离职，请重选执行人")
        worker="player"
    elseif s.staff[worker] and not W.on(s,s.staff[worker]) then
        u:text("负责人未在岗，任务将在到岗后开始。")
    end
    local minutes=plan and W.duration(s,{station=id,recipe=r,worker=worker}) or r.minutes
    u:text(minutes.." 分钟 / 份   "..(r.automatic and "独立运行" or "需要操作员").."   "..energy)
    if plan then
        if r.cartridge then u:text("滤芯剩余 "..(m.life or 0).." 分钟 · 用尽后需零件更换") end
        if plan.step then
            u:text(("亲自操作达到 %d 分，%s"):format(r.threshold,r.recover and "多回收一件。" or "多留一份净水。"))
        end
        if not m.on then
            u:act("开机 · "..A.recipes[id].name,function(x) x.stations[id].on=true end,nil,"primary")
        elseif m.paused then
            u:act("恢复工位",function(x) x.stations[id].paused=false end,nil,"primary")
        end
        u:stepper("制作份数",n.." 份",function() u.qty=math.max(1,n-1) end,function() u.qty=math.min(100,n+1) end)
        local cost={}
        for _,k in ipairs(A.keys(input)) do
            local stay=W.contents(s,id,k)
            local need=n*input[k]
            local missing=math.max(0,need-stay-A.count(s,k,"room",s.source and s.source[k]))
            cost[#cost+1]=A.goods[k].name.." ×"..need..(missing>0 and "（缺 "..missing.."）" or "")
        end
        u:text(table.concat(cost,"　")..(r.hiddenOutput and "" or "　→　净水 ×"..n*r.output.CleanWater))
    else
        if not r.service then u:quantity() end
        materials(u,s,r,input,n)
    end
    u:button("执行人   "..name(s,worker).."    ›",function()
        u.workers[id]=worker=="player" and "pool" or u:nextStaff(s,type(worker)=="number" and worker) or "player"
    end)
    local playable=r.game~=nil and r.game~=""
    local function dispatch(x,game,pupil)
        local task=W.queue(x,id,n,worker,game,pupil,nil,option)
        if plan and game then
            local issue=W.ready(x,task)
            assert(not issue,issue)
        end
        return task.id
    end
    local function go(result)
        if worker=="player" then walk(u,result) end
    end
    if not r.service or not s.commission.task then
        local primary=plan and m.on and not m.paused and "primary" or nil
        local icon=plan and (id=="filter" and "CleanWater" or "Scrap")
        u:act("加入生产队列",function(x) return dispatch(x,false) end,go,
            (worker~="player" or not playable) and primary or nil,icon)
        if worker=="player" then
            if playable then
                u:act(plan and "亲自操作 · "..plan.name or "亲自操作 · 小游戏",
                    function(x) return dispatch(x,true) end,go,primary,icon)
            end
            local idle=true
            for _,t in ipairs(s.work) do
                if t.station==id and not t.closed then idle=false break end
            end
            if idle and not r.automatic and next(s.staff) then
                u:head("按本机工序示范")
                teaching(u,s,r,function(x,pupil,game) return dispatch(x,game,pupil) end)
            end
        end
    end
    tasks(u,s,id,worker)
    receipt(u,s,m)
    if plan then materials(u,s,r,input,n) end
    settings(u,s,r,m,input,plan)
    u:button("工坊与布局",function() u:go("workshop") end)
end
return V
