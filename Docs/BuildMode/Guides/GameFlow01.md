# Playtest Main · 夜鸦工会主线

在 Dev01 目录双击 [PlaytestMain.bat](../../../PlaytestMain.bat) 进入主线。直接在编辑器播放 [TideLane](../../../Content/Building/TideLane.umap) 走同一流程。每次启动从序章开始，旧的清晨存档保留在原处。

## 试玩入口与后续开发

日常只用 `PlaytestMain.bat`。在 Dev01 的 PowerShell 窗口运行 `.\PlaytestMain.bat -CheckOnly` 只检查主线，`.\PlaytestMain.bat -ListBranches` 列出专项参数。

| 用途 | 在 Dev01 执行 |
| --- | --- |
| 夜鸦酒馆布置、烘焙间 | `.\PlaytestMain.bat -Branch NightRaven` 或 `.\PlaytestMain.bat -Branch Bakery` |
| 魔王城总览、单间、史莱姆 | `-Branch Frostgate`、`-Branch Vesper -VesperRoom=7`、`-Branch Slime`，都接在 `.\PlaytestMain.bat` 后面 |
| 原版 01 回归 | `.\PlaytestMain.bat -Branch Original01` |
| A、B、C 回放 | 使用[验收脚本](FlowArt.md)分配测试目录并传入对应的 QA 用例 |
| 美术地图 | `-Branch NightRavenView` 或 `-Branch MoonGalleryView`，可加 `-editor`，前者还可加 `-full` |
| 独立 RTS 原型 | `.\PlaytestMain.bat -Branch DungeonRTS` 先编译再启动，详见[原型说明](../../ManualSheet/DungeonRTS_ImplementationStatus.md) |

新功能从当前主干拉分支，沿用 Playtest Main 的关卡、资源检查和启动流程。平时直接运行主线。需要单独进入的开发场景在[启动脚本](../../../Scripts/GuildTrial/StartGameFlow.ps1)登记 `-Branch` 参数和隔离存档，避免增加根目录批处理。合入前同时回归新功能和无参数主线。`-Branch` 只用于选择本地试玩场景，不会切换代码版本。

`GuildFusion` 是旧版合并流程的内部标识，保留在引擎参数和 `%LOCALAPPDATA%\YogProject\GuildFusion\Player` 存档路径中。练习场继续使用各自的目录。

## 第一次玩

