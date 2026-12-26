# 夜鸦酒馆 · 烘焙间 R03

[看整间与道具](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html) · [查物件表](NightRavenBakeryProps.md) · [打开练习](../../../PlayNightRavenBakery.bat) · [原版酒馆操作](NightRaven.md)

这次只细化吧台后四间工坊中的烘焙间。沿用已确认的 [四工坊 R01 整屋图](../../../../ConceptArt/NightRaven-Tavern/Workshop-Review/Workshops-R01.png)、原房体、木墙地板、楼梯、通道、窗光和工位朝向。R03 修正 R02 实机里过硬的倒角、材质和工位局部灯光。原始 [Workshops.blend](../../../SourceArt/NightRaven/Workshops.blend) 与两张旧预览关卡保留。其他工坊仍沿用 R01 的道具。

## 怎么看

| 想检查的内容 | 入口和操作 |
|---|---|
| UE 新旧原图 | [拱炉](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#play/EdgeBrick)、[案板](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#play/EdgeBoard)、[游戏距离](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#play/EdgeRoom) 直接对照 R02 与 R03。点「只看 R02」「只看 R03」或拖动分界线。展开实测剖面看桌沿的几何和法线 |
| Blender 对照 | [评审页](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#board/Compare) 拖动分界线，切换待加工、醒发和出炉。用左右方向键翻页，点图放大，Esc 收起 |
| 在房间里找 | [点选封口罐](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#board/Locate/Crock/Idle) 或 [看出炉的面包](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#board/Locate/Batard/Ready)。直接点图或选名称，金色亮边标出同一网格的可见实例。可切换三个工序并返回单件资料。定位工具只在评审页使用 |
| 每件物品的职责 | [物件图册](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#items/Kiln) 可按用途、名称、网格编号和复用情况查找。可下载 [CSV](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/Props.csv) |
| 旋转检查 | [砖窑](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#items/Kiln) 或 [柳编筐](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#items/Basket) → 旋转查看 3D 模型。拖动旋转，滚轮或双指缩放，双击复位。可切换材质、素模和线框，用下方箭头浏览筛选结果。已实例化的物品可点「对比」并排查看。陈列时统一朝向，沿用真实缩放与颜色。网页按源网格显示，独立布光。浏览器缺少 WebGL 2 时显示棚拍原图 |
| 独立模型 | 打开 [Bakery_Library.blend](../../../SourceArt/NightRaven/Bakery_Library.blend)。场景「01 · 独立物件」有 38 件带预览、用途与编号的物品。资产浏览器选「当前文件」。切到「02 · 整套陈列」后按小键盘 0 看棚拍相机，F12 渲染 |
| 真实房间 | 打开 [Bakery.blend](../../../SourceArt/NightRaven/Bakery.blend)。`07_Bakery` 看完整房间，`02_Kitchen` 与 R01 同机位，`01_Cellar` 看四工坊。选相机按 Ctrl + 小键盘 0 切换。两份工程都内嵌了图集和「上次渲染」，修改后要重新渲染 |
| 游戏操作 | 双击 [PlayNightRavenBakery.bat](../../../PlayNightRavenBakery.bat) 从烘焙间近景开始。F6 隐藏界面并看案板，左右方向键切换，Home 或 Esc 回到布置。回到布置后右键或 Esc 返回总览。可收回石磨、收回基础工位、封存和重建空房，按原有规则换房。练习入口使用独立目录 |
| 正常经营 | [PlayGuildFusion.bat](../../../PlayGuildFusion.bat) → 直接接手酒馆。H 看全楼，B 从吧台后下楼，J 进入布置，4 找烘焙。磨粉、揉面、放入发酵柜，隔夜后收取黑面包。正常入口沿用原存档 |
| 美术关卡 | UE 打开 [L_NightRavenBakery](../../../Content/Building/NightRaven/L_NightRavenBakery.umap) 查看静态陈列。实际游戏由 TideLane 加载并随经营状态更新。两者的灯光、相机和构建方式有差别 |

同一台本机的开发版可以从 Dev01 目录运行下列练习。参数用于美术比对，正式经营的工序由游戏决定。

```powershell
.\PlayNightRavenBakery.bat -CheckOnly
.\PlayNightRavenBakery.bat -NRBMacro
.\PlayNightRavenBakery.bat -NRBOriginal
.\PlayNightRavenBakery.bat -NRBProof
.\PlayNightRavenBakery.bat -NRBReady
```

[镜头定义](../../../Source/DevKit/Private/GuildTrial/NRBakeryView.inl) 仅接入烘焙练习。用 `-NRBMacro` 直接从案板开始。F6 可依次查看案板、砖窑正面、石磨、面包筐、擀面杖、炉砖、釉罐、布边木榫与抽屉，再按一次回到布置。特写保留游戏的灯、材质和 LOD 规则。正常经营的相机和输入不改。用 `-NRBOriginal` 加载四工坊最初的 R01，R02 的同机位图与导入读数单独存档。

## 这次如何复查倒角

- 先看正常距离的台面前缘，再放大确认接缝、轮廓和高光走向。上次的桌沿在 UE 里只有一层 1.4 cm 宽的平斜面，同一位置出现了 0° 与 45° 或 45° 与 90° 两套法线。转角处的亮度会跳变。
- 这次台面由五块板构成。前缘采用半径 5.2 cm 的五段圆弧，圆角切入平面的地方沿用平面法线，转角接球面。UE 的 LOD0 上测得 0°、18°、36°、54°、72°、90°。这些值是同一段横截面上的法线方向。小件和不同材料采用各自的圆角半径，保留铁片折线、磨槽和刀口这些有意的硬边。
- `inspect_source.py` 逐件查零面积几何、UV、反向法线和切线。导出使用逐角法线，非等比变换用逆转置矩阵。UE 保留导入法线，案板、炉体、磨盘和储物台使用高精度切线基。最后 `inspect_finish.py` 从 UE 的 `RENDER_DATA` 读取 LOD0，分别比对位置、方向和 UV 拆点的法线。抽查的 12 份资产共 6,028 个位置，法线方向最大偏差为 0.37021°，不能据此替代目视评审。参见 [R02 读数](../../../SourceArt/NightRaven/Bakery/R02-EdgeReport.json)、[R03 读数](../../../SourceArt/NightRaven/Bakery/EdgeReport.json) 与 [源网格检查](../../../SourceArt/NightRaven/Bakery/SurfaceReport.json)。
- 拱券保留独立楔形砖、砖缝、金属压边与麦穗铭牌，炉内用卷曲火舌和余烬。石磨保留 14 道磨沟，木台增加抽面、五金和榫头。统一图集表达石纹、釉面开片、木纹、撒粉、织纹和金属锤痕。工位只调两盏已有的灯，一盏从上方打出投影及接触阴影，另一盏在炉膛内补暖光。预览关卡和实际运行分别对齐这两盏灯。
- 评审依次看同机位整屋、特写、组装和拆除、昼夜工序及性能。单件棚拍、渲染缓冲抽查、玩法回归和用户认可各自单列。

## 本次示范的制作顺序

1. **确定表现方向。** 根据本次用户指示，分开记录造型、色彩、材料、照明、镜头和玩法的参考。新房间或改方向先生成一张能看到整屋模型、配色、光影和渲染效果的图，明确通过后再开始 Blender。本次直接承接已通过的 R01。
2. **先看整体。** 量房、走位、门口、相机高度和窗光先对齐。房间整体合适后再确定物件清单。R02 的 [道具设计图](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/Props-Reference.png) 由内置图像工具生成，附 [原提示词](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/Prompt-Props.txt)。该图供造型、用色和材质参考。图册里的独立物件、组合和整屋画面均由三维模型渲染。
3. **逐件制作。** 从磨粉、揉面、醒发、烘烤、出品和储藏的实际用途倒推物品。窑口的拱心石、桌面榫头、擀面杖轴套、割口、柳编绞边、织物褶皱和磨盘刻槽保留真实几何。木纹、积粉、织纹和印记由共用图集表达。在 [素模对照](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/index.html#board/StudioSplit) 中查看中性灰模和完成版。棚拍会为陈列单独摆放或缩放道具，房间中的位置和尺寸以房间文件为准。
4. **按用途复用。** 一件母型只保留一份网格。先试旋转、大小、釉色、烘烤色和配件组合。外形、动作或显示时机有实质差异时再拆分。五只封口罐共用一个模型，两个面包筐和出炉板共用两种面包里的相应原型。工序变化只切换台面上的对应物件。
5. **回到游戏核对。** 近景检查触地、穿插、尺度和主材质，总览检查轮廓、房间识别和动线。实际操作检查拆装、换位、工作状态、阴影、存档和界面。对照同机位的原版与细化版性能，记录机器、采样范围和局限。

后续同类任务沿用本机 `game-scene-art-direction` 技能，[技能副本](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/game-scene-art-direction.zip) 中含 `references/prop-production.md` 和可直接在 Blender 后台运行的 `scripts/audit_scene.py`。这套工序可跨主题使用，风格与房间定稿按各自任务确认。

## 美术编辑与经营边界

- 房间文件选中「00 · 工坊陈设」后修改对象的自定义属性。`Layout` 为 0 至 23，`Bench0` 控制烘焙台一组，`Device0` 控制石磨一组，`Batch` 为 0 待加工、1 醒发、2 四只面包待收。前排挂旗自动适配矮墙。旧房间的其他属性仍然可用。
- 玩家能分别安装、收回的是基础工位和石磨。工具、食材、炉火、装饰跟着所属工位。抽屉内腔、窑铲、带把陶罐等保留了独立模型，当前没有给每一件摆设增加独立菜单、动作、配方或额外碰撞。麦粒、面粉等陈设不反映即时库存。
- 在物件库内部，陈列的 64 次摆放与独立物件共享网格。进编辑模式改网格会影响关联的陈列件。对象的变换与物体颜色可分别调整。房间文件内同一 `Family` 也共享网格。**两份 .blend 独立打包**，编辑物件库不会跨文件改写房间。若需两处重建一致，改 `hearth.py`、`bench.py`、`mill.py`、`bread.py` 或 `larder.py` 后重建。手工改模时另存源稿，并将同编号网格替换进房间，再从房间导出。
- 追加物件时保留 `Swatch` UV、`Pigment` 与 `Finish` 角点属性和原点。用 Alt + D 创建关联副本。只换釉色或烤色时调对象颜色。重新导出前检查 `Family`、`Station`、所属锚点、显隐驱动和清单。共享关系检查会拒绝同编号多个网格。
- `game_export.py` 使用房间内的当前网格、锚点局部变换和颜色。静态清单 `Catalog.json` 由生成脚本写出，手工改几何、增删摆放、重定原点后也要同步更新尺寸、面数与摆放表。给新房间复用时从母件或可见网格入手，勿把整个烘焙台的投影网格直接搬到新布局。

### 从麦粒到成品

| 操作 | 游戏中的消耗和结果 | 画面中的对应物件 |
|---|---|---|
| 安装石磨 | 烘焙台和石磨同室配齐后，1 份小麦产出从 1 份面粉增至 2 份。收回石磨后恢复基础产量 | 支架、磨盘、铜斗、手摇柄、出粉槽、桶与面粉随整机一起收回。粮袋内的麦粒继续保留 |
| 揉面 | 消耗 1 份面粉，井水免费。完成后得到 1 份面团。已有面团、正在发酵或成品待收时不能重复揉面 | 待加工台面有面坯、擀面杖和撒粉。面坯代表可工作状态，精确库存看配方栏 |
| 放入发酵柜 | 消耗 1 份面团并进入夜间发酵。保留游戏原有按钮名称 | 醒发布罩与底盘出现，面坯隐藏。沿用已定房间，以台面状态提示发酵进程，未新增可摆放的柜体 |
| 次日收取 | 次日出现 4 份待领成品。取出后黑面包库存加 4，台面复原 | 出炉板上的 4 只面包和常驻筐共用同一种三刀麦包。只隐藏出炉板和本批面包 |

对应 [配方](../../../Source/DevKit/Private/GuildTrial/FusionDomain.h)、[设备增产](../../../Source/DevKit/Private/GuildTrial/CellarService.inl)、[动作与结算](../../../Source/DevKit/Private/GuildTrial/FusionMarket.inl)、[操作按钮](../../../Source/DevKit/Private/GuildTrial/FusionShopUI.inl) 和 [工序显隐](../../../Source/DevKit/Private/GuildTrial/NRBakery.inl)。[摆放记录](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/Placements.csv) 包含三种工序的原始位置、欧拉角 XYZ、缩放和线性 RGB 乘色。坐标以初始布局中的 Blender 米制空间为准，其他布局还要应用工位变换。关联物件列用于标记放置关系。

## 游戏端如何组织

| 层 | 实际内容 |
|---|---|
| 美术源 | 38 件独立模型，包含各工序共 90 次摆放，母件各计一次共 98,193 个三角面 |
| 实例 | 12 种重复模型共 64 次摆放，按设备和显隐拆成 15 组 ISM。每个实例用 3 个自定义数值控制颜色。相同的面包可在备餐篮里常驻，在出炉板上跟订单显隐 |
| 固定组合 | 其余 26 件按随动关系组合成 9 份静态网格。游戏可见资源共 21 份，全部带三个 LOD，每档一个材质分区。各可见资源各计一次，依次为 98,193、39,655、16,949 个三角面 |
| 投影 | 56 个随台移动、相对位置固定的小件共用一份只投影的网格，三档为 2,936、1,448、608 个三角面。它不写主画面或相机深度。石磨、开放架、工序件独立投影，脚垫关闭投影 |
| 材质 | 一个不透明材质 `M_NR_Bakery`，一张 2048 × 2048 的线性 BC7 图集 `T_NR_Bake`，分成 16 格。R 存明暗，G 存面粉和双色图案遮罩，BA 存切线法线 XY。UV0 采样图集，UV1、UV2 存基础颜色和自发光，UV3 存金属与粗糙度。局部遮蔽写入颜色。为减少首次进入房间时的低清贴图，这一张图集随资产一同完整加载，保留整条 mip 链。BC7 图像数据按格式估算约 5.33 MiB。未改变其他纹理和全局流送配置 |
| 编辑器与运行 | [资产目录](../../../Content/Building/HarborKit/NightRavenBakery) 保留 22 个网格、1 张贴图和 1 个材质。[源文件与导入记录](../../../SourceArt/NightRaven/Bakery) 保留 22 份 FBX、1 份 TGA 和报告。预览图内 20 个可见网格 Actor 承载 66 个变换，另有一份投影。美术摆件、游戏网格、Actor、组件与实际绘制调用各有不同统计范围 |

游戏加载逻辑在 [NRBakery.inl](../../../Source/DevKit/Private/GuildTrial/NRBakery.inl) 和 [NRBakeryLayout.inl](../../../Source/DevKit/Private/GuildTrial/NRBakeryLayout.inl)。沿用 `NightRaven.inl` 的房间变换，`FusionSet.inl` 的生产流程，`InnControl.inl` 接入练习近景。正常模式如果缺失可见网格，会在组装前保留原工位。练习专用批处理会先检查完整资源。

[物件表](NightRavenBakeryProps.md) 按工序列出所有物件统一用某档 LOD 时的几何量。屏幕中会同时出现多档，近中远的几何估算与 [整帧实测](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/Checks.md) 分开解读。旧版六件在 Blender 合计 63,962 个三角面，和新方案比较时须区分母件总数与实际摆放量。

## 从源文件复查与重建

在 Dev01 目录用 PowerShell。下列片段按顺序运行。指定本机 Blender 4.2 LTS，工作目录每次唯一。按需执行，日常验收可跳过重建。对应 [制作脚本](../../../Scripts/GuildTrial/NightRaven/Bakery)。

```powershell
$project = (Get-Location).Path
$bl = 'Z:\GZA_Software\blender-4.2.7-windows-x64\blender.exe'
$kit = Join-Path $project 'Scripts\GuildTrial\NightRaven\Bakery'
$src = Join-Path $project 'SourceArt\NightRaven'
$work = Join-Path $env:TEMP ('Bakery-' + [guid]::NewGuid().ToString('N'))
$build = Join-Path $work 'build'
$pack = Join-Path $work 'portable'
$audit = Join-Path $work 'audit'
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:PYTHONUTF8 = '1'
New-Item -ItemType Directory -Path $build,$pack,$audit | Out-Null
$headless = @('-b','--factory-startup','--disable-autoexec','-t','4')
Copy-Item -Path "$src\Bakery\*.json" -Destination $audit
& $bl @headless "$src\Bakery.blend" --python-exit-code 1 -P "$kit\measure.py" -- $audit
& $bl @headless "$src\Bakery.blend" --python-exit-code 1 -P "$kit\measure.py" -- $audit checkbasket
& $bl @headless "$src\Bakery_Library.blend" --python-exit-code 1 -P "$kit\measure.py" -- $audit library
& $bl @headless "$src\Bakery.blend" --python-exit-code 1 -P "$kit\inspect_source.py" -- $audit strict
```

复查成功可看到 `BAKERY_VERIFIED` 的 120 组组合、两条 `OVERLAPS []`、`BAKERY_LIBRARY 38` 和 `BAKERY_SOURCE 38`。前者覆盖 24 种布局各 5 组状态，穿插检查针对两筐面包。库中检查缩略图、图集打包和陈列件共用关系。

### 重新生成源稿、渲染、导出

```powershell
& $bl @headless "$src\Workshops.blend" --python-exit-code 1 -P "$kit\assemble.py" -- $build build
& $bl @headless "$build\Bakery.blend" --python-exit-code 1 -P "$kit\assemble.py" -- $build render 2048 40 Room Kitchen Proof Ready Cellar RoomProof RoomReady
& $bl @headless "$build\Bakery.blend" --python-exit-code 1 -P "$kit\measure.py" -- $build
& $bl @headless "$build\Bakery.blend" --python-exit-code 1 -P "$kit\project_props.py" -- $build 1024
& $bl @headless "$build\Bakery.blend" --python-exit-code 1 -P "$kit\game_export.py" -- $build
& $bl @headless --python-exit-code 1 -P "$kit\studio.py" -- $build 544 28 items
& $bl @headless --python-exit-code 1 -P "$kit\studio.py" -- $build 2048 40 Dressed Clay Oven Bench ProofTable ReadyTable Mill Tasting Glaze Store Bags library
& $bl @headless "$build\Bakery_Library.blend" --python-exit-code 1 -P "$kit\web_models.py" -- $build
& $bl @headless "$build\Bakery.blend" --python-exit-code 1 -P "$kit\present.py" -- $pack "$build\Room.png"
& $bl @headless "$build\Bakery_Library.blend" --python-exit-code 1 -P "$kit\present.py" -- $pack "$build\Dressed.png"
```

`project_props.py` 从房间的 07 号相机向实际几何体投射射线，保存 1024 × 576 的物件编号查找表 `where.js`。更换模型、相机或摆放时同步更新 `Room.png`、`RoomProof.png`、`RoomReady.png` 和查找表。当前相机可直接点到 38 种模型、90 次摆放里的 86 次，其余三只圆包和一只醒发底盘被前景完全遮住。

`web_models.py` 在独立物件场景导出 `models.js`，含实际三角面、角点法线、UV、着色属性与内嵌图集。查看器首次打开时加载，按操作重绘。换模型后同时更新 `catalog.py` 生成的 `data.js`、单件图与 `models.js`。网页使用中性展示光，几何来自 Blender 的原始精度。判定游戏内的光照、简化和颜色请用实机页。

检查每条命令的退出码和输出。`items` 会跳过已有缩略图，局部重渲可指定 `item=Kiln` 等编号。`present.py` 生成两份内嵌图集与预览的副本，不会直接覆盖交付文件。`game_export.py` 从房间里读取网格与放置数据，产出 `Engine.json`、`Shadow.json`、FBX 和布局包含文件。修改相对位置后必须同时重建布局和投影。如果只在已有文件里做手工编辑，省略从 `Workshops.blend` 重建的步骤，直接用含有最新手改的房间和配套清单导出。

### 只读核对 UE 导入结果和关卡

```powershell
$env:NRB_DIR = $audit
$editor = Join-Path $project 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$unrealArgs = @("$project\DevKit.uproject",'/Engine/Maps/Entry',
  "-ExecutePythonScript=$kit\check_editor.py",'-NRBCheck','-nullrhi',
  '-NoP4','-unattended','-NoSound','-NoSplash','-NoLiveCoding','-NoLoadStartupPackages',
  '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False',
  "-abslog=$work\Check.log")
& $editor @unrealArgs
if ($LASTEXITCODE -or !(Select-String -Path "$work\Check.log" -SimpleMatch 'NRB_CHECK_COMPLETE' -Quiet)) {
    throw "核对未完成，请查 $work\Check.log"
}
python "$kit\catalog.py" $audit "$work\catalog"
```

脚本逐项核对网格、LOD、材质、UV、包围盒、23 个重导入路径和关卡，然后在临时目录产生物件清单、摆放记录、网页数据与导入报告。`catalog.py` 将源文件摆放与 UE 导出逐件配对，核对可复用物件的位置、工位、尺寸和乘色。成功时有 `NRB_VERIFIED 21`、`source files=23 updated=0`、`NRB_MAP_OK actors=20 placements=66`、`NRB_COMPLETE RENDER_NORMALS 12` 和 `NRB_CHECK_COMPLETE`。单看编辑器退出码不足以证明 Python 脚本完成。

仅在有明确资产修改任务时使用写入开关。先保护已有资产和未提交改动，准备并比对新的数据，签出实际要改的文件。`import_bakery.py` 的 `-NRBImport` 会重新导入此套件，`-NRBHearthOnly` 只更新窑炉组合，`-NRBShadowOnly` 只更新投影，`-NRBMaterial` 重建材质和图集。确保 `NRB_DIR` 里有匹配的 FBX、TGA 和两份清单。`source_paths.py -NRBRelink` 只允许重定位到内容相同的源文件。`preview_bakery.py -NRBCreateMap` 仅用于目标还不存在时新建。`preview_bakery.py -NRBRefresh` 只允许在现有美术关卡里微调两组面包实例（移动不足 2 cm）和两盏烘焙灯。其他布局变化要单独检查、更新关卡并用 `-NRBCheck` 独立复查，不覆盖 R01。运行时代码变动需编译 DevKitEditor。

### 游戏验收

保存同一引擎、同一项目版本的既有 TideLane 启动日志，将其路径赋给 `$baseline`。脚本对照既有错误，额外错误仍判失败。每次测试按独立目录运行。录制游戏与统计帧开销要分开运行。

```powershell
$qa = Join-Path $work 'qa'
New-Item -ItemType Directory -Path $qa | Out-Null
python .\Scripts\GuildTrial\CheckFusion.py Workrooms WorkroomsCompact WorkroomsWide WorkshopTour Counter Resume3Layout --output $qa --baseline-log $baseline
python "$kit\review_states.py" --output $qa --baseline-log $baseline
python "$kit\capture_bakery.py" --output $qa
python "$kit\profile_bakery.py" --output $qa --trials 2 --frames 960
$gameRun = (Get-ChildItem -LiteralPath $qa -Directory -Filter 'GuildFusion-*').FullName
$artRun = (Get-ChildItem -LiteralPath $qa -Directory -Filter 'NRB-review-*').FullName
$profile = (Get-ChildItem -LiteralPath $qa -Directory -Filter 'NRB-profiles-*').FullName
python "$kit\verify_play.py" "$src\Bakery" $gameRun $artRun "$profile\Performance.json" "$work\verified"
```

`capture_bakery.py` 输出 11 张实机 PNG、按键回执及哈希，包含带 UI 的正常视角、9 个练习特写和 1 个与 R02 对齐的侧面视角。当前一组的 [CameraReport.json](../../../SourceArt/NightRaven/Bakery/CameraReport.json) 另存有 9 张 R02 历史原图的哈希。`BAKERY_PLAY_VERIFIED` 核对操作结果、正常经营的四次状态记录、R01 对照、两种练习预览和两轮交叉采样。逐项结果见 [PlayReport.json](../../../SourceArt/NightRaven/Bakery/PlayReport.json)，R02 同机读数见 [R02-Performance.json](../../../SourceArt/NightRaven/Bakery/R02-Performance.json)，本轮 R01 与 R03 对照见 [Performance.json](../../../SourceArt/NightRaven/Bakery/Performance.json)。开发模式的测试不包含打包发布、受控的空闲显卡基准或其他平台。

若需复现本次六项操作、三组工序对照和交叉采样的启动环境，在独立 PowerShell 窗口先运行 `${env:UE-CmdLineArgs} = '-AsyncTextureCompilation=0'`，再运行对应脚本，结束后关闭该窗口。该开关仅在这批子进程里同步编译纹理，规避本机并行工作负载下进入关卡之前偶发的纹理编译错误。两版测试用相同的选项。常规入口和全局配置均保持原样。同机采样与复测范围见[实测记录](../../../../ConceptArt/NightRaven-Tavern/Bakery-Props/Checks.md)。

