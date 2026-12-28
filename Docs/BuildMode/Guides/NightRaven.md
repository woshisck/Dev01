# 夜鸦酒馆 · 吧台后的四间工坊

**直接试摆**　运行 `PlaytestMain.bat -Branch NightRaven`。起点是四间工坊的布置总览，基础工位和四件配套设备都已放好。按 Esc 回到走动模式。这个入口使用独立的练习目录，不读取或覆盖经营清晨档。

[看 24 秒换房和生产实录](../../../../ConceptArt/NightRaven-Tavern/Workshops-R01/WorkshopTour.mp4)　｜　[看 21 秒过门和施工实录](../../../../ConceptArt/NightRaven-Tavern/Workshops-R01/DoorWalk.mp4)

**正常经营**　运行 `PlaytestMain.bat -Guild01Wait`，选择「直接接手酒馆」。按 **H** 看整栋楼，按 **B** 从吧台后方的钥匙门下楼。也可以直接点门或楼梯。店主走同一条红毯返回前厅，客人始终在楼上。

## 和城堡房间一样布置工坊

1. 过门后按 **J** 或点「布置工坊」。经营计时暂停，选择房间或点下方页签。双击房间或按 Enter 进入近景，左右键切换房间，滚轮缩放，Home 复位。右键或 Esc 逐层退出。
2. 右侧可分别「收回」基础工位和配套设备。把左侧物品拖到房间里，或先选物品、再点右侧「放置」。同一工种的两件物品可以按任意顺序放入同一间空房。每件只能放在一处，已安装的设备收回后可以再次使用。拖动时看下方提示和房间四角，绿色可放，红色会说明原因。按右键取消本次拖动。
3. 例如要把烘焙间与炼金间互换，先把两间的工位和设备都收回，再把烘焙台和石磨放到右前，把炼金台和蒸馏器放到左后。按「完成布置」后，快捷键、店主走位、生产加成、炉光和接地阴影都跟随新位置。只有设备的房间须先补上工位才能生产。
4. 空房可「封存空房」，再选「建造房间」恢复。封存时会挡住入口。若摆放会困住店主，先回中廊再调整。烤炉里有面包时先取出面包。魔工施工时可以继续营业，完工后再改布局。
5. 四个房位继续沿用已开放的初始状态。房体、工位、配套设备分开控制。每间使用固定的工位槽和设备槽，走道留给通行。左右扩建增加客席。

## 营业与建造

下表中的方位是初始布局，数字键始终按工种索引。

| 区域 | 操作 | 效果 |
| --- | --- | --- |
| 前厅 | 选「客席」，展开西厅或东厅，再选「完成布置」 | 主厅 4 桌、12 张桌边凳和 2 个吧台位。两侧各加 2 桌 6 座，合计 14、20 或 26 座 |
| 后场左上 | 按 4 去烘焙间 | 装好石磨后，1 份小麦磨 2 份面粉。发酵面包仍在次日收取 |
| 后场左下 | 按 5 去酿酒间 | 装好糖化槽后，1 份麦芽酿 3 杯酒 |
| 后场右上 | 按 6 去锻造间 | 装好淬火池后，修补与锻造耗时减半 |
| 后场右下 | 第 3 天起按 7 去炼金间 | 装好蒸馏器后，1 份草药调制 2 瓶红药水 |
| 吧台 | 按 8 查看当前订单 | 缺货时选「去补货」，店主会自己过门。制作完成后可直接返回订单 |
| 镜头 | WASD 平移，Q / E 旋转，滚轮对准鼠标缩放，Home 复位 | 双击生产台拉近。H 切换总览和近景 |
| 手记 | F1 或「教程」重看，Enter 收起 | 教程会暂停模拟，关掉后保留原速度。主提示靠下，交易和施工信息在两侧 |

在「布置工坊」里选已放基础工位的房间，右侧可委托魔工安装配套设备。设备各装一次，同时施工一件。施工时店主仍可营业，完工后才能切到魔王城。

