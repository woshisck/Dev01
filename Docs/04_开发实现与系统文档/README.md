---
status: current
type: guide
owner: engineering
updated: 2026-12-15
---

# 《方舟商埠》开发实现与系统文档

在原 Dev01 工程中开发模拟经营玩法。先查 [模拟经营开发基线](../BuildMode/模拟经营开发基线.md) 确定业务规则，再查 [模拟经营进度](../BuildMode/模拟经营进度.md) 区分计划、已实现和已验证内容。

## 开发入口

| 需要确认 | 入口 |
| --- | --- |
| 建造、配方、物资流转和游戏时钟 | [建筑经济技术说明](../BuildMode/Technical/BuildingEconomy_Technical.md) |
| NPC 对话、需求、交付和关系变化 | [对话与委托技术说明](../BuildMode/Technical/Smuggling_Technical.md) |
| 哪些模块可复用、如何追踪数据 | [系统索引](系统/README.md) · [代码目录](系统/CodeCatalog.md) · [依赖图](系统/SystemDependencyMap.md) |
| 编码、资源和性能要求 | [编码规范](编码规范/) · [GameplayTag 规范](标签/) · [性能文档](性能/) |

CL197 的 BuildMode 资料与本地旧版 UE 源码有版本差异。实现前核实目标版本的类、配置、地图和运行路径。旧战斗系统文档只用于追溯既有行为和兼容性。

## 新资料放在哪里

经营系统的实现说明放在 `Docs/BuildMode/Technical/`，配置步骤放在 `Docs/BuildMode/Guides/`，由 [BuildMode 索引](../BuildMode/README.md) 统一导航。跨版本通用技术保留在本目录。验收证据和待办更新到经营进度页。
