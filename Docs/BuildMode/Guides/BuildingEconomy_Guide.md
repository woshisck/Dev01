---
status: current
type: guide
owner: design
updated: 2026-12-09
---

# Building Economy — Configuration Guide

> **Scope:** building-mode maps: items, recipes, buildings (Lua, ports, production), game clock /
> fast-forward, item backpack, ground items.
> **Audience:** designers, technical designers.
> **Companion docs:** [BuildingEconomy_Technical](../Technical/BuildingEconomy_Technical.md) (code reference),
> [BuildMode README](../README.md).
> **Last updated:** 2026-12-09

> **Status:** the C++ for these systems has not been compiled yet. Expect a first build pass before
> any of the test steps below work.

---

## 1. Where things are configured

| What | Where |
| --- | --- |
| Item table, recipe table, starting stock | Project Settings > Yog > **Economy** |
| Default ground mesh, pickup radius / delay | Project Settings > Yog > **Economy \| Ground Items** |
| Day length, start hour, max speed | Project Settings > Yog > **Time** |
| Items | `/Game/Building/DT_YogItem` (row struct `YogItemRow`) |
| Recipes | `/Game/Building/DT_YogRecipe` (row struct `YogRecipeRow`) |
| CSV round-trip files | `SourceData/Economy/DT_Items.csv`, `DT_Recipes.csv` |
| Building behaviour | Building Blueprint (`AYogBuildingBase` subclass) + `Content/Script/Buildings/*.lua` |
| Backpack key | `IA_ToggleItemBackpack` → Tab in `/Game/Building/IMC_Build` |
| Backpack / port / clock inputs | Build player controller Blueprint (`AYogBuildPlayerController`) |

---

## 2. Items

Each row is one item. The **row name is the item id** used everywhere else (recipes, starting stock,
scripts) — it is case-sensitive in practice, keep it PascalCase with no spaces.

| Field | Default | Recommended | Notes |
| --- | --- | --- | --- |
| Row Name | — | `Wood`, `IronOre` | The id |
| `DisplayName` | — | `Wood` | Shown in UI |
| `Category` | — | `Raw`, `Material`, `Food` | Free label for sorting in Excel; code ignores it |
| `Icon` | empty | 128×128 texture | Empty = the cell shows the name instead |
| `PickupMesh` | empty | Small prop mesh, pivot anywhere | Empty = `DefaultPickupMesh`, then a small cube |
| `PickupScale` | 1.0 | 0.5–1.5 | Ground mesh scale |
| `MaxStack` | 99 | 99 for materials, 1–10 for tools | Per-cell cap in every container |
| `Notes` | — | | |

**Create an item in the editor:** open `DT_YogItem` → **Add** → rename the row → fill the fields → save.

---

## 3. Recipes

Each row is one recipe; row name = recipe id.

| Field | Default | Recommended | Notes |
| --- | --- | --- | --- |
| `DisplayName` | — | `Saw Plank` | |
| `Building` | None | Same text as the building's `BuildingId` | None = any building may run it |
| `Inputs` | empty | `Wood:2; Stone:1` | Empty = free (gatherers) |
| `Outputs` | — | `Plank:1` | |
| `DurationMinutes` | 60 | 30–240 | **Game** minutes; 1 day = 1440 = 5 real minutes at 1x |
| `MinDay` | 1 | | First day it may start |
| `StartHour` / `EndHour` | 0 / 24 | `6`/`18` = daytime, `20`/`4` = night | Start window only; a running cycle always finishes |
| `Notes` | — | | |

**Item list format:** `Item:Count` separated by `;` or `,`. `Wood` alone means 1. Repeated items add
up. Counts must be whole numbers ≥ 1. A bad row shows an error in the reimport dialog and is skipped at
runtime (`LogYogEconomy` in the Output Log).

Seed examples in `DT_Recipes.csv`:

