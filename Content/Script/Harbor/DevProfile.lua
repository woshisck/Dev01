-- Data-only overrides. Keep Config and each nested table's identity: runtime modules
-- cache references to these tables. Restore fields even when the callback fails.
local C=require("Harbor.Config")
local A=require("Harbor.Accounts")
local T=require("Harbor.TradeConfig")
local People=require("Harbor.People")
local P={}
P.header="version,group,id,field,value,note"
P.defaults={days=30,residents=100,pickers=10,workshops=3,extraShops=2,capacity=120,
    district="slum",target="slum",seed=C.seed,cash=C.cash,mode="savings",background=true}
local function csvCell(v)
    local text=tostring(v)
    if text:find('[,"\r\n]') then return '"'..text:gsub('"','""')..'"' end
    return text
end
function P.row(...)
    local values={}
    for i=1,select("#",...) do values[i]=csvCell(select(i,...)) end
    return table.concat(values,",")
end
local function invalid(row,field,msg)
    error(("Profile.csv 第 %d 行 [%s] %s"):format(row,field,msg),0)
end
local function split(str,row)
    local a,i={},1
    while i<=#str+1 do
        local cell=""
        if str:sub(i,i)=='"' then
            i=i+1
            while true do
                local j=str:find('"',i,true)
                if not j then invalid(row,"CSV","引号未闭合") end
                cell=cell..str:sub(i,j-1)
                i=j+1
                if str:sub(i,i)~='"' then break end
                cell=cell..'"'
                i=i+1
            end
            if i<=#str and str:sub(i,i)~="," then invalid(row,"CSV","引号后需要分隔符") end
        else
            local j=str:find(",",i,true) or #str+1
            cell=str:sub(i,j-1)
            i=j
        end
        a[#a+1]=cell
        i=i+1
    end
    return a
end

-- Ranges reflect the units in Config.lua. Values other than these cannot be
-- written by a profile, even if the data file names an existing Lua field.
local positive={1,100000}
local zero={0,100000}
local minute={0,1439}
local percent={0,100}
local weight={0,1,true}
local text={kind="text"}
local bool={kind="boolean"}
local schema={
    run={days={1,90},residents={1,10000},pickers={0,500},workshops={1,500},
        extraShops={1,500},capacity={20,2000},seed={0,4294967295},cash=zero,
        district=text,target=text,mode=text,background=bool},
    game={goal=positive,roomCapacity=positive,handCapacity={1,999},staffLimit={1,#C.candidates}},
    electricity={cpPerKwh=zero,watts=positive,standbyWatts=zero,issueAt=minute,dueAt=minute,suspendOverdue=bool},
    priority={wage=zero,ticket=zero,tax=zero,turf=zero},
    light={battery=positive,oilCapacity=positive,radius={1,100}},
    visitors={at=minute,duration={1,1439}},
    repair={quote=positive,counter=positive,latePercent=percent,pickup=positive},
    minigame={seconds={1,15,true},rounds={1,20},threshold={1,100},bonusAt=percent},
    costs={ticket=zero,fine=zero,tax=zero,turf=zero,history=zero,permit=zero,lampMinutes=positive,
        deposit=zero,call=zero,reroute=zero,visit=positive},
    day={start=minute,powerOn=minute,powerOff=minute,open=minute,close=minute,ticketAt=minute,
        wageAt=minute,taxAt=minute,turfAt=minute,warning=minute,workLoss={0,99},
        bonusLoss=percent,sellLoss=percent,fatigue=zero,stress=zero},
    market={period={1,1440},restockAt=minute,spread={0,99},fee=percent,commission=percent,
        upfront=percent,buyout=percent,elasticity={0.1,5,true},trip=positive,expiry=positive,
        delivery=positive,demandWeight=weight,smoothing=weight,refWeight=weight,shock=weight,
        merchantCash=positive,visit={1,1440},visitors={1,100},visitorBudget=positive,
        vendorCap=positive,special=positive,specialBudget=positive,specialEvery=positive},
    samples={minTrades=positive,minUnits=positive,minBuyers=positive,minSellers=positive,slow=weight,fast=weight},
    privateTrade={budget=zero,stock=zero,need=zero},
    stalls={rent=zero,leaseMinutes=positive},
    relocation={price=positive,follower=zero,qualificationMinutes=positive,terms=positive,
        capacity={1,#C.candidates},warning=minute,intelMinutes=positive},
    goods={base=positive,stock=zero,need=zero,life=positive,ask=positive,bid=zero},
    recipes={minutes={1,1440},job=text,power=positive,buffer=positive,life=positive,bonus=zero,
        threshold=percent,service=positive,deadline=positive,cartridge=text},
    shift={from=minute,to=minute,extra=minute,arrears=positive},
    candidates={main=text,second=text,wage=positive,skill=zero,limit=positive},
    events={day=positive,at=minute,stage={1,1440},kind=text}
}
local keyed={goods=true,recipes=true,events=true,candidates=true}
local function lookup(group,id,row)
    if keyed[group] then
        for i,obj in ipairs(C[group]) do
            if (group=="candidates" and tostring(i) or obj.id)==id then return obj end
        end
        invalid(row,"id",group.." 未定义 "..id)
    end
    if id~="-" then invalid(row,"id","单例表应使用 -") end
    if group=="run" then return P.defaults end
    if group=="relocation" then return People.rules end
    if group=="samples" or group=="privateTrade" or group=="stalls" then return T[group] end
    return group=="game" and C or group=="minigame" and C.game or C[group]
end
local function parse(raw,range,row,key)
    if raw=="" then invalid(row,key,"缺值，0 与空白不能互代") end
    if range.kind=="text" then return raw end
    if range.kind=="boolean" then
        if raw~="true" and raw~="false" then invalid(row,key,"需要 true / false") end
        return raw=="true"
    end
    local n=tonumber(raw)
    if not n or n<range[1] or n>range[2] or (not range[3] and math.type(n)~="integer") then
        invalid(row,key,("需要 %s 至 %s 的%s"):format(range[1],range[2],range[3] and "数值" or "整数"))
    end
    return n
end
local function ref(group,id,key) return group.."/"..id.."/"..key end
local function index(p,group,id,key)
    return p.index[ref(group,id,key)]
end
local function check(p)
    local function expect(ok,group,id,key,msg,other)
        if ok then return end
        local e=index(p,group,id,key) or (other and index(p,group,id,other))
        invalid(e and e.row or 1,ref(group,id,key),msg)
    end
    expect(p.run.district=="slum","run","-","district","仅开放 slum")
    expect(p.run.target==p.run.district,"run","-","target","缺失目标区 "..p.run.target)
    expect(p.run.mode=="move" or p.run.mode=="savings","run","-","mode","剧本未注册")
    expect(C.day.powerOff~=C.day.powerOn,"day","-","powerOff","供电时段为空","powerOn")
    expect(C.day.open~=C.day.close,"day","-","close","营业时段为空","open")
    -- Compare elapsed minutes from opening. A 23:00 close precedes a 01:00
    -- shutdown on the following day, even though its clock value is larger.
    if (C.day.close-C.day.open)%1440>(C.day.powerOff-C.day.open)%1440 then
        local e=index(p,"day","-","close") or index(p,"day","-","powerOff") or index(p,"day","-","open")
        invalid(e and e.row or 1,e and e.name or "day/-/close","闭市不能晚于本次营业后的停电时点")
    end
    expect(C.shift.from<C.shift.to and C.shift.to+C.shift.extra<1440,"shift","-","to","班次无效","from")
    expect(C.market.trip<=C.market.delivery,"market","-","delivery","小于单趟运输时间","trip")
    expect(C.game.threshold<=C.game.bonusAt,"minigame","-","threshold","成功线高于奖励线","bonusAt")
    if C.light.oilCapacity<C.costs.lampMinutes then
        local e=index(p,"light","-","oilCapacity") or index(p,"costs","-","lampMinutes")
        invalid(e and e.row or 1,e and e.name or "light/-/oilCapacity","油灯容量不足一次补油")
    end
    expect(C.repair.counter<=C.repair.quote,"repair","-","counter","还价超出上限","quote")
    expect(T.samples.slow<=T.samples.fast,"samples","-","fast","应急速率低于普通速率","slow")
    local total=0
    for k,n in pairs(C.initial) do
        expect(A.goods[k] and n>=0,"initial","-",k,"物资引用无效")
        total=total+n
    end
    expect(total<=C.roomCapacity,"game","-","roomCapacity","无法放下初始物资")
    for g in pairs(keyed) do
        local ids={}
        for i,v in ipairs(C[g]) do
            local id=g=="candidates" and tostring(i) or v.id
            expect(id and not ids[id],g,id or tostring(i),"id","重复或缺失主键")
            ids[id]=true
            if g=="recipes" then
                expect(C.jobs[v.job],g,id,"job","未注册岗位 "..v.job)
                expect(not v.cartridge or A.goods[v.cartridge],g,id,"cartridge","未知耗材")
                for _,side in ipairs({"input","output","failure"}) do
                    for item,n in pairs(v[side] or {}) do
                        expect(A.goods[item] and n>0,g,id,side.."."..item,"无效物资或数量")
                    end
                end
            elseif g=="candidates" then
                expect(C.jobs[v.main],g,id,"main","未注册主岗 "..v.main)
                expect(C.jobs[v.second],g,id,"second","未注册副岗 "..v.second)
                expect(v.main~=v.second,g,id,"second","主副岗相同","main")
            elseif g=="events" then
                expect(({tide="water",raid="supply",conflict="route"})[id]==v.kind,g,id,"kind","未注册效果分支 "..v.kind)
            elseif g=="goods" then
                expect(v.ask>=v.bid,g,id,"bid","官方买卖倒挂","ask")
            end
        end
    end
end

function P.with(p,fn,...)
    if not p or #p.edits==0 then return fn(...) end
    local before={}
    for i,e in ipairs(p.edits) do
        before[i]=e.object[e.field]
        e.object[e.field]=e.value
    end
    local result=table.pack(pcall(fn,...))
    for i=#p.edits,1,-1 do
        local e=p.edits[i]
        e.object[e.field]=before[i]
    end
    if not result[1] then error(result[2],0) end
    return table.unpack(result,2,result.n)
end
function P.load(data)
    local p={source=data or "",version="base-"..C.version,run=A.copy(P.defaults),edits={},index={}}
    if p.source~="" then
        if #p.source>131072 then invalid(1,"CSV","文件超过 128 KiB") end
        local row=0
        for line in (p.source:gsub("^\239\187\191",""):gsub("\r\n","\n").."\n"):gmatch("(.-)\n") do
            row=row+1
            if line:find("[%z\r]") then invalid(row,"CSV","非法控制字符或换行格式") end
            if row==1 then
                if line~=P.header then invalid(1,"CSV","应为 "..P.header) end
            elseif line~="" then
                local cols=split(line,row)
                local version,group,id,key,raw,note=table.unpack(cols)
                if #cols~=6 then invalid(row,"CSV","每行应有六列") end
                if not version:match("^[%w_.-]+$") or #version>40 or next(p.index) and version~=p.version then
                    invalid(row,"version","需要同一非空版本号")
                end
                p.version=version
                if not schema[group] then invalid(row,"group","未注册配置表 "..group) end
                local name=ref(group,id,key)
                if p.index[name] then invalid(row,name,"重复键") end
                local object=lookup(group,id,row)
                local field,range=key,schema[group][key]
                local side,item=key:match("^(%a+)%.([%w_]+)$")
                if group=="recipes" and (side=="input" or side=="output" or side=="failure") then
                    object,field,range=object[side],item,positive
                end
                if not range or not object or object[field]==nil then invalid(row,name,"无效字段或引用") end
                local value=parse(raw,range,row,name)
                local e={row=row,name=name,object=object,field=field,value=value,note=note,group=group,id=id}
                p.index[name]=e
                if group=="run" then p.run[field]=value
                elseif value~=object[field] then table.insert(p.edits,e) end
            end
        end
        if not next(p.index) then invalid(1,"CSV","没有配置行") end
    end
    P.with(p,check,p)
    return p
end
function P.new(p,seed,mode)
    -- Seed and starting resources must be set before NPC appearance and stock
    -- initialization, rather than patching an already materialized character.
    local init={edits={{object=C,field="seed",value=seed or p.run.seed},
        {object=C,field="cash",value=p.run.cash}}}
    local s=P.with(p,P.with,init,require("Harbor.Day").new,mode or p.run.mode)
    if s.community then s.community.walking=p.run.background end
    return s
end
function P.template(version)
    local lines={P.header}
    for _,group in ipairs(A.keys(schema)) do
        for i,obj in ipairs(keyed[group] and C[group] or {lookup(group,"-",1)}) do
            local id=keyed[group] and (group=="candidates" and tostring(i) or obj.id) or "-"
            for _,key in ipairs(A.keys(schema[group])) do
                if obj[key]~=nil then lines[#lines+1]=P.row(version,group,id,key,obj[key],obj.name or "") end
            end
            if group=="recipes" then
                for _,side in ipairs({"input","output","failure"}) do
                    for _,item in ipairs(A.keys(obj[side] or {})) do
                        lines[#lines+1]=P.row(version,group,id,side.."."..item,obj[side][item],obj.name)
                    end
                end
            end
        end
    end
    return table.concat(lines,"\n").."\n"
end
-- A duration only affects a new queue entry. Avoid silently changing a recipe's
-- running ingredients or active orders. Contracts and started events own their snapshots.
function P.transition(old,nextProfile,s)
    if not s then return end
    local touched={}
    for _,p in ipairs({old,nextProfile}) do
        for _,e in ipairs(p.edits) do
            local prev=old.index[e.name]
            local new=nextProfile.index[e.name]
            if (prev and prev.value or e.object[e.field])~=(new and new.value or e.object[e.field]) then
                touched[e.name]=e
            end
        end
    end
    for _,e in pairs(touched) do
        local function safe(ok,reason) if not ok then invalid(e.row,e.name,reason) end end
        if e.group=="recipes" and e.field~="minutes" then
            for _,t in ipairs(s.work) do safe(t.closed or t.station~=e.id,"先完成该工位的任务或重置场景") end
        elseif e.group=="events" then
            for _,v in ipairs(C.events) do
                if v.id==e.id then
                    local function future() return (v.day-1)*1440+v.at>s.now end
                    safe(P.with(old,future) and P.with(nextProfile,future),"当前或已过事件保留原版本，请重置场景")
                end
            end
        elseif e.group=="market" then
            for _,o in ipairs(s.orders) do safe(o.status~="履约中","先完成在途订单或重置场景") end
        elseif e.group=="costs" or e.group=="day" then
            safe(not s.sleepUntil and not s.queue[1] and not s.debt,"先完成睡眠、事件或补缴欠票")
        elseif e.group=="minigame" then
            safe(not s.game,"先完成当前小游戏")
        elseif e.group=="light" then
            safe(not s.light,"调整灯具前先熄灯")
            safe(P.with(nextProfile,function()
                return (s.battery or 0)<=C.light.battery and (s.oil or 0)<=C.light.oilCapacity
            end),"新容量低于现有余量，请先消耗或返回正式局后应用")
        elseif e.group=="visitors" and e.field=="at" then
            local function future() return C.visitors.at>s.now%1440 end
            safe(P.with(old,future)==P.with(nextProfile,future),"避免当天重复或遗漏来访，请在新局应用")
        elseif e.group=="relocation" then
            safe(not (s.community and s.community.qualification),"先结束现有迁居申请")
        elseif e.group=="repair" then
            safe(not s.commission,"先交付正在执行的维修委托")
        elseif e.group=="game" and e.field=="roomCapacity" then
            safe(P.with(nextProfile,A.space,s)>=0,"新容量小于已存物资")
        elseif e.group=="game" and e.field=="handCapacity" then
            safe(P.with(nextProfile,function() return A.count(s,nil,"hand")<=C.handCapacity end),"新容量小于手持物资")
        end
    end
end
return P
