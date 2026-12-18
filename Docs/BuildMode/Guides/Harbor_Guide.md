---
status: current
type: guide
owner: programming
updated: 2026-12-18
---

# 方舟商埠 V1 · 第七码头试玩与配表

在已同步本版项目模块的 Dev01 里双击 [PlayHarbor.bat](../../../PlayHarbor.bat) 开始游戏。它调用工作区的 UE 5.8 Installed Build，以玩家模式运行 [Harbor](../../../Content/Building/Harbor.umap)，不显示 GM。要看开发工具，打开 DevKit.uproject，运行默认地图，或从 Dev01 执行 `PlayHarbor.bat dev`。旧地图 BuildTest 仍保留给原有建造流程。

拿到独立 Win64 试玩目录时，保留整个目录，双击其中的 **PlayHarbor.bat** 即可，不需要打开编辑器。直接打开 DevKit.exe 也默认关闭 GM。Development 构建可执行 `PlayHarbor.bat dev` 开启 F9。Shipping 构建不带 GM 脚本和自动回放入口。按 Esc 选「退出游戏」，确认页会告知下次可继续的时点。

## 开局和操作

白色小白人是玩家。房内靠墙从床边依次是食品台、净水机、拆解台和维修台。街上红白棚是街市，青白棚是自己的摊位。仓库、招工点和码头都可从手环定位。

| 键位 | 行为 |
| --- | --- |
| WASD | 按相机方向步行。自动前往与普通制作中可接管移动 |
| E、滚轮 | 进入范围后同时显示头顶图标和底部提示，滚轮切换重叠目标，E 打开选中对象 |
| 按住 Alt | 查看附近工位与街坊状态 |
| H | 打开或收起手环。街区导览选择目的地，到达后按 E |
| Tab | 打开随身物品，时钟继续走。靠近仓库或收纳箱才能存入或取出仓储物资 |
| B | 回房后预览、旋转、移动或收起工位和收纳箱 |
| 1–5、空格 | 一至五倍时间，手动暂停或恢复。面板关闭后保留手动暂停 |
| Esc | 打开暂停页或收起当前面板。小游戏内退出时按普通工时与产物继续 |
| F9 | 仅开发入口。独立测试局、快照、发放、参数、推演及验收见 [GM 指南](Harbor_GM.md) |

## 先做一单

1. 选「开始新局」，初始 180 CP。按 H → 街区导览 → 街市。到达后滚轮选叶掌柜，按 E 打招呼，再点「查看商行」。也可直接对红白棚按 E。
2. 在商行左栏点「买入 鲜鱼」，也可把商品拖到中栏。数量用 1，检查底部应付 12 CP，点「确认交易」。默认送往仓库。记下回执上的余额，走路时设备待机也会产生电费。
3. 关面板，按 H → 街区导览 → 食品台。按 E，执行人选自己。点「加入生产队列」可按普通工时完成。想试「亲自操作」时，等火温到达青色区内的白线，按空格或点「翻面」。
4. 到青白棚摆摊，切换为盐渍鱼，选数量和单价，自己看摊并上架。关面板留在摊位旁，每半小时接待一轮。也可去商行快售。手环「钱包」可看实收、冻结、托管和待领。
5. 18:00 当日船票 40 CP。首次不足可获一次宽限，次日同刻合缴 92 CP。22:00 停电，回床边按 E 就寝。06:00 实际醒来自动保存。临近停电看时间栏。用电工位保留进度，无电照明只能支持覆盖区域的手工操作。
6. 手环「任务」可固定或取消目标。存款局的可用额达到 1800 CP 后确认通关。迁居局则要申请资格，核对随行、房价和手续，登记后直接结算。本版只加载一个街区。

## 手环与商行

按 H 后，标准宽度的手环首页从右侧展开。先看「今日待办」里的船票时间、待领款和履约合同。点订单可进入对应合同，点「返回」回到原页。存款局的进度使用可用余额，托管和待领的钱不计入。首页的「固定到 HUD」和「取消固定」只改变目标显示。