| Id | Building | Inputs | Outputs | Minutes | Condition |
| --- | --- | --- | --- | --- | --- |
| GatherGas | GasExtractor | — | Gas:1 | 60 | |
| SawPlank | Sawmill | Wood:2 | Plank:1 | 30 | |
| SmeltIron | Smelter | IronOre:2; Coal:1 | IronIngot:1 | 120 | MinDay 2 |
| GrowFood | Farm | — | Food:2 | 180 | 6:00–18:00 |

---

## 4. CSV / Excel round trip

| Step | Action |
| --- | --- |
| Export | Right-click the DataTable → **Export as CSV** (or open the files in `SourceData/Economy/`) |
| Edit | Open in Excel. Keep the header row and the first column header `---` exactly as is |
| Save | **CSV UTF-8** (plain "CSV" in Excel corrupts Chinese text) |
| Import | Open the DataTable → **Reimport**, or drag the CSV onto the asset. Check the dialog for row errors |
| Apply | Changes are read at game start — restart PIE |

Asset references (`Icon`, `PickupMesh`) are written as paths, e.g.
`/Game/Props/SM_Log.SM_Log`. Leave the cell empty for none.

---

## 5. Buildings

Create a Blueprint from `AYogBuildingBase` (or an existing building BP) and set the class defaults:

| Field | Recommended | Notes |
| --- | --- | --- |
| `BuildingId` | `Sawmill` | Must match `Building` in recipes |
| `LuaModule` | `Buildings.Sawmill` | Dots = folders under `Content/Script/`; no `.lua` suffix; empty = no script |
| `bHasImportPort` / `bHasExportPort` | true | Turn off a port the building does not need (e.g. Import on a gatherer) |
| `bRestrictImportToRecipeInputs` | true | Import only accepts this building's recipe inputs |
| `ImportPortBox` / `ExportPortBox` | Move / resize in the viewport | Green = Import, orange = Export. Place them where the player can walk in |
| `ImportStorage` / `ExportStorage` → `Columns`, `Rows` | 5 × 2 | Storage size per port |

### Production

Add a **Yog Production** component to the Blueprint:

| Field | Default | Notes |
| --- | --- | --- |
| `DefaultRecipe` | None | Recipe id that starts when the building is placed |
| `bRepeatDefaultRecipe` | true | Loop forever |
| `RetryIntervalMinutes` | 30 | How often a waiting building re-checks time conditions |
| `bRefundInputsOnRemove` | true | Demolishing mid-cycle gives the inputs back |
| `OverflowDropRadius` | 150 | Only used without ports |

How a building with ports behaves:

```text
 player drops materials into Import ──► cycle starts (inputs consumed)
          ... DurationMinutes of game time (fast-forward applies) ...
 outputs placed into Export ──► player walks into Export box and drags them to the backpack
 Export full ──► building waits until the player empties it
```

Without ports (both turned off), inputs come from the player's backpack and outputs go straight into
it; what does not fit is dropped on the ground. Demolishing a building drops everything in its ports
on the ground.

### Lua script

Create `Content/Script/Buildings/<Name>.lua`:

```lua
local M = UnLua.Class("Buildings.BuildingBase")

function M:OnBuildingPlaced()
    self:Log("placed")
    self:StartBuildingTimer(60, function() self:Log("one game hour") end, true)
end

function M:OnBuildingRemoved(Reason)
end

return M
```

| Helper | Use |
| --- | --- |
| `self:StartBuildingTimer(Minutes, Fn, bLoop)` | Game-time timer; auto-cleared on removal |
| `self:GetProduction()` | Production component, e.g. `:StartRecipe("SawPlank", true)` |
| `self:GetBackpack()` | Player backpack, e.g. `:AddItem("Wood", 5)` |
| `self:Log(Text)` | On-screen print |

Do not start gameplay in `ReceiveBeginPlay` — the placement preview runs the same script. Use
`OnBuildingPlaced`. See `Example_Pulse.lua`.

---

