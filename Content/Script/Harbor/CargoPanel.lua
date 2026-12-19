local A=require("Harbor.Accounts")
local Cargo=require("Harbor.Cargo")
local Meal=require("Harbor.Meal")
local O=require("Harbor.Opening")
local V={}
local function draw(s)
    local total=0
    for _,row in ipairs(Cargo.finds) do total=total+row.weight end
    -- Use the high bits: the low bits of the project RNG cycle over short periods.
    local roll=((A.draw(s,4294967296)-1)>>16)*total//65536+1
    for _,row in ipairs(Cargo.finds) do
        roll=roll-row.weight
        if roll<=0 then return row.item end
    end
end

-- Run inside A.commit. The draft owns the roll, native removal is reversed
-- if the new object cannot fit, and a successful open consumes exactly one.
function V.open(s,id,bag)
    local b=assert(Meal.first(s,"FishBelly",nil,id),"请先把鱼肚拿到手上或装进背包")
    local k=draw(s)
    local bin=b.bin
    Meal.transfer(s,"FishBelly",1,nil,bag,id)
    if not k then return {message="鱼肚里是空的"} end
    local to=bin
    if to=="hand" and Meal.handSpace(s)==0 then to="bag" end
    if to=="bag" and (not bag or s.packOff or bag:AddItem(k,1)>0) then
        if Meal.handSpace(s)>0 then to="hand"
        else
            if bin=="bag" then assert(bag:AddItem("FishBelly",1)==0,"背包还原失败") end
            error("请先腾出一格再打开鱼肚")
        end
    end
    local found=A.add(s,k,1,to)
    return {item=k,id=found.id,message="鱼肚里找到"..A.goods[k].name.." ×1"..(to=="hand" and " · 手上" or " · 背包")}
end

function V.bag(u,s)
    local b=A.findBatch(s,u.gridBatch)
    if not b or b.item~=u.item or not A.goods[b.item].shelf then return end
    local id,k,bin=b.id,b.item,b.bin
    local g=A.goods[k]
    if g.hint then u:text(g.hint) end
    local function after(result)
        u.batch,u.gridPick,u.gridBatch=nil,nil,result.id
        u.item,u.message=result.item or k,result.message
    end
    local function store()
        assert(u:near("store") and not s.opening.outside,"请先走到储物箱旁")
    end
    local function act(label,fn,primary)
        u:act(label,function(x)
            assert(Meal.first(x,k,bin,id),"这批物品已移走或变质")
            return fn(x)
        end,after,primary and "primary" or "batch",k)
    end
    if bin=="room" then
        if u:near("store") and not s.opening.outside then
            act("取出"..g.name.." ×1",function(x)
                store()
                return {id=Meal.take(x,id,1,u.bag)}
            end,true)
        else u:text("到储物箱旁取出") end
    elseif bin=="hand" or bin=="bag" then
        local meal=g.meal
        if k=="FishBelly" then
            act("打开鱼肚 ×1",function(x) return V.open(x,id,u.bag) end,true)
        elseif meal then
            local day=A.day(s)
            if O.meal(s)[meal] then u:text("今天已经吃过了")
            else
                act("食用"..g.name.." ×1",function(x)
                    assert(day==A.day(x) and not O.meal(x)[meal],"今日记录已变化")
                    O.eat(x,k,id,u.bag)
                    return {message=x.notice}
                end,true)
            end
        end
        if u:near("store") and not s.opening.outside then
            local n=b.n
            act("整批入库 · "..g.name.." ×"..n,function(x)
                store()
                local parts=Meal.transfer(x,k,n,"room",u.bag,id)
                return {id=parts[1].id,message="已收入储物箱"}
            end,k~="FishBelly" and not meal)
        end
    end
    return true
end
return V
