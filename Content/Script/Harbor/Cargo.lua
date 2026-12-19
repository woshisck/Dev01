-- 体验流程画板（价格单位 CP）。bid 玩家卖出，ask 商行卖出。
-- 鲜鱼继续使用 Minnow，首份教学的 Food 与成品美味煎鱼分开。
-- 煤油仅回收；避孕套当前是日用品，轻工业加工未开放。
local Cargo={
    sections={"日常","鱼货","加工","机修","杂货"},
    -- 图标只用于显示，库存、操作和交易始终用原物品 ID。
    icons={FishScale="Scrap",FishGut="Minnow",FishBelly="Minnow",Fillet="Minnow",
        FishSoup="Food",DeliciousFish="Food",FishGlue="RawWater",FishOil="Gas",
        GrindingPowder="Scrap",RustGear="Scrap",Polish="CleanWater",NewGear="SpareParts",
        TinyBattery="SpareParts",MysteryDrug="RawWater",LostRing="IronIngot",Condom="SpareParts",Kerosene="Gas"},
    dishes={"Food"},
    goods={
        {id="FishScale",name="鱼鳞",bid=0,ask=2,shelf=2,hint="可磨成研磨粉或熬成天然鱼胶。商行按零价回收。"},
        {id="FishGut",name="内脏",bid=3,ask=6,shelf=2,life=1440,hint="当作鱼饵，更容易钓到大鱼。"},
        {id="FishBelly",name="鱼肚",bid=5,ask=20,shelf=2,hint="打开看看鱼吞过什么，也可能是空的。"},
        {id="Fillet",name="切好的鱼肉",bid=10,ask=16,shelf=2,life=1440,hint="在食品台煎熟，能收集精炼鱼油。"},
        {id="FishSoup",name="简易鱼汤",bid=22,ask=32,shelf=3,life=2880,meal="Food"},
        {id="DeliciousFish",name="美味煎鱼",bid=30,ask=42,shelf=3,life=2880,meal="Food"},
        {id="FishGlue",name="天然鱼胶",bid=15,ask=24,shelf=3},
        {id="FishOil",name="精炼鱼油",bid=30,ask=40,shelf=3},
        {id="GrindingPowder",name="研磨粉",bid=8,ask=15,shelf=4},
        {id="RustGear",name="生锈齿轮",bid=15,ask=25,shelf=4,hint="在维修台用抛光剂翻新。"},
        {id="Polish",name="抛光剂",bid=8,ask=15,shelf=4},
        {id="NewGear",name="崭新齿轮",bid=55,ask=80,shelf=4},
        {id="TinyBattery",name="微型电池",bid=55,ask=70,shelf=5},
        {id="MysteryDrug",name="不明药品",bid=35,ask=55,shelf=5},
        {id="LostRing",name="无主的戒指",bid=85,ask=130,shelf=5},
        {id="Condom",name="避孕套",bid=30,ask=45,shelf=5},
        {id="Kerosene",name="煤油",bid=50,shelf=5,hint="油灯燃料。商行只收购，不出售。"}
    },
    -- 画板未指定概率。按相对权重抽一次，空肚不产出物品。
    finds={{weight=55},{item="RustGear",weight=30},{item="TinyBattery",weight=6},
        {item="MysteryDrug",weight=7},{item="LostRing",weight=2}}
}
for _,g in ipairs(Cargo.goods) do
    if g.meal=="Food" then table.insert(Cargo.dishes,g.id) end
    g.sellOnly=g.ask==nil
    g.ask=g.ask or g.bid
    g.base=(g.ask+g.bid)//2
    g.stock=g.sellOnly and 0 or 8
    g.need=16
end
return Cargo
