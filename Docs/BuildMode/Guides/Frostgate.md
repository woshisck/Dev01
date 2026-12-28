# 魔王城 · 霜门十二室

`PlaytestMain.bat -Branch Frostgate`　[PlaytestMain.bat](../../../PlaytestMain.bat)　[十二室母版](../../../SourceArt/Frostgate/Frostgate-Rooms.blend)　[共用墙基和门洞](../../../SourceArt/Frostgate/Frostgate-B.blend)

## 先看布置

运行 `PlaytestMain.bat -Branch Frostgate`，使用独立玩家目录进入 4 列 × 3 行的布防沙盒。双击任意一间可以查看近景，包括入口、王座和废墟。点击右上小地图或用左右键翻房。滚轮缩放，Home 复位。右键、Esc 或「返回总览」回到全城。附加 `-FrostgateRoom` 会从中排左侧的断锁井开始。

沙盒开局有 7 间通路、5 间废墟。勇者从左上城门下到中排，依次经过混合防守房、怪物房和陷阱房，抵达王座。修复上排第二间坠钟楼会打通上方捷径。修好的房间可以直接布防。正式流程仍从 7 间废墟开始。

总览可将道具拖进普通房，房内的「收回」或「放置」只改这一项。

| 位置（行、列，从零开始） | 初始内容 | 可以比较的变化 |
| --- | --- | --- |
| (1, 0) | 喷火陷阱 + 大史莱姆 | 单独收回任一件，另一件和墙地都保留 |
| (1, 1) | 大史莱姆 | 放入喷火陷阱，已有的驻守单位不重建、不刷新血量 |
| (1, 2) | 喷火陷阱 | 收回后成为空房，先放怪物再放陷阱也成立 |

布置时，每间已修好的普通房间有一个陷阱位和一个怪物位。放置扣一件，收回返还一件。重复放同类物品不扣库存。入口、王座和废墟不能布防。融合版的工会宝箱仍独占空房。正式流程受库存、修复和教学步骤限制，战斗中锁定布置。

沙盒、GameFlow01 和融合版默认使用夜鸦角色库的翡翠史莱姆。运行 `PlaytestMain.bat -Branch Frostgate -FrostgateHorned` 或 `PlaytestMain.bat -FrostgateHorned` 可比较原来的角盔模型。战斗规则一致，外观选择不写入存档。

## 试战与正式守夜

- **本房试战**从所选房的上一段通路开始，只结算本房。结算列出击败、撤退和通过的人数。点「调整本房」返回同一间，或回到总览。观战时可暂停、加速或返回总览，镜头切换不重置战斗。
- **开始测试战斗**从总览启动。队伍从城门出发，按实际通路去王座。前房挡住所有人时，后房自然不触发。
- **共同规则**为每位勇者首次进房触发一次喷火。普通命中扣 10 点，抗火可挡下这次伤害。仍在前进的勇者再与存活的史莱姆交战。史莱姆有 40 点生命，沙盒中每秒攻击 5 点，优先打重甲且对重甲双倍。正式守夜按怪物等级与勇者状态结算。
- **沙盒**在试战结束时恢复开战前的布置、血量与库存。退出沙盒则恢复进入沙盒前的状态。试玩入口使用「重新测试」会回到三种布置均已摆好的开局。不要把沙盒修改当成正式布防存档。
- **融合版**在回城布防阶段使用相同的房间和库存逻辑。正式守夜从总览发起，按原有日结规则保存。旧存档的 0 到 6 号房间继续可读，7 代表混合房。旧二进制没有 7 号房间的读取支持。

## UE 5.8 结构

关卡使用 `/Game/Building/TideLane`。GameFlow01 与 GuildFusion 在运行时创建城堡，无需另建地图。`PlaytestMain.bat -Branch Frostgate` 只进入独立的布防沙盒。正式经营与守夜请用 `PlaytestMain.bat`。

