-- A meal, a listing and a gift compete for the same physical lots.
-- Native backpack quantities are mirrored only at the transfer boundary.
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local M={}
M.labels={Food="熟鱼",Minnow="生鱼",CleanWater="饮用水"}

function M.enabled(s)
    return s.opening and s.opening.rules==4 and not s.opening.free
end

function M.name(s,k,b)
    if k=="Food" and b and b.panFish and M.enabled(s) then return b.quality<70 and "煎过头的鱼" or "香煎鱼" end
    if k=="Food" and b and b.dryFish and M.enabled(s) then return "鱼干" end
    return M.enabled(s) and M.labels[k] or A.goods[k].name
end

function M.recipe(r,option)
    local cfg=C.storyKitchen
    r.buffer=cfg.capacity
    if option=="handPrep" then
        r.name,r.minutes,r.energy="手工腌鱼",cfg.manualMinutes,"manual"
        r.power=nil
    else
        r.name,r.minutes,r.energy="电蒸鱼",cfg.minutes,"electric"
        r.power,r.watts,r.standbyWatts=1,cfg.watts,cfg.standbyWatts
        if option=="soup" or option=="glue" or option=="fryFish" then
            local data={
                soup={"简易鱼汤","Minnow","FishSoup",14},
                glue={"天然鱼胶","FishScale","FishGlue",18},
                fryFish={"美味煎鱼","Fillet","DeliciousFish",8}
            }
            local row=data[option]
            r.name,r.step,r.input,r.output,r.minutes=row[1],option,{[row[2]]=1},{[row[3]]=1},row[4]
            r.game,r.bonus,r.threshold,r.failure=nil,0,100,{}
            if option=="fryFish" then
                r.game,r.failure,r.failureQuality="fryFish",{Food=1},C.panFish.failureQuality
            end
        elseif option=="panFish" then
            local f=C.panFish
            r.name,r.game,r.minutes="香煎鱼","panFish",f.minutes
            r.bonus,r.threshold,r.saveMinutes=0,f.excellent,f.timeSaved
            r.failure,r.failureQuality={Food=1},f.failureQuality
        end
    end
    return r
end

local function usable(s,b,k,bin,id)
    return b.item==k and (not id or b.id==id) and b.owner=="self" and b.n>0 and b.quality>0
        and (not b.expires or b.expires>s.now)
        and (b.bin~="bag" or not s.packOff)
        and (bin and b.bin==bin or not bin and (b.bin=="hand" or b.bin=="bag"))
end

-- Hands have priority. Inside one container consume the shortest-lived lot first.
function M.first(s,k,bin,id)
    if not bin then return M.first(s,k,"hand",id) or M.first(s,k,"bag",id) end
    local chosen
    for _,b in ipairs(s.batches) do
        if usable(s,b,k,bin,id) and (not chosen or (b.expires or math.huge)<(chosen.expires or math.huge)) then
            chosen=b
        end
    end
    return chosen
end

function M.stock(s,k,bin,id)
    local count=0
    for _,b in ipairs(s.batches) do
        if usable(s,b,k,bin,id) then count=count+b.n end
    end
    return count
end

function M.handSpace(s)
    if A.freeHands(s)==0 then return 0 end
    return math.max(0,C.handCapacity-A.count(s,nil,"hand")-(s.carriedUnits or 0))
end

function M.take(s,id,n,bag)
    local b=assert(A.findBatch(s,id),"这份物品已移走")
    assert(b.bin=="room" or b.bin=="bufferkitchen","请检查物品位置和锁定状态")
    assert(usable(s,b,b.item,b.bin) and b.n>=A.int(n),"没有足够的可用物品")
    local target=M.handSpace(s)>=n and "hand" or "bag"
    if target=="bag" then
        assert(not s.packOff and bag and bag:GetSpaceFor(b.item)>=n,"腾出一格再拿，物品还在原处")
        local left=bag:AddItem(b.item,n)
        if left>0 then
            if left<n then bag:RemoveItem(b.item,n-left) end
            error("背包空间已变化")
        end
    end
    local part=A.move(s,b.item,n,b.bin,target,id)[1]
    return part.id
end

-- All validation precedes the native removal. Callers using a draft must
-- perform any other fallible operation before handing the lots over.
function M.transfer(s,k,n,to,bag,id)
    assert(to~="hand" and to~="bag","请用背包整理随身物品")
    assert(M.stock(s,k,nil,id)>=A.int(n),"随身物品已变化，请重新选择")
    if to=="room" then assert(A.space(s)>=n,"仓库空间不足") end
    local packed=math.max(0,n-M.stock(s,k,"hand",id))
    if packed>0 then
        assert(bag and not s.packOff and bag:RemoveItem(k,packed),"背包库存已变化")
    end
    local moved={}
    while n>0 do
        local b=M.first(s,k,nil,id)
        local qty=math.min(n,b.n)
        local part=A.move(s,k,qty,b.bin,to,b.id)[1]
        if part then moved[#moved+1]=part end
        n=n-qty
    end
    return moved,packed
end

function M.collect(s,id,bag)
    local b=assert(M.first(s,"Food","bufferkitchen",id),"这份熟鱼已领取或变质")
    local carried=M.take(s,b.id,1,bag)
    local log=s.opening.log
    log.collected=log.collected or {at=s.now,value=carried}
    A.note(s,"已领取"..M.name(s,"Food",b).." ×1　·　Tab 查看随身物品")
    return carried
end

return M
