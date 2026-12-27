# 魔王城场景美术基准

[鎏金内室](../../../SourceArt/MoonGallery/T_MG_A.png) · [石砌内厅](../../../SourceArt/MoonGallery/T_MG_B.png) · [Playtest Main](../../../PlaytestMain.bat) · 原版对照用 `PlaytestMain.bat -Branch Original01`

## 今后的房间

沿用这两张图的古堡结构、手绘感和光色关系。尖拱、束柱、石窗花决定轮廓。帷幔、肖像、旧金雕花与一两处生活痕迹交代房主。金饰集中在画框和线脚。外墙接深蓝色岩石与花藤，紫晶用作废墟里的局部亮点。

保持中央可走区域清楚。低矮隔墙划出房间，厚墙、门窗、挂画放在外沿。蓝色窗棂影斜落在石地上，烛光只打亮附近的石边和木雕，门槛的暖光指明入口。转镜头后，前景高墙和王座靠背要能让出视野。

装饰密度和破损程度分别控制。石砌房也可以保存完整。破损房要看得到错位的砖、断梁、石块断面和落地碎屑。修复后露出完整镶边地砖，通路随相邻房间状态打开。新房间可以换陈设与窗外景色，同一片夜空只留一轮月亮。

## UE 5.8 实现

TideLane 的 GameFlow01 和 GuildFusion 共用 [Flow01Castle.inl](../../../Source/DevKit/Private/GuildTrial/Flow01Castle.inl) 和 [Flow01Stage.h](../../../Source/DevKit/Private/GuildTrial/Flow01Stage.h)。场景运行时组装，地图文件不存放这些墙体。新增格子仍使用 400 厘米的中心轴心，局部 X 向右，Y 朝前景，Z 向上。装饰模型关闭碰撞，通行和选取由原有房间数据控制。

模型与材质在 `Content/Building/HarborKit/MoonGallery`。两个参考纹理仅在窗景和画心上按 UV 采样。其余部分使用几何、逐面颜色和材质明暗。UV0 指向纹理或程序化石面，UV1 与 UV2 存放颜色和自发光强度。材质的投影以场景根节点 (32000, 32000, 2800)、偏航 45° 为基准，挪动根节点时需一起更新。门后拱廊是透视浮雕，朝深处延伸的空间只供观看。

### 重建资产

现有资源可直接运行。若调整造型，在 Dev01 根目录用 Blender 4.2 的后台模式运行以下命令，临时 FBX 放在 Saved。导入会覆盖同名资源，重建前签出需要更新的文件并保留手工调整。

```powershell
$source = (Resolve-Path 'Scripts\GuildTrial\MoonGallery').Path
& blender -b --factory-startup --python-exit-code 2 -P "$source\export_castle.py" -- "$PWD\Saved\MoonGalleryFBX"
& '.\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\DevKit.uproject" -run=pythonscript "-script=$source\import_castle.py" -nullrhi -unattended -NoP4 -NoSound '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False'
```

仅重建材质可在导入进程中设置 `MOON_GALLERY_SHADER_ONLY=1`。需要重新导入两张来源图时设置 `MOON_GALLERY_REFRESH_ART=1`。出图后在原镜头核对月窗、肖像、修复前后、陷阱、旋转视角和王座，执行 `Scripts/GuildTrial/CheckFlow01.py Story` 和 `Scripts/GuildTrial/CheckFusion.py Defence`。