## 6. Game clock and fast-forward

| Setting | Default | Notes |
| --- | --- | --- |
| `DayLengthSeconds` | 300 | One day at 1x |
| `StartHour` | 6 | Clock starts at day 1, 06:00 |
| `MaxTimeScale` | 5 | Highest speed |

Fast-forward (1x–5x) only speeds up the **game clock**: production, building timers, day / hour
events. The player, enemies and animations stay at normal speed.

| How | Command / input |
| --- | --- |
| Set speed | `yog.Clock.Scale 3` (console, `~`) |
| Pause / resume | `yog.Clock.Pause` |
| Skip ahead | `yog.Clock.Skip 60` (1 hour), `yog.Clock.Skip 1440` (1 day) |
| On-screen info | `yog.Clock.Debug 1` |
| Print status | `yog.Clock.Status` |
| Key binding | Create `IA_TimeScale` (Axis1D) / `IA_ToggleClockPause`, map them in `IMC_Build`, assign `Input_TimeScale` / `Input_ToggleClockPause` on the controller |

**Reading the debug display:** `measured` game-min/s should match `expected`
(1440 / `DayLengthSeconds` × speed = 4.8 × speed at defaults). A mismatch means a hitch or the clock
is paused.

---

## 7. Backpack and ground items

| Item | Setting |
| --- | --- |
| Size | 25 × 10, one stack per cell |
| Open / close | Tab (`IA_ToggleItemBackpack`, assigned to `Input_ToggleItemBackpack` on the controller) |
| Starting items | `StartingStock` in Project Settings (item id → count) |
| Move | Drag a cell; **Shift + drag** takes half |
| Drop on the ground | Drag a stack outside the window; lands under the cursor, at most 400 cm from the player |
| Pick up | Walk over it (`GroundItemPickupRadius` 100 cm, after `GroundItemPickupDelay` 0.4 s). A dropped stack waits until you step away and come back |
| Ground look | Item's `PickupMesh` / `PickupScale`; cheap instanced meshes, not actors |
| Debug | `yog.GroundItems.Debug 1` — green circle = collectable, orange = waiting |

Spawn ground items from Blueprint or Lua with **Get Ground Items → Drop Item** (item id, count,
location).

---

## 8. Testing checklist

| # | Steps | Expected |
| --- | --- | --- |
| 1 | PIE on a build map, `yog.Clock.Debug 1` | Day 1 06:00, time advancing |
| 2 | `yog.Clock.Scale 5` | Measured rate ≈ 24 game-min/s |
| 3 | Tab | 25 × 10 backpack with `StartingStock` |
| 4 | Drag a stack outside the window | Mesh appears on the ground; walk away and back → collected |
| 5 | Place a Sawmill (`DefaultRecipe = SawPlank`), walk into the green box | Port screen: Import panel + backpack |
| 6 | Drag `Wood` into Import, try dragging `Stone` | Wood accepted, Stone refused |
| 7 | Wait 30 game minutes (or `yog.Clock.Skip 30`) | `Plank` in Export; walk into the orange box and drag it out |
| 8 | Fill Export, keep feeding Wood | Building stops consuming until Export is emptied |
| 9 | Demolish the building | Port contents and any refund drop on the ground |
| 10 | Close and reopen the backpack with the cursor over a cell | No cell stays highlighted |

### Troubleshooting

| Symptom | Check |
| --- | --- |
| Recipe never starts | Output Log `LogYogEconomy`; `Building` matches `BuildingId`; `MinDay` / hours |
| Lua does nothing | `LuaModule` set on the **class defaults**, no `.lua`, no spaces; file path matches the dots |
| Tab opens the rune backpack | `Input_ToggleItemBackpack` not assigned on the controller BP |
| Port screen does not open | Building placed (not the preview); port enabled; backpack and build menu closed |
| Ground item invisible | `PickupMesh` path valid; check `yog.GroundItems.Debug 1` for its circle |