首页常用位默认为钱包、行情、订单、库存。下方还有工坊、员工、联系人、消息、任务和身份。存款局初次找不到「员工」时，可先去招工点按 E，或与求职者交谈。迁居剧本默认可见员工入口。未发现的入口隐藏，锁定的入口显示原因。点手环顶部「放大」或「还原」可在当前页切换宽度。

| 商行区域 | 操作 |
| --- | --- |
| 左栏「供货」 | 查看商家余量。点击商品或拖到中栏来买入。点详情查看实际报价，街市还可切换渠道 |
| 中栏「本次交易」 | 选数量，分别检查买入与卖出小计。可减少一件、移除某项或清空重选。有议价资格时可提出最后一次议价 |
| 右栏「可售库存」 | 查看自己的可用余额和仓库余量。点商品或拖到中栏来卖出。详情中可指定批次，也可用默认临期优先 |
| 底部结算区 | 查看费用、净付或净收及确认后余额。买卖可在同一单抵扣，最后点「确认交易」才交割 |

街面采购时若已装备背包，可在中栏把「送往仓库」切成「背包自提」。装不下的会留在街面，回执显示入包和落地数量。离开街区后公共余货有被清理的风险。

## 随身物品与拆箱

Tab 打开的库存会继续走时。用 E 检查仓库、收纳箱，或从手环进入库存时暂停。左栏有左右手、背包和附近地面，中栏有主箱、副箱及已放置的收纳箱，右栏显示批次来源、数量、品质和保鲜情况。仓库外可以查看箱内物品。

1. 悬停看摘要，单击看批次。拖到空格，或先点来源再点目标格。默认拖整批，可切到按数量转移。燃料、铁锭、废料占两格，选中后可在右栏旋转。放不下时先留出连续空格。
2. 两只手各拿一批。亲自送货要留一只空手和足够的件数额度。卸下背包会保留内装物，重新装备后再取用。
3. 按 B 选收纳箱，先确认摆放，再靠近仓库或箱子把物品拖入收纳箱。收箱前移走或解锁锁定批次。主箱、副箱不受拆箱影响。
4. 收起时先把箱内物品放到私人地面，放不下的进入「拆箱暂存」并暂停时间。可逐批转入主箱、拿到手中或按页面报价出售。强关要再次确认，剩余物品会永久丢失且没有售款。

[双手、背包与收纳箱](Harbor_Crew.md) 提供 9 条鲜鱼拆箱的复测步骤和参数说明。

## 亲自操作与教学

从食品台、拆解台或维修台选择可用工序和「亲自操作」。世界时间在小游戏内暂停，实际计时仍继续。默认每份 3 轮，每轮 3.6 秒。靠近白线时按空格或点击操作按钮，超时该轮计零分，均分至少 55 分及格。

| 工位 | 判断时机 |
| --- | --- |
| 食品台「控火煎鱼」 | 火温进入青色区后，在白线处翻面。每轮白线位置不同 |
| 维修台「校准螺栓」 | 转针每轮换向，进入青色弧段后对准白线锁紧 |
| 拆解台「对准刻线」 | 指示位置进入青色区后对准白线确认，完工再看实际回收物 |

多份生产逐份评分。Esc 或「转普通生产」让当前份按普通工时继续。想教学时，到设备旁选本机工序或队首未开工任务，选一名在岗员工示范。中断示范不会给学员发奖，也不消耗该工序的教学机会。普通加工、自动净水和存款通关均可跳过小游戏。

## 顾客、员工与地区事件

顾客轮换到街面看货。每位顾客的当面交易与逛摊共用本人的钱、物资和需求。顾客买过货后，余款或需求不足就会少买或离开。关闭联系人页的「街头人群与散步」仍会保留顾客、商人和求职者。可和顾客交谈，核对上次经过摊位时的反馈。

招工面板左侧查看候选与签约条件，右侧选择已签约员工并核对合同、经手额度、底价和搬运权限。工资、加班与津贴分别处理。

默认第 2 天 10:00 海潮预警，12:00 进入高峰，14:00 回落，16:00 解除。留意码头广播文字、水位和行情页中鲜鱼、原水、净水的阶段标记。高峰前可先备原水，安排净水生产。声音开启时，预警用上行双音，高峰用汽笛，回落用下行双音，解除用短音。第 3 天异兽可能延误商行补货，第 4 天冲突会限制渠道。另购补给不会撤销原定到货。