[飞书 gameflow01](https://gcnpwzkldqv6.feishu.cn/wiki/GiAmwmF6aijyuckTo66czYKKn8b) 的[序章](https://gcnpwzkldqv6.feishu.cn/wiki/KXv0wWBd0iPaVQk6JeYcoKL5nKc) 有六张插画。每张停留三秒，点击可提前翻页，最后一张等你点「继续」。

- **移动镜头**用 WASD 或按住鼠标中键拖动，Q / E 旋转，滚轮缩放，Home 复位。单间近景也可按住中键平移。在仓库物品条上滚动时优先翻动物品。左键选中，按住拖放，右键取消。F1 重看当前教程。
- **控制时间**用右上角按钮或空格暂停和恢复，1、2、3 选择倍速。暂停时仍可以调整视角。首战按提示先暂停，再悬停查看一名勇者，移开后点「播放」。
- **经营酒馆**时在前厅点地面移动看板娘。用 WASD 移镜头看后厨，或按 B 在前厅和后厨间切换视角。前厅和后厨切换时只移动镜头。左键或右键点工位立即做一份，直接放进仓库。点人物查看属性，按 N 查已发现的配方。

| 阶段 | 你要做的事 | 可以观察的结果 |
| --- | --- | --- |
| [1 · 首次布防](https://gcnpwzkldqv6.feishu.cn/wiki/LayFw2noDi9V7dkdSPsc4VPgnng) | 选中间一排的第二间废墟，花 10 金币修复。打开物品栏，把喷火陷阱拖进刚修好的房间。 | 未修复的房间呈暗灰色。修好后恢复灯光和完整地板，相邻房间自动开门。装好陷阱时兽首亮起，地面出现两道铜色标记。拆下陷阱后标记消失。点「路线预览」检查连通，点房间看详情，准备好后点「准备接敌」。 |
| [2 · 初次遇袭](https://gcnpwzkldqv6.feishu.cn/wiki/KMfww2DZ3iPZeMk3I0HcgS0Vnsb) | 检视、播放、进入战斗。魔王首次受伤时点右下角「撒灰」或按 R。 | 陷阱分别扣 10 点生命。战士被牧师救走。回收 20 金币、1 灵魂、长剑和虚弱药水。战后恢复最大生命的 10%，由 45 恢复至 50。点法阵去酒馆。 |
| [3 · 酒馆初遇](https://gcnpwzkldqv6.feishu.cn/wiki/CNuBwuty3iythvk9yiWcbY23nMf) | 仓库已有麦酒 3 杯、面包 2 份和小麦 4 份。把一杯麦酒拖到面包上，直接把虚弱药水拖到另一杯麦酒上。将虚弱麦酒交给战士，拉丝面包交给法师。前厅拖到客人身上，后厨拖到头像上。 | 可以先卖普通麦酒和面包，各收 2 金币，需求仍在。重复卖同款不扣货。特制餐点可先给任意一人，共收 7 金币。两人都满足后，点紫色气泡查看记忆锚点，对话结束后商人前来收购战利品、出售补给。可直接离开。采购时为下一战预留 20 金币。 |
| [4 · 再度讨伐](https://gcnpwzkldqv6.feishu.cn/wiki/LKa8wLZuCi0LBukohaRc1LY0nea) | 收下大大魔王赠送的守卫，点水晶球查看充能。建造时花 20 金币收回喷火陷阱，在旧位置放大史莱姆，在它和王座之间放喷火陷阱。退出建造并开战。 | 战士预喝火抗药水，面对的是史莱姆。虚弱使战士伤害减半，金属盔甲受到双倍伤害。战士倒地后法师理智归零，点「继续」观察他丢掉法杖后撤退。长剑若没卖掉，会和盔甲、橡木法杖一起留在仓库。若首场未交易，战后有 22 至 26 金币、2 灵魂、10 威胁。 |
| [5 · 自由活动](https://gcnpwzkldqv6.feishu.cn/wiki/YiHiwezpnis33lkcGLMc5xncnJg) | 找杂物商人卖战利品，买吉利丁片和苹果，每件 2 金币。去后厨拆信。左键或右键点坩埚，放入原料后炼药。也可继续接待顾客、收回和放置家具、回城测试。 | 桌边客人接受普通及调制后的饮食。物品每格 10 件，更多物品可拖动下方的滑条查看。「开始正式流程」显示「敬请期待」。选择「重新测试」并确认才会重置本次试玩。 |

## 试验配方

配方以飞书[重点对照表](https://gcnpwzkldqv6.feishu.cn/wiki/ZByWwKvFdiqUGGkmCQZc65YXnrc)的最新内容为准。阶段正文、旧图或示例与表中配方冲突时，优先采用表中的原料、产物及分类。阶段正文决定出现时机和操作。

开店的第一批库存足够卖掉两份普通餐点并完成两份特制订单。点击后厨酒桶或烤炉，每次消耗 1 份小麦，立即得到 1 杯麦酒或 1 份面包。点水缸得到炼药用的小史莱姆。制作不受暂停和倍速影响。食物、药水、原料、家具与战利品共用一个仓库，城堡布防道具仍单列。

杂物商人收购武器和盔甲，出售小麦（1 金币）、苹果和吉利丁片（各 2 金币）。自由经营可随时在前厅采购。卖出饮食后直接点法阵，会在返回魔王城前出现一次补货机会。若卖出后已找过商人，则直接回城。

| 笔记分类 | 成品 | 各取 1 份 | 做法 |
| --- | --- | --- | --- |
| 人类饮食 | 果馅面包 | 面包、苹果 | 坩埚 |
| 人类饮食 | 果味啤酒 | 麦酒、苹果 | 坩埚 |
| 魔物饮食 | 拉丝面包 | 面包、麦酒 | 仓库拖拽 |
| 加料的东西 | 虚弱麦酒 | 虚弱药水、麦酒 | 仓库拖拽 |
| 药剂秘方 | 虚弱药水 | 小史莱姆、吉利丁片 | 收起信后用坩埚 |
| 药剂秘方 | 粘滞药水 | 小史莱姆、苹果 | 坩埚 |

绿色表示减益，紫色表示魔物配方。红色保留给增益。药效边框优先。

收起信以后，笔记会记下「小史莱姆 + 吉利丁片」。信保留在仓库，可以再次打开。坩埚有三个原料槽，每种最多放 5 份。每份配方只放两种材料各 1 份。点原料可以取回，配错或关闭界面会原样退回。试着把苹果分别与面包、麦酒或小史莱姆放进坩埚。首次成功会记下新配方。

## 回城试防

自由阶段可经法阵往返。点「沙盒模式」后，金币不限，大史莱姆和喷火陷阱各有 5 个。水晶球立即充能。点击水晶球，点出现的大大魔王。暂时没有可交易的守卫，空手送走他会变成小史莱姆，属性保持原值，下一次讨伐结束后恢复。此后每两场讨伐充满一次。

点「开始测试战斗」后，入口每隔 5 秒生成一队战士、皮甲潜行者和法师，共 5 队。每人独立等概率选择未探索的邻室，只有走到死路才回头。预览显示一条连通路径，勇者实际会分开走。可以先保留原路，再修通上排对照。战后恢复开打前的布置、库存和生命，测试战利品与威胁不带出。退出沙盒后，地块、道具和水晶球都恢复至进入之前。

## 开发者复测

更新配方时先核对[重点对照表](https://gcnpwzkldqv6.feishu.cn/wiki/ZByWwKvFdiqUGGkmCQZc65YXnrc)，再维护 [FlowRecipes.inl](../../../Source/DevKit/Private/GuildTrial/FlowRecipes.inl)。主线的拖拽判定、配方笔记、阶段 3 引导和 F1 的两道招牌餐点引用同一组配方。更改原料后复查取料次数、缺货提示、交易及战斗效果，并复测下面三种路线。

在当前工程编译 DevKitEditor Win64 Development 后运行 `PlaytestMain.bat -CheckOnly`。确认 `[Playtest Main] OK`、实际使用的 DLL 路径和房间状态检查结果。UGS 重新提取预编译包时可能覆盖本机 DLL。即使引擎 BuildId 相同，也要核对游戏功能和材质参数。工程游戏模块优先，旧包缺少功能时可使用已绑定到同一工程的本机 PlayBuild。两处都不匹配时停止启动并提示更新。存档目录随试玩分支确定。

验收用默认主线进入首次布防。01、05、07、08 已建，其余八间应呈暗灰色。修复 06 后，石砖、墙灯恢复亮度。布置陷阱后，只有 06 出现两道橙色预警。对照 `02-ruin.png`、`05-route.png` 和 `07-warning.png`，并确认 `Vesper finish v1 | room=06` 的 built/trap 依次为 0/0、1/0、1/1。替换游戏模块后，已打开的窗口仍使用原版本，需要重新启动试玩。

开发版可从空目录用真实输入回放整条新主线。回放使用独立目录，不读取个人的试玩档。日志搜索 `Flow01 QA Journey PASS`，截图位于该目录下的 `Saved/Flow01QA/Journey`。

```powershell
$env:GUILDFUSION_USER = Join-Path $env:TEMP ("Flow01-" + [guid]::NewGuid().ToString("N"))
.\PlaytestMain.bat -Guild01QA=Journey -RenderOffscreen -unattended -NoSound -NoVSync -benchmark -fps=18 -ForceRes
```

`Journey` 用中键拖动、滚轮缩放、Home 复位，直接出售开局库存，在仓库调酒并检查收摊补给。用 S 平移到后厨，先把拉丝面包交给法师。改为 `-Guild01QA=JourneyNatural` 可检查自动翻页、八处 F1 提示，并用 B 切换镜头，从后厨把酒和面包依次拖到战士、法师的头像上。每次回放请使用新的空目录。

在独立目录用 `-Guild01QA=Journey -JourneyCamera -benchmark -fps=30` 可录制 240 帧连续镜头。先用 S 穿过楼梯，再连续按 B 中途折返，滚轮拉近后按 D 横移，从偏离中心的位置往返。截图为 `Saved/Flow01QA/Journey/lens-000.png` 至 `lens-239.png`。日志中 `Journey lens` 依次记录帧号、焦点 X/Y、俯角、水平视场角、视野宽度和后厨状态。

`-Guild01QA=JourneyRules` 单独检查分岔选路、暂停时即时制作、小麦扣除、仓库与直接交付、收摊补给与布防预留金、合成退料、逃跑、战败及沙盒恢复。它会准备测试局面，不计入玩家通关时间。

直接运行 TideLane 时，`-GuildTrial`、`-InnBTutorial`、`-InnCTutorial` 和 `-GuildFlow01` 也默认进入合并版。需要对照旧 01 时使用 `PlaytestMain.bat -Branch Original01`。旧版回归仍走独立参数和存档。

[CheckFlow01.py](../../../Scripts/GuildTrial/CheckFlow01.py) 从独立临时目录运行真实渲染的 UE 进程，走鼠标点击、悬停、键盘和拖放。测试依次覆盖正常速度、手动翻页、宽屏、序章停页、失败投放、出售、沙盒三人队与恢复、菜单取消和从头开始。

```powershell
python -B .\Scripts\GuildTrial\CheckFlow01.py Natural Story Wide Book
# 从编辑器直启地图，带显式的 Story 回放参数检查旧 01
python -B .\Scripts\GuildTrial\CheckFlow01.py Story --direct
```

如当前 Dev01 的原版启动也有 `UI_PlayerMain / WBP_HeatBar` 旧 GUID 的 ensure，可附加 `--baseline-log "原版启动日志路径"`。仅当启动前的具体报错与基准完全一致时单独列出。证据目录中有 check.json、各场景的 Game.log 以及 Saved/Flow01QA 下的原始截图。
