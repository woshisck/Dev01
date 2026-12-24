# 魔王城卧底 · GameFlow01 试玩

从 Dev01 根目录双击 [PlayGameFlow01.bat](../../../PlayGameFlow01.bat)。看到拿着酒桶的小怪，就进了这一版。六幅序章原画每 3 秒翻一页，也可以点图快进。最后一页会等你点「继续」。用 `PlayGameFlow01.bat -Guild01Wait` 启动时，先点击「开始序章」。

首次同步请在 UGS 里选择包含此入口的完整 Dev01 版本，启用对应的预编译编辑器包，等同步成功后再运行。原始序章、阶段 1 至 5 和 15 张插画首次随 CL239 一起发布。只更新一个 bat 会漏掉插画或继续使用旧的游戏模块。

现在直接在编辑器里播放 `TideLane` 会进入原版 01。想在教程后继续经营七天，请双击 [PlayGuildFusion.bat](../../../PlayGuildFusion.bat)，见[合并版指南](GuildFusion.md)。原版 01 和合并版各用自己的存档目录。

在工程根目录运行 `.\PlayGameFlow01.bat -CheckOnly` 可检查所需资源、引擎和实际加载的 DevKit 模块。检查通过后会打印 `[GameFlow01] OK` 和模块路径。它只读取本次试玩需要的文件，不改工作区。普通启动沿用本版独立存档目录，优先使用当前工程的匹配模块，正式试玩不会加载合并版模式。默认使用本机预览的光照设置，仅影响这次启动。

- 本版在 UE 5.8 的 [TideLane](../../../Content/Building/TideLane.umap) 上运行，魔王城与村庄酒馆共用一个俯视镜头。左键点选或按住拖放，右键取消，WASD 移动镜头，Q / E 旋转，滚轮缩放，Home 复位。
- 战斗中空格暂停或恢复，右上角可选 1 倍或 2 倍。首次暂停请按画面提示操作。Esc 打开菜单，随时可以从头再来。试玩进度只保留在本次运行中，关闭窗口后下次从序章开始。
- 使用独立用户目录 `%LOCALAPPDATA%\YogProject\GuildFlow01\Player`。如需调整窗口，可在启动前设置环境变量 `GUILD01_X` 和 `GUILD01_Y`，默认 1600 × 900。

## 首次试玩