## 其他路线

- [交易、库存与履约](Harbor_Trade.md) 说明批次、锁定、背包、街边交易、黑市、寄售、线上挂单、分趟交付、佣金与账单。主副箱共用仓库容量。临期批次优先，挂牌、在途、机内和客户物品不能重复使用。
- [街坊、员工和迁居](Harbor_People.md) 说明街坊作息、合同、主副岗、员工授权、加班、工序示范和随行资格。教学从设备发起，员工需要实际到达操作点。
- **夜间手工**。靠近住处或手工设备，在面板中放置储能灯，或消耗 1 燃料补油并点灯。灯具可在另一处重新放置，熄灭后保留余量。储能在白天恢复。夜间普通市场休息，有资格时可在联系人处理专门收购。
- **搬动工位**。回到房间按 B，选择设备或收纳箱，移动或旋转。青色标记为占地，黄色标记为操作点。预览和确认都会检查占地、操作点、住处、门口和人员通路。取消预览不改变原位。高度、承重仅保留数据。
- **客户维修**。免费检查后谈部件来源、工费和期限。确认后单独代管原件。完成后先通知客户，等其抵达，在维修台交还并收款。逾期按约减收，失败需补料返工。

## 数值和内容迭代

直接编辑 [Config.lua](../../../Content/Script/Harbor/Config.lua)、[TradeConfig.lua](../../../Content/Script/Harbor/TradeConfig.lua)、[Storage.lua](../../../Content/Script/Harbor/Storage.lua) 或 [People.lua](../../../Content/Script/Harbor/People.lua) 中的对应表，保存为 UTF-8，重开 PIE 并选新局。GM 的 Profile.csv 只支持已登记字段，校验失败时保留原有效参数。改变数据结构、物品或工位 ID 时需要核对存档兼容性及 UE 背包行名。

| 运行表 | 含义与当前样例 |
| --- | --- |
| seed、cash、goal | 初始种子 1717，资金 180 CP，存款目标 1800 CP |
| wrist.apps、wrist.locks | 应用顺序前四位为常用入口。锁定项按应用 ID 配置可见原因 |
| day、costs | 时间以零点起的分钟表示，供电 360–1320，营业 480–1320。发薪 1200，周地税 70、地盘费 45 |
| priority | 同一分钟先结算实际成交，待领款不自动抵费。随后按小到大执行工资 10、船票 20、地税 30、地盘费 40。同值沿用此表顺序，前项有决定时等待答复。可在 GM Profile 覆盖 |
| electricity | 6 CP/kWh，运行 1200 W，待机 120 W。逐分钟累计，关机与停电不计费 |
| light、visitors | 储能 60 分钟，油灯容量 360 分钟，每次加油 180 分钟，覆盖两格。普通来访 14:30，60 分钟内答复 |
| goods、initial | 基价、供给、需求、保质分钟、官价。开局零件 3、燃料 4 |
| recipes、game | 单份材料、产出、工时、工种。game 为空只做普通工序，timing 按工位选择控火、校准或对准。轮数、时长、及格线与配方奖励分开配置 |
| repair | 检查来源、分摊料价、报价 140、还价 120、逾期 50%、通知后 15 分钟到达 |
| market、TradeConfig | 补货 09:00，首款 40%，佣金 10%，单趟 20 分钟，渠道、样本门槛、租摊和批次 |
| market.special、specialBudget、specialEvery | 大额请求门槛 100 CP，特殊意向预算 180 CP，抽取间隔参数 8。仍按本人实际余款和需求核对，低于员工底价时可能发起请示 |
| TradeConfig.privateTrade、customers | 普通街坊初始预算 115 CP，顾客 360 CP。顾客食品、鲜鱼每 60 分钟消耗一件，净水 90 分钟，原水 120 分钟 |
| candidates、shift、staffLimit | 候选、工资、主副岗、08:00–18:00 班次、加班 120 分钟、最多 5 人 |
| events | 第 2 天海潮影响原料和净水需求，第 3 天异兽延迟商行到货，第 4 天冲突限制渠道 |
| places、room、lane、range | 房间 6×4，每格 165 cm，交互半径 200 cm。face 1–4 对应 +Y、+X、−Y、−X |
| roomCapacity、handCapacity | 仓库共用 400 件，双手和亲送货物合计最多 10 件 |
| Storage.rules | 收纳箱 10 格，拆箱时私人地面额度 6 件，回收价按官方收购价的 50% 再计品质与鲜度 |

