# Dev01 文档库 · 模拟经营

**2026-12-15**　沿用 UE 5.8 的 `DevKit.uproject`，玩法参考[《第四天灾》中的《方舟商埠》](https://github.com/GGGgza/TheFourthCalamity/blob/main/docs/GameDesign/README.md)。先看玩家怎样完成第一笔交易，再看一天结束后还能否维持经营。

## 从这里开始

| 你要判断什么 | 入口 |
| --- | --- |
| 当前方向、玩家选择、第一笔交易的验收例子 | [模拟经营开发基线](BuildMode/模拟经营开发基线.md) |
| 做到了哪一步，哪些只在设计或技术资料里出现过 | [模拟经营进度](BuildMode/模拟经营进度.md) |
| 属于哪个版本和功能，如何找到原始规则 | [贫民区 Demo 和 V1 制作计划](https://github.com/GGGgza/TheFourthCalamity/blob/main/docs/GameDesign/制作计划/README.md) · [模块短卡](https://github.com/GGGgza/TheFourthCalamity/blob/main/docs/AI/V1/START_HERE.md) |
| 建造模式、时间、库存、生产、NPC 和委托 | [BuildMode 总览](BuildMode/README.md) · [常用源码入口](06_AI协作与VibeCoding/常用源码入口.md) |
| 接手和交付任务 | [开发手册](MANUAL.md) · [AI 协作](06_AI协作与VibeCoding/README.md) · [任务交接模板](06_AI协作与VibeCoding/AI任务交接模板.md) |

## 按工作内容查资料

| 工作内容 | 入口 |
| --- | --- |
| 配置物品、配方、工坊和时钟 | [建造与生产配置](BuildMode/Guides/BuildingEconomy_Guide.md) · [技术说明](BuildMode/Technical/BuildingEconomy_Technical.md) |
| 配置角色、对话、需求和声望 | [NPC 配置](BuildMode/Guides/Smuggling_Guide.md) · [技术说明](BuildMode/Technical/Smuggling_Technical.md) |
| 查现有编辑器、交互、UI、存档与工程能力 | [配置与制作](03_策划配置与制作手册/README.md) · [系统索引](04_开发实现与系统文档/README.md) · [代码目录](04_开发实现与系统文档/系统/CodeCatalog.md) |
| 查场景制作和性能经验 | [渲染与性能](04_开发实现与系统文档/性能/README.md) · [材质和贴图工具](04_开发实现与系统文档/性能/UE58_VirtualTexture_And_VTC_Guide.md) · [雾效技术记录](Rendering/StylizedFog/GlobalFog.md) |
| 查工具、文档规范和工作区 | [开发工作流](Dev01_Workflow_Guide.md) · [文档规范](00_入口与规范/README.md) · [工程指南](../guide.md) |
| 查验收、变更和旧资料 | [记录导航](05_完成记录与任务看板/README.md) · [自动报告](90_自动生成报告/README.md) · [历史归档](99_归档/README.md) · [废弃资料](98_废弃/README.md) |

## 旧资料的适用范围

原《星骸降临》动作战斗、卡组、地牢及过往场景验收保留供查询。旧工作区可能仍能搜到名为“当前上下文”的战斗方案、旧版 P0、策划配置清单和项目排期。它们只说明当时的工作。新需求、当前任务和完成情况从上方的经营入口查询。参见[入口变更记录](00_入口与规范/路径迁移表.md)。