[飞书 GameFlow01](https://gcnpwzkldqv6.feishu.cn/wiki/GiAmwmF6aijyuckTo66czYKKn8b) 的[序章](https://gcnpwzkldqv6.feishu.cn/wiki/KXv0wWBd0iPaVQk6JeYcoKL5nKc)和五个阶段顺序衔接。下面按默认镜头描述位置。

| 阶段 | 你要做的事 | 可以观察的结果 |
| --- | --- | --- |
| [1 · 首次布防](https://gcnpwzkldqv6.feishu.cn/wiki/LayFw2noDi9V7dkdSPsc4VPgnng) | 左键点中排第二间废墟，花 10 金币修复。点亮起的物品栏，把喷火陷阱拖进刚修好的房间。点「准备接敌」。 | 相邻房间的墙打开，箭头连到王座。此时还可以点房间看详情。 |
| [2 · 初次遇袭](https://gcnpwzkldqv6.feishu.cn/wiki/KMfww2DZ3iPZeMk3I0HcgS0Vnsb) | 点暂停，移到门口的勇者身上查看属性，再移开，点播放和「进入战斗」。魔王第一次受伤时点右下角的「撒灰」或按 1。 | 两名勇者依次触发喷火。击退后获得 20 金币、1 魂魄和长剑。结束战斗后点王座厅的粉色法阵，魔王从 45 恢复到 50 点生命。 |
| [3 · 酒馆初遇](https://gcnpwzkldqv6.feishu.cn/wiki/CNuBwuty3iythvk9yiWcbY23nMf) | 点地面走近酒桶、桌子和水缸，分别按 F。把小史莱姆拖到面包上，再把麦酒拖给战士，把紫框拉丝面包拖给法师。点战士头上的紫色气泡。 | 收到 2 和 5 金币。战士的属性栏出现「锚点 - 喷火陷阱」。听完两人计划后，点右侧后厨法阵返回城堡。 |
| [4 · 再度来袭](https://gcnpwzkldqv6.feishu.cn/wiki/LKa8wLZuCi0LBukohaRc1LY0nea) | 进入建造模式，点原陷阱收回，花 20 金币。把大史莱姆放在原位置，再把喷火陷阱往王座方向移一间。退出建造并开战。 | 战士会在旧位置提前喝药，迎面遇到专攻金属护甲的史莱姆。法师失去理智时点「继续」。战后仓库里同时保有长剑、盔甲和橡木法杖，共有 22 金币、2 魂魄、10 威胁。 |
| [5 · 测试流程结束](https://gcnpwzkldqv6.feishu.cn/wiki/YiHiwezpnis33lkcGLMc5xncnJg) | 回酒馆后可以继续走动、取物、合成，点击游商出售战利品。建造模式可把圆桌和吧台收回，再拖到同类家具的空槽上。 | 玩家主动点「重新测试」并确认才会清空本轮。也可以随时走法阵回城，试沙盒。 |

**沙盒可以反复试。** 进入后金币无限，额外提供两组各 5 个的大史莱姆和喷火陷阱。试着修通最上排三间房，观察路线变化。点「开始测试战斗」会出现没有锚点的战士 A、皮甲战士 B 和法师 C。结束战斗恢复到这一次开打前的布置。点「退出沙盒」或直接用法阵离开，回到最初进入沙盒前的状态。沙盒的收益、损失和威胁都不带出。

**试玩暂定值**　飞书未给游商回收价，长剑 8、盔甲 12、橡木法杖 10 金币。相同长度的路线优先向右。第二战按飞书结算示意加 1 魂魄。原文中下一次集结更多勇者的可能性由理智说明提示，主线截至阶段 5。

## 旧版 A、B、C 怎么跑

[GitHub main 对应提交](https://github.com/woshisck/Dev01/commit/0ef2ecf72ce13d4649e4980707efc9dd97d7af50) 收录 P4 CL234、235、236 的镜像代码和指南。这个提交里没有引擎、根目录的启动脚本、角色模型和动画目录，以及 B / C 的 `Content/Slate/InnB` 图集。单独下载仓库 ZIP 无法直接试玩。新版 01 需要带有 `GuildFlow01` 代码和 `Content/Slate/GuildFlow01` 的本地编译版本。

在另一台电脑上试玩，请用 UGS 打开 `//Dev01/main/DevKit.uproject`，启用预编译编辑器，完整同步当前工程和对应的编辑器包。A、B、C 与原版 01、合并版可以在同一个版本中分别运行。进入 Dev01 根目录，任选下表中的脚本启动。

| 版本 | 在完整工程里双击 | 对应开关 | 如何辨认 |
| --- | --- | --- | --- |
| [A · 00](GuildTrial.md) | [PlayGuildTrial.bat](../../../PlayGuildTrial.bat) | `-GuildTrial` | 从第一次守城开始，验证骑士带回酒馆的记忆 |
| [B · 三天见习](FlowB.md) | [PlayFlowB.bat](../../../PlayFlowB.bat) | `-InnBTutorial` | 从任命书进入，和露露一起开门营业 |
| [C · 七日工会](FlowC.md) | [PlayFlowC.bat](../../../PlayFlowC.bat) | `-InnCTutorial` | 任命书有 FLOW C 标识，可读档继续 |

已经补齐资源并编译 `DevKitEditor Win64 Development`，但手头只有代码没有启动脚本时，可在含 `DevKit.uproject` 的目录运行以下 PowerShell。把第一行改成 A、B 或 C，每次只开一种。

```powershell
$mode = 'A'
$flag = @{ A = '-GuildTrial'; B = '-InnBTutorial'; C = '-InnCTutorial' }[$mode]
$profileDir = @{ A = 'GuildTrial'; B = 'InnB\Player'; C = 'InnC\Player' }[$mode]
$editor = '.\Engine\Binaries\Win64\UnrealEditor.exe'
if (!(Test-Path -LiteralPath $editor)) { $editor = '..\Engine\Binaries\Win64\UnrealEditor.exe' }
& $editor "$PWD\DevKit.uproject" /Game/Building/TideLane -game -HarborPlayer $flag `
    -windowed -ResX=1600 -ResY=900 -NoP4 -NoLiveCoding -NoSteam -NoSplash `
    -NoScreenMessages "-UserDir=$env:LOCALAPPDATA\YogProject\$profileDir"
```

## 给开发者的复测方法

入口是 [GuildTrialSubsystem.cpp](../../../Source/DevKit/Private/GuildTrial/GuildTrialSubsystem.cpp)。[启动脚本](../../../PlayGameFlow01.bat) 会传入 `-GuildTrial -GuildFlow01`。它先核对当前工作区的模块清单、引擎版本和实际 DLL。当前模块不能运行 01 时，才会查找来源路径绑定到本工程的本机 PlayBuild。两者都不匹配时，窗口会提示重新同步。

[CheckFlow01.py](../../../Scripts/GuildTrial/CheckFlow01.py) 从独立临时目录运行真实渲染的 UE 进程，走鼠标点击、悬停、键盘和拖放。测试依次覆盖正常速度、手动翻页、宽屏、序章停页、失败投放、出售、沙盒三人队与恢复、菜单取消和从头开始。

```powershell
python -B .\Scripts\GuildTrial\CheckFlow01.py Natural Story Wide Book
# 用当前工程的编辑器直接运行地图，检查默认流程
python -B .\Scripts\GuildTrial\CheckFlow01.py Story --direct
```

如当前 Dev01 的原版启动也有 `UI_PlayerMain / WBP_HeatBar` 旧 GUID 的 ensure，可附加 `--baseline-log "原版启动日志路径"`。仅当启动前的具体报错与基准完全一致时单独列出。证据目录中有 check.json、各场景的 Game.log 以及 Saved/Flow01QA 下的原始截图。
