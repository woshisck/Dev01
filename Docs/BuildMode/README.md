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
```

| Folder | Put here | File name |
| --- | --- | --- |
| `Guides/` | Anything a designer does in the editor or in data tables | `<System>_Guide.md` |
| `Technical/` | Architecture and API notes for programmers | `<System>_Technical.md` |

## Documents

| Topic | Guide | Technical |
| --- | --- | --- |
| Building economy — Lua buildings, items / recipes, game clock and fast-forward, item backpack, ground items, building ports, production | [BuildingEconomy_Guide](Guides/BuildingEconomy_Guide.md) | [BuildingEconomy_Technical](Technical/BuildingEconomy_Technical.md) |
| Smuggling — NPC conversations, faction reputation / NPC trust, demand lists, contraband | [Smuggling_Guide](Guides/Smuggling_Guide.md) | [Smuggling_Technical](Technical/Smuggling_Technical.md) |

Add a row here for every new document.
