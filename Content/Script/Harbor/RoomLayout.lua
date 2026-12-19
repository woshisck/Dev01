-- A drag only moves a local ghost. Confirm rechecks both the workshop graph
-- and the live UE floor / player capsule on the same transaction as a click.
local A=require("Harbor.Accounts")
local W=require("Harbor.Workshop")
local Room={}
local movable={kitchen=true,filter=true,bench=true,crate=true}
local choices={"kitchen","filter","bench","crate"}

function Room.enabled(s)
    return s and s.opening and s.opening.rules==4 and not s.opening.free
end
local function outside(u,s)
    return s.opening.outside or u.world and u.world.IsHarborStreet and u.world:IsHarborStreet()
end
local function check(u,s)
    assert(Room.enabled(s) and u.page=="layout","请先按 B 打开布局")
    assert(not outside(u,s),"请回到棚屋内调整布局")
    assert(not s.game and not s.sleepUntil and not s.playerTask and not s.carry
        and not s.queue[1] and not s.skipTo and not u.walk,"请先结束手头工作")
end
function Room.select(u,s,id)
    assert(movable[id],"维修台和工具柜固定相连")
    u.layoutId,u.preview,u.message=id,A.copy(W.place(s,id)),nil
end
function Room.open(u,s,id)
    assert(Room.enabled(s) and not outside(u,s),"请回店后摆放")
    u:go("layout")
    Room.select(u,s,id)
end
function Room.drag(u,s,arg)
    check(u,s)
    local id,x,y=arg:match("^(%a+):(%-?%d+):(%-?%d+)$")
    assert(movable[id] and math.tointeger(x) and math.tointeger(y),"无效的设备或格位")
    if u.layoutId~=id or not u.preview then Room.select(u,s,id) end
    u.preview.x,u.preview.y=tonumber(x),tonumber(y)
    u.message=nil
end
function Room.key(u,s,key)
    check(u,s)
    local handle=u.layoutKeys and u.layoutKeys[key]
    assert(handle and u.actions[handle],"当前无法执行这个布局操作")
    u:dispatch(handle,"")
end

local function position(u,s,p)
    check(u,s)
    W.layout(s,p.id,p.x,p.y,p.face,false,u.world)
    if u.world then
        local x,y=W.spot(p)
        assert(u.world:CanPlaceHarborCell(p.x,p.y,false) and u.world:CanPlaceHarborCell(x,y,true),
            "现场被占用或地面不平")
    end
end
local function reset(u)
    u.preview,u.layoutValid,u.layoutKeys=nil,nil,nil
end
function Room.render(u,s)
    u.layoutKeys={}
    if outside(u,s) then
        reset(u)
        return u:text("请回到棚屋内调整布局。进屋后再按 B。")
    end
    if not u.layoutId or not movable[u.layoutId] then Room.select(u,s,"filter") end
    u:text("拖到格子 · R 旋转 · 回车放置 · 右键取消")
    for _,id in ipairs(choices) do
        local row=W.place(s,id)
        local selected=u.preview and id==u.preview.id
        local label=row.name..(row.stowed and " · 已收纳" or " · 已摆放")
        local tip=row.stowed and "拖到屋内空地摆放" or "拖动换位，选中后可收起"
        table.insert(u.rows,{label,u:action(function() Room.select(u,s,id) end),"layout",id,id,"",
            tip,selected and "selected" or "",row.stowed and "stowed" or ""})
    end
    u:text("金色箭头是操作位，记得留出过道。")
    local p=u.preview
    if not p then return end
    local x,y=W.spot(p)
    local ok,reason=pcall(position,u,A.copy(s),p)
    u.layoutValid=ok
    u:head("格位 "..p.x..","..p.y.."    操作位 "..x..","..y.."    "..(ok and "可放置" or "不可放置"))
    if not ok then u:text(tostring(reason):gsub("^.-:%d+: ","")) end
    local function bind(key) u.layoutKeys[key]=u.rows[#u.rows][2] end
    if ok then
        u:act("确认摆放",function(a) position(u,a,p) end,function() reset(u) end,"primary")
        bind("confirm")
    end
    u:button("旋转 90°",function() p.face=p.face%4+1 end)
    bind("rotate")
    u:button("取消预览",function() reset(u) end)
    bind("cancel")
    for _,v in ipairs({{"上",0,-1},{"下",0,1},{"左",-1,0},{"右",1,0}}) do
        u:button(v[1].."移一格",function() p.x=p.x+v[2] p.y=p.y+v[3] end)
    end
    local id=p.id
    if W.place(s,id).stowed then return end
    if id=="crate" then
        local Storage=require("Harbor.Storage")
        local n=0
        for _,b in ipairs(s.batches) do if Storage.box(b)=="box3" then n=n+b.n end end
        u:text("箱内 "..n.." 件 · 拆箱先放私人地面，放不下的物品暂停处理。")
    end
    u:act(id=="crate" and "收起箱子 · 先放私人地面" or "收起设备",function(a)
        check(u,a)
        local q=W.place(a,id)
        W.layout(a,id,q.x,q.y,q.face,true)
    end,function()
        reset(u)
        if s.crateOverflow then u.page="crateOverflow" u.stack={} u.forfeit=nil end
    end)
    bind("stow")
end
return Room
