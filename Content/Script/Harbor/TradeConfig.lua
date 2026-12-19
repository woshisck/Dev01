-- 单位与 Config.lua 一致。把可调的玩法值集中于此，不写回存档模板。
return {
    stock={stack=30,near=25,discount=60,boxes={"主箱","副箱"},clearAfter=60},
    privateTrade={budget=115,stock=3,need=5}, -- 普通街坊
    -- 每位顾客独立的现金、目标缺口和每件消耗间隔（游戏分钟）。
    customers={budget=360,need=12,interval=360,consumption={Food=60,Minnow=60,CleanWater=90,RawWater=120}},
    delayedRoute="official", -- 异兽只影响商行当天的补货车
    negotiation={minutes=60,maxPercent=5},
    online={opening=0}, -- V1 预装线上服务。提高后需在订单页独立购买
    alerts={periods={7,1,30},rows=8},
    categories={
        {name="全部"},
        {name="食品与饮水",Minnow=true,Food=true,RawWater=true,CleanWater=true,Fillet=true,FishSoup=true,DeliciousFish=true},
        {name="工坊物资",Gas=true,SpareParts=true,Scrap=true,IronIngot=true,FishScale=true,FishGut=true,
            GrindingPowder=true,FishGlue=true,FishOil=true,RustGear=true,NewGear=true,Polish=true,Kerosene=true},
        {name="随身杂物",FishBelly=true,TinyBattery=true,MysteryDrug=true,LostRing=true,Condom=true}
    },
    stalls={rent=2, leaseMinutes=240},
    samples={minTrades=3,minUnits=10,minBuyers=2,minSellers=2,slow=.20,fast=.50},
}
