# 霜门魔王城 · 晚祷地城

在 Dev01 同步包含 Vesper 的工程和对应的 UGS 预编译包。使用随包的 UE 5.8 编辑器。入口都从 TideLane 加载，房间由场景代码在运行时组装。

## 打开游戏实看

从 Dev01 工程根目录运行。以下命令使用独立的练习存档目录。

| 入口 | 可以核对的内容 |
| --- | --- |
| `PlaytestMain.bat -Branch Vesper` | 从 02 坠钟楼进入。修复后，双向门洞、小砖和两处防守槽会在同一个镜头里更新。 |
| `PlaytestMain.bat -Branch Vesper -VesperRoom=7` | 从 07 伏牙廊进入。房间号为 1 至 12，界面从左到右、从上到下编号。 |
| `PlaytestMain.bat -Branch Vesper -VesperRoom=6 -VesperStonewing` | 只在练习场的 06 号位试看 Blender 石翼兽外观。沿用大史莱姆的物品名、属性和结算，正式流程使用原有动态守卫。 |
| `PlaytestMain.bat -Branch Frostgate` | 从 4 列 3 行的总览进入。双击看房，修复后可在同一间放怪物和陷阱。 |
| `PlaytestMain.bat -Branch Vesper -CheckOnly` | 检查 139 个 Vesper 资产包、游戏模块标识和通用启动要求，不打开游戏。 |

日常试玩双击 `PlaytestMain.bat`。原版 01 使用 `PlaytestMain.bat -Branch Original01`，A、B、C 只用于指定的自动回放。加 `-CheckOnly` 查看文件总数和实际使用的 DLL。`-MoonGallery` 沿用独立资源清单。

在总览中旋转视角检查剔墙。近景和总览共用房间实例。建造、回收、修复和试战都使用原有房间数据。修复旁路会改变路线，掉落和结算由原流程负责。保留 `PlaytestMain.bat -Branch Frostgate -MoonGallery` 用于比对早期近景。

## 模块和通路

| 北排 | 01 霜门前庭 | 02 坠钟楼 | 03 月窗哨厅 | 04 残像廊 |
| --- | --- | --- | --- | --- |
| 中排 | 05 断锁井 | 06 困兽室 | 07 伏牙廊 | 08 荆冠王座 |
| 南排 | 09 断桥厅 | 10 军械室 | 11 坠笼机房 | 12 裂棺墓室 |

- 原版 01、合并主线和练习场使用完整棋盘。A 依教学路线重排十二室。B、C 保留上下分岔和汇合点，用六个可见位置组成战场。两条分支修复时可从 02 或 04 废墟换到 07 或 06。C 的机关跟随摆放位置切换安装点。
- Blender 里布置的展示图有 14 条连接。实机开放相邻格间全部 17 条候选通路，另有前庭的外入口。格心间距 900 × 580 厘米，铺地 825 × 425 厘米。东西连桥长 75 厘米，南北长 155 厘米。断锁井到断桥厅走右侧对齐门，左侧木桥保留原有 14 厘米登阶。
- `Scripts/GuildTrial/Frostgate/vesper_parts.py` 列出资产与门位。Blender 以米为单位，向北为正。UE 局部坐标以厘米为单位，Y 向南为正。改门位时同步维护 `Source/DevKit/Private/GuildTrial/FrostgatePlan.inl` 中的 Offset、Sill 和步行投影，再检查双向三条行走位置。
- `VesperVaults.inl` 负责组装和切面。每间四面墙，门楣、封门和桥面可以分别显隐。02、09、11、12 同时提供破口和实体地板，04 保留铺地并移除倒像。11 的吊笼与破损机架一并移除。05 绞盘在下行通道打开后收起。位置名称保持不变，功能随库存和战斗更新。
- 只在 01、02、03、05、09 的真实开窗处放置窗光。石材用顶点辐照和表面颗粒，地板用两张 4096 × 4096 图集。活动角色受场景灯影响。室内静态光随模型携带，更改结构或光位后需要重烘焙。
- 本版本使用中轴方案预生成模型。偏廊版、网页中的门位试选和重新排墙保留在美术工程。游戏中可改变连通状态和设施，存档中没有新增随机布局数据。

## 从 Blender 重建

源文件为 `SourceArt/Frostgate/Frostgate-Vesper.blend`，包括内嵌的 Vesper.py。导出器使用同目录的 `cutaway.py`、`export_mesh.py` 和 `vesper_parts.py`。在项目根目录运行 PowerShell，把路径设为本机 Blender 4.2 和本次任务输出目录。运行前确认工作区和要改动的资产，保留已有修改。

```powershell
$blender = (Get-Command blender.exe).Source
$dir = (Resolve-Path .\Scripts\GuildTrial\Frostgate).Path
$env:FROSTGATE_BUILD = Join-Path (Read-Host '输入任务输出目录') 'Export'
& $blender --factory-startup -b .\SourceArt\Frostgate\Frostgate-Vesper.blend --python-exit-code 5 -P "$dir\vesper_export.py" -- $env:FROSTGATE_BUILD 64 2048
```

默认一次导出十二室、连接件、机关和两张图集。分批时在 2048 后加上 `01,02` 等房号，所有接收面齐全后，将最后一批参数换成 `atlas` 单独打包。每块地面为 2048 × 1024。UE 网格有五组 UV，依次携带表面或图集坐标、光照 RG、光照 B 与粗糙度、底色 RG、底色 B 与金属度。地板最后一项用作接收面权重。

```powershell
$project = (Resolve-Path .\DevKit.uproject).Path
$editor = (Resolve-Path .\Engine\Binaries\Win64\UnrealEditor-Cmd.exe).Path
$env:FG_REPORT = Join-Path $env:FROSTGATE_BUILD 'readback.json'
$flags = @($project, '-run=pythonscript', '-nullrhi', '-unattended', '-NoP4', '-NoLiveCoding', '-NoSound',
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False', "-script=$dir\vesper_ue.py")
$env:VESPER_ONLY = ''
$env:VESPER_MODE = 'import'
& $editor @flags
if ($LASTEXITCODE) { throw '导入失败' }
$env:VESPER_MODE = 'audit'
& $editor @flags
if ($LASTEXITCODE) { throw '读回失败' }
```

只核对已提交的包时可以直接运行 audit，确保报告目录存在。局部更新可在完整包基础上设置 `VESPER_ONLY=V11N,V11Relic,atlas`。仅更新石材时使用 `VESPER_MODE=shade`。检查读回报告中的 134 个网格、16 块地面、35 个门楣端点、材质绑定和尺寸。

## 游戏回归

`Scripts/GuildTrial/CheckFrostgate.py` 使用独立目录启动游戏，操作真实界面。准备同版本 TideLane 启动日志，并使用空的验收目录。加入 `--night` 会先完整运行 Counter 再验证夜战与重启。用 `--stonewing` 单独复核 06 石翼外观。

```powershell
python -B .\Scripts\GuildTrial\CheckFrostgate.py --baseline-log $baseline --output $out --night
```

查看 `check.json` 和截图。历史截图名 room-00 至 room-11 从零编号，对应界面 01 至 12。修复截图 repaired-02、04、09、11、12 使用界面编号。流程 A、B、C、原版 01、合并主线另按 [模型接入指南](FlowArt.md) 复验。
