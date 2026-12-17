local A=require("Harbor.Accounts")
local T=require("Harbor.TradeConfig")
local V={channels={official="官方商行",street="街边摊贩",black="黑市买断"}}
function V.amount(n)
    local whole=math.tointeger(n)
    return whole and tostring(whole) or string.format("%.2f",n)
end
function V.cp(n) return V.amount(n).." CP" end
function V.channel(id)
    local number=tonumber(id:match("^npc(%d+)$"))
    return V.channels[id] or (number and require("Harbor.People").name(number)) or id
end
function V.page(u,key,rows,render,n)
    n=n or T.alerts.rows
    local pages=math.max(1,math.ceil(#rows/n))
    local page=math.max(1,math.min(pages,u[key] or 1))
    if pages>1 then
        u:head("第 "..page.." / "..pages.." 页    共 "..#rows.." 条")
        if page>1 then u:button("上一页",function() u[key]=page-1 end) end
        if page<pages then u:button("下一页",function() u[key]=page+1 end) end
    end
    for i=(page-1)*n+1,math.min(page*n,#rows) do render(rows[i],i) end
end
function V.select(u,k,batch)
    u.item,u.price,u.batch=k,A.goods[k].base,batch
    u.batchPage=1
end
function V.line(line)
    local g=A.goods[line.item]
    return (line.buy and "买 " or "卖 ")..g.name.." × "..line.n.."  @ "..line.price..
        (line.standard and "" or " · 特殊价")..(line.batch and "   "..line.batch or "")
end
function V.error(reason) return tostring(reason):gsub("^.-:%d+: ","") end
return V
