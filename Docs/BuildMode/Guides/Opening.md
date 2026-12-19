# 深舱小店 · Opening-F

[启动本机试玩](../../../../Play/Opening-F-Win64/PlayTideLane.bat)　·　[改造前后及摆放图解](../../../../Play/Opening-F-小店/index.html)　·　[08 方舟空间方案对照](https://gcnpwzkldqv6.feishu.cn/wiki/PMPDwrPWuiF0uikCStJcZ6yKnwe)　·　[09 方舟船体与深舱聚落](https://gcnpwzkldqv6.feishu.cn/wiki/F5S4wNPKEig6OWkvjpkcvIFLntf)

## 第一次进屋

从 TideLane 的「开始新局」进入剧情。先看看床边挂着的外套、灶台上方的排烟管和另一端的台钳。按 WASD 起身，听见敲窗声就去发亮的营业窗。按 E 支窗、读通知、签收。金边移向厨台，按 T 也能带路。第一条鱼可选「亲自下厨」处理，也可电蒸。领出后打开背包吃饭，再喝水。

陆承海当年办熟食证，把另一张工具台改成了厨台。游戏里沿用「食品台」名称。过了早餐，地图的「备菜台」和「食品台」都带你到这张台前。按 E 可单独杀鱼。移动厨台后，导航、取料、小游戏和领取成品都在新位置。

开局只有一张床、一张带台钳和锁柜的维修台、一张厨台。营业窗、储物箱、饭盒桌和手册柜是生活设施。维修台固定在工具柜边。净水机、拆解台和额外的收纳箱开局收起，需要时可以摆出来。旧存档保留玩家摆过的设备。此调整适用于四日剧情新局，沿用 6 × 4 格与原有通道，设备数量按可用空间决定。

## 把设备拖出来

| 动作 | 在游戏里看到什么 |
| --- | --- |
| 在屋内站起，手头空闲时按 **B** | 镜头拉开，右侧列出食品台、净水机、拆解台、收纳箱。也可在 T 的地图中选一件已收纳的设备 |
| 左键按住一行，拖到地板再松手 | 预览自动吸附格子。绿色可放，红色拒绝，金色箭头是人站立的操作位。确认前不会修改存档里的布局 |
| **R** 旋转，或点方向按钮微调 | 一次转 90°。留出门口、床边、设备操作位和通路。已有设备、人物、工作占用都可能挡住放置 |
| **回车**、**E** 或点「确认摆放」 | 提交时再查一次占用。右键取消预览。按 B 返回，走到新位置按 E 使用 |
| 点已摆放的一行再按 **Delete** | 收起空闲设备。收箱时物品先转到私人地面，放不下时处理溢出。缺少厨台时可从 T 的引导入口放回 |
| 回床边过夜，重启后继续 | 从清晨存档恢复。放下设备本身不会立即生成清晨存档 |

## 画面与配置

参考 08 第三节的切墙视点及 09 第四节的小店。室内剖面以外按本次要求留纯黑，保留窗口来客与出门后的原街区。沿用现有角色骨架与鱼模型。钢板、铆钉、排水格栅、台钳、床架和灶具由工程运行时组合，属于可玩布景。案板跟随可移动厨台，秤留在营业窗。下文 Opening-E 的独立备菜站已并入厨台。

| 工程位置 | 负责内容 |
| --- | --- |
| Content/Script/Harbor/OpeningPlan.lua、Config.lua | 新局收纳清单 `stowed`、设施格位和朝向。修改新局配置后请用新档验证 |
| RoomLayout.lua、Workshop.lua | 可移动清单、拖放与收起、占位和通路复查、旧档中断备菜的恢复 |
| OpeningGuide.lua、OpeningView.lua、Port.lua | 第一餐指引、地图入口、缺台提醒、备菜和烹饪共用工位 |
| Source/DevKit/Private/Harbor/YogHarborLayout.cpp、YogHarborDistrict.cpp | 鼠标投射、网格预览、镜头、碰撞与人物操作位 |
| YogHarborOpening.cpp、YogHarborHold.inl、YogHarborCabinProps.inl | 室内剖面、陈设与设备、窗板和工位高亮 |
| Scripts/HarborQA/CreateHoldMaterials.py、CreateHoldMatte.py | UE Python 生成 M_HoldMetal、M_HoldDark、M_HoldMatte。最后一个只挂在室内镜头，消除色调映射后的近黑噪点，出门即移除。运行游戏只需已生成的资源 |

## Opening-F 验证记录

2026-12-19，UE 5.8 Win64 Development。游戏与编辑器目标均通过编译，TideLane 打包成功。交付目录 121 个文件与打包产物 SHA-256 逐一相同。共跑通 12 次玩家模式回放，合计 1,855 个操作与检查，保留 211 张实机截图。包含按键、鼠标拖拽、UI 点击与时钟推进，没有使用 GM。测试采用隔离的存档目录，未覆盖个人进度。

起床和旋转预览两张 1600 × 900 截图分别采样左上与右上背景区，每张 13,066 个像素，RGB 全部为零。采样矩形按左上角为原点、右边界与下边界不计入，分别为 (0,78) 到 (150,150) 和 (1495,2) 到 (1598,24)。

| 运行记录 | 覆盖内容 |
| --- | --- |
| [规则与边界](../../../Saved/HarborQA/Runs/test-20261219-131904-2e832a76/run.json) | 29 组 Lua 测试。含旧档中断分切后放回厨台，首单前误收设备、占位拒绝、过期确认与箱内物资保护 |
| [布局与生产 · 900p](../../../Saved/HarborQA/Runs/ue-20261219-132622-569b3600/replay.json) | 1600 × 900，拖净水机、旋转与取消、实地操作、首餐杀鱼煎鱼、净水与拆解的四条工序、账单结算 |
| [摆放与读档 · 720p](../../../Saved/HarborQA/Runs/ue-20261219-132823-6f2897e8/replay.json) | 1280 × 720，收厨台再找回、床和门口拒放、设备互斥、换位做饭、过夜重启、导航到新位置、收回拆解台和箱子 |
| [连续四日与分支](../../../Saved/HarborQA/Runs/ue-20261219-132623-f4435395/replay.json) | TideFourDays 从第 1 天早上连续走到第 4 天 22:01。另测晚营业与自由经营 |
| [旧档兼容](../../../Saved/HarborQA/Runs/ue-legacyF-b56b3686/replay.json) | 启动交付目录中的游戏，用 Opening-E 的第 4 天存档副本继续营业。读档前后清晨档校验值相同 |

本次未验收其他地图或 Shipping 包。生成材质的编辑器命令行退出时，旧 UI_PlayerMain 报告残留 WBP_HeatBar 的 GUID。TideLane 打包和以上回放没有触发该问题。

---

# 木窗初开 · Opening-E 生产与四日经营

[启动本机试玩包](../../../../Play/Opening-E-Win64/PlayTideLane.bat)　·　[操作图解与验收](../../../../Play/Opening-E-体验/index.html)　·　[飞书生产画板](https://gcnpwzkldqv6.feishu.cn/wiki/WDFewyciHi7YIdkuZqJcIUzlncd)　·　[四天体验脚本](https://gcnpwzkldqv6.feishu.cn/wiki/VIwbwBbWPi68uzkU0uLcTdLhnRe)

**第一顿就能玩。** 从床边起身，去营业窗签收，按 T 跟到食品台。点金色「亲自下厨　杀鱼 → 煎鱼」进入连续操作。直接按 E 仍然做电蒸鱼。两条路都要取成品、吃饭、喝水，都会占用游戏时间并记电表。只在确认付款时扣电费。

## 一条鱼的去向

| 在哪里 | 操作 | 收到什么 |
| --- | --- | --- |
| 食品台 · 亲自下厨 | 刮鳞、剖腹、分切、翻面、起锅 | 教程用香煎鱼，可吃、交饭盒或按熟食上架。高分每份省 3 分钟，失手仍有低品质熟鱼 |
| 早饭后 T → 地图 → 备菜台 | 按住鼠标向右、向左、向右刮鳞，向右剖腹，再向左拉出内脏。刀刃对准两道青色虚线各点一次 | 一条鲜鱼按刀工出 1–3 份切好的鱼肉，另有鱼鳞、内脏和鱼肚各一份，送入储物箱 |
| 食品台 · 鱼肉煎制 | 指针进青色区时按住鼠标向上推铲，再进一次时向下拉。方向键或空格也能操作 | 一份美味煎鱼。两面都掌握好，再得精炼鱼油。失手出低品质熟鱼，按 Esc 转普通制作只出美味煎鱼 |
| 食品台 · 其他做法 | 整鱼煮汤或手工腌制，鱼鳞熬胶 | 简易鱼汤、鱼干、天然鱼胶。汤和美味煎鱼可食用、交给营业窗售卖。精炼鱼油可补灯油 |
| 维修台 · 材料加工 | 鱼鳞可磨成粉。生锈齿轮加抛光剂，拖刷或点四次覆盖齿面，分几次按住打磨，发热就松开 | 研磨粉、崭新齿轮。过热从打磨阶段重来，不重复耗料。顾客的水泵独立保管 |
| 解封后 T → 地图 → 码头钓位 | 点击抛竿，看到浮漂抖动和叹号再按住收线，松开降力 | 拉满断线。大鱼按两份鲜鱼收货。内脏可作饵，鱼肚从背包打开，有机会得到生锈齿轮等物品 |
| 净水机、拆解台 | 选工序，开机后选亲自操作，跟刻线调压、落锤 | 手压慢滤省电省燃料，加压蒸馏省时。挑拆零件与熔回铁料可定向回收，旧件实际回收量在拆完后揭示 |

小游戏运行时世界暂停。结束后按工时推进，可能遇到来客、警报或账单。手动分切与锅上连做是两条独立路线，同一条鱼不能重复领取副产物。Esc 在未收线时收竿并退饵。单独备菜转普通制作保留最低一份鱼肉。工序若因来客中断，回原工位继续。完成后若箱子满了，腾出空间后再收。

## 四天如何安排

- **第一天**　卖出一份饭，也可先从餐桌搭熏鱼架。10–13 点有人搭手，工时从 40 分钟减至 20 分钟。每炉消耗一份燃料，挂一到两条鱼，离开后照常熏制。搭架和拆件都消耗起步废料。
- **第二天**　拿到工具后，在维修台做分鱼刀或备用滤芯。分鱼刀每份省 2 分钟，滤芯给净水机补 60 分钟寿命。10–14 点返潮，熏制变慢，空架可装风管。
- **第三天**　街区开放，去钓鱼或商行采购。14–17 点海风有利熏制。机械零件可在商行「机修」栏买到，回储物箱整批入库再做。
- **第四天**　换班客会检验备货节奏。可提前熏好、趁空出门，或人留店里现做。电费 22 点出账，次日 6 点仍逾期才停电。精力低于 25 时亲自劳动工时增加 25%，床边小憩 30 分钟可恢复 35 点。

## 调整与复验

| 配置位置，Lua 文件在 Content/Script/Harbor | 可调整内容 |
| --- | --- |
| Cast.lua | 陆承海、陈素琴、叶明远等称呼。旧档仅迁移命中默认名的角色 |
| Cargo.lua、OpeningPlan.lua | 商行货架、价格、图标、鱼肚掉落权重。17 项新增物资用画板买卖价，鲜鱼沿用四天开局商行玩家卖 3 / 买 5 CP，画板为 12 / 20 CP |
| Fishery.lua、Meal.lua、Config.lua 中 panFish | 海钓、分切、菜谱、火候判定、时间与奖励。大鱼概率暂定空钩 15%、挂饵 55% |
| Fitout.lua、StationPlans.lua、ToolJobs.lua | 时间窗、熏架、体力、两件工装、净水、拆解、研磨和抛光 |
| 项目源码 Source/DevKit/Private/Harbor/YogHarborCraft.cpp | 鼠标笔画与键盘、浮漂、火候、刀刃和电刷的实时反馈 |

画板中标为后续的轻工业配方仍未开放。煤油仅可回收或补灯油。鱼肚内容物的暂定权重为空 55、生锈齿轮 30、微型电池 6、不明药品 7、无主的戒指 2。人物和设备沿用项目骨架、鱼模型及临时几何美术，新物品借用已有分类图标。

### Opening-E 验证记录

2026-12-19，Win64 Development。游戏与编辑器目标编译成功，打包成功。交付目录与打包目录 121 个文件的 SHA-256 全部一致。28 组 Lua 测试通过，UE 玩家模式 13 次回放通过，共 2,095 个操作与检查，236 张截图。主线在新档连续走完四天，另用 Opening-D 第四天的存档副本测试兼容。未使用 GM。部分回放推进了游戏时钟，首次玩家能否独立理解仍需真人观察。

| 运行记录 | 覆盖内容 |
| --- | --- |
| [Lua 回归](../../../Saved/HarborQA/Runs/test-20261219-123151-34df00c5/run.json) | 28 组。含锁料、拒绝过期回调、停供、物品消耗、仓储、17 项报价、鱼肚和两种新餐点上架 |
| [四日主线与分支](../../../Saved/HarborQA/Runs/ue-20261219-123424-cd0d6c02/replay.json) | TideFourDays 连续 681 步，TideLate、TideFree 从第四天分叉 |
| [生产与建设](../../../Saved/HarborQA/Runs/ue-20261219-123422-82510b78/replay.json) | TideChef 鼠标下厨 99 分，另测键盘分切、煎糊及取消。TideFitout、TideValve、TideRefine 核对建造、净水与拆解 |
| [工装、采购、抛光和海钓](../../../Saved/HarborQA/Runs/ue-20261219-123702-b14ca228/replay.json) | TideOpening → TideTools → TideCabinet → TideMarketGear → TideRod，重启进程继承同一目录的睡醒档 |
| [上一版旧档复测](../../../Saved/HarborQA/Runs/ue-legacyE-c4ed3998/replay.json) | 读取上一版第四天存档副本，TideLate 完成 60 步，存档前后摘要一致 |

规则测试入口为 `python -X utf8 Scripts/HarborQA/Run.py test`。实机回放入口为 `Scripts/HarborQA/PlayUE.py`，加 `--entry TideLane --audio --exe` 和本机包内 DevKit/Binaries/Win64/DevKit.exe 的绝对路径。每次使用独立存档目录。场景与结果见[操作图解](../../../../Play/Opening-E-体验/index.html)。

## Opening-D 四日试玩 · 历史记录

[启动本机试玩包](../../../../Play/Opening-D-Win64/PlayTideLane.bat)　·　[看实机截图](../../../../Play/Opening-D-验收/index.html)　·　[逐项验收](Opening_D_QA.csv)　·　[四天体验脚本](https://gcnpwzkldqv6.feishu.cn/wiki/VIwbwBbWPi68uzkU0uLcTdLhnRe)　·　[电费账单](https://gcnpwzkldqv6.feishu.cn/wiki/LyvtwNJcIiLwKlkt5yvc7N29nVd)

## 从新档体验

进入 TideLane，选「开始新局」。前三天学会留饭和挣票钱，第四天自己决定怎么迎接换班客。旧版「继续」会保留已有故事进度。想与别人共用机器试玩，可另指定空的 `-UserDir`，保留原来的存档。

- **第一天**　床边按 WASD 起身。听到敲窗声，走向发亮的营业窗，按 E 支窗、读通知并签收。首餐要自己做，原料、熟鱼和饭盒分开计算。去食品台做一条鱼，领到手后 Tab 吃掉，到储物箱取饮用水喝。再做一份，回窗口取证、挂牌、陈列、定价、选看守人，开张。守住首单，13 点处理警报，18 点确认船票，22 点查看电费，回床睡觉。
- **第二天**　从窗口签收找回的物品。钥匙开维修台下柜，工具只取一次。书架上的手册可随身查阅。换维修标识，回应客户，带原件到台前检查，谈妥供料和费用再修。普通做工可以中断续作，校准可以亲自操作。取回同一件原件，回窗口通知、等客、交还，至此才有修理收入。也可以继续经营熟食店。
- **第三天**　内街解封。可从桌上拿空盒，去邻居窗前敲窗，预览后只送盒或附一份饭。跳过邻居也可从商行听到换班的消息。8 点开市后买鱼和水，核对随身数量，装不下的货留在公共地面。回家做一份卖掉，留两条鱼一份水过夜。18 点在街上也会提示交票。
- **第四天**　没有路线箭头，走到工位仍有 E 提示。提前做两份鱼，自己吃喝，挂一份，8 点开市就守窗。临时才做会错过赶班客，稍后仍可卖给别人。按 T 查看营业记录和算账示例。想腾出手做下一份，可以找人看窗。第四晚仍能继续经营。

WASD 可接管寻路或中断人工工序。E 执行当前主动作，Esc 返回。Tab 管随身物品，H 查手环和账单，T 查今日安排、地图或等候。空格手动暂停，数字 1 至 5 调速。面板与手动暂停各自生效，最后一层解除才走时。左下的报价可按 Y 接受或 N 拒绝。游戏的「目标高亮」和「首次说明」分别可关。

## 实际账目

本轮使用正常费率。运行和待机按实际分钟累计用电，关机停止新增。整点不扣钱。每天 22 点独立出单，点「稍后处理」保留待缴。若次晨 6 点仍未付，电器暂停。去 H → 电费账单 → 缴纳电费 → 确认缴费，足额时只扣一次。补缴不会清除缺料、停机等其他原因。早睡、跨日、读档都不代付。

| 节点 | 可用现金的变化 | 结余 |
|---|---|---:|
| 第一晚 | 补助 30，首卖 +12，船票 −10，电费 −1.38 | 30.62 |
| 第二晚 | 交还水泵 +12，船票 −10，电费 −0.78 | 31.84 |
| 第三晚 | 进三鱼一水 −17，卖鱼 +12，船票 −10，电费 −1.98 | 14.86 |
| 第四晚 | 换班客 +12，船票 −10，电费已出单未确认 | 16.86 |

单位均为 CP。设计例子将额外费用隔离，第四天起床为 19 CP。对应规则用例复现了 19 → 31。实机前三日共交电费 4.14，第四天起床为 14.86。另一局关闭教学提示、不接维修、未还盒，第三晚提前睡。醒来仍有 9.06，主动补缴 0.78 后剩 8.28。

## 如何调整

| 位置（相对 Content/Script/Harbor） | 可以改什么 |
|---|---|
| OpeningPlan.lua | 补给、开局用水、鱼的保鲜时长、柜台零售价与预留、邻居作息及交互点 |
| OpeningGuide.lua、OpeningView.lua | 目标、固定待办、就近操作、报价及重读入口 |
| Meal.lua、MealPanel.lua、InventoryPanel.lua | 食物与饮水批次、制作、领取、手持和背包 |
| ShutterConfig.lua、Shutter.lua、ShutterPanel.lua | 换班客等待、报价、授权、陈列和无人看守事件 |
| Production.lua、Workshop.lua | 供料、估价、工单、暂停和交件 |
| Config.lua 的 electricity、Electricity.lua、FinancePanel.lua | 单价、功率、待机、出单、到期停供和收据 |
| Day.lua、Snapshot.lua、Port.lua | 结算顺序、睡醒保存、旧档及交互校验 |

本版沿用 UE 5.8 的 TideLane 地图，运行时布置窗台、书架、邻居及高亮。人物仍是占位模型。新手剧本采用规则 4，保留旧故事档兼容路径。手工鱼干和电蒸熟鱼共用 Food，按实际批次显示品类，混盘显示熟食。

## 验收记录

2026-12-18 的 Win64 Development 包通过 23 组规则、17 组 UE 回放，共 2,622 步、264 张实机截图。新手故事及分支共 13 组、2,207 步。主线从空目录起步，单进程 681 步，到第四天 22:01。支线用相同目录重启进程，核对睡醒档摘要。旧版 155 条中 146 条规则通过，9 条另有配套 UE 技术检查。

[逐项验收表](Opening_D_QA.csv) 保存设计库 [c1623ca](https://github.com/GGGgza/TheFourthCalamity/commit/c1623cad9669429ecf55b9122b36ea55caca59a4) 的 206 个原编号，另列 7 个首次玩家观察点。规则测试负责同一状态分叉、批次、读档、异常和重复提交。UE 实机回放使用隔离存档、引擎按键、Slate 按钮、真实关卡寻路，并在部分步骤推进游戏时钟。新手剧本全程玩家模式。旧版 Clock 使用独立的开发测试模式。截图、状态和动作可复核，首次玩家能否独立理解仍要真人观察，含 QA-27 的阅读判断。

本机批次位于 `Dev01/Saved/HarborQA/Runs/`。

| 类别 | 批次 | 记录 |
|---|---|---|
| 规则 | `test-20261218-225156-087f4d7f` | run.json 与分组日志 |
| 主线 | `ue-20261218-225323-77e5605d` | replay.json、引擎日志与原图 |
| 支线 | `ue-20261218-225331-6ea57e9e` | replay.json、引擎日志与原图 |
| 专项 | `ue-20261218-225629-15a1b6db` | replay.json、引擎日志与原图 |
| 旧版 | `ue-20261218-225458-b399d600` | replay.json、引擎日志与原图 |


在 Dev01 目录执行以下命令可复测。QA-43 的历史存档对照取自本机留存的 12 月 17 日 Repair 测试档。没有该文件时需要另提供历史存档，规则日志会据此区分覆盖程度。

```powershell
$env:HARBOR_QA_OLD_WAKE = (Resolve-Path 'Saved/HarborQA/Runs/ue-20261217-134632-16d8d198/Repair/Saved/SaveGames/HarborWake.v1').Path
python -X utf8 Scripts/HarborQA/Run.py test
$exe = '../Play/Opening-D-Win64/DevKit/Binaries/Win64/DevKit.exe'
python -X utf8 Scripts/HarborQA/PlayUE.py TideFourDays TideLate TideFree --resume TideLate --resume TideFree --timeout 650 --entry TideLane --audio --width 1600 --height 900 --exe $exe
python -X utf8 Scripts/HarborQA/PlayUE.py TideOpening TideCalibration TideNoRepair TideSkipBox --resume TideCalibration --resume TideNoRepair --resume TideSkipBox --timeout 480 --entry TideLane --audio --width 1600 --height 900 --exe $exe
python -X utf8 Scripts/HarborQA/PlayUE.py TidePower TideClock TideResume TideCounter TideMiss TideRadio --timeout 400 --entry TideLane --audio --width 1360 --height 810 --exe $exe
python -X utf8 Scripts/HarborQA/PlayUE.py Clock WorkshopProbe WorkshopBatch Reading --timeout 400 --exe $exe
```

## 以下为 Opening-C 历史版本

以下记录保留旧包的输入步骤、费用与历史验收结论。当前新档以本页上方的四日流程为准。


**2026-12-18 · Opening-C · UE 5.8 Win64 Development**　新档从第七码头临街小店开始。目标是让玩家亲自经历一次进货、做工、成交、缴票、再补货，并发现离开柜台的时间成本。

[启动本机 Opening-C](../../../../Play/Opening-C-Win64/PlayTideLane.bat)　·　[实机图解](../../../../Play/Opening-C-验收/index.html)　·　[工程入口](../../../PlayTideLane.bat)　·　[开局与营业](https://gcnpwzkldqv6.feishu.cn/wiki/HUXjweWTLiS9YlkUz78c9bb1npg)

## Opening-C 怎么玩

选「开始新局 · 木窗初开」。中下方看下一步，金色标记指向实际物件。WASD 移动，靠近后按 E。面板里的 E 对应亮色主按钮，Esc 返回一层。鼠标可直接点物品、加减和报价。多个物件重叠时可滚轮换目标。T 查今日安排、带路、地图与等候，H 查手环和账单，空格暂停，1–5 调速。营业窗只需点 ✓ 或 ✕，保留 Y / N 快捷键。

| 哪一天 | 体验与操作 | 进度凭据 |
|---|---|---|
| 第一天，卖出第一批鱼 | 起身听见两声敲窗。到木窗支起盖板，签收 120 CP 和 6 条鲜鱼。高亮转到食品台，调份数，看原料、产出、余量和工时。可去餐桌吃喝。做完回窗选陈列量和标价，按 E 挂牌营业。 | 签收、亲手做鱼、首笔成交分别记录。自带早餐不能跳过制作。正式工单做出成品才点亮做鱼，库存和报价都不能抵账。 |
| 第一天，保住生意 | 做 4 份通常需 40 分钟，饥饿且口渴时 52 分钟。人工做工时按 WASD 暂离，回原台继续。可给隔壁留 1 份。13 点警报后亲自关窗，14 点解除。18 点确认船票，22 点停电后到床边睡觉。 | 先收款再付票。签收后 128 CP，三份原价 81，接受 78 的还价后为 206，缴票后余 166。这里和次日例子均未开启电器。 |
| 第二天，靠手艺挣钱 | 收钥匙和书，开维修台工具柜。书可反复翻阅。8 点开市，去柜台挂牌接修。点 ✓ 接受水泵需求，检查原件，确定供料，去维修台开工。回柜台通知顾客，等人到窗，交还水泵。 | 开柜、签约和交还分别记录。选客户带铁锭可按现有材料开工。只有同一原件交还后收一次服务费。本次按时收了 110 CP，晚上缴完船票 236 CP。 |
| 第三天，自己进货 | 解封后可在餐桌带饭盒。出门前决定是否关窗。可还空盒、附餐或稍后再去。商行 8 点开市，左边选供货，中间核对买卖及净额，右边选自己的货。确认成交再回屋。 | 解封、商行进货和带货回店分别记录。示例买一条鲜鱼付 12 CP，回店有 224 CP。回礼不影响主线。事件中断时先处理事件。 |

**接下来自己决定做什么。** 可守着窗口等行情，换成维修生意，或雇人看店、自己去找货。新手剧本存款达到 1,800 CP 后可在手环确认结算。第三天睡醒解锁其他剧本。切换场景不会复制物资，正式存档在睡醒后写入。

## 两个值得试的分支

- 第一位客人来还价时离柜。未吃早餐，先做 1 份再回来，有机会接到原来那一单。做 2 份，回窗时顾客可能已走。按实测路线，首位议价客等 40 个游戏分钟，普通来客等 20 分钟。只在新手第一天第一位还价顾客还在等候时保护陈列免遭随机失窃。之后无人守窗照常有风险。
- 开局净水机与拆解台均关闭。开启后按真实工作、待机分钟计量，关机停止新增用量，整点合扣。18 点先确认船票，随后扣同刻电费，再核对吃喝。买卖、工资和其他到期款项按各自事件结算。未满一分的用量结转。钱不够交电费时暂停用电，保留欠款，不透支。旧档保留设备开关。

## 调整与验证

| 要改什么 | 负责文件 | 复测重点 |
|---|---|---|
| 初始物资、事件时间、文字与交互点 | [OpeningPlan.lua](../../../Content/Script/Harbor/OpeningPlan.lua) | 初始钱鱼仅发一次。坐标须与碰撞和操作位一起验证。 |
| 目标优先级、收件、任务与面板 | [OpeningGuide.lua](../../../Content/Script/Harbor/OpeningGuide.lua)、[Opening.lua](../../../Content/Script/Harbor/Opening.lua)、[OpeningView.lua](../../../Content/Script/Harbor/OpeningView.lua)、[Port.lua](../../../Content/Script/Harbor/Port.lua) | 关闭说明与关闭高亮互不影响。按 E、点击主按钮走同一操作。 |
| 陈列、顾客间隔、还价和保护 | [ShutterConfig.lua](../../../Content/Script/Harbor/ShutterConfig.lua)、[Shutter.lua](../../../Content/Script/Harbor/Shutter.lua)、[ShutterPanel.lua](../../../Content/Script/Harbor/ShutterPanel.lua) | 首客等候时间按行走距离调整。旧单过期不能扣货或收钱。 |
| 电价、计量、结算与工时 | [Config.lua](../../../Content/Script/Harbor/Config.lua)、[Production.lua](../../../Content/Script/Harbor/Production.lua)、[Day.lua](../../../Content/Script/Harbor/Day.lua)、[Workshop.lua](../../../Content/Script/Harbor/Workshop.lua) | 净水机 16:31 开机，到 17:00 扣 0.34 CP，17:35 仍有 127.66。18 点再付票 40 与电费 0.72，剩 86.94 CP。 |
| 高亮、按键、敲窗和弹窗 | [UE 项目 Harbor 模块](../../../Source/DevKit/Private/Harbor) | 木窗声源、可交互物、金色目标一致。动作面板避免遮住当前目标。 |

工程地图为 `/Game/Building/TideLane`。原 Harbor 测试图和旧街坊委托剧本保留。使用独立 UserDir 的回放不会覆盖个人存档。Win64 使用包内 Lua，改动后须重新暂存脚本。角色、街区与配音仍是试做内容。

[18 组规则回归](../../../Saved/HarborQA/Runs/test-20261218-213517-631374a7/run.json)　·　[连续三天与分支回放](../../../Saved/HarborQA/Runs/ue-20261218-213545-611add42/replay.json)　·　[跨进程读档与自由经营](../../../Saved/HarborQA/Runs/ue-20261218-213632-b5017ef3/replay.json)

```powershell
python -X utf8 Scripts/HarborQA/Run.py test
$game = "../Play/Opening-C-Win64/DevKit/Binaries/Win64/DevKit.exe"
python -X utf8 Scripts/HarborQA/PlayUE.py TidePower TideThreeDays TideCounter TideMiss --entry TideLane --audio --width 1600 --height 900 --exe $game
python -X utf8 Scripts/HarborQA/PlayUE.py TideOpening TideCabinet TideOutside TideFree TideSkipBox --resume TideCabinet --resume TideOutside --resume TideFree --resume TideSkipBox --entry TideLane --audio --width 1280 --height 720 --exe $game
```
