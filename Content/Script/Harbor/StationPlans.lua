-- 木窗初开专用。原有普通/深度、快拆/精拆的配方仍由 Config 和 Production 提供。
-- 选项顺序也是面板顺序。首项是每次开局的默认选择。手压和挑拆只需要照明。
local Plans={
    filter={
        {name="普通净化",hint="自动过滤，开机后可离开。"},
        {option="pure",name="深度净化",hint="多滤一份水，不多烧燃料。"},
        {option="press",name="手压慢滤",hint="手压省电省燃料，耗时更长。",
            step="water.press",minutes=36,manual=true,input={RawWater=3},output={CleanWater=2},failure={CleanWater=1}},
        {option="distill",name="加压蒸馏",hint="用燃料换时间，适合赶在开摊前补水。",
            step="water.distill",minutes=18,watts=1800,input={RawWater=4,Gas=2},output={CleanWater=3},failure={CleanWater=2}},
    },
    bench={
        {option="quick",name="快拆",hint="手拆最快，拆完才知道能用什么。"},
        {option="fine",name="精拆",hint="通电精拆，熟手能多回收一些。"},
        {option="parts",name="挑拆零件",hint="挑出可用零件，能修泵、换滤芯。",
            step="scrap.parts",minutes=14,manual=true,input={Scrap=1},recover="SpareParts"},
        {option="iron",name="熔回铁料",hint="加燃料熔炼，为修泵备铁。",
            step="scrap.iron",minutes=16,watts=1500,input={Scrap=1,Gas=1},recover="IronIngot"},
    }
}
function Plans.list(s,id)
    if s.opening and s.opening.rules==4 then return Plans[id] end
end
function Plans.find(s,id,option)
    local list=Plans.list(s,id)
    if list and option then
        for _,row in ipairs(list) do
            if row.option==option and row.step then return row end
        end
    end
end
return Plans
