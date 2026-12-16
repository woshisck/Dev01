# 模拟经营系统依赖与历史架构

2026-12-15 更新 · [模拟经营开发基线](../../BuildMode/模拟经营开发基线.md) · [模拟经营进度](../../BuildMode/模拟经营进度.md) · [代码目录](CodeCatalog.md)

## BuildMode 资料中的数据流

下图依据 CL197 的 [建筑经济](../../BuildMode/Technical/BuildingEconomy_Technical.md) 与 [对话及委托](../../BuildMode/Technical/Smuggling_Technical.md) 文档。箭头表示数据或事件流向。本地旧版 UE 源码未核实这些运行链路，图中不含实现进度判断。

```mermaid
flowchart LR
    Tables["物品表与配方表"] --> Recipes["配方查询"]
    Recipes --> Work["建筑生产"]
    Mode["建造模式开局"] --> Clock["游戏时钟"]
    Clock -->|游戏分钟| Work
    Bag["玩家物资背包"] --> In["建筑进料容器"]
    In -->|开工扣料| Work
    Work -->|完工入库| Out["建筑出料容器"]
    Out -->|取货| Bag
    Clock -->|跨日| Jobs["NPC 需求单"]
    Talk["NPC 对话"] -->|接单与交付| Jobs
    Bag -->|交付扣货| Jobs
    Jobs -->|物品奖励| Bag
    Jobs -->|关系变化| Rep["声望与信任"]
    Rep -->|资格判断| Jobs
```

- **生产与搬运**　图示采用启用进出料口的路径。无端口时，资料描述了从背包取料、向背包交付和溢出落地的备用路径。
- **时间与状态**　时钟和对话随世界运行，声望、信任和需求进度由 GameInstance 子系统维护。对象跨场景存续不代表退出后能从磁盘恢复。
- **核验边界**　两份技术资料均列有存档缺口。对照目标版本检查时钟、物资、端口、地面物品、声望与需求单的读写。委托交货不能直接证明商行钱货交割或市场订单履约已完成。

---

## 原动作项目历史架构

2026-05-28 的原始记录依据头文件静态扫描和当时的调用链追踪。以下内容用于兼容性排查。卡组、教程导演和房间奖励不构成经营玩法的前置依赖。

## 历史 · 三层架构总览

```
╔══════════════════════════════════════════════════════════════════╗
║                   GAME INSTANCE 层（跨局全局）                    ║
║                                                                  ║
║  YogGameInstanceBase  ──────────────── 所有 Subsystem 宿主        ║
║  │                                                               ║
║  ├─ YogSaveSubsystem          存档读写唯一入口                    ║
║  │    └─ YogSaveGame          存档数据对象                        ║
║  │    └─ YogSettingsSave      全局设置存档                        ║
║  │                                                               ║
║  ├─ StoryEngineSubsystem      故事规则 / 事件 / 标志位             ║
║  │    └─ StoryEventManager    事件注册与触发                       ║
║  │    └─ StoryEncounterRuntimeSubsystem  遭遇图执行               ║
║  │                                                               ║
║  ├─ FirstRunTutorialDirectorSubsystem   教程导演（教程专属）       ║
║  │                                                               ║
║  ├─ UTutorialManager          弹窗/教程步骤管理                   ║
║  │                                                               ║
║  └─ YogMetaProgressionSubsystem  局外货币 / 升级节点 / 功能解锁   ║
║         └─ (持久化委托 SaveSubsystem)                            ║
╚══════════════════════════════════════════════════════════════════╝
                           │ 新局开始（关卡加载）
                           ▼
╔══════════════════════════════════════════════════════════════════╗
║                   WORLD / GAMEMODE 层（单局生命周期）             ║
║                                                                  ║
║  AYogGameMode                                                    ║
║  │  关卡流程：房间生成 → 刷怪 → 奖励发放 → 传送门                ║
║  │  读取 FStoryNextRoomPlan ◄── 导演写入                         ║
║  │                                                               ║
║  └─ YogWorldSubsystem         关卡流媒体加载 / LevelScript 管理  ║
╚══════════════════════════════════════════════════════════════════╝
                           │ Actor Spawn
                           ▼
╔══════════════════════════════════════════════════════════════════╗
║                   CHARACTER / COMPONENT 层（Actor 生命周期）      ║
║                                                                  ║
║  APlayerCharacterBase                                            ║
║  ├─ YogAbilitySystemComponent   能力激活枢纽                     ║
║  ├─ BuffFlowComponent           符文/Buff 执行引擎                ║
║  ├─ BackpackGridComponent       背包 + 热度                      ║
║  ├─ CombatDeckComponent         战斗卡组                         ║
║  ├─ PlayerActiveSkillComponent  主动技能                         ║
║  └─ SacrificeRuneComponent      献祭符文                         ║
║                                                                  ║
║  AEnemyCharacterBase                                             ║
║  ├─ YogAbilitySystemComponent                                    ║
║  └─ BuffFlowComponent                                            ║
╚══════════════════════════════════════════════════════════════════╝
```

