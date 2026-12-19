local Cast=require("Harbor.Cast")
local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local T=require("Harbor.TradeConfig")
local G={}
-- The box belongs to the shared warehouse. The backpack keeps its native
-- quantity limits while these positions track the provenance of individual lots.
G.rules={columns=5,page=10,crateCells=10,floorUnits=6,buyback=50,
    shapes={Gas={1,2},IronIngot={2,1},Scrap={2,1}}}
local R=G.rules
function G.crate(s)
    for _,p in ipairs(s.places) do if p.id=="crate" then return not p.stowed end end
    return false
end
function G.box(b)
    if b.bin=="room" or b.bin=="locked" then return "box"..(b.box or 1) end
    return b.bin
end
function G.dimensions(b)
    local shape=R.shapes[b.item]
    if not shape then return 1,1 end
    if b.turned then return shape[2],shape[1] end
    return shape[1],shape[2]
end
local function fits(grid,b,at)
    local w,h=G.dimensions(b)
    if at<1 or at>grid.limit or (at-1)%R.columns+w>R.columns then return false end
    for y=0,h-1 do for x=0,w-1 do
        local k=at+y*R.columns+x
        if grid[k] or k>grid.limit or (at-1)//R.page~=(k-1)//R.page then return false end
    end end
    return true
end
local function place(grid,b,at)
    if not at then
        for n=1,grid.limit do if fits(grid,b,n) then at=n break end end
    end
    assert(at and fits(grid,b,at),"放不下，请旋转或另选空位")
    local w,h=G.dimensions(b)
    grid.anchor[b.id]=at
    for y=0,h-1 do for x=0,w-1 do grid[at+y*R.columns+x]=b end end
    grid.last=math.max(grid.last,at+(h-1)*R.columns+w-1)
    return at