- 关门施工需要 15 个游戏秒。开门时帮工沿楼梯运料，全程开门需要 9 个游戏秒。按 L 改变门闩，已完成的进度保留。
- 门开着、工匠正在施工，且有客人在柜台等单或坐在吧台时，侧边出现观察进度。同一客人连续观察 5 个游戏秒，威胁加 1 并自动关门。提前关门可中断观察。餐桌客人不触发。这里按座位和订单状态判断视线。
- 扩建与设备暂不收金币，不改变剧本每日客流。满座预览只显示当前座位的临时客人，不会产生订单、收入或名望。店主须先走出侧厅，已分配到该厅的客人也须离场，才能收回这一侧。
- 客席扩建、房间开闭、工位、设备归属与摆放沿用次日清晨自动存档。当天中途退出会回到上一个已保存的清晨。旧档缺少 `workrooms` 时按初始房间放回已有设备。缺少 `wings` 或 `devices` 时沿用初始状态。读到重复工位、未拥有的设备或损坏的新档时，改读另一份有效清晨档。

## 场景与灯光

`PlaytestMain.bat -Branch NightRavenView` 和 `PlaytestMain.bat -Branch NightRavenView -full` 打开两张 UE 5.8 美术关卡，按 Alt + F4 关闭。基础图默认聚焦门后，扩建图展示酒馆和后场。两张图都装有全套设备，魔工只在经营版施工时出现。可玩版在 TideLane 内按营业进度动态组装。原始 [L_NightRaven](../../../Content/Building/NightRaven/L_NightRaven.umap) 仍保留。

| 查看位置 | 内容 |
| --- | --- |
| `PlaytestMain.bat -Branch NightRavenView -editor` | [基础关卡](../../../Content/Building/NightRaven/L_NightRavenWorkshops.umap)，64 个网格实例、11 台相机、34 盏灯 |
| `PlaytestMain.bat -Branch NightRavenView -editor -full` | [扩建关卡](../../../Content/Building/NightRaven/L_NightRavenWorkshopsFull.umap)，94 个网格实例、13 台相机、42 盏灯 |
| [Workshops.blend](../../../SourceArt/NightRaven/Workshops.blend) | 默认相机 00_Tavern 拍全景，01_Dining 和 01_Cellar 分拍前厅和工坊。选相机后 Ctrl + 小键盘 0 切换，F12 渲染 |
| Blender 的「00 · 酒馆扩建」 | 自定义属性 WestHall、EastHall、DoorOpen 切换两个客厅和门扇。前厅相机、墙体和家具一起调整 |
| Blender 的「00 · 工坊陈设」 | Layout 设为 0 看定稿，1 交换烘焙和炼金。可选 0 至 23，完整表见文件内「布局索引」。Bench0 至 Bench3 控制工位，Device0 至 Device3 控制石磨、糖化槽、淬火池和蒸馏器。收空后用 Closed0 至 Closed3 显示封板。Staff 控制工匠 |

[room_layout.py](../../../Scripts/GuildTrial/NightRaven/room_layout.py) 共用厘米坐标。X 向右，Y 朝前景，Z 向上。后场原点在前厅的 (225, 1570, -188)，吧台后门中心在 (225, 621)。前厅采用窗格日照，工坊用独立灯光通道，炉火偏暖，炼金间偏冷。M_NR_Void 只作用在建筑外的底板上。UE 经营版将底板抬高 55 厘米，盖住其他场景共用的深蓝底板。

经营版装配在 [NightRaven.inl](../../../Source/DevKit/Private/GuildTrial/NightRaven.inl)，相机与点击在 [InnControl.inl](../../../Source/DevKit/Private/GuildTrial/InnControl.inl)，施工和通行在 [CellarService.inl](../../../Source/DevKit/Private/GuildTrial/CellarService.inl)。顾客路线由 [DiningService.inl](../../../Source/DevKit/Private/GuildTrial/DiningService.inl) 处理。只在一张预览图中移动演员，不会改变经营版的站位。

## 设计与后续房间

