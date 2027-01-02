# 魔王城 · 中庭直路

## 最快看出改动

在 Dev01 打开 [PlaytestMain.bat](../../../PlaytestMain.bat)，主线从序章开始。首次到城堡，镜头会指向横厅。花 10 金币修好它，查看路线预览，再把喷火陷阱放进去。换防时花 20 金币收回陷阱，让大史莱姆守横厅，把喷火陷阱移到右侧的内厅。交易、配方、授课次序和档位沿用合并主线。

直接试门和墙时，在 Dev01 运行 `.\PlaytestMain.bat -DuskCourse=4`。

1. 按 **L** 或点「连接房间」。点内厅，再点正下方的直廊。也可按住左键从一间拖向另一间。两间共墙，墙体同时换成对应的拱门。再连一次，原墙和窗格恢复。
2. 从折廊连到正上方的锁书阁。这里有 4 米空隙，系统在两侧门洞间铺一块短廊，补齐侧墙和照明。断开后整段短廊一起撤除。只允许连接已修复且上下或左右相邻的房间。
3. 试走下排时，依次连通 **折廊 → 西折廊 → 穿堂 → 直廊 → 内厅**。再断开折廊与横厅的连接。只添一间支房，勇者仍会选择经过房间更少的直路。先用「路线预览」确认。
4. 右键取消起点。再按 **L** 结束连线，双击进入单间。**Q / E** 旋转，**WASD** 平移，滚轮缩放，**Home** 恢复当前镜头。总览可用中键拖动。近侧遮挡墙与上部构件逐渐隐去，转到背面会重新显现。门洞的通行状态始终由连线控制。
5. 「恢复直路」保留已修房间与房内布防。正式流程保护最后一条通路，交战中不能改路。沙盒可暂时断路，重新连通后才能开始试战。战后还原试战前的房间、连接和物品，退出沙盒回到原进度。

## 布局与试玩

入口在左，王座在右。开局有四间可用，横厅与上下排共七间破损。横厅修复后，中排首尾直通。序号对应 `-DuskRoom=N` 的近景编号。内部存档序号从 0 开始，上一版的第 12 间兽门廊仅在旧版使用，原存档槽位保留。

| 区域 | 第一间 | 第二间 | 第三间 |
|---|---|---|---|
| 上排 | 03 锁书阁 · 12 × 8 米 | 10 分岔廊 · 12 × 12 米 | 09 缚兽牢庭 · 12 × 12 米 |
| 中排 | 05 折廊 · 12 × 12 米 | 06 横厅 · 16 × 12 米 | 07 内厅 · 16 × 12 米 |
| 下排 | 04 西折廊 · 12 × 8 米 | 02 穿堂 · 12 × 12 米 | 11 直廊 · 16 × 12 米 |

01 北门室与 08 王座之间均为 12 × 12 米。平面位置由室内开间决定。锁书阁走书桌南侧，缚兽牢庭走兽笼前的过道。人物行进点、陷阱地板与驻守点各自独立。

| 启动参数 | 行进顺序 | 距离 | 初始状态 |
|---|---|---|---|
| `-DuskCourse=1` | 01 → 05 → 06 → 07 → 08 | 56.01 米 | 中排直达，不预放陷阱，方便观察行军 |
| `-DuskCourse=2` | 01 → 05 → 03 → 10 → 09 → 07 → 08 | 81.32 米 | 锁书阁有喷火陷阱 |
| `-DuskCourse=3` | 01 → 05 → 04 → 02 → 11 → 07 → 08 | 81.41 米 | 直廊有大史莱姆，从北门回到内厅 |
| `-DuskCourse=4` | 初始只连中排 | 随连接变化 | 十一间都可用，九间可布防 |

前三条演练开战后自动跟随前队，手动移动镜头即可接管，按 Home 恢复跟随。每 5 秒来一队，共 5 队，空格暂停，1、2、3 调速。距离沿房间行进点、拱门与实际折线测量，从北门室集合点到王座厅交战点，不含门外的 8 米进场段。行军中攻击、停留和战斗用时另计。测试部队按房间数选择经过最少房间的通路，同长度按连接表次序确定。

## 维护