| 工序 | 单份投入 | 分钟 | 结果 |
| --- | --- | --- | --- |
| 食品台 | 鲜鱼 1 | 10 | 盐渍鱼 1，小游戏 80 分可多 1，失败产腐坏物 |
| 烟熏 | 鲜鱼 2、燃料 1 | 16 | 盐渍鱼 3 |
| 净水 | 原水 2、燃料 1 | 30 | 净水 2。滤芯寿命 120 运转分钟，更换用零件 1 |
| 深度净化 | 原水 3、燃料 1 | 45 | 净水 3 |
| 快拆 / 精拆 | 废料 1 | 8 / 22 | 每件内部内容固定。精拆受熟练度影响，只展示实际回收物 |
| 维修 | 零件 1、铁锭 1，按约定分供 | 25 | 服务收入独立入账，不计入行情样本 |

## 保存和复测

存档位于用户目录的 `Saved/SaveGames/HarborWake.v1`。写入先校验临时文件，主档损坏时尝试 `.previous`。退出、普通跨夜、事件和终局都不触发存档。结算后保留最近睡醒档，新局真正睡醒时才覆盖。GM 的 Test.v1 在独立目录。

在 Dev01 根目录运行下面两条命令。第一条用项目 Lua.dll，第二条启动有渲染的 UE Development 实例，用玩家控制器和 Slate 按钮回放场景。脚本用实际逐分钟逻辑加速等待，按键与按钮由程序触发。每次使用独立用户目录，PlayerB 只读取同轮 PlayerA 写出的档。无 GM 启动参数为 `-HarborPlayer`。

```powershell
py -3.13 -X utf8 Scripts/HarborQA/Run.py test
py -3.13 -X utf8 Scripts/HarborQA/PlayUE.py
```

单独复查时在第二条命令后追加场景名，例如 `Inventory Layout Crew TradeGM`。用 `--exe` 指定对应的编辑器或独立 Development 游戏程序。用 `--build` 给本次输出标明版本。输入见 [Scenarios](../../../Scripts/HarborQA/Scenarios)，日志、截图及摘要写入 `Saved/HarborQA/Runs`。启动时其他系统的报错与回放断言分别保留。逐条对照见 [155 条验收记录](Harbor_QA.csv)。

PlayerA、PlayerB、WriteError 与 Recovery 按顺序共用一次临时档。后两项分别制造临时文件写入失败和主档损坏。Commerce 经营到存款达标，MoveEarned 复用前五天的进货、加工和摆摊步骤，继续营业到第五天 21 点再签约、申请随行和结算迁居。只有 Move、TradeGM、Profile 和 Pause 开 GM。Pause 检查来客在交易、手动暂停和船票弹窗期间的倒计时，以及处理后的时钟倍率。Profile 读取 [示例 CSV](../../../Scripts/HarborQA/Scenarios/Profile.csv)，把测试局停电时间改为 20 点并验证回滚。Batch 连做十份，Takeover 覆盖移动接管、续做与净水。

### 截图索引与验证边界

下表按脚本中的 `shot` 指令列出截图名。2026-12-17 新版独立包的回放目录以 `ue-20261217-223146-` 开头，按下表和各目录的 `replay.json` 核对。上一版 `v1-win64-r4` 仅供对照。

