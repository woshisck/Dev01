local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local M=require("Harbor.Meal")
local O=require("Harbor.Opening")
local P=require("Harbor.Production")
local W=require("Harbor.Workshop")
local V={}

local function close(u)
    u.page,u.message,u.bagOpen,u.stack=nil,nil,nil,{}
    u.gridBatch,u.batch,u.gridPick,u.cookQty,u.handPrep=nil,nil,nil,nil,nil
end

local function near(u,id)
    assert(u:near(id) and not u.s.opening.outside,"请先走到"..(id=="store" and "储物箱" or "食品台").."旁")
end

local function readyToEat(s,m,k,id)
    if k~="Food" and k~="CleanWater" then return end
    local b=M.first(s,k,nil,id)
    if not b or m[k] then return end
    return k=="Food" and "食用"..M.name(s,k,b).." ×1" or "饮水 ×1",b
end

-- A selected item takes precedence over a suggestion. All actions bind to a
-- batch and the current day, and are rechecked when invoked.
function V.bag(u,s)
    local m=O.meal(s)
    local day=A.day(s)
    local function use(label,b,kind)
        local id,k,bin=b.id,b.item,b.bin
        u:act(label,function(x)
            assert(A.day(x)==day and not O.meal(x)[k],"今日记录已变化")
            assert(M.first(x,k,bin,id),"物品已移动或变质")
            O.eat(x,k,id,u.bag)
        end,function() close(u) end,kind,k)
    end
    local function take(b,kind)
        local id,k=b.id,b.item
        u:act("取出"..M.name(s,k,b).." ×1",function(x)
            near(u,"store")
            assert(M.first(x,k,"room",id),"箱内物品已变化")
            return M.take(x,id,1,u.bag)
        end,function(new)
            u.batch,u.gridBatch,u.gridPick,u.item,u.message=nil,new,nil,k,nil
        end,kind,k)
    end
    local store=u:near("store") and not s.opening.outside
    local b=A.findBatch(s,u.gridBatch)
    if b and b.item==u.item then
        if b.item=="RawWater" then return u:text("原水不能直接喝，先取饮用水") end
        if not M.labels[b.item] then return end
        if b.bin=="locked" then return u:text("这批物品已锁定，请先解锁") end
        if b.item=="Minnow" then u:text("生鱼是原料，带到食品台做熟") end
        if b.bin=="room" and store and M.first(s,b.item,"room",b.id) then
            take(b,"primary")
            return
        end
        local label=readyToEat(s,m,b.item,b.id)
        if label then use(label,b,"primary")
        elseif b.bin=="room" and not store then u:text("到储物箱旁再取出")
        elseif m[b.item] then u:text(b.item=="Food" and "今天已经吃过了" or "今天已经喝过水了") end
        return
    end
    for _,k in ipairs({"Food","CleanWater"}) do
        if not m[k] then
            local label,row=readyToEat(s,m,k)
            if label then use(label,row,"primary") return end
            row=store and M.first(s,k,"room")
            if row then take(row,"primary") return end
        end
    end
    if not m.Food and M.stock(s,"Food","bufferkitchen")>0 then u:text("成品还在食品台，先去领取") end
end

local function collect(u,s)
    local extra=false
    for _,id in ipairs({"DeliciousFish","FishOil","FishSoup","FishGlue"}) do
        local row=M.first(s,id,"bufferkitchen")
        if row then
            u:act("领取"..M.name(s,id).." ×"..row.n.."  ·  放入储物箱",function(x)
                near(u,"kitchen")
                local lot=assert(M.first(x,id,"bufferkitchen",row.id),"已领走")
                assert(A.space(x)>=lot.n,"储物箱空间不足")
                A.move(x,id,lot.n,"bufferkitchen","room",lot.id)
                A.note(x,M.name(x,id).."已入箱")
            end,function() u.message=nil end,extra and "batch" or "primary",id)
            extra=true
        end
    end
    local n=M.stock(s,"Food","bufferkitchen")
    if n<1 then return extra end
    local b=M.first(s,"Food","bufferkitchen")
    u:head("已做好 "..n.." 份　·　鲜度 "..A.freshness(s,b).."%")
    u:act("领取"..M.name(s,"Food",b).." ×1",function(x)
        near(u,"kitchen")
        return M.collect(x,b.id,u.bag)
    end,function() close(u) end,"primary","Food")
    if n>1 then
        u:act("全部领取 ×"..n,function(x)
            near(u,"kitchen")
            local total=0
            for i=1,n do
                local row=M.first(x,"Food","bufferkitchen")
                if not row or (M.handSpace(x)<1 and (not u.bag or x.packOff or u.bag:GetSpaceFor("Food")<1)) then break end
                M.collect(x,row.id,u.bag)
                total=total+1
            end
            assert(total>0,"腾出一格再拿，成品还在台上")
            A.note(x,"已领取 "..total.." 份　·　台上还有 "..(n-total).." 份")
        end,function() close(u) end,"batch","Food")
    end
    return true
end

local function launch(u,id)
    close(u)
    u.walk=id
end

