# 模拟经营代码与工程积累

2026-12-15 更新 · [模拟经营开发基线](../../BuildMode/模拟经营开发基线.md) · [模拟经营进度](../../BuildMode/模拟经营进度.md) · [系统依赖图](SystemDependencyMap.md)

## BuildMode 接口检索

下表整理自 CL197 的 [建筑经济](../../BuildMode/Technical/BuildingEconomy_Technical.md) 和 [对话与委托](../../BuildMode/Technical/Smuggling_Technical.md) 技术资料。本地 UE 源码版本较早，表中类名供查找目标版本使用。编译和运行状态以进度页中的实测记录为准。

| 玩家行为 | 资料中的入口 | 接入前核对 |
| --- | --- | --- |
| 放置设备、开始工作 | `AYogBuildGameMode`、`AYogBuildingBase` | 目标地图的模式，预览与实际放置的触发时机 |
| 快进、暂停、跨日 | `UYogGameClockSubsystem` | 游戏分钟计时、生产回调与日切的先后顺序 |
| 搬货、堆叠、拾取 | `UYogItemBackpackComponent`、`UYogItemContainerComponent`、`UYogGroundItemSubsystem` | 货物所在容器、容量限制、移动失败后的剩余数量 |
| 按配方加工 | `UYogRecipeSubsystem`、`UYogProductionComponent` | 配方来源、扣料时点、产出位置及中断退款 |
| 接取与交付委托 | `UYogConversationSubsystem`、`UYogDemandSubsystem`、`UYogReputationSubsystem` | 接单条件、扣货与发奖、过期和关系变化 |

## 原工程可评估的通用接口

以下路径相对 `Source/DevKit/Public/`。这里只记录本地可查到的接口，复用前需确认经营场景中的调用方。

- `Character/YogInteractable.h` 定义交互对象注册与优先级。检查摊位、设备和 NPC 重叠时的选择逻辑。
- `UI/YogUIManagerSubsystem.h` 定义面板层级、光标和输入策略。单独核对游戏时钟与界面暂停的关系。
- `SaveGame/YogSaveSubsystem.h` 提供槽位与存取接口。逐项核对经营数据的序列化范围，读档后复查库存和待结算事务。

## 历史目录的阅读范围

以下均为原动作项目记录。旧标签只描述记录当时的适用范围，不能据此认定功能已适配经营版本。尤其要区分符文背包与经营物资容器、战斗时间缩放与经营时钟。

---

## 历史 · 标签说明

| 标签 | 含义 |
|---|---|
| `#可复用` | 可以直接用于新角色/新武器/新场景 |
| `#DA配置` | 策划通过 DataAsset 配置，无需改代码 |
| `#蒙太奇驱动` | 通过拖放 AnimNotify 到蒙太奇时间轴激活 |
| `#Subsystem` | 全局单例，任何地方可访问 |
| `#GAS` | 基于 Gameplay Ability System |
| `#符文联动` | 支持符文/BuffFlow 扩展 |
| `#UI` | 纯 UI 组件 |

---

## 历史 · 战斗手感

### HitStopManager
`#Subsystem` `#可复用` `#蒙太奇驱动`  
**文件**：`AbilitySystem/HitStopManager.h/.cpp`  
**用途**：命中停顿（冻帧）+ 全局时间缩放（慢动作），走实时时钟，TimeDilation=0时仍正常运行。  
**接入**：攻击蒙太奇命中帧放 `AN Hit Stop`，配置 FrozenDuration / SlowDuration / SlowTimeDilation。  
**参考值**：轻攻 F=50ms；重攻 F=80ms/S=120ms@25%；暴击 F=60ms/S=150ms@20%

---

### ANS_AutoTarget
`#可复用` `#蒙太奇驱动` `#DA配置`  
**文件**：`Animation/ANS_AutoTarget.h/.cpp`  
**用途**：攻击区间内自动旋转角色朝向最近活着的敌人，支持锥角过滤和持续跟踪。  
**接入**：攻击蒙太奇挥击区间拖入 `ANS Auto Target`。  
**配置**：SearchRadius（默认 300）/ SearchHalfAngleDeg / bContinuousTracking

---

### ANS_PreAttackFlash
`#可复用` `#蒙太奇驱动`  
**文件**：`Animation/ANS_PreAttackFlash.h/.cpp`  
**用途**：敌人攻击前摇期间触发角色发红光（预警玩家），Begin=StartPreAttackFlash，End=StopPreAttackFlash。  
**接入**：敌人攻击蒙太奇**前摇帧**到命中帧，拖入 `ANS Pre Attack Flash`。  
**前提**：敌人 BP Details → CharacterFlashMaterial 已填入 Overlay 材质

---

### AN_HitStop
`#可复用` `#蒙太奇驱动`  
**文件**：`Animation/AN_HitStop.h/.cpp`  
**用途**：触发 HitStopManager 的冻帧 + 慢动作。  
**接入**：玩家攻击蒙太奇**命中帧**放置，填写参数。

---

### ANS_AttackRotate
`#可复用` `#蒙太奇驱动`  
**文件**：`Animation/ANS_AttackRotate.h/.cpp`  
**用途**：攻击区间内朝摇杆/移动方向持续旋转角色。  
**接入**：攻击蒙太奇挥击区间拖入。

---

## 历史 · 技能与能力

### SkillChargeComponent
`#可复用` `#DA配置` `#符文联动`  
**文件**：`Component/SkillChargeComponent.h/.cpp`  
**用途**：多段充能 + 冷却，替代 GAS 自带的单段 CD 系统。支持符文修改 CD。  
**接入**：挂在 Character 上，GA 的 CanActivateAbility 调 HasCharge()，ActivateAbility 调 ConsumeCharge()。  
**配置**：MaxCharge（最大充能次数）/ CooldownDuration（单次恢复时间）

