-- 第七码头角色显示名。角色关系、合同、消息和往来继续使用原有编号。
local Cast={
    guardian="陆承海", guardianNo="07-16",
    neighbor="陈素琴", netShop="网具铺",
    merchant="叶明远", resident="阮慧芳", dockhand="吴满仓",
    buyer="米娅", trader="钱志平", clerk="苏禾", runner="路扬", visitor="严鹤",
    cook="林舟", vendor="方梅", recycler="郭建平", operator="许澄", porter="何春生"
}
Cast.neighborSign=Cast.netShop.." · "..Cast.neighbor
-- 以前的存档会缓存联系人与已雇员工的显示名。只换已知的旧名，
-- 保留自定义称呼、交易记录、历史消息及合同本身。
local former={"阿舟","小梅","老郭","阿澄","春生","叶掌柜","阮姨","阿满","米娅","老钱","苏禾","小路","夜鸦"}
function Cast.restore(s)
    local names=require("Harbor.People")
    local function restore(list)
        for i,row in pairs(list or {}) do
            if former[i] and row.name==former[i] then row.name=names.name(i) end
        end
    end
    restore(s.community and s.community.people)
    restore(s.staff)
end
return Cast
