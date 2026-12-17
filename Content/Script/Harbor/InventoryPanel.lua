local A=require("Harbor.Accounts")
local C=require("Harbor.Config")
local T=require("Harbor.TradeConfig")
local View=require("Harbor.CommerceView")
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
        local label=A.goods[b.item].name.."   "..b.id.." × "..b.n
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
    u:act("整理仓库 · 同品质合堆取最低鲜度",A.sort,function() u.batch=nil end)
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
    u:act("放到私人地面",function(x) A.move(x,k,n,"room","floor",batch) end)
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
        u:act("拆分 "..n.." 件",function(x) return A.split(x,id,n) end,function(new) u.batch=new end)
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
function V.inventory(u,s)
    u:text("仓库空位 "..A.space(s).."   手持 "..(A.count(s,nil,"hand")+(s.carriedUnits or 0)).."/"..C.handCapacity)
    u:goods()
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
    u:text("持有 "..total.."    可用 "..A.count(s,k,"room").."    手持 "..A.count(s,k,"hand")..
        "    背包 "..A.count(s,k,"bag").."    锁定 "..A.count(s,k,"locked"))
    local source=s.source and s.source[k]
    if source then
        u:act("工坊指定 "..source.." · 点此恢复临期优先",function(x) x.source[k]=nil end)
    end
    u:quantity()
    ground(u,s)
    u:head("批次与占用    "..(picked and "已选 "..picked.id or "默认临期优先"))
    if picked then rowActions(u,s,picked,k,n) end
    View.page(u,"batchPage",rows,function(b)
        local box=(b.bin=="room" or b.bin=="locked") and (" · "..T.stock.boxes[b.box or 1]) or ""
        local label=b.id.." × "..b.n.."    "..location(b.bin)..box.."    品质 "..b.quality..
            (b.expires and "    鲜度 "..A.freshness(s,b).."% · 剩 "..math.max(0,b.expires-s.now).." 分钟" or "")
        if b.bin=="room" or b.bin=="locked" then
            u:button((u.batch==b.id and "● " or "○ ")..label,function() u.batch=b.id u.discard=nil end)
        elseif b.bin=="hand" then
            local public=street(u)
            local qty=math.min(n,b.n)
            u:act(label.." · 放下 "..qty.." 件"..(public and "（街面将变无主）" or ""),function(x)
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
    u:head("全部库存")
    for _,g in ipairs(C.goods) do
        local count=A.count(s,g.id,"room")
        if count>0 or A.count(s,g.id)>0 then
            u:button(g.name.."   可用 "..count,function() View.select(u,g.id) end)
        end
    end
end
return V