| 脚本 | 预期截图 | 核对内容 |
| --- | --- | --- |
| [Panels](../../../Scripts/HarborQA/Scenarios/Panels.txt) | `Panels-wrist.png`、`Panels-wallet.png`、`Panels-barter.png`、`Panels-carrying.png`、`Panels-blocked.png`、`Panels-rotated.png` | 手环缩放、同单买卖、手持与占格。第 50 步旋转受阻，随后从原占用格拖到副箱，第 56 步确认旋转成功 |
| [Crate](../../../Scripts/HarborQA/Scenarios/Crate.txt) | `Crate-stored.png`、`Crate-overflow.png`、`Crate-warning.png` | 九件货收箱后的三件余货，入库、回收、取消和确认丢弃 |
| [Calibration](../../../Scripts/HarborQA/Scenarios/Calibration.txt) | `Calibration-first.png`、`Calibration-reverse.png`、`Calibration-repaired.png` | 顺时针、逆时针、顺时针三次校准，取件收款 120 CP |
| [PlayerA](../../../Scripts/HarborQA/Scenarios/PlayerA.txt) 与 [TradeGM](../../../Scripts/HarborQA/Scenarios/TradeGM.txt) | `PlayerA-apps.png`、`TradeGM-wrist.png` | 前者先在设置页切换宽度，后者在开局后打开手环。检查常用入口、今日待办和目标进度 |
| [TradeGM](../../../Scripts/HarborQA/Scenarios/TradeGM.txt) | `TradeGM-meet.png`、`TradeGM-prices.png`、`TradeGM-sale.png`、`TradeGM-receipt.png` | 对话、商行三栏、选货后的底部净额与成交回执 |
| [Inventory](../../../Scripts/HarborQA/Scenarios/Inventory.txt) 与 [Layout](../../../Scripts/HarborQA/Scenarios/Layout.txt) | `Inventory-stack.png`、`Inventory-transfer.png`、`Layout-crate.png`、`Layout-access.png` | 批次详情、物资转移、箱子摆放与打开。另按[拆箱步骤](Harbor_Crew.md)复查余货处置 |
| [Crew](../../../Scripts/HarborQA/Scenarios/Crew.txt) 与 [Batch](../../../Scripts/HarborQA/Scenarios/Batch.txt) | `Crew-candidates.png`、`Crew-contract.png`、`Crew-taught.png`、`Batch-first.png` | 招工前后两栏、教学回执与食品台首份小游戏 |
| [PlayerB](../../../Scripts/HarborQA/Scenarios/PlayerB.txt) | `PlayerB-peak.png`、`PlayerB-ebb.png` | 海潮高峰和回落时的水位与文字。`PlayerB-warning.png` 对应晚间停电预警 |

在本次 `ue-日期-时间-编号` 目录下查 `replay.json`，核对 build、程序和脚本摘要、各场景的 passed、errors、startupErrors 和 images。图片位于场景子目录的 `Saved/HarborQA`，四条重启脚本共用 `Restart/Saved/HarborQA`。引用截图时写明批次、场景、文件名及同批次日志中的步骤号。不同批次可能包含同名文件。

[CoreEdges.lua](../../../Scripts/HarborQA/CoreEdges.lua) 用内存存档和模拟背包检查拖放回调、双手运货及拆箱售款。[Trade.lua](../../../Scripts/HarborQA/Trade.lua) 检查具名顾客的预算、货物和重复客流。Panels 和 Crate 通过 Slate 命中测试发送鼠标按下、移动与释放，普通按钮使用程序点击。

复验声音用 `python -X utf8 Scripts/HarborQA/PlayUE.py --audio PlayerA PlayerB`。本轮 `e2880d4b` 的 PlayerB 检查了海潮阶段 1、2、3、0 的音频组件创建和水层变化。默认回放采用 `-NoSound`，有声模式关闭 UE 跑分参数，改用固定时间步。日志不评价音量和主观听感。

### 逐条验收 V1

在 [用例底表](Harbor_QA.csv) 查工作包、原始操作、预期与早期验证范围。本轮的 [逐条结果](Harbor_QA_Results.csv) 单独保留，对应 QA-01 至 QA-155。表内证据编号以本轮的归档目录为根，井号后的数字是日志行号。可按下列步骤生成新的一轮。

