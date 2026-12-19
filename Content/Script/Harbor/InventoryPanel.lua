local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local T=require("Harbor.TradeConfig")
local View=require("Harbor.CommerceView")
local G=require("Harbor.Storage")
local Meal=require("Harbor.Meal")
local V={}
local function street(u)
    if u.world and u.world.IsHarborStreet then return u.world:IsHarborStreet() end
    return u:near("shop")
end
local function ground(u,s)
    local public=street(u)
    local rows={}
    for _,b in ipairs(s.batches) do
        if public and b.bin=="public" and b.owner=="public" or
            not public and b.bin=="floor" and b.owner=="self" then rows[#rows+1]=b end
    end
    if #rows==0 then return end
    u:head("附近物品    "..(public and "街区无主物" or "私人房间"))
    if public then u:text("回房满 "..T.stock.clearAfter.." 分钟后，街面的余货会被清理。") end
    local bag=not s.packOff and u.bag
    View.page(u,"groundPage",rows,function(b)
        local n=math.min(b.n,u.qty)
        local function grab(qty)
            return function(x)
                assert(public==street(u),"已离开该区域")
                local moved=A.pickup(x,b.id,qty,public,bag)
                assert(moved>0,"携带空间不足")
                return moved
            end
        end
        local function report(qty) u.message="拾取 "..qty.." 件，原地剩 "..(b.n-qty).." 件" end
        local label=Meal.name(s,b.item,b).."   "..b.id.." × "..b.n
        u:act(label.."  ·  拾取 "..n.." 件至"..(bag and "背包" or "手持"),grab(n),report)
        if n<b.n then u:act("尽量拾取整批 "..b.id,grab(b.n),report) end
    end,3)
end
V.nearby=ground

-- The UE grid holds the equipped pack. Unequipping removes only V1 items and
-- preserves the individual lot records in private custody until re-equipped.
local function pack(x,bag,equip)
    assert(bag and equip==not not x.packOff,"背包状态已变化")
    local from,to=equip and "pack" or "bag",equip and "bag" or "pack"
    local moved={}
    local ok,err=pcall(function()
        for _,g in ipairs(C.goods) do
            local k=g.id
            local n=A.count(x,k,from)
            if n>0 then
                if equip then
                    local overflow=bag:AddItem(k,n)
                    moved[k]=n-overflow
                    assert(overflow==0,"背包空间不足")
                else
                    assert(bag:RemoveItem(k,n),"背包数量已变化")
                    moved[k]=n
                end
            end
        end
    end)
    if not ok then
        for k,n in pairs(moved) do
            if n>0 then
                if equip then bag:RemoveItem(k,n) else bag:AddItem(k,n) end
            end
        end
        error(err,0)
    end
    for _,b in ipairs(x.batches) do if b.bin==from then b.bin=to end end
    x.packOff=not equip
end
local function store(u,s,k,n,batch)
    u:act("整理仓库 · 同品质合堆取最低鲜度",function(x)
        A.sort(x)
        for _,b in ipairs(x.batches) do
            if b.bin=="room" or b.bin=="locked" then b.slot=nil end
        end
        G.grid(x,"box3")
    end,function() u.batch,u.gridPick=nil,nil end)
    u:act("仓库 → 手持",function(x) A.move(x,k,n,"room","hand",batch) end)
    u:act("手持 → 仓库",function(x) A.move(x,k,n,"hand","room") end)
    if u.bag then
        if not s.packOff then
            u:act("从现有背包入库 "..n.." 件",function(x)
                assert(u.bag:GetCount(k)>=n,"背包数量不足")
                A.move(x,k,n,"bag","room")
                assert(u.bag:RemoveItem(k,n),"背包已变化")
            end)
            u:act("仓库 → 现有背包",function(x)
                local qty=math.min(n,u.bag:GetSpaceFor(k))
                assert(qty>0,"背包已满")
                A.move(x,k,qty,"room","bag",batch)
                local overflow=u.bag:AddItem(k,qty)
                if overflow>0 then
                    if qty>overflow then u.bag:RemoveItem(k,qty-overflow) end
                    error("背包空间已变化")
                end
                return qty
            end,function(qty) u.message="入包 "..qty.." 件，仓库保留未装入的 "..(n-qty).." 件" end)
        end
        local off=not not s.packOff
        u:act(off and "装备背包与内装物" or "卸下背包与内装物",function(x) pack(x,u.bag,off) end)
    end
    if A.count(s,k,"room")>0 then
        u:act("仓库 → 放到私人地面",function(x) A.move(x,k,n,"room","floor",batch) end)
    end
    for _,where in ipairs({"floor","overflow"}) do
        local count=A.count(s,k,where)
        if count>0 then
            u:act((where=="floor" and "拾取地面" or "取回暂存").." × "..count,function(x)
                local qty=math.min(count,n,A.space(x))
                assert(qty>0,"请先腾出仓库空间")
                A.move(x,k,qty,where,"room")
                return qty
            end,function(qty) u.message="取回 "..qty.." 件，原地剩余 "..(count-qty).." 件" end)
        end
    end
end
local locations={room="仓库",hand="手持",bag="背包",pack="卸下的背包",floor="私人地面",locked="锁定",
    overflow="暂存",public="公共地面"}
local function location(bin)
    if locations[bin] then return locations[bin] end
    if bin:match("^list") then return "挂牌 "..bin end
    if bin:match("^stall") or bin:match("^consign") then return "摊位 "..bin end
    if bin:match("^work") or bin:match("^feed") then return "在制 "..bin:sub(5) end
    if bin:match("^buffer") then return "设备暂存 "..bin:sub(7) end
    if bin:match("^inbound") then return "待验收 "..bin:sub(8) end
    if bin:match("^cargo") then return "在途 "..bin:sub(6) end
    if bin:match("^customer") then return "客户代管" end
    return bin
end
local function openOrder(u,s,bin)
    if bin:match("^list") then
        u.listId,u.onlyOrders=bin,false
        u:go("orders")
        return
    end
    for _,o in ipairs(s.orders) do
        if o.bin==bin then return u:go("orders",o.id) end
        for _,trip in ipairs(o.trips or {}) do
            if trip.bin==bin then return u:go("orders",o.id) end
        end
    end
    error("对应订单已失效")
end
local function rowActions(u,s,b,k,n)
    local id=b.id
    u:button("取消指定批次",function() u.batch=nil end)
    if not u:near("store") then return end
    if b.bin=="room" and k~="Waste" then
        if s.source and s.source[k]==id then
            u:act("恢复工坊临期优先",function(x) x.source[k]=nil end)
        else
            u:act("工坊后续任务只用 "..id,function(x)
                assert(A.count(x,k,"room",id)>0,"批次已失效")
                x.source=x.source or {}
                x.source[k]=id
            end)
        end
    end
    if b.n>1 then
        u:act("拆分 "..n.." 件",function(x)
            local new=A.split(x,id,n)
            if b.box==3 then G.grid(x,"box3") end
            return new
        end,function(new) u.batch,u.gridBatch,u.gridPick=new,new,nil end)
    end
    local nextBox=(b.box or 1)%#T.stock.boxes+1
    u:act("移到"..T.stock.boxes[nextBox].." · 保持锁定状态",function(x)
        assert(u:near("store"),"已离开仓库")
        A.transferBox(x,id,nextBox)
    end)
    u:act(b.bin=="locked" and "解锁整批" or "锁定整批",function(x)
        A.move(x,k,b.n,b.bin,b.bin=="locked" and "room" or "locked",id)
    end)
    if b.bin=="room" then
        u:act("丢弃 "..n.." 件 · 再点确认",function(x)
            if u.discard==id.."/"..n then A.move(x,k,n,"room",nil,id) return "done" end
            return "ask"
        end,function(result)
            if result=="ask" then
                u.discard=id.."/"..n
                u.message="再次点击丢弃将移除 "..n.." 件，不会获得 CP"
            else u.discard,u.batch=nil,nil end
        end)
    end
end
local boxNames={box1="主箱",box2="副箱",box3="收纳箱",bag="背包",hand="手持",floor="私人地面",public="街面"}
local function drawGrid(u,s)
    local cells={}
    local selected=A.findBatch(s,u.gridBatch)
    if selected and selected.item~=u.item then selected=nil end
    local function inspect(b)
        local box=G.box(b)
        View.select(u,b.item,box:match("^box") and b.id or nil)
        u.gridBatch,u.discard=b.id,nil
    end
    local function drop(box,index,key,expected)
        local source=assert(cells[key],"原格位已变化，请重新选择")
        local ok,result=A.commit(s,"拖放"..(s.serial+1),function(x)
            x.serial=x.serial+1
            local batch=A.findBatch(x,source.id)
            assert(batch and batch.bin==source.bin and batch.item==source.item and batch.n==source.n,
                "原批次已变化，请重新选择")
            local now=G.grid(x,box)[index]
            assert((now and now.id)==expected,"目标格位已改变，请重新选择")
            return G.drag(x,source.id,source.box,source.index,box,index,u.dragPart and u.qty or nil,
                {store=u:near("store"),bag=u.bag,street=street(u)})
        end)
        assert(ok,result)
        u.gridPick=nil
        inspect(A.findBatch(s,result.id))
        u.message="已移至"..boxNames[box].." "..result.n.." 件"..(result.left>0 and " · "..boxNames[source.box].."剩 "..result.left.." 件" or "")
    end
    local function draw(box)
        local slots=G.grid(s,box)
        local hand=box=="hand"
        local size=hand and 2 or G.rules.page
        local pages=math.min(math.ceil(slots.limit/size),1+slots.last//size)
        local page=math.min(pages,(u.gridPage or {})[box] or 1)
        local function turn(delta)
            u.gridPage=u.gridPage or {}
            u.gridPage[box]=math.max(1,math.min(pages,page+delta))
        end
        if not hand then
            u:head(boxNames[box]..(pages>1 and "    "..page.." / "..pages or ""))
            if page>1 then u:button(boxNames[box].." · 上一页",function() turn(-1) end) end
        end
        for index=(page-1)*size+1,math.min(page*size,slots.limit) do
            local b=slots[index]
            local held=slots.story and slots.story[index]
            local id=box.."/"..index.."/"..(b and b.id or "_")
            local label=hand and (index==1 and "左手" or "右手") or ""
            local tip=label~="" and label or boxNames[box].." · 第 "..index.." 格"
            if b then
                cells[id]={box=box,index=index,id=b.id,item=b.item,n=b.n,bin=b.bin}
                local anchor=slots.anchor[b.id]==index
                local name=Meal.name(s,b.item,b)
                if not hand then label=anchor and name or "占格" end
                local title=hand and Meal.enabled(s) and name or b.bin=="locked" and "锁" or ""
                label=label.."\n"..(anchor and (title.."×"..b.n) or "")
                tip=tip.."   "..name.." × "..b.n.."   "..b.id.."   品质 "..b.quality
                    ..(b.expires and "   鲜度 "..A.freshness(s,b).."%" or "")..(b.bin=="locked" and " · 已锁定" or "")
            elseif held then
                label=label.."\n"..held.label
                tip=held.tip
                id=box.."/"..index.."/"..held.id
            elseif slots.reserved==index then
                label=label.."\n运输中"
                tip="合同 "..s.carry.." · "..(s.carriedUnits or 0).." 件"
            elseif hand then label=label.."\n空" end
            u:tile(label,function()
                if held then
                    u.message=held.tip
                elseif b then
                    inspect(b)
                    u.gridPick=id
                    u.message="已选 "..b.id.." · 点击空格放置，或拖放整批"
                elseif u.gridPick and cells[u.gridPick] and cells[u.gridPick].item==u.item then drop(box,index,u.gridPick)
                else u.message="先点选一个有物品的格位" end
            end,b and b.item or held and held.icon or "",id,function(key) drop(box,index,key,b and b.id) end,tip,
                b and (b==selected or (not selected and b.item==u.item)),b and slots.anchor[b.id]~=index)
        end
        if page<pages then u:button(boxNames[box].." · 下一页",function() turn(1) end) end
    end
    u:section("left","随身物品")
    if Meal.enabled(s) then
        if not require("Harbor.CargoPanel").bag(u,s) then require("Harbor.MealPanel").bag(u,s) end
    end
    draw("hand")
    if u.bag and not s.packOff then
        draw("bag")
        u:act("整理背包格位",function(x)
            assert(not x.packOff,"背包已卸下")
            for _,b in ipairs(x.batches) do if b.bin=="bag" then b.slot=nil end end
            local slots=G.grid(x,"bag")
            for id,pos in pairs(slots.anchor) do A.findBatch(x,id).slot=pos end
        end,function() u.gridPick=nil u.gridPage=nil end)
    elseif s.packOff then u:text("背包已卸下 · 内装物 "..A.count(s,nil,"pack").." 件")
    else u:text("未装备背包") end
    local public=street(u)
    draw(public and "public" or "floor")
    if public then u:text("街面物品离场后可能遗失。") end
    u:section("middle","储物箱")
    if not u:near("store") then u:text("远程只读 · 到仓库或收纳箱旁调整") end
    draw("box1")
    draw("box2")
    if G.crate(s) then draw("box3") end
    u:section("right","批次详情")
    local b=A.findBatch(s,u.gridBatch)
    if b and b.item==u.item then
        local box=G.box(b)
        local w,h=G.dimensions(b)
        u:head(Meal.name(s,b.item,b).." × "..b.n.."    "..b.id)
        u:text((boxNames[box] or location(b.bin)).."   品质 "..b.quality.."    来源 "..(b.origin or b.id)
            ..(b.expires and "   鲜度 "..A.freshness(s,b).."%" or ""))
        if w~=h and (box=="bag" or box:match("^box") and u:near("store")) then
            u:act("旋转 90° · "..w.." × "..h.." 格",function(x)
                assert(box=="bag" or u:near("store"),"已离开仓库")
                G.rotate(x,b.id)
            end,function() u.gridPick=nil end)
        end
    end
    u:button(u.dragPart and "拖放 · 按下方数量" or "拖放 · 整批",function() u.dragPart=not u.dragPart end)
end
function V.crateOverflow(u,s)
    local state=s.crateOverflow
    if not state then return end
    u:head("房间地面已放 "..state.floor.." 件    待处理 "..A.count(s,nil,"unpacked").." 件")
    u:text("已售 "..state.earned.." CP · 时间暂停，可按下方数量转入仓库、拿到手中或低价出售。")
    u:quantity()
    local function resolve(label,action,b,n)
        u:act(label,function(x)
            return G.resolve(x,action,b and b.id,n)
        end,function(remaining)
            u.forfeit=nil
            if remaining==0 then
                u.page,u.preview,u.message="layout",nil,s.notice
            end
        end)
    end
    for _,b in ipairs(s.batches) do
        if b.bin=="unpacked" then
            local n=math.min(b.n,u.qty)
            u:head(Meal.name(s,b.item,b).." × "..b.n.."   "..b.id)
            resolve("转入主箱 "..n.." 件","room",b,n)
            resolve("拿到手中 "..n.." 件","hand",b,n)
            local bid=G.bid(s,b)
            if bid>0 then resolve("官方低价回收 "..n.." 件 · 实收 "..bid*n.." CP","sell",b,n)
            else u:text("本批次暂无回收报价") end
        end
    end
    if u.forfeit then
        u:text("强行关闭将永久丢失剩余全部 "..A.count(s,nil,"unpacked").." 件，不获得信用点。")
        resolve("确认丢弃余货并关闭","discard")
        u:button("继续整理",function() u.forfeit=nil end)
    else u:button("强行关闭 · 将丢弃余货",function() u.forfeit=true end) end
end
-- Count personal lots by custody. A serving on the counter or stove is
-- neither available in a crate nor ready to eat from the backpack.
local function storyStock(s,k)
    local box,held,other=0,0,0
    local title
    for _,b in ipairs(s.batches) do
        if b.item==k and b.owner=="self" and b.bin~="public" then
            local name=Meal.name(s,k,b)
            title=title and title~=name and "熟鱼 / 鱼干" or name
            if b.bin=="room" then box=box+b.n
            elseif b.bin=="hand" or (b.bin=="bag" and not s.packOff) then held=held+b.n
            else other=other+b.n end
        end
    end
    return (title or Meal.name(s,k)).."   箱内 "..box.." · 随身 "..held..(other>0 and " · 其他 "..other or "")
end
function V.inventory(u,s)
    if u.tile and u.section then drawGrid(u,s) end
    local story=Meal.enabled(s)
    if story then
        u:head(storyStock(s,u.item))
    else
        u:text("仓库空位 "..A.space(s).."   手持 "..(A.count(s,nil,"hand")+(s.carriedUnits or 0)).."/"..C.handCapacity)
        u:goods()
    end
    local k,n=u.item,u.qty
    local picked=A.findBatch(s,u.batch)
    if not picked or picked.item~=k or (picked.bin~="room" and picked.bin~="locked") then
        picked=nil
        u.batch=nil
    end
    local rows,total={},0
    for _,b in ipairs(s.batches) do
        if b.item==k then
            rows[#rows+1]=b
            if b.owner=="self" and b.bin~="public" then total=total+b.n end
        end
    end
    if not story then
        u:text("持有 "..total.."    可用 "..A.count(s,k,"room").."    手持 "..A.count(s,k,"hand")..
            "    背包 "..A.count(s,k,"bag").."    锁定 "..A.count(s,k,"locked"))
    end
    local source=s.source and s.source[k]
    if source then
        u:act("工坊指定 "..source.." · 点此恢复临期优先",function(x) x.source[k]=nil end)
    end
    u:quantity()
    ground(u,s)
    u:head("批次与占用    "..(picked and "已选 "..picked.id or "默认临期优先"))
    if picked then rowActions(u,s,picked,k,n) end
    View.page(u,"batchPage",rows,function(b)
        local box=(b.bin=="room" or b.bin=="locked") and (" · "..(T.stock.boxes[b.box or 1] or "收纳箱")) or ""
        local label=b.id.." × "..b.n.."    "..location(b.bin)..box.."    品质 "..b.quality..
            (b.expires and "    鲜度 "..A.freshness(s,b).."% · 剩 "..math.max(0,b.expires-s.now).." 分钟" or "")
        if b.bin=="room" or b.bin=="locked" then
            u:button((u.batch==b.id and "● " or "○ ")..label,function()
                u.batch,u.gridBatch,u.gridPick,u.discard=b.id,b.id,nil,nil
            end)
        elseif b.bin=="hand" then
            local public=street(u)
            local qty=math.min(n,b.n)
            u:text(label)
            u:act(public and ("放下 "..qty.." 件到街面 · 将失去所有权") or ("放下 "..qty.." 件到私人地面"),function(x)
                assert(public==street(u),"已离开该区域")
                return A.drop(x,b.id,qty,public)
            end)
        elseif b.bin:match("^list") or b.bin:match("^单") or b.bin:match("^inbound") or b.bin:match("^cargo") then
            u:button(label.."  ›",function() openOrder(u,s,b.bin) end)
        elseif b.bin:match("^stall") or b.bin:match("^consign") then
            u:button(label.."  ›",function() u.stallId=b.bin u:go("stall") end)
        else u:text(label) end
    end,4)
    if u:near("store") then store(u,s,k,n,u.batch)
    else u:text("到仓库旁可拆分、锁定、指定批次和转移物资。") end
    u:button("打开挂单",function() u:go("orders") end)
    local alert=s.stockAlerts and s.stockAlerts[k]
    u:act(alert and "取消低库存提醒 · "..alert.n or "可用量低于 "..n.." 件时提醒",function(x)
        x.stockAlerts=x.stockAlerts or {}
        if alert then x.stockAlerts[k]=nil else x.stockAlerts[k]={n=n} end
    end)
    u:head(story and "全部库存    箱内空位 "..A.space(s) or "全部库存")
    for _,g in ipairs(C.goods) do
        local count=A.count(s,g.id,"room")
        if count>0 or A.count(s,g.id)>0 then
            u:button(story and storyStock(s,g.id) or g.name.."   可用 "..count,function()
                if story then u.gridBatch,u.gridPick=nil,nil end
                View.select(u,g.id)
            end)
        end
    end
end
return V