- [房间状态](../../../Source/DevKit/Private/GuildTrial/FrostgateRoom.inl) 把房间主体、陷阱和驻守分开。[布置与试战](../../../Source/DevKit/Private/GuildTrial/FrostgateBuild.inl) 管库存和单房范围。[战斗](../../../Source/DevKit/Private/GuildTrial/Flow01Raid.inl) 只在入房和接战事件读取对应内容。以后增加新种类时，需要扩展物品、效果、模型和存档编码。
- [城堡拼装](../../../Source/DevKit/Private/GuildTrial/FrostgateVaults.inl) 在场景里放置 12 个房间，共有 17 条相邻边。近景保留同一个房间实例并隐藏相邻模块。开门、修复和镜头朝向共同控制过道、门楣与墙的显示。旧总览可用 `-MoonGallery` 对照。
- [坐标与过门](../../../Source/DevKit/Private/GuildTrial/FrostgatePlan.inl) 沿用原存档和寻路的逻辑格。室内约 8.25 × 4.25 米，房间中心相距 900 × 580 厘米，纵向门洞向左偏移 253 厘米。王座有四级 12 厘米的台阶。点击、路线和勇者移动按同一组位置换算。[Flow A](../../../Source/DevKit/Private/GuildTrial/FrostTrial.inl) 沿用自己的 376 × 301 厘米格距和修复、分路逻辑。各流程共用模型，布置和存档仍各自独立。
- [UE 资源](../../../Content/Building/HarborKit/Frostgate) 包含 78 个静态网格、9 个材质和 3 张贴图，含兼容资源。十二室母版提供 24 个网格、一个地面材质和一张图集。墙基、侧墙、桥、铁闸、月光束沿用共用组件。机关、史莱姆、铁闸和勇者在 UE 里独立变化。

## 从十二室母版更新

工程的 `Frostgate-Rooms.blend` 来自 `ConceptArt/DemonCastle-Frostgate/Rooms/Frostgate.blend`。更新时先核对实际批准的源文件和游戏相机参考图，再备份并同步工程副本。只在临时目录生成 FBX 和烘焙图，保留原始分层与约束。用 [room_parts.py](../../../Scripts/GuildTrial/Frostgate/room_parts.py) 查场景编号、网格名和图集顺序。

| 母版 | UE 部件与交互 |
| --- | --- |
| 01 霜门前庭、08 荆冠王座 | `RavenGate` 和 `Thorn` 各有专用地面。入口和王座不接受布防。 |
| 02 坠钟楼、04 残像廊、09 断桥厅、11 坠笼机房、12 裂棺墓室 | `Bellfall`、`Effigy`、`Chasm`、`Crane`、`Crypt`。修复时一并切换破洞地面和受损物件。 |
| 03 月窗哨厅、05 断锁井、06 困兽室、10 军械室 | `Sentry`、`Gaol`、`Corral`、`Armory` 和 `Wing`。断锁井的南向通路打开后改用完好石板，避免勇者穿井。 |
| 07 伏牙廊 | `Fang` 为双兽首，火焰按实战时机触发。共用北墙分成 `Rib`、`RibArch`、`Swords`。门楣和雕像可以独立隐藏。 |

[rooms.py](../../../Scripts/GuildTrial/Frostgate/rooms.py) 按 `RoomID` 和 `Role=Moon` 选场景，在第 241 帧取求值后的世界变换再解除父子关系。八张 2048 × 1024 地面图按两列四行组成 4096 方形图集 `T_FG_Tessera`。顶视相机只拍石板，墙体和道具只参与光照。材质用 UV0 取地表，UV1 至 UV4 保存光照、粗糙度、底色和金属度。不要让 UE 自动生成光照 UV 并覆盖这些通道。

在 Dev01 目录使用 Blender 4.2 和 UE 5.8。先备份并签出目标资产。完整重建保留现有共用材质和墙基，缺失时先执行下一节。用新的中间目录，避免混入上次的 FBX。

```powershell
$work = Join-Path 'X:\CodexTasks\YogProject' ((Get-Date -Format yyyy-MM-dd) + '_Frostgate_' + [guid]::NewGuid().ToString('N').Substring(0,8))
$scripts = Join-Path $PWD "Scripts/GuildTrial/Frostgate"
blender -b --factory-startup "$PWD/SourceArt/Frostgate/Frostgate-Rooms.blend" --python-exit-code 2 -P "$scripts/rooms.py" -- $work 36 2048
if ($LASTEXITCODE) { throw "Blender 导出失败" }
$env:FROSTGATE_BUILD = $work
$env:FG_ONLY = "rooms"
$env:FG_REPORT = Join-Path $work "readback.json"
$ue = @("$PWD/DevKit.uproject","-run=pythonscript","-nullrhi","-unattended","-NoP4","-NoLiveCoding","-NoSound",
    "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocolEngine.ModelContextProtocolSettings]:bAutoStartServer=False",
    "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False")
& "./Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @ue "-script=$scripts/import_ue.py" "-UserDir=$work/Import" "-abslog=$work/Import.log"
if ($LASTEXITCODE) { throw "UE 导入失败" }
& "./Engine/Binaries/Win64/UnrealEditor-Cmd.exe" @ue "-script=$scripts/audit_rooms.py" "-UserDir=$work/Verify" "-abslog=$work/Verify.log"
if ($LASTEXITCODE -or !(Test-Path $env:FG_REPORT)) { throw "UE 回读失败" }
```