- 地图与模型来自 [NightCourt](../../../Content/Building/HarborKit/NightCourt/L_NightCourt.umap)。保留九间原室的陈设、灯光和尺寸，复用实际模块加建西折廊与分岔廊。墙面分成 4 米开间。正式游戏只调组件位置与朝向，尺寸为 1 倍。
- [Plan.inl](../../../Source/DevKit/Private/GuildTrial/Dusk/Plan.inl) 中的 LineSite 保存房间边界和交战位置，Pairs 给出可相连的房间，前四项是主路。PlanDoor 按两面墙重叠范围对齐可开的开间。14 处连接中 9 处直接开门，5 处补 4 米短廊。选择通过拱门时先走正再过门槛。正式战斗队列两人并排进入。
- [Masonry.inl](../../../Source/DevKit/Private/GuildTrial/Dusk/Masonry.inl) 在运行时组装拱门、托座、墙段和短廊。连接变化时只切换对应构件。房间显示、路线预览、勇者行走和悬木方向检查都读取同一份有效连接。幕墙淡出使用 CourtCut 的独立材质，槽 4 写入渐隐量，投影保留。原关卡和原材质不回写。
- 重建开间索引可运行 `python Scripts/GuildTrial/Dusk/export_bays.py SourceArt/NightCourt/night.json Source/DevKit/Private/GuildTrial/Dusk/Bays.inl`。先复核模型索引，尤其是墙面、固定陈设和开口朝向。材料检查脚本 [make_cut.py](../../../Scripts/GuildTrial/Dusk/make_cut.py) 默认只校验，需在 UE 的 Python 环境中设置 COURT_CUT_WORK 为检查输出目录。要创建缺失的变体才另设 COURT_CUT_CREATE=1。
- 共享前须带齐 NightCourt 地图与美术资产、CourtCut 渐隐材质、RavenActors 和 CastleWatch。交战时，王座角色和战斗单位暂不计算眨眼和凝视，行走、攻击与受击动作保留。切回酒馆时，等人物先显示几帧再恢复面部表情，避免快速切场景时使用失效的上一帧数据。缺少 NightCourt 地图会提示并退回旧版预览。
- `-DuskGalleries` 保留原尺寸九室三廊，`-DuskCompact` 回看早期紧凑版，`-VesperClassic` 保留更早的展示。A、B、C 与原 01 是历史入口。

## 复测

在独立测试存档中向主线入口传入以下参数。自动截图会写入该测试配置下的 Saved/Flow01QA。

| 检查 | 启动参数 |
|---|---|
| 逐一核对 16,384 种门的组合、寻路、入场顺序和战斗效果 | `-Guild01QA=JourneyRules` |
| 点击或拖线、自动补廊、补墙、复位与四面旋转 | `-DuskCourse=4 -Guild01QA=Journey -CourtCarve` |
| 逐房布防、撤除、双向门槛、模型与队列采样 | `-DuskCourse=4 -Guild01QA=Journey -CourtSurvey -CourtOpenAll -CourtPlates` |
| 九宫布防中拖动五次，改走下排，逐人核对 15 名勇者从直廊进入内厅再到王座 | `-DuskCourse=4 -Guild01QA=Journey -CourtLinkRaid` |
| 各自开关十四处连接，核对门位、墙体、短廊和同机位截图 | `-DuskCourse=4 -Guild01QA=Journey -CourtCarve -CourtPairs` |
| 制作队列保留时连续用 Tab 切换酒馆和魔王城 24 次 | `-Guild01QA=JourneyScenarios -CourtCutTest` |
| 从序章到五天正式流程，第 2 天固定抽到黑市商人，种子 8 可测行商 | `-Guild01QA=JourneyNatural -CourtDayTwoSeed=1` |
| 从序章到五天正式流程 | `-Guild01QA=JourneyNatural -DuskEvidence` |

对应[飞书主线](https://gcnpwzkldqv6.feishu.cn/wiki/GiAmwmF6aijyuckTo66czYKKn8b)的[阶段 1](https://gcnpwzkldqv6.feishu.cn/wiki/LayFw2noDi9V7dkdSPsc4VPgnng)、[阶段 2](https://gcnpwzkldqv6.feishu.cn/wiki/KMfww2DZ3iPZeMk3I0HcgS0Vnsb)和[阶段 4](https://gcnpwzkldqv6.feishu.cn/wiki/LKa8wLZuCi0LBukohaRc1LY0nea)。
