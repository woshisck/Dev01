---
status: current
type: index
owner: programming
updated: 2026-12-09
---

# BuildMode Docs

> **Scope:** the grid-building game mode — buildings, economy, time, inventory.
> **Audience:** designers, programmers.
> **Last updated:** 2026-12-09

All documentation for the building gameplay lives here, separate from the older numbered `Docs/`
folders (combat roguelike).

## Layout

```text
Docs/BuildMode/
  README.md        this index
  Guides/          editor how-tos: what to configure, fields, examples, test steps
  Technical/       code reference: classes, data flow, APIs, known gaps
  Plans/           milestone and development plans
  Journey/         dated records of what was built and why
```

| Folder | Put here | File name |
| --- | --- | --- |
| `Guides/` | Anything a designer does in the editor or in data tables | `<System>_Guide.md` |
| `Technical/` | Architecture and API notes for programmers | `<System>_Technical.md` |
| `Plans/` | Milestone plans and roadmaps | `<Name>_Plan.md` |
| `Journey/` | Records of a span of commits: what each contained, decisions, follow-ups | `<Name>_Journey_<from>_to_<to>.md` |

## Documents

| Topic | Guide | Technical |
| --- | --- | --- |
| Building economy — Lua buildings, items / recipes, game clock and fast-forward, item backpack, ground items, building ports, production | [BuildingEconomy_Guide](Guides/BuildingEconomy_Guide.md) | [BuildingEconomy_Technical](Technical/BuildingEconomy_Technical.md) |
| Smuggling — NPC conversations, faction reputation / NPC trust, demand lists, contraband | [Smuggling_Guide](Guides/Smuggling_Guide.md) | [Smuggling_Technical](Technical/Smuggling_Technical.md) |
| Trading — trade component for any actor or character (it is the stock container), two-offer deal panel (your offer and their offer, each with items and Gold, confirm when your total is at least theirs), ready-made station, trade as a conversation option | [Trade_Guide](Guides/Trade_Guide.md) | — |
| Gold currency — existing `UYogRunEconomySubsystem`, API, persistence, usage, relation to Credits | — | [GoldCurrency_Technical](Technical/GoldCurrency_Technical.md) |

| Plans | Plan |
| --- | --- |
| Ark Workshop V1 — milestones mapping the V1 gameplay design onto the building mode (P0, M0-M4), gap analysis, early decisions | [V1_UE_DevelopmentPlan](Plans/V1_UE_DevelopmentPlan.md) |
| V1 module cases — a short case (player scenario, rules, done-when, packages, current UE state) for each of the 26 V1 modules, plus build order | [V1_ModuleCases](Plans/V1_ModuleCases.md) |
| Trading future work — AI-managed stock / prices / cash, stall, offering and quest-demand kinds, fees and haggling | [Trade_FuturePlan](Plans/Trade_FuturePlan.md) |

| Journey | Record |
| --- | --- |
| 2026-12-11 to 12-16 — the base building mode, fishing, trading: what each of the three commits contained, decisions, housekeeping, a by-topic regrouping | [BuildMode_Journey_2026-12-11_to_12-16](Journey/BuildMode_Journey_2026-12-11_to_12-16.md) |
| 2026-12-08 to 12-16 — V1 design requirements vs the UE project: 26-module status (done / partial / missing), work-package view, built-but-out-of-design work, build order, open decisions | [V1_Progress_Journey_2026-12-08_to_12-16](Journey/V1_Progress_Journey_2026-12-08_to_12-16.md) |

Add a row here for every new document.