回读日志应包含 `FG_READBACK_OK 24 meshes, 8 receivers, 4096 px`。对照 `readback.json` 检查材质路径、五套 UV、厘米包围盒。只更新某一件且没有改变投影或地面时，导出命令末尾可加场景号和 `mesh`，例如 `7 mesh`，再设置 `$env:FG_ONLY="Rib"`。造型、照明或布局影响地面时应重烘整套图集。

## 重建共用部件和旧版对照

在 Dev01 目录运行，先把 Blender 4.2 放到 PATH。使用新的中间目录，UE 导入只写 Frostgate 资源目录，已有资产先签出并保留备份。重新构建图片不需要运行 UE 导入。

```powershell
$work = Join-Path 'X:\CodexTasks\YogProject' ((Get-Date -Format yyyy-MM-dd) + '_Frostgate-B_' + [guid]::NewGuid().ToString('N').Substring(0,8))
$scripts = Join-Path $PWD "Scripts/GuildTrial/Frostgate"
$base = Join-Path $PWD "SourceArt/Frostgate/Frostgate-B.blend"
blender -b --factory-startup $base --python-exit-code 2 -P "$scripts/lookdev.py" -- $work "$work/Blender" 2560 48
blender -b --factory-startup $base --python-exit-code 2 -P "$scripts/bake_room.py" -- $work 144
blender -b --factory-startup "$work/receivers.blend" --python-exit-code 2 -P "$scripts/export_mesh.py" -- $work
blender -b --factory-startup --python-exit-code 2 -P "$scripts/forge.py" -- $work
blender -b --factory-startup --python-exit-code 2 -P "$scripts/assembly.py" -- $work 112 1400
blender -b --factory-startup --python-exit-code 2 -P "$scripts/cutaway.py" -- $work "$work/receivers.blend"
$env:FROSTGATE_BUILD = $work
$env:FG_ONLY = ""
& "./Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/DevKit.uproject" -run=pythonscript "-script=$scripts/import_ue.py" -nullrhi -unattended -NoP4 -NoLiveCoding -NoSound "-UserDir=$work/Import" "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False"
```

新生成的 `Blender/Frostgate-Defence.blend` 中，选场景自定义属性 FireTrap、Keeper、Jet 可分别控制喷火盘、驻守及火焰。Jet 仅在喷火盘已放置时显示。源文件与成品分开保存。

## 验证

`PlaytestMain.bat -Branch Frostgate -CheckOnly` 检查启动模块和依赖。[CheckFrostgate.py](../../../Scripts/GuildTrial/CheckFrostgate.py) 真实运行 UE 窗口并操作 Slate。基线日志使用同工程、同一离屏启动方式的旧记录。每次验证新建隔离目录，不指定玩家存档。

```powershell
python Scripts/GuildTrial/CheckFrostgate.py --output $work --baseline-log $baseline --night --tour
```

默认运行 [十二室检查](../../../Source/DevKit/Private/GuildTrial/FrostgateVisit.inl) 和单房沙盒检查。前者逐间双击，核对 17 条相邻边、两种修复入口、改道后的混合防守和旋转后选房。后者核对两种放置顺序、收回、单房试战和全城战斗。可用 `--size 2560 1440` 调整分辨率。`--night` 新跑融合版第三天的旧格式单房布置，合并后守夜，第四天重开进程核对存档。`--tour` 保存 24 帧每秒的实机序列。用 check.json 核对各项结果和截图。

需要单独复查旧档兼容性时，可用 `--night-from <旧测试结果目录>` 替换 `--night`，指向含成功 Counter 记录的 check.json 所在目录。该选项复制第二、三天两份测试存档并在新目录运行守夜与读档，不重跑酒馆白天的流程，不读取默认玩家目录。来源记在 fixture.txt 中。
