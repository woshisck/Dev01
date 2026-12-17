# 模拟经营系统与通用技术索引

2026-12-15 更新 · [模拟经营开发基线](../../BuildMode/模拟经营开发基线.md) · [模拟经营进度](../../BuildMode/模拟经营进度.md)

## 从玩家行为追踪系统

- 放置工作设备、搬运物资、开始加工、推进时间时，查 [建筑经济](../../BuildMode/Technical/BuildingEconomy_Technical.md)。
- 与居民对话、接取需求、交货、检查关系变化时，查 [对话与委托](../../BuildMode/Technical/Smuggling_Technical.md)。
- 查类名和状态归属时，先读 [代码目录](CodeCatalog.md) 和 [系统依赖图](SystemDependencyMap.md)。CL197 资料描述的经营接口需与目标版本源码核对，本地旧版工程尚不能证明其可用。

## 可复用的工程资料

| 入口 | 在经营场景中重点检查 |
| --- | --- |
| [相机遮挡](Camera/CameraOcclusionFade_Guide.md) | 走近工作台、摊位和商行时能否看清交互对象 |
| [UI 管理](UI/UIManager_Guide.md) · [WBP 布局](UI/WBP_LayoutSpec_Standard.md) | 多面板焦点、关闭后的输入恢复、暂停策略 |
| [存档架构](Progression/SaveSubsystem_Architecture.md) | 睡醒后保存哪些经营状态，读档是否重复结算 |
| [材质制作](VFX/Material_Authoring_Guide.md) · [特效制作](VFX/VFX_CreationGuide.md) | 物件的可读性、运行状态与交互反馈 |
| [GM 命令](GMCommands_Guide.md) | 在目标版本核对调试指令，另行验证正常游玩路径 |

这些资料记录旧工程通用能力。旧版战斗、符文和关卡规则仅作历史参考。