---

## 历史 · 主要依赖方向（A → B 表示 A 调用 B）

### GameInstance 层内部

| 调用方 | 被调用方 | 说明 |
| --- | --- | --- |
| FirstRunTutorialDirectorSubsystem | StoryEngineSubsystem | 广播故事事件、执行 Action |
| FirstRunTutorialDirectorSubsystem | YogGameInstanceBase | 写入 PendingStoryNextRoomPlan |
| FirstRunTutorialDirectorSubsystem | YogSaveSubsystem | 标记教程完成 |
| FirstRunTutorialDirectorSubsystem | AYogGameMode | 调用 StartForcedSurvivalEncounter |
| StoryEventManager | UTutorialManager | 触发教程弹窗 |
| YogMetaProgressionSubsystem | YogSaveSubsystem | 持久化委托 |

### GameInstance → World

| 调用方 | 被调用方 | 说明 |
| --- | --- | --- |
| AYogGameMode | YogGameInstanceBase | 读取 PendingStoryNextRoomPlan、切关状态保存 |
| AYogGameMode | YogSaveSubsystem | Checkpoint 触发 |
| AYogGameMode | YogMetaProgressionSubsystem | 结算时广播 RunEnded |

### World → Character

| 调用方 | 被调用方 | 说明 |
| --- | --- | --- |
| AYogGameMode | APlayerCharacterBase | 死亡处理 |
| AYogGameMode | AEnemyCharacterBase | 注册表管理、击杀统计 |

### Component 内部

| 调用方 | 被调用方 | 说明 |
| --- | --- | --- |
| BuffFlowComponent | YogAbilitySystemComponent | 能力触发 |
| BackpackGridComponent | YogAbilitySystemComponent | 能力激活 |
| BackpackGridComponent | YogMetaProgressionSubsystem | 隐藏被动激活 |
| CombatDeckComponent | YogAbilitySystemComponent | 卡牌激活 |

---

## 历史 · 导演可调用的系统接口概览

> 原接口文档名为 `DirectorInterfaces.md`。

| 系统 | 已暴露给导演的调用点数量 | 文档 |
| --- | --- | --- |
| GameInstance（通过 GI） | 1（SetPendingStoryNextRoomPlan） | 本文 |
| AYogGameMode | 1（StartForcedSurvivalEncounter） | 待补：GameMode 接口文档 |
| StoryEngineSubsystem | 3（ExecuteAction / Broadcast / SetFlag） | `StoryEngine_Architecture.md`（旧文档） |
| YogMetaProgressionSubsystem | 1（UnlockFeature） | `MetaProgression_Architecture.md`（旧文档） |
| YogSaveSubsystem | 1（MarkFirstRunTutorialCompleted） | [SaveSubsystem_Architecture.md](Progression/SaveSubsystem_Architecture.md) |

---

## 历史 · 孤立系统（被依赖较少，需关注集成点）

| 系统 | 当前被依赖方 | 备注 |
| --- | --- | --- |
| YogWorldSubsystem | 仅 AYogGameMode | 关卡流媒体管理，无文档 |
| StoryEncounterRuntimeSubsystem | Story 系统内部 | 遭遇图执行，无文档 |
| YogInstanceSubSystem | 通用基类 | 容器级，职责不明确 |
