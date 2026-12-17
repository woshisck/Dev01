-- 单位与 Config.lua 一致。把可调的玩法值集中于此，不写回存档模板。
return {
    stock={stack=30,near=25,discount=60,boxes={"主箱","副箱"},clearAfter=60},
    privateTrade={budget=115,stock=3,need=5}, -- 街坊和顾客独立额度
    delayedRoute="official", -- 异兽只影响商行当天的补货车
    negotiation={minutes=60,maxPercent=5},
    online={opening=0}, -- V1 预装线上服务。提高后需在订单页独立购买
    alerts={periods={7,1,30},rows=8},
    categories={
        {name="全部"},
        {name="食品与饮水",Minnow=true,Food=true,RawWater=true,CleanWater=true},
        {name="工坊物资",Gas=true,SpareParts=true,Scrap=true,IronIngot=true}
    },
    stalls={rent=2, leaseMinutes=240},
    samples={minTrades=3,minUnits=10,minBuyers=2,minSellers=2,slow=.20,fast=.50},
}
