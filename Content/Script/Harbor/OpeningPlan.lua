local Cast=require("Harbor.Cast")
-- 新手故事专用参数。金额 CP，时刻为当天零点起分钟数。
return {
    unlockDay=3, streetDay=3, parcelDay=2, autoMealDay=2,
    -- 4 为新档。已保存的旧故事不改动批次、费用或证件状态。
    rules=4, ticket=10, fine=3, fishCount=5, grantLife=72*60, initialWater=3, dayOneCash=0,
    -- 上午补给延误时留在柜面的零售份额。玩家购买照常扣货，不凭空补货。
    shopReserve={Minnow=5,CleanWater=2},
    shopPrices={Minnow={5,3}, CleanWater={2,1},Food={15,9},SpareParts={4,3}},
    fee=12, maxFee=15, neighborFrom=6*60,neighborTo=20*60,
    shiftFrom=8*60,firstLessonMinutes=6, recallAfter=15,
    -- 自由经营及旧存档
    wallet=8, ticketDays=3, fish=6, kitchenBatch=4,
    breakfast={Food=1,CleanWater=2,RawWater=4,Scrap=2},
    alarmAt=13*60, allClear=14*60, missingLoss=10,
    pumpFee=110, pumpDue=480,
    -- 初次靠近后在相应面板里显示一行说明，关闭首次说明不改变实际操作。
    tips={
        window="支窗能收件。挂上招牌后，才开始营业。",
        table="吃饱喝足，今天做工更快。",
        cook="做好先领取，走开可暂停，回台继续。",
        sell="留在窗前才有人收钱。离开太久，顾客会走。",
        repair="先看客户的原件，谈妥供料与工钱再开工。",
        street="先留好今晚的船票，再去商行进货。"
    },
    stowed={"filter","bench","crate"},
    -- 目标 / 站点 / 物体格 / 操作格。备菜与烹饪共用可移动的食品台。
    points={
        {"shelf","书架 · 机械维修手册",2,1,1,1},{"table","餐桌 · 饭盒",-3,0,-2,0},{"door","屋门",-1,1,-1,0},
        {"returnDoor","回家",0,1,0,2},{"neighbor",Cast.neighborSign,-3,0,-3,1},
        {"sideStall","街边货摊",2,4,2,3},
        {"rod","码头钓位 · 钓鱼",0,5,0,4}
    },
    street={shop=true,dock=true,hire=true,neighbor=true,returnDoor=true,sideStall=true,rod=true},
    supplies={"Minnow","CleanWater","IronIngot","SpareParts","RawWater","Scrap","Gas","Food"}
}