1. QA-43 使用以前 UE 的 Repair 起床档作为对照。在 Dev01 根目录把环境变量 `HARBOR_QA_OLD_WAKE` 指向独立测试档。原档只读，在内存副本给旧设备写入零耐久，对照两路生产 30 分钟后的耗材、账目与产量。缺对照时该条保留待验。
2. 执行 `python -B -X utf8 Scripts/HarborQA/Run.py test`，保留命令首行打印的 test 目录。15 组测试包括四组按编号单列的检查。带 PARTIAL 的用例还需要对应实机证据。
3. 指定独立 Development 程序，运行 `python -B -X utf8 Scripts/HarborQA/PlayUE.py --exe $devExe --audio --timeout 720`。保留 ue 目录。可分组执行，将同一程序的目录一起传给汇总脚本，场景不得重复。PlayerA、PlayerB、WriteError、Recovery 共用隔离玩家档，ClockWrite、ClockRestart 传递独立 GM 快照，分别需要在同一批内按该顺序运行。
4. QA-27 只提供目标和游戏画面，记录观察者、选择、误点、绕路、计时方法及耗时。QA-30、QA-95 用全新用户目录运行 Shipping，实测结局、重开、退出和快捷键。每项通过 `python -B -X utf8 Scripts/HarborQA/Run.py record --help` 所列参数写一份含证据文件的记录，使用同一 Shipping 构建号。复测保留前次记录。
5. 将各次实际目录赋给下列变量。汇总核验编号、Lua 与程序摘要、场景脚本、逐步日志、音频事件、截图及补充记录。新目录含 QA155.csv 和 report.json，缺证时命令返回非零。

```powershell
python -B -X utf8 Scripts/HarborQA/Accept.py --lua $luaRun --exe $devExe --ue $ueRuns --record $readRun --record $endingRun --record $menuRun
```

## 生成独立试玩包

先用项目对应的 UE 5.8 Installed Build 编译 DevKitEditor 和 DevKit 的 Win64 Development 目标。在 Dev01 根目录为每次输出指定项目以外的新目录。脚本复制本地图、材质、小白人、背包表、项目模块及 Lua 到隔离工程，在副本内使用原生 GameInstance 和码头加载页，保留原工程旧地图及资源配置。构建机需要有项目插件及游戏目标的运行库。

```powershell
py -3.13 -X utf8 Scripts/HarborQA/Stage.py ..\HarborCandidate --engine X:\Dev-InstalledBuilds\UE_5.8_Dev01\Windows\Engine
py -3.13 -X utf8 Scripts/HarborQA/PlayUE.py --exe ..\HarborCandidate\Game\Windows\DevKit\Binaries\Win64\DevKit.exe
```

分发时取输出目录下 Game 下的整个 Windows 文件夹。UE 资产、启动脚本和验收工具从 P4 工作区获取。运行游戏不需要 Python。

本机 Installed Build 只有 Development 游戏目标。Shipping 使用本机同版本源码引擎的构建工具、配套的编辑器和独立派生数据缓存，串行编译项目、烹饪和组装。两套 UE 均标为 5.8，但材质着色器布局有差异。曾将 Installed Build 的烹饪结果交给另一套 Shipping 游戏程序，D3D11、D3D12 首屏均在绑定着色器参数时崩溃。复测时保持同一次构建的程序、资源包和插件清单配套。

只在隔离副本中关闭 Shipping 作弊入口，移除开发脚本。该地图不使用的 MeshPartitionWater、MeshPartition、PCGWaterInterop、VEUV、WaterAdvanced 和 NiagaraFluids 六个插件在两个隔离目标中统一关闭，避免加载不匹配的编辑器模块。针对 UnLua 原始指针的 GC 兼容警告，关闭隔离配置的增量可达性分析和增量收集。源工程插件和两项增量设置保持原值。

可先加 `--build-only` 编译游戏，再对同一隔离目录加 `--resume` 更新码头代码与脚本并打包。已有独立包时用 `--stage-name Game-Release` 选择新输出目录。使用前核对本机已有编辑器，不需要提交或更新引擎源码。

```powershell
py -3.13 -X utf8 Scripts/HarborQA/Stage.py ..\HarborRelease --configuration Shipping --engine X:\Dev-InstalledBuilds\UE_5.8_Dev01\Windows\Engine --source-engine X:\Dev-BuildEngine\Engine
```
