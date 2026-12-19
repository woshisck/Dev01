local Cast=require("Harbor.Cast")
-- 贫民区试玩配置。金额为整数 CP，时间为从零点起的分钟，长度为 UE 厘米。
local Config={
    version=1, seed=1717, cash=180, goal=1800, roomCapacity=400, handCapacity=10,
    lane={doorX=0,doorY=1,storeX=-2,storeY=0,stallX=1,stallY=0},
    range=200,
    -- The first four entries are shortcuts. A lock maps an app id to its visible reason.
    wrist={apps={"wallet","market","orders","inventory","workshop","staff","contacts","messages","goals","identity"},locks={}},
    priority={wage=10,ticket=20,tax=30,turf=40},
    day={start=480, powerOn=360, powerOff=1320, open=480, close=1320,
         warning=60, ticketAt=1080, wageAt=1200, taxAt=960, turfAt=1020,
         sellLoss=10, workLoss=10, bonusLoss=10, fatigue=30, stress=20},
    costs={ticket=40, fine=12, tax=70, turf=45, history=15, permit=20,
           lampMinutes=180, deposit=20, call=5, reroute=5, visit=120},
    -- 只计量，22 点合单，次晨 6 点到期。欠费停供不改变设备开关。
    electricity={cpPerKwh=6,watts=1200,standbyWatts=120,issueAt=1320,dueAt=360,suspendOverdue=true},
    light={battery=60,oilCapacity=360,radius=2},
    visitors={at=870,duration=60},
    game={seconds=3.6,rounds=3,threshold=55,bonusAt=80},
    repair={parts={SpareParts=20,IronIngot=10},counter=120,quote=140,latePercent=50,
        sources={"街坊上门","市场介绍","手环询问"},clients={9,10,11},pickup=15},
    market={period=60, restockAt=540, spread=10, fee=0, commission=10, upfront=40,
            buyout=70, elasticity=1.4, trip=20, expiry=1440, delivery=720,
            demandWeight=.6, smoothing=.5, refWeight=.3, shock=.3, merchantCash=1000,
            visit=30, visitors=4, visitorBudget=100, vendorCap=10, special=100, specialBudget=180, specialEvery=8},
    goods={
        {id="Minnow", name="鲜鱼", base=11, stock=40, need=28, life=1440, ask=12, bid=9},
        {id="Food", name="盐渍鱼", base=27, stock=4, need=32, life=4320, ask=32, bid=22},
        {id="SpareParts", name="零件", base=34, stock=12, need=16, ask=40, bid=30},
        {id="Gas", name="燃料", base=5, stock=36, need=20, ask=5, bid=3},
        {id="RawWater", name="原水", base=4, stock=36, need=28, ask=5, bid=3},
        {id="CleanWater", name="净水", base=16, stock=6, need=20, ask=18, bid=13},
        {id="Scrap", name="废料", base=9, stock=25, need=18, ask=10, bid=7},
        {id="IronIngot", name="铁锭", base=15, stock=6, need=14, ask=18, bid=12},
        {id="Waste", name="腐坏物", base=1, stock=0, need=0, ask=1, bid=0}
    },
    initial={SpareParts=3, Gas=4},
    -- The story stove and the hand-prepared recipe share the kitchen's physical slots.
    -- 每条鱼单独备菜和煎两面。高分缩短当份工时，失手仍可吃，品质降低。
    panFish={seconds=3.6,pass=55,excellent=85,timeSaved=3,failureQuality=55,minutes=12},
    storyKitchen={watts=600,standbyWatts=0,minutes=10,manualMinutes=20,capacity=8},
    recipes={
        {id="kitchen", name="食品台", job="cook", minutes=10, input={Minnow=1}, output={Food=1},
         game="timing", failure={Waste=1}, bonus=1, threshold=80},
        {id="filter", name="净水机", job="water", minutes=30, input={RawWater=2,Gas=1},
         output={CleanWater=2}, power=2, automatic=true, cartridge="SpareParts", life=120},
        {id="bench", name="拆解台", job="scrap", minutes=20, input={Scrap=2},
         output={IronIngot=1,SpareParts=1}, power=1, buffer=8},
        {id="repair", name="维修台", job="repair", minutes=25, input={SpareParts=1,IronIngot=1},
         output={}, service=25, deadline=480,game="timing",failure={}}
    },
    staffLimit=5, shift={from=480,to=1080,extra=120,arrears=2},
    jobs={cook="食品",water="净水",scrap="拆解",repair="维修",stall="看摊",carry="搬运"},
    candidates={
        {name=Cast.cook,main="cook",second="carry",wage=24,skill=12,limit=150},
        {name=Cast.vendor,main="stall",second="cook",wage=22,skill=9,limit=180},
        {name=Cast.recycler,main="scrap",second="repair",wage=30,skill=19,limit=200},
        {name=Cast.operator,main="water",second="stall",wage=20,skill=7,limit=100},
        {name=Cast.porter,main="carry",second="repair",wage=18,skill=4,limit=120}
    },
    events={
        {id="tide",name="辐射海潮",day=2,at=600,stage=120,kind="water"},
        {id="raid",name="异兽来袭",day=3,at=510,stage=90,kind="supply"},
        {id="conflict",name="区域冲突",day=4,at=720,stage=120,kind="route"}
    },
    -- 同一房间内的格位和门外街道。操作位朝向 1 南 2 东 3 北 4 西。
    room={width=6,depth=4,cell=165,height=300,load=600},
    places={
        {id="bed",name="住处 · 休息",x=-2,y=-2},
        {id="store",name="仓库",x=-2,y=1},
        {id="kitchen",name="食品台",x=-1,y=-2,face=1},
        {id="filter",name="净水机",x=0,y=-2,face=1},
        {id="bench",name="拆解台",x=1,y=-2,face=1},
        {id="repair",name="维修台",x=2,y=-2,face=1},
        {id="stall",name="门口摊位",x=1,y=1},
        {id="shop",name="街市 · 商行",x=3,y=2},
        {id="hire",name="街坊 · 招工",x=-1,y=2},
        {id="dock",name="码头 · 交付",x=-3,y=2},
        {id="crate",name="收纳箱",x=-3,y=-2,face=1,stowed=true}
    }
}
for _,g in ipairs(require("Harbor.Cargo").goods) do table.insert(Config.goods,g) end
return Config