---

### GA_PlayerDash
`#GAS` `#可复用`  
**文件**：`AbilitySystem/Abilities/GA_PlayerDash.h/.cpp`  
**用途**：玩家冲刺，含越障（台阶/坡度）、穿透敌人、无敌帧、根运动驱动。  
**调试**：控制台 `Dash.DebugTrace 1` 绘制扫描路径和命中信息。  
**配置**：DashMaxDistance / DashCapsuleRadius / DashMontageRootMotionLength

---

## 历史 · 背包 / 符文 / 热度

### BackpackGridComponent
`#可复用` `#DA配置` `#符文联动`  
**文件**：`Component/BackpackGridComponent.h/.cpp`  
**用途**：符文背包格管理、4 阶热度计算、激活区动态扩展、符文激活/升级（Lv.I/II/III）、Producer/Consumer 链路传导。  
**接入**：挂在 PlayerCharacterBase 上。  
**旧文档名**　`BackpackSystem_Technical.md`

---

### BuffFlow / FA 系统
`#可复用` `#DA配置` `#符文联动`  
**文件**：`BuffFlow/` 目录  
**用途**：所有 Buff/符文效果的可视化节点图（Flow Asset），无需 C++ 即可组合效果。  
**接入**：创建 FA（Flow Asset），连接 BFNode 节点，在 RuneDA 里引用 FA。  
**旧文档名**　`BuffFlow_ProgrammerGuide.md`

---

## 历史 · 武器系统

### WeaponSpawner / WeaponInstance / WeaponDefinition
`#可复用` `#DA配置`  
**文件**：`Weapon/WeaponSpawner.h/.cpp`、`Weapon/WeaponInstance.h/.cpp`  
**用途**：武器拾取交互、装备、热度发光联动、切关状态恢复。  
**配置**：DA_Weapon_Xxx（WeaponDefinition）填写武器属性。  
**旧文档名**　`WeaponSystem_Technical.md`

---

### 火绳枪 GA 套件
`#GAS` `#DA配置`  
**文件**：`AbilitySystem/Abilities/Musket/` 目录（6 个 GA）  
**GA 列表**：LightAttack / HeavyAttack / SprintAttack / Reload_Single / Reload_All / SprintReload  
**旧文档名**　`Musket_System_Guide.md`

---

## 历史 · 关卡 / 循环

### LevelFlow（LevelFlowAsset + LevelEventTrigger）
`#可复用` `#DA配置`  
**文件**：`LevelFlow/LevelFlowAsset.h/.cpp`、`LevelFlow/LevelEventTrigger.h/.cpp`  
**用途**：关卡内时间膨胀、延迟执行、引导弹窗按时间轴编排的可视化节点系统。  
**接入**：创建 DA_LevelEvent_Xxx，连节点，放 BP_LevelEventTrigger 在关卡中。  
**旧文档名**　`EditorSetup_LevelFlow_Tutorial_WeaponSpawner.md`

---

### TutorialManager
`#可复用` `#DA配置`  
**文件**：`Tutorial/TutorialManager.h/.cpp`  
**用途**：两段引导（武器拾取后 + 战斗后），存档记录已显示状态，配合 LevelFlow 节点触发。

---

### YogSaveSubsystem
`#Subsystem` `#可复用`  
**文件**：`Subsystem/YogSaveSubsystem.h/.cpp`  
**用途**：HP / 金币 / 背包符文跨关卡持久化存储和恢复。

---

## 历史 · 特效 / 视觉

### CharacterFlash（YogCharacterBase）
`#可复用`  
**文件**：`Character/YogCharacterBase.h/.cpp`  
**接口**：`StartHitFlash()`（受伤自动调）/ `StartPreAttackFlash()` / `StopPreAttackFlash()`  
**用途**：命中闪白（0.12s 线性淡出）+ 前摇闪红（sin 脉冲）。  
**前提**：角色 BP Details → CharacterFlashMaterial 填入含 FlashColor/FlashAlpha/Power 参数的 Overlay 材质

---

### 热度升阶发光（PlayerCharacterBase + WeaponInstance）
`#DA配置`  
**文件**：`Character/PlayerCharacterBase.h/.cpp`、`Weapon/WeaponInstance.h/.cpp`  
**用途**：热度 Phase1/2/3 触发玩家身体 + 武器发光，颜色从 DA_BackpackStyle 读取。

---

## 历史 · UI 组件

### GlassFrameWidget
`#UI` `#可复用` `#DA配置`  
**文件**：`UI/GlassFrameWidget.h/.cpp`  
**用途**：液态玻璃框，双层模糊 + SDF 圆角边框 + 底边炫彩。  
**文档**：[GlassFrame_Technical.md](UI/GlassFrame_Technical.md)

---

### AmmoCounter（WBP_AmmoCounter）
`#UI` `#GAS`  
**文件**：`UI/AmmoCounter.h/.cpp`  
**用途**：图标式横排弹药显示，监听 GAS Ammo Attribute 变化自动刷新。

---

### LootSelectionWidget
`#UI` `#可复用`  
**文件**：`UI/LootSelectionWidget.h/.cpp`  
**用途**：三选一符文奖励界面，结束后自动打开背包。

---

## 历史 · 相机

### YogCameraPawn
`#可复用` `#DA配置`  
**文件**：`Camera/YogCameraPawn.h/.cpp`  
**用途**：6 状态优先级相机（普通/冲刺/战斗/背包/引导/边界），前瞻跟随，多边形边界约束，无 LookAhead。  
**文档**：[Camera_Design.md](Camera/Camera_Design.md)