end
function G.grid(s,box)
    local grid={anchor={},last=0,limit=box=="box3" and R.crateCells or math.max(C.roomCapacity*2,#s.batches*3+R.page)}
    if box=="hand" then
        for i,b in pairs(A.hands(s)) do grid[i],grid.anchor[b.id]=b,i end
        if s.carry then grid.reserved=grid[2] and 1 or 2 end
        local o=s.opening
        if o and o.rules==4 then
            -- These story objects never participate in sales, splitting or stacking.
            -- Reserve the same free slots that Accounts.freeHands subtracts.
            grid.story={}
            local function hold(label,object,tip,icon)
                for slot=2,1,-1 do
                    if not grid[slot] and slot~=grid.reserved and not grid.story[slot] then
                        grid.story[slot]={label=label,id=object,tip=tip,icon=icon}
                        return
                    end
                end
            end
            if o.box.carried then hold("空饭盒",o.box.id,Cast.neighbor.."的旧饭盒，里面是空的","LunchBox") end
            if o.key and o.key.location=="hand" then hold("钥匙",o.key.id,"匹配维修台下柜的锁孔","ToolKey") end
            if o.pump and o.pump.location=="hand" then
                hold("水泵",o.pump.object,"顾客的原件，不能出售","Pump")
            end
        end
        grid.limit,grid.last=2,2
        return grid
    end
    local later={}
    for _,b in ipairs(s.batches) do
        if G.box(b)==box then
            if b.slot and fits(grid,b,b.slot) then place(grid,b,b.slot)
            else later[#later+1]=b end
        end
    end
    for _,b in ipairs(later) do place(grid,b) end
    return grid
end
local function remove(grid,b)
    for k,row in pairs(grid) do if row==b then grid[k]=nil end end
end
local function pin(grid)
    for _,row in pairs(grid) do
        if type(row)=="table" and row.id then row.slot=grid.anchor[row.id] end
    end
end
function G.rotate(s,id)
    local b=assert(A.findBatch(s,id),"批次已移走")
    local box=G.box(b)
    assert((box=="bag" or box:match("^box")) and R.shapes[b.item],"该批次无需旋转")
    local grid=G.grid(s,box)
    pin(grid)
    remove(grid,b)
    b.turned=not b.turned
    b.slot=place(grid,b,b.slot)
end
local function check(s,box,env)
    if box:match("^box") then
        assert(env.store,"请靠近仓库")
        assert(box=="box1" or box=="box2" or box=="box3" and G.crate(s),"箱子已收起")
    elseif box=="bag" then assert(env.bag and not s.packOff,"请先装备背包")
    else assert(box=="hand" or box==(env.street and "public" or "floor"),"不在当前区域") end
end
-- Only the draft is modified before the final native transfer. A partial
-- native insertion is undone on failure, preserving the source stack.
function G.drag(s,id,from,source,to,at,n,env)
    check(s,from,env)
    check(s,to,env)
    local b=assert(A.findBatch(s,id),"批次已移走")
    local src=G.grid(s,from)
    local dst=from==to and src or G.grid(s,to)
    assert(G.box(b)==from and src[source]==b and (b.owner=="self" or from=="public" and b.owner=="public"),"来源已改变")
    assert(math.type(at)=="integer" and at>=1 and at<=dst.limit,"格位无效")
    local held=b.bin=="locked"
    local target=to:match("^box") and (held and "locked" or "room") or to
    assert(not held or target=="locked","请先解锁")
    local other=dst[at]
    assert(not dst.reserved or dst.reserved~=at,"该手正在运送合同货物")
    assert(not dst.story or not dst.story[at],"该手已经拿着物品，请先腾出位置")
    assert(not other or from==to,"请拖到空格")
    local item=b.item
    local qty=math.min(A.int(n or b.n),b.n)
    if from==to then
        if from=="hand" then
            if other then other.hand=source end
            b.hand=at
        else
            pin(src)
            local origin=src.anchor[id]
            remove(src,b)
            if other==b then other=nil end
            if other then remove(src,other) end
            b.slot=place(src,b,at)
            if other then other.slot=place(src,other,origin) end
        end
        return {id=id,n=b.n,left=0}
    end
    if to=="bag" then qty=math.min(qty,env.bag:GetSpaceFor(item)) end
    if to=="hand" then qty=math.min(qty,C.handCapacity-A.count(s,nil,"hand")-(s.carriedUnits or 0)) end
    if to=="box3" then qty=math.min(qty,A.goods[item].stack or T.stock.stack) end
    if target=="room" and not from:match("^box") then qty=math.min(qty,A.space(s)) end
    assert(qty>0,"目标空间不足")
    -- Preserve the other lots at their displayed coordinates. Returning a stack
    -- to the cell it left must not require manually undoing an implicit sort.
    if from~="hand" then pin(src) end
    local left=b.n-qty
    local part
    if b.bin==target then
        part=qty==b.n and b or A.findBatch(s,A.split(s,id,qty))
    else
        part=A.move(s,item,qty,b.bin,target,id)[1]
    end
    part.owner=to=="public" and "public" or "self"
    part.box=tonumber(to:match("^box(%d+)$"))
    if to=="hand" then part.hand=at
    else
        pin(dst)
        part.slot=place(dst,part,at)
    end
    if from=="bag" then assert(env.bag:RemoveItem(item,qty),"背包库存已变化") end
    if to=="bag" then
        local over=env.bag:AddItem(item,qty)
        if over>0 then
            if qty>over then env.bag:RemoveItem(item,qty-over) end
            error("背包空间已变化")
        end
    end
    return {id=part.id,n=qty,left=left}
end
function G.stow(s)
    local ids={}
    for _,b in ipairs(s.batches) do
        if G.box(b)=="box3" then
            assert(b.bin=="room","请先把收纳箱中的锁定批次移到主箱或解锁")
            ids[#ids+1]=b.id
        end
    end
    local capacity=math.max(0,R.floorUnits-A.count(s,nil,"floor"))
    local floor,overflow=0,0
    for _,id in ipairs(ids) do
        local b=A.findBatch(s,id)
        local n=math.min(capacity,b.n)
        local rest=b.n-n
        if n>0 then A.move(s,b.item,n,"room","floor",id) end
        if rest>0 then A.move(s,b.item,rest,"room","unpacked",id) end
        floor,overflow,capacity=floor+n,overflow+rest,capacity-n
    end
    if overflow>0 then s.crateOverflow={n=overflow,floor=floor,earned=0} end
    if #ids>0 then A.note(s,"收箱 · 房间地面 "..floor.." 件，临时空间 "..overflow.." 件") end
end
function G.bid(s,b)
    local g=A.goods[b.item]
    return math.floor((g.bid or 0)*b.quality*A.condition(s,b)*R.buyback/1000000)
end
function G.resolve(s,action,id,n)
    local state=assert(s.crateOverflow,"暂存已清空")
    if action=="discard" then
        local ids={}
        for _,b in ipairs(s.batches) do if b.bin=="unpacked" then ids[#ids+1]=b.id end end
        for _,key in ipairs(ids) do
            local b=A.findBatch(s,key)
            A.move(s,b.item,b.n,"unpacked",nil,b.id)
        end
    else
        local b=assert(A.findBatch(s,id),"批次已转出")
        assert(b.bin=="unpacked" and A.int(n)<=b.n,"暂存数量已变化")
        if action=="sell" then
            local cash=G.bid(s,b)*n
            local merchant=s.merchants.official
            assert(cash>0 and merchant.cash>=cash,"官方暂不收购该批数量")
            merchant.cash=merchant.cash-cash
            A.money(s,"拆箱回收",cash,nil,true,{item=b.item,n=n})
            state.earned=state.earned+cash
            A.move(s,b.item,n,"unpacked",nil,id)
        else
            assert(action=="room" or action=="hand","请选择转出位置")
            A.move(s,b.item,n,"unpacked",action,id)
        end
    end
    local remaining=A.count(s,nil,"unpacked")
    if remaining==0 then
        s.crateOverflow=nil
        A.note(s,"已清空临时空间，售出所得 "..state.earned.." CP")
    end
    return remaining
end
return G