四工坊沿用[已确认的 R01](../../../../ConceptArt/NightRaven-Tavern/Workshop-Review/Workshops-R01.png)。[渲染与实机对照](../../../../ConceptArt/NightRaven-Tavern/Workshops-R01/index.html)、[旧版与新版的墙地对照](../../../../ConceptArt/NightRaven-Tavern/Workshops-R01/index.html#1-7)和[设计记录](../../../../ConceptArt/NightRaven-Tavern/Workshop-Review/酒馆场景制作与验收.md)放在本地参考图目录。[实测记录](../../../../ConceptArt/NightRaven-Tavern/Workshops-R01/验收记录.md)列出窗口尺寸、换房前后和跨夜存档的核对结果。工程本身无需这些图片即可启动。

- 每次新增或重做酒馆场景，先按酒馆 T2 原画、用户给的《沉星之序》截图和实际前厅机位生成一张参考图。用户确认这张图后再在 Blender 里建模、布光、渲染，最后在 UE 里对照同一视角。
- [WorkroomLayout.inl](../../../Source/DevKit/Private/GuildTrial/WorkroomLayout.inl) 定义房位和工种关系。右侧房间沿中廊镜像，前排较低的隔墙使用较低的旗杆。两排中心相距 858 厘米。增加房位时要同时复核基础工位、设备、灯光、店主可达性和清晨存档。
- 炉边用局部石板，其他地面用连续橡木板。墙面由灰泥、实木护墙板、弧撑和窗棂组成。侧窗投影使用遮光网格，器具各有自己的暖光。玻璃使用 M_NR_Flint。Blender 从模型生成 T_NR_Joinery，四个通道依次记录工位、设备、固定木构和封板的接地阴影。M_NR_Deck 随布局切换取样。

## 重建与验证

工程已含模型和地图。以下为维护用 PowerShell 命令，在 Dev01 目录使用 Blender 4.2 和配套 UE 5.8。模型脚本会写入指定的 blend 和临时 FBX，导入会更新同名资源，改动过的美术文件应先另存。

```powershell
$src = "$PWD\Scripts\GuildTrial\NightRaven"
$base = "$PWD\SourceArt\NightRaven\NightRaven.blend"
$env:NIGHT_RAVEN_FBX = "$PWD\Saved\NightRavenWorkshopFBX"
& blender -b --factory-startup --python-exit-code 2 -P "$src\model_annex.py" -- $env:NIGHT_RAVEN_FBX "$PWD\Saved\Workshops.blend" $base
python "$src\room_layout.py"
$editor = "$PWD\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$flags = @('-nullrhi','-unattended','-NoP4','-NoSound','-NightRavenWings')
& $editor "$PWD\DevKit.uproject" -run=pythonscript "-script=$src\import_inn.py" @flags '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False'
& $editor "$PWD\DevKit.uproject" -run=pythonscript "-script=$src\preview.py" @flags -NightRavenCheck
& $editor "$PWD\DevKit.uproject" -run=pythonscript "-script=$src\preview.py" @flags -NightRavenExtended -NightRavenCheck
```

- 两次 `-NightRavenCheck` 都会重开地图核对模型、位置、灯光通道和相机。仅在新建地图时去掉它，脚本会保护已有地图。修改共用坐标后重新运行 `room_layout.py` 生成 InnPieces.inl，并重新编译 DevKitEditor。
- 原始 28 件使用 `export_inn.py` 从 NightRaven.blend 导出。与后续 46 件分目录存放，原始套件导入和预览不带 `-NightRavenWings`。如只需更换四工坊，给 import_inn.py 的 UE 命令加 `-NightRavenWorkrooms`，只更新 26 个专用部件及配套材质和接地贴图。UV0 存米制表面坐标，UV1 和 UV2 存线性底色和发光，UV3 存材质类别、金属度和粗糙度。
- [CheckFusion.py](../../../Scripts/GuildTrial/CheckFusion.py) 的 Workrooms 实点、拖放并验证换房、封存、重建、走位与制作，检查 384 种布局和 2,304 条路径。WorkroomsCompact 和 WorkroomsWide 分别用 1280 × 800 和 1920 × 810 复测同一套操作。Counter 测席位、镜头、施工和三天营业，Builder 测发现、及时关门、酿酒增产和锻造提速，Resume 测读档、石磨和蒸馏器产出、旧档兼容、换房后读档及生产、重复工位和坏档回退和夜袭重试，Fusion 与 Wide 测完整经营周。WorkshopTour 记录重建、四次跨房拖放与换房后做面团，InnTour 记录过门、施工与返回前厅。两段都用实机以每秒 24 帧录制。使用独立输出目录和同版本启动基线，不读取玩家存档。原版 01 的回归入口是 `Scripts/GuildTrial/CheckFlow01.py Story`。
