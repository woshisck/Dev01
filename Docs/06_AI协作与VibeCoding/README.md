---
status: current
type: guide
owner: ai
updated: 2026-12-15
---

# 《方舟商埠》AI 协作入口

继续在原 UE 5.8 工程 `Dev01/DevKit.uproject` 开发模拟经营游戏。初期聚焦贫民区，让玩家走到商行完成第一笔交易，再串起采购、加工、摆摊、缴费、就寝和次日经营。

## 接手任务

1. 读工程 [guide.md](../../guide.md) 和 [AGENTS.md](../../AGENTS.md)，核对[模拟经营开发基线](../BuildMode/模拟经营开发基线.md)与[进度](../BuildMode/模拟经营进度.md)。
2. 按用户本次目标，查[《第四天灾》main 制作计划](https://github.com/GGGgza/TheFourthCalamity/tree/main/docs/GameDesign/制作计划)和[模块短卡](https://github.com/GGGgza/TheFourthCalamity/blob/main/docs/AI/V1/START_HERE.md)，再查关联功能页。界面演示数字仅作示例。
3. 先看 [BuildMode](../BuildMode/README.md) 已记录的技术方案，再对照本地版本、实际地图、源码、配置和资产，确认能复用的部分。设计目标、工程记录和本机验证结果分开写。
4. 用[任务交接模板](AI任务交接模板.md)记录修改边界、验证结果和待办。旧战斗、卡组和房间方案仅供兼容排查与历史追溯。

## 操作指南

- 开工前查[引擎版本与项目依据](引擎版本与项目依据.md)、[修改边界与禁区](AI修改边界与禁区.md)。
- 实作时查[源码入口](常用源码入口.md)、[代码编写规范](AI代码编写规范.md)。
- 交接时查[测试与验证要求](测试与验证要求.md)、[文档引用规范](Obsidian引用与文档规范.md)。