function V.cook(u,s,wait)
    local job=O.job(s,"kitchen")
    local working=job and s.playerTask==job.id
    local pickup=collect(u,s)
    if job then
        u:head(W.recipe(job).name.."　·　已做 "..(job.portion-1).." 份　待做 "..job.left.." 份")
        if job.worker~="player" then return u:text("员工正在使用食品台") end
        local why=W.ready(s,job)
        if why then u:text(why) end
        if working then
            wait(u,s,pickup)
        elseif not job.pending and not why then
            u:act("继续第 "..job.portion.." 份 · "..job.progress.."/"..(job.minutes or W.duration(s,job)).." 分",function(x)
                near(u,"kitchen")
                assert(O.job(x,"kitchen").id==job.id,"原工单已结束")
                return O.work(x,"kitchen",job.left)
            end,function(id) launch(u,id) end,pickup and "choice" or "primary","Food")
        elseif why and not job.pending then
            u:act("撤销未做部分",function(x)
                near(u,"kitchen")
                W.cancel(x,assert(O.job(x,"kitchen")))
            end,function() u.message=nil end,"choice")
        end
        return
    end
    local first=A.day(s)==1 and not s.opening.log.breakfast
    if pickup and first then return end
    local box=M.stock(s,"Minnow","room",s.source and s.source.Minnow)
    local held=M.stock(s,"Minnow")
    local fed=M.stock(s,"Minnow","feedkitchen")
    local available=box+held+fed
    local power=A.power(s) and not s.unpaid
    local option=(u.handPrep or not power) and "handPrep" or nil
    local r=P.recipe(s,"kitchen",option)
    local max=math.min(available,r.buffer-A.count(s,nil,"bufferkitchen"))
    local n=first and 1 or math.max(1,math.min(u.cookQty or 1,max))
    local per=W.duration(s,{recipe=r,station="kitchen",worker="player"})
    u:head(option and r.name or "亲自下厨  /  "..r.name)
    u:text("生鱼 ×"..n.."  →  "..(option=="handPrep" and "鱼干" or "熟鱼").." ×"..n,"recipe",tostring(n))
    u:text("锅里 "..fed.." / "..n.."　　随身 "..held.."　　箱里可取 "..box)
    if not first and power and not option then
        local function order(label,what,material,slots)
            local have=M.stock(s,material)+M.stock(s,material,"room")+M.stock(s,material,"feedkitchen")
            if have==0 or r.buffer-A.count(s,nil,"bufferkitchen")<slots then return end
            local recipe=P.recipe(s,"kitchen",what)
            local mins=W.duration(s,{recipe=recipe,station="kitchen",worker="player"})
            u:act(label.."   ·   "..mins.." 分",function(x)
                near(u,"kitchen")
                assert(not u.walk and not O.job(x,"kitchen"),"已有工序，回台继续")
                local t=W.queue(x,"kitchen",1,"player",what=="fryFish",nil,nil,what)
                local why=W.ready(x,t)
                assert(not why,why)
                return t.id
            end,function(id) launch(u,id) end,"batch",material)
        end
        order("鱼肉煎制   →   美味煎鱼 ＋ 精炼鱼油","fryFish","Fillet",2)
        order("鱼鳞熬胶   →   天然鱼胶","glue","FishScale",1)
        order("鲜鱼煮汤   →   简易鱼汤","soup","Minnow",1)
    end
    if max<1 then
        u:text(available>0 and "先领走台上的成品" or (s.source and s.source.Minnow and
            "指定批次不可用，去储物箱更换" or "缺一条生鱼，先检查库存或补货"))
        return
    end
    if power and not option then
        local pan=P.recipe(s,"kitchen","panFish")
        local mins=W.duration(s,{recipe=pan,station="kitchen",worker="player"})
        u:act("亲自下厨    杀鱼 → 煎鱼    ×"..n,function(x)
            near(u,"kitchen")
            assert(not u.walk and not O.job(x,"kitchen"),"已有工序，回台继续")
            assert(A.power(x) and not x.unpaid,"电炉停供")
            local t=W.queue(x,"kitchen",n,"player",true,nil,nil,"panFish")
            local why=W.ready(x,t)
            assert(not why,why)
            return t.id
        end,function(id) launch(u,id) end,"batch","Minnow")
        u:text("小游戏  ·  "..mins.." 分 / 份    刀工火候出色省 "..pan.saveMinutes.." 分")
    end
    if not first then
        u:stepper("制作份数",n.." 份",n>1 and function() u.cookQty=n-1 end or nil,
            n<max and function() u.cookQty=n+1 end or nil)
    end
    local minutes=n*per
    local cost=minutes*(r.watts or 0)*C.electricity.cpPerKwh/60000
    u:text(("普通制作  ·  余 %d 条  ·  约 %d 分钟  ·  电费 %.2f CP"):format(available-n,minutes,cost))
    if not power then u:text(s.unpaid and "电费逾期，改用手工腌鱼" or "停电中，可点灯做手工腌鱼") end
    u:act("确认制作 · "..r.name,function(x)
        near(u,"kitchen")
        assert(not u.walk and not O.job(x,"kitchen"),"已有工序，回台继续")
        local t=W.queue(x,"kitchen",n,"player",false,nil,nil,option)
        local why=W.ready(x,t)
        assert(not why,why)
        return t.id
    end,function(id) launch(u,id) end,pickup and "choice" or "primary","Food")
    if power and not first then
        u:button(option and "换成电蒸鱼" or "换成手工腌鱼 · 不用电",function()
            u.handPrep=not option
        end,"choice")
    end
end

return V
