# 夜鸦酒馆、霜门与角色模型

[PlayGuildFusion.bat](../../../PlayGuildFusion.bat)、[PlayGameFlow01.bat](../../../PlayGameFlow01.bat)、[A](../../../PlayGuildTrial.bat)、[B](../../../PlayFlowB.bat)、[C](../../../PlayFlowC.bat) 默认都在 TideLane 上装配[同一条主线](GameFlow01.md)。验收从序章进入夜鸦前厅、下层四工坊、R03 烘焙间和霜门十二室。检查换装、交易、物资栏、记忆锚点、水晶球、临时变形及五队勇者依次进场时的骨骼姿态。角色和头像按实际出场身份选择。A 用 02B，B 用 05B，C 用 08A，代理魔王用 01C，大大魔王用 11AC。

旧流程保留作独立回归，使用对应回放参数，避免改动原有存档。下表记录各自的历史检查范围。

| 入口 | 实机内容 | 主要检查点 |
| --- | --- | --- |
| [Flow A](GuildTrial.md) · [PlayGuildTrial.bat](../../../PlayGuildTrial.bat) | 夜鸦前厅、吧台、圆桌和炉火，按原来的 4 × 3 路线装配霜门 | 同一名勇者进店、带货回城。查改建、史莱姆、烟雾、火焰和重试 |
| [Flow B](FlowB.md) · [PlayFlowB.bat](../../../PlayFlowB.bat) | 见习酒馆和操作工位，短路径城堡与分岔桥 | 来客点单、落座和夜袭。查订单气泡、宝箱、伏击和修复 |
| [Flow C](FlowC.md) · [PlayFlowC.bat](../../../PlayFlowC.bat) | 复用 B 的场景。独立勇者次序、双路布防与喷火兽首 | 同一交易条件下换火房、读清晨存档、检查来客身份 |
| [原版 01](GameFlow01.md) · `PlayGameFlow01.bat -Guild01Original` | 单屏夜鸦酒馆、分阶段解锁的工位和霜门十二室 | 序章至第五阶段、旧存档路径、重试和沙盒恢复 |
| [经营练习](GuildFusion.md) · `PlayGuildFusion.bat -Guild01Wait` 后选择「直接接手酒馆」 | 扩建前厅、侧厅、下层工坊、R03 烘焙间、霜门十二室 | 订单、工坊收纳与换位、配方、布防、伏击、夜袭与清晨读档 |

用 [PlayNightRaven.bat](../../../PlayNightRaven.bat) 练习布置，[PlayNightRavenBakery.bat](../../../PlayNightRavenBakery.bat) 看烘焙间，[PlayFrostgate.bat](../../../PlayFrostgate.bat) 看各房间，[PlaySlime.bat](../../../PlaySlime.bat) 检查史莱姆。给任一入口追加 `-CheckOnly` 可检查模块和资源，不打开游戏。A、B、C 优先使用本工程的实际 DLL。已开启的编辑器仍持有先前加载的代码，保存工作并重开后再用 PIE 比较。

## 更新时优先复用

从 [场景美术共识](../../../../ConceptArt/DemonLord-Art/README.md) 及本轮确认的游戏镜头图开始。已确认模型直接复用，新增整屋或更改构图按[酒馆制作与验收约定](../../../../ConceptArt/NightRaven-Tavern/Workshop-Review/酒馆场景制作与验收.md)先对照机位出图。只在明确了玩法位置、动作、镜头和验收状态后替换。备用造型保留在素材库。

- [酒馆源文件](../../../SourceArt/NightRaven) 包括 `NightRaven.blend`、`Workshops.blend`、`Bakery.blend` 和 `Bakery_Library.blend`。配套[夜鸦指南](NightRaven.md)。在 `Content/Building/HarborKit` 下沿用 `NightRaven`、`NightRavenWings` 和 `NightRavenBakery`。吧台与部分设备使用整屋原点，圆桌自带侧凳。换件时保留交互锚点，对照烤炉开口、凳子数量、门洞和前墙遮挡。
- [霜门指南](Frostgate.md) 包含 Blender 导出、图集烘焙、导入及回读操作。`Frostgate-Rooms.blend` 提供 24 个房间和结构网格，`Frostgate-B.blend` 提供共用墙基、门洞和连接件。沿用 `Frostgate` 目录和 `M_FG_Tessera`、`T_FG_Tessera`。核对修复前后地面、近景切墙、火焰、门轴、桥面与行走路径。城堡立面试件单独评审。
- [角色制作与回读](../../../Scripts/GuildTrial/Actors/RUN.md) 记录人形、史莱姆、夜玫瑰及实拍头像的工序。模型在 [RavenActors](../../../Content/Building/HarborKit/RavenActors)，头像在 [Slate/RavenActors](../../../Content/Slate/RavenActors)。当前库含 18 种人形外观、86 段动画和 20 幅头像。每条流程按需选人。01A 店主和 01C 代理魔王是同一身份，11AC 大大魔王单独分配。旧版 B 首客 03A，旧版 C 首客 02B。14B 夜玫瑰用于旧版 B、C 和经营练习中的小恶魔伏击，沿用卡牌和结算。工坊工匠使用工坊专用模型。

## 代码位置

在 [GuildTrial](../../../Source/DevKit/Private/GuildTrial) 查 `RavenHall.h` 的网格挂接、`RavenWardrobe.h` 的身份和头像映射、`RavenCreatures.h` 的魔物与 `NightRoseMotion.h` 的动作。日间排队、座位和夜袭的数组下标可能不同，应按角色身份配对。走位由玩法控制，采用原地步态，动态材质在隐藏或等待复用期间也要持有有效引用。

| 入口 | 场景装配 |
| --- | --- |
| A | `GuildStage.h`、`FrostTrial.inl`、`GuildView.inl` |
| B / C | [InnB](../../../Source/DevKit/Private/InnB) 的 `StageTavern.inl`、`StageVault.inl`，以及 [InnC](../../../Source/DevKit/Private/InnC) 的 `StageHearth.inl` |
| 01 / 主线 | `Flow01Stage.h`、`FrostgateVaults.inl`、`FusionSet.inl`、`NightRavenCast.inl` |

## 复验

更新[启动预检](../../../Scripts/GuildTrial/StartGameFlow.ps1)及相关回放断言。编译配套 UE 5.8 的 `DevKitEditor Win64 Development`，预检打印的 DLL 应与本次编译一致。在 Dev01 目录运行以下命令，`$out` 指向本次任务的独立测试目录。没有同版本旧问题时去掉 `--baseline-log` 参数。需要对照时，`$baseline` 只使用改动前同引擎的真实日志，检查新错误增量。

```powershell
python -B Scripts/GuildTrial/Check.py Story Retry --output $out
python -B Scripts/InnB/Check.py Journey CTruth CResume --output $out --baseline-log $baseline
python -B Scripts/GuildTrial/CheckFlow01.py Story --output $out --baseline-log $baseline
python -B Scripts/GuildTrial/CheckFusion.py Counter Workrooms Defence --output $out --baseline-log $baseline
python -B Scripts/GuildTrial/CheckFrostgate.py --night-from $counterRun --output $out --baseline-log $baseline
python -B Scripts/GuildTrial/CheckRavenActors.py NightRavenCast RavenGel --output $out --baseline-log $baseline
```

`$counterRun` 为上一步 Counter 通过后含 `check.json` 的 `GuildFusion-*` 目录。霜门脚本复制其中的测试档。逐项检查回放结果、资源回读、同机位实机图和错误日志。特别留意模型朝向、脚底、接触动作、头像、路径和订单标记。用户验收与对外发布另行记录。
