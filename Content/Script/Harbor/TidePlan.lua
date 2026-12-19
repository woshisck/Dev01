-- 潮巷剧本。所有委托使用仓库现货，结算使用 CP；日内时间跟随 Config。
-- 角色、商品和设备均沿用现有表，表内不保存运行时进度。
return {
    neighbor=7, gift=4, noPromise=2, extraPortions=1, trust=2,
    -- 自营计划只给出操作建议。数量为工序次数，产量与价格从现有规则计算。
    routes={
        {station="kitchen",item="Food",sizes={6,12,24},hint="先做小批。鱼放久了会坏，趁当天出货。"},
        {station="filter",item="CleanWater",sizes={2,4},hint="灌水时可以去干别的，注意电费和滤芯。"},
        {station="bench",item="SpareParts",sizes={3,6},hint="拆解后收回零件，余下的铁锭可以维修或卖钱。"}
    },
    kits={
        {name="灶台帮手",item="Minnow",n=1,tip="多一条鱼，可以多摆一份货。"},
        {name="水站学徒",item="RawWater",n=2,tip="明早能直接试一批净水。"},
        {name="拆船短工",item="Scrap",n=2,tip="开拆解台，备下修补用的铁锭。"}
    },
    days={
        {title="第一盏灯",station="kitchen",item="Food",n=2,reward=54,
            line="驳船夜里出港。替我给值夜的两个人各腌一份鱼，余下的鱼归你。",
            hint="在食品台做盐渍鱼。留够夜班的两份，还能摆一份摊。",
            thanks="船上两个人都吃上了。明天潮头高，趁早给水桶灌满。"},
        {title="潮水变色以前",station="filter",item="CleanWater",n=2,reward=44,
            line="潮水泛绿了，楼上的水桶还是空的。能不能分我们两瓶净水？",
            hint="净水机要用原水和燃料。开机后可离开，别忘了电费。",
            thanks="两瓶够撑过这一潮了。船坞在加固，明天会找你收铁。"},
        {title="补上挡板",station="bench",item="IronIngot",n=1,reward=34,
            line="昨夜有东西撞弯了防浪板。带一块铁锭来，拆出的零件留给自己。",
            hint="拆解台的成品会留在出料格，记得收回仓库。",
            thanks="挡板装好了。有人想买你的零件，明天先别急着出手。"},
        {title="封路前的生意",station="bench",item="SpareParts",n=2,reward=78,
            line="街口要封。给两盏应急灯换零件，咱们就能照常开摊。这单当面结。",
            hint="仓库有零件就能交货。也能留着修设备，去商行换一批。",
            thanks="两盏灯都亮了。以后回来，顺着这排灯就能认出你的铺子。"}
    }
}
