-- Production board, with physical stock and delayed receipts on the story clock.
local A=require("Harbor.Accounts")
local M=require("Harbor.Meal")
local Fit=require("Harbor.Fitout")
local F={prepMinutes=8,castMinutes=18,large=15,baited=55}
local function check(s,station)
    local o=s.opening
    assert(M.enabled(s) and o.gift,"先去营业窗签收物资")
    assert(o.log.breakfast or A.day(s)>1,"吃过早饭再来，第一份可以到食品台亲自下厨")
    assert(not o.alarm and not s.playerTask and not s.skipTo and not s.carry and not s.sleepUntil and not s.queue[1]
        and not s.game and not o.fishing,"先处理手头的事")
    if station=="rod" then assert(o.outside and o.released,"等街区开通后再出海钓")
    else
        local W=require("Harbor.Workshop")
        assert(station=="prep" and not o.outside and not W.place(s,"kitchen").stowed,"请回到食品台备菜")
        assert(not require("Harbor.Opening").job(s,"kitchen"),"食品台正在做饭")
    end
end
function F.start(s,station,bait,bag)
    check(s,station)
    local prep=station=="prep"
    local id=prep and "Minnow" or bait and "FishGut"
    if id then
        local lot=M.first(s,id) or M.first(s,id,"room")
        assert(lot,prep and "还没有鲜鱼" or "没有内脏可挂饵")
        if lot.bin=="room" then A.move(s,id,1,"room",nil,lot.id)
        else M.transfer(s,id,1,nil,bag,lot.id) end
    end
    s.game={task=A.id(s,"渔"),portion=1,field=station,path=prep and "prepFish" or "rodFish",
        bait=bait,title=prep and "备菜台   /   处理鲜鱼" or bait and "码头   /   挂饵钓鱼" or "码头   /   海钓"}
end
local function collect(s,job)
    local name=job.field=="rod" and "码头" or "备菜台"
    if job.n>A.space(s) then
        if not job.full then A.note(s,"储物箱已满，腾出空间后回"..name.."领取") end
        job.full=true
        return
    end
    local line={}
    for _,id in ipairs(A.keys(job.goods)) do
        local n=job.goods[id]
        local b=A.add(s,id,n)
        if job.large and id=="Minnow" then b.large=true end
        line[#line+1]=A.goods[id].name.." ×"..n
    end
    s.opening.fishing=nil
    s.opening.lastCatch={id=job.id,at=s.now,goods=job.goods,large=job.large,score=job.score}
    A.note(s,job.lost and "鱼线断了，没钓到鱼" or (job.large and "大鱼！" or "")..table.concat(line,"  ").."  已入箱")
end
function F.score(s,status,score)
    local g=assert(s.game)
    assert(g.field and (status=="win" or status=="fail" or status=="cancel"),"渔获结算已过期")
    assert(type(score)=="number" and score>=0 and score<=100,"无效分数")
    s.game=nil
    if status=="cancel" and g.field=="rod" and not g.bait then A.note(s,"已收起钓竿") return end
    local prep=g.field=="prep"
    local j={id=g.task,field=g.field,score=score,goods={},n=0}
    if prep then
        local slices=status=="cancel" and 1 or score>=85 and 3 or score>=55 and 2 or 1
        j.goods={FishScale=1,FishGut=1,FishBelly=1,Fillet=slices}
    elseif status=="win" then
        j.large=A.draw(s,100)<=(g.bait and F.baited or F.large)
        j.goods.Minnow=j.large and 2 or 1
    elseif status=="cancel" then
        j.goods.FishGut=1
    else j.lost=true end
    for _,v in pairs(j.goods) do j.n=j.n+v end
    s.opening.fishing=j
    j.left=status=="cancel" and not prep and 0 or Fit.minutes(s,prep and F.prepMinutes or F.castMinutes,prep and "kitchen")
    if j.left==0 then collect(s,j) else s.skipTo=s.now+j.left j.untilAt=s.skipTo end
end
function F.tick(s)
    local j=s.opening.fishing
    if not j or j.left<=0 or not j.untilAt or j.untilAt~=s.skipTo or s.skipTo~=s.now+j.left-1 then return end
    j.left=j.left-1
    Fit.labor(s)
    if j.left==0 then collect(s,j) end
end
function F.open(u,s,id)
    local prep=id=="prep"
    local function close() u.page,u.stack,u.message=nil,{},nil end
    local o=s.opening
    if not o.gift or not o.log.breakfast and A.day(s)==1 then
        return u:text("先去食品台亲自下厨，吃过早饭再来单独加工。")
    end
    if o.fishing then
        local j=o.fishing
        if j.field~=id then return u:text(j.field=="rod" and "先回码头钓位收线" or "先回备菜台完成分切") end
        return u:act(j.left==0 and "收进储物箱" or "继续 · 还要 "..j.left.." 分钟",function(x)
            local job=assert(x.opening.fishing)
            assert(not x.playerTask and not x.game and not x.skipTo and not x.opening.alarm,"请先结束其他工作")
            if job.left>0 then x.skipTo=x.now+job.left job.untilAt=x.skipTo
            else assert(A.space(x)>=job.n,"储物箱需腾出 "..job.n.." 格") collect(x,job) end
        end,close,"primary")
    end
    local function play(title,bait,kind)
        u:act(title,function(x) F.start(x,id,bait,u.bag) end,close,kind,bait and "FishGut" or "Minnow")
    end
    if prep then
        local n=M.stock(s,"Minnow")+M.stock(s,"Minnow","room")
        u:head("鲜鱼 ×"..n.."     →     切好的鱼肉 ×1–3")
        u:text("鱼鳞可研磨或熬胶，内脏能挂饵。鱼肚可在背包里打开。")
        if n>0 then play("亲手杀鱼   ·   "..Fit.minutes(s,F.prepMinutes,"kitchen").." 分钟",false,"primary")
        else u:text("去码头钓鱼或到商行补货") end
    else
        u:head("海钓   ·   每竿 "..Fit.minutes(s,F.castMinutes).." 分钟")
        u:text("拉力过大会断线。大鱼按两份鲜鱼入箱。")
        play("抛竿钓鱼",false,"primary")
        if M.stock(s,"FishGut")+M.stock(s,"FishGut","room")>0 then play("挂内脏钓鱼    ·    更容易钓到大鱼",true,"batch")
        else u:text("备菜台处理鲜鱼可获得鱼饵") end
    end
end
return F
