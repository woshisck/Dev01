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
```

| Folder | Put here | File name |
| --- | --- | --- |
| `Guides/` | Anything a designer does in the editor or in data tables | `<System>_Guide.md` |
| `Technical/` | Architecture and API notes for programmers | `<System>_Technical.md` |
| `Plans/` | Milestone plans and roadmaps | `<Name>_Plan.md` |

## Documents

| Topic | Guide | Technical |
| --- | --- | --- |
| Building economy — Lua buildings, items / recipes, game clock and fast-forward, item backpack, ground items, building ports, production | [BuildingEconomy_Guide](Guides/BuildingEconomy_Guide.md) | [BuildingEconomy_Technical](Technical/BuildingEconomy_Technical.md) |
| Smuggling — NPC conversations, faction reputation / NPC trust, demand lists, contraband | [Smuggling_Guide](Guides/Smuggling_Guide.md) | [Smuggling_Technical](Technical/Smuggling_Technical.md) |
| Trading — trade component for any actor or character (it is the stock container), deal panel (their goods, your offer, your bag, confirm), ready-made station, trade as a conversation option | [Trade_Guide](Guides/Trade_Guide.md) | — |
| Gold currency — existing `UYogRunEconomySubsystem`, API, persistence, usage, relation to Credits | — | [GoldCurrency_Technical](Technical/GoldCurrency_Technical.md) |

| Plans | Plan |
| --- | --- |
| Ark Workshop V1 — milestones mapping the V1 gameplay design onto the building mode (P0, M0-M4), gap analysis, early decisions | [V1_UE_DevelopmentPlan](Plans/V1_UE_DevelopmentPlan.md) |
| Trading future work — AI-managed stock / prices / cash, stall, offering and quest-demand kinds, fees and haggling | [Trade_FuturePlan](Plans/Trade_FuturePlan.md) |

Add a row here for every new document.
