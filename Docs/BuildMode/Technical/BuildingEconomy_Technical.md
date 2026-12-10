---
status: current
type: technical
owner: programming
updated: 2026-12-09
---

# Building Economy — Technical Reference

> **Scope:** building-mode maps (`AYogBuildGameMode`): Lua buildings, recipes / items, game clock and
> fast-forward, item backpack, ground items, building import / export ports, production.
> **Audience:** programmers, technical designers.
> **Companion docs:** [BuildingEconomy_Guide](../Guides/BuildingEconomy_Guide.md) (editor configuration),
> [BuildMode README](../README.md).
> **Last updated:** 2026-12-09

None of this touches combat maps: the rune grid (`UBackpackGridComponent`), `AYogGameMode` and
`IMC_YogPlayerBase` are unchanged. Everything below runs only where a build game mode / build player
controller / building actor is in use.

---

## 1. Architecture

```text
                    Project Settings > Yog (UYogSettings)
          ItemTable  RecipeTable  StartingStock  Time  Ground Items
               |          |             |          |        |
               v          v             |          v        |
      +--------------------------+      |   +---------------------+
      | UYogRecipeSubsystem (GI) |      |   | UYogGameClockSubsys |  started by
      | items + parsed recipes   |      |   | day / hour / timers |  AYogBuildGameMode::StartPlay
      +--------------------------+      |   | 1x..5x time scale   |
               ^      ^                 |   +---------------------+
               |      |                 |          ^  game-minute timers
               |      |                 v          |
               |   +------------------------------------+
               |   | AYogBuildPlayerController          |
               |   |  ItemBackpack (25x10 container) <--+---- seeded from StartingStock
               |   |  backpack screen / port screen     |
               |   +------------------------------------+
               |        ^ drag & drop          ^ overlap opens port screen
               |        |                      |
   +---------------------------------------------------------------+
   | AYogBuildingBase                (Lua module per class)        |
   |   ImportPortBox -> ImportStorage --+                          |
   |                                    v                          |
   |                       UYogProductionComponent  (recipe cycle) |
   |                                    |                          |
   |   ExportPortBox <- ExportStorage <-+                          |
   +---------------------------------------------------------------+
               |  overflow / demolish / drag-out
               v
      +-----------------------------+
      | UYogGroundItemSubsystem     |  items as data, 1 ISM per mesh,
      | distance-check auto pickup  |  collected into ItemBackpack
      +-----------------------------+
```

### Source layout

| Folder | Classes |
| --- | --- |
| `Source/DevKit/*/Building/` | `AYogBuildingBase`, `AYogBuildGrid`, `UYogBuildPlacementComponent`, `UYogBuildingDataAsset` |
| `Source/DevKit/*/Economy/` | `YogEconomyTypes.h` (rows, structs, parser), `UYogRecipeSubsystem`, `UYogProductionComponent` |
| `Source/DevKit/*/Inventory/` | `UYogItemContainerComponent`, `UYogItemBackpackComponent`, `UYogGroundItemSubsystem` |
| `Source/DevKit/*/Time/` | `UYogGameClockSubsystem` |
| `Source/DevKit/*/UI/` | `UYogItemSlotWidget` (+ `UYogItemDragOperation`), `UYogItemContainerWidget`, `UYogItemBackpackWidget`, `UYogBuildingPortWidget` |
| `Source/DevKit/*/Character/` | `AYogBuildPlayerController` |
| `Content/Script/Buildings/` | `BuildingBase.lua`, `Example_Pulse.lua` |
| `SourceData/Economy/` | `DT_Items.csv`, `DT_Recipes.csv` (seed / round-trip files) |

---

## 2. Lua buildings

`AYogBuildingBase` implements `IUnLuaInterface`. `GetModuleName` returns `LuaModule` trimmed, with any
`.lua` suffix removed.

| Rule | Reason |
| --- | --- |
| `LuaModule` is `EditDefaultsOnly` | UnLua resolves the module from the **CDO**; a per-instance value is ignored |
| Empty `LuaModule` = no binding | `FLuaEnv::TryBind` skips empty module names |
| Gameplay starts in `OnPlaced`, never `ReceiveBeginPlay` | The placement preview is the same class and is bound too |
| A Lua override of `OnPlaced` / `OnRemoved` replaces a Blueprint graph implementation | Use one or the other per class |

`BuildingBase.lua` turns the C++ events into `OnBuildingPlaced()` / `OnBuildingRemoved(Reason)` for
subclasses (`UnLua.Class("Buildings.BuildingBase")`) and provides:

| Helper | Does |
| --- | --- |
| `StartBuildingTimer(Minutes, Callback, bLoop)` | Game-clock timer, cleared automatically on removal |
| `ClearBuildingTimers()` | Clears all of the above |
| `GetProduction()` | The building's `UYogProductionComponent` or nil |
| `GetBackpack()` | `UYogItemBackpackComponent.GetPlayerBackpack(self)` |
| `Log(Message)` | On-screen print prefixed with the actor name |

### Building events

| Event | When | Notes |
| --- | --- | --- |
| `OnPlaced()` | Once, after the building is committed to the grid | Raised before production auto-start so script can change `DefaultRecipe` |
| `OnRemoved(EEndPlayReason)` | Once, when a placed building leaves play | Grid cells are still held at this point |

`NotifyPlaced` order: configure import filter → `OnPlaced` → `Production->HandleOwnerPlaced()` →
open ports for pawns already standing inside.

---

## 3. Items and recipes

### Tables

Both tables are `UDataTable`s assigned in **Project Settings > Yog > Economy** (`ItemTable`,
`RecipeTable`). Current assets: `/Game/Building/DT_YogItem`, `/Game/Building/DT_YogRecipe`.

**`FYogItemRow`** — row name = item id.

| Field | Type | Default | Notes |
| --- | --- | --- | --- |
| `DisplayName` | FText | — | UI name |
| `Category` | FName | — | Free label, not read by code |
| `Icon` | soft `UTexture2D` | — | Backpack cell icon; empty = name shown instead |
| `PickupMesh` | soft `UStaticMesh` | — | Ground mesh; empty = `DefaultPickupMesh`, then engine cube |
| `PickupScale` | float | 1.0 | Ground mesh scale |
| `MaxStack` | int32 | 99 | Per-cell cap in every container |
| `Notes` | FString | — | Designer notes |

**`FYogRecipeRow`** — row name = recipe id.

| Field | Type | Default | Notes |
| --- | --- | --- | --- |
| `DisplayName` | FText | — | |
| `Building` | FName | None | Must equal the owner's `BuildingId`; None = any production owner |
| `Inputs` / `Outputs` | FString | — | `"Item:Count; Item:Count"` — see parser below |
| `DurationMinutes` | float | 60 | **Game** minutes (1 day = 1440) |
| `MinDay` | int32 | 1 | First day a cycle may start |
| `StartHour` / `EndHour` | int32 | 0 / 24 | Start window; `Start > End` wraps midnight; equal or 0-24 = any |
| `Notes` | FString | — | |

Item lists are plain strings, not `TArray<FYogItemAmount>`, so a CSV cell stays readable in Excel
(UE exports struct arrays as `((Item=...,Count=...))`).

### Parser — `YogEconomy::ParseItemList`

| Input | Result |
| --- | --- |
| `Wood:2; Stone` | Wood x2, Stone x1 |
| `Wood:2, Wood:3` | Wood x5 (duplicates merged; `,` and `;` both separate) |
| `Wood:abc`, `Wood:0`, `Wood:1.5`, `:3` | Error |

Errors surface in two places: `FYogRecipeRow::OnPostDataImport` adds them to the **reimport dialog**;
`UYogRecipeSubsystem` **drops** a malformed row at load with a `LogYogEconomy` error. Recipe items that
are missing from the item table log a warning (only when an item table exists).

### `UYogRecipeSubsystem` (GameInstance subsystem)

Loads both tables once on `Initialize`; table edits apply on the next PIE (or `ReloadTables()`).

| Function | Notes |
| --- | --- |
| `GetRecipeSubsystem(WorldContext)` | Static accessor |
| `FindRecipe(Id, OutRecipe)` / C++ `FindRecipe(Id)` | Parsed `FYogRecipe` |
| `GetRecipesForBuilding(BuildingId)` | Matching recipes **plus** recipes with no `Building` |
| `FindItem`, `IsKnownItem`, `GetMaxStack` | `GetMaxStack` falls back to 99 for unknown items |

---

## 4. Game clock and fast-forward

`UYogGameClockSubsystem` (tickable world subsystem, game worlds only). Idle until `StartClock()`, which
`AYogBuildGameMode::StartPlay` calls — combat maps never count days.

| Setting (`UYogSettings`, Time) | Default |
| --- | --- |
| `DayLengthSeconds` | 300 (one game day at 1x) |
| `StartHour` | 6 |
| `MaxTimeScale` | 5 |

**Time scale only speeds up this clock.** Player movement, combat, animation and UE world timers run
at normal speed. Anything that should follow fast-forward must schedule through the clock.

| API | Notes |
| --- | --- |
| `GetGameClock(WorldContext)` | Static accessor |
| `StartClock`, `SetClockPaused`, `IsClockRunning`, `IsClockPaused` | |
| `SetTimeScale(1..Max)`, `StepTimeScale(+1/-1)`, `GetTimeScale` | Clamped, no wrap |
| `GetCurrentDay` (1-based), `GetDaysSurvived` (= day − 1), `GetHour`, `GetMinute`, `GetDayProgress`, `GetClockText` | |
| `SetGameTimer(Delegate, Minutes, bLoop)` → handle | Lua: `Clock:SetGameTimer({ self, self.Func }, 30, true)` |
| `ClearGameTimer`, `IsGameTimerActive`, `GetGameTimerRemaining` | |
| `DebugSkipMinutes(Minutes)` | Jumps ahead, firing everything on the way |
| Events | `OnDayStarted(Day)`, `OnHourChanged(Day, Hour)`, `OnTimeScaleChanged(Scale)`, `OnClockPaused(bPaused)` |

**Ordering guarantee:** each frame is advanced stop by stop (next hour boundary or next timer
deadline), so at 5x a timer due at 23:50 fires before the day event at 00:00, and a callback reading the
clock sees its own fire time. A looping timer's interval is clamped to ≥ 0.01 game minutes and a frame
is capped at 10 000 steps. Timers whose delegate target died are dropped on their next fire.

### Debug

| Command | Effect |
| --- | --- |
| `yog.Clock.Debug 1` | On-screen readout: day/time, state, speed, measured vs expected game-min/s, next timer; hourly log lines |
| `yog.Clock.Scale <n>` | Set speed |
| `yog.Clock.Pause [0\|1]` | Toggle / set pause |
| `yog.Clock.Skip <minutes>` | `60` = 1 hour, `1440` = 1 day |
| `yog.Clock.Status` | One log line |

Log category: `LogYogClock` (clock start, speed change, pause, each new day).

### Input

`AYogBuildPlayerController` binds two optional actions (Started): `Input_TimeScale` (Axis1D, sign =
direction) and `Input_ToggleClockPause`. Assets are not created yet; map them in `IMC_Build`.

---

## 5. Item containers

`UYogItemContainerComponent` is the shared grid: `Columns x Rows` cells, one stack per cell
(`FYogItemStack { Item, Count }`), capped by `MaxStack`.

| Property | Default | Notes |
| --- | --- | --- |
| `Columns` / `Rows` | 5 / 2 | `EditDefaultsOnly`; backpack overrides to 25 / 10 |
| `DisplayName` | — | Panel title |
| `bPlayerCanInsert` | true | False = player can only take out (export port) |
| `AllowedItems` | empty | Player insert whitelist; empty = any |
| `MaxDropDistance` | 400 cm | Clamp for drag-to-ground drops |

| Function | Behaviour |
| --- | --- |
| `AddItem(Item, Count)` → leftover | Tops up partial stacks, then fills empty cells |
| `AddItems(List, OutLeftover)` | Per-entry leftover |
| `RemoveItem` / `RemoveItems` | All or nothing; removes from the last cells first |
| `HasItems`, `GetCount`, `GetSpaceFor`, `CanFitAll`, `GetUsedSlotCount` | `CanFitAll` accounts for items competing for empty cells |
| `TransferSlot(From, FromSlot, To, ToSlot, Count)` | Player drag rules (below) |
| `MoveSlot(From, To, Count)` | `TransferSlot` within one container |
| `DropSlot(Slot, Count, Location, IgnoredPawn)` | Moves a stack to `UYogGroundItemSubsystem` |
| `DropSlotAtCursor(Slot, Count, Player)` | Cursor hit, clamped to `MaxDropDistance` from the player's pawn |
| Events | `OnSlotChanged(SlotIndex)`, `OnItemCountChanged(Item, NewTotal)` |

**`TransferSlot` rules** (`Count <= 0` = whole stack):

| Target cell | Result |
| --- | --- |
| Empty | Move |
| Same item | Merge up to `MaxStack`, remainder stays |
| Different item | Swap — only for a whole stack, and only if the source container accepts the target's item |
| Any, across containers | Refused when `!To->CanPlayerInsert(Item)` |

Code paths (production, pickups) call `AddItem` directly and are **not** subject to
`bPlayerCanInsert` / `AllowedItems`.

### `UYogItemBackpackComponent`

Subclass on `AYogBuildPlayerController` (component name `ItemBackpack`, 25 x 10). Seeds
`StartingStock` on `BeginPlay` when `bSeedStartingStock`. `GetPlayerBackpack(WorldContext)` finds it on
the first player controller, then its pawn, then its player state. Lives on the controller so it
survives pawn death.

---

## 6. Ground items

`UYogGroundItemSubsystem` (tickable world subsystem). **No actor per item.**

| Aspect | Implementation |
| --- | --- |
| Storage | `TMap<int32, FGroundItem>` + spatial hash (250 cm cells) |
| Rendering | One `UInstancedStaticMeshComponent` per mesh, all on one transient host actor; instances added / removed by `FPrimitiveInstanceId` |
| Placement | Trace down (WorldStatic only) to snap to floor; lifted by `-Bounds.Min.Z * Scale` so any pivot rests on the ground; random yaw |
| Pickup | Every 0.05 s, each player pawn scans its 3 x 3 cells: 2D distance ≤ `GroundItemPickupRadius`, height delta ≤ 200 cm |
| Delay | `GroundItemPickupDelay` after spawn |
| Dropper guard | `IgnoredUntilLeft` pawn cannot collect until it is out of radius (checked every pass, not only nearby) |
| Partial pickup | Leftover stays on the ground with the reduced count |

| API | Notes |
| --- | --- |
| `GetGroundItems(WorldContext)` | Static accessor |
| `DropItem(Item, Count, Location, IgnoredUntilLeft)` → id | 0 on failure |
| `RemoveGroundItem(Id)`, `GetGroundItemNum()` | |
| `OnGroundItemCollected(Item, Count, Collector)` | For SFX / VFX |
| `yog.GroundItems.Debug 1` | Radius circles + labels; green = collectable, orange = waiting |

There is no level-placed pickup actor. Items reach the ground through `DropItem` (code, Blueprint,
Lua), backpack drag-out, production overflow, or building demolition.

---

## 7. Building ports

Every `AYogBuildingBase` owns two trigger boxes and two containers:

| Component | Default | Collision |
| --- | --- | --- |
| `ImportPortBox` (green) | (-120, 0, 60), extent (40, 60, 60) | QueryOnly, WorldDynamic, overlap Pawn only |
| `ExportPortBox` (orange) | (120, 0, 60), extent (40, 60, 60) | same |
| `ImportStorage` | 5 x 2, DisplayName "Import" | — |
| `ExportStorage` | 5 x 2, DisplayName "Export", `bPlayerCanInsert = false` | — |

| Property | Default | Effect |
| --- | --- | --- |
| `bHasImportPort` / `bHasExportPort` | true | False disables the box and makes `GetPortStorage` return null |
| `bRestrictImportToRecipeInputs` | true | On placement, `ImportStorage.AllowedItems` = inputs of recipes whose `Building == BuildingId` (generic recipes excluded); left open if there are none |

Port boxes never fire on the placement preview (actor collision disabled) and ignore unplaced buildings.

```text
 pawn enters port box ──► AYogBuildingBase::OpenPortFor
                              └► AYogBuildPlayerController::OpenBuildingPort(Building, Port)
                                     skipped while build menu / backpack open or placing
                                     └► UYogBuildingPortWidget::ShowPort  (port panel + backpack panel)
 pawn leaves port box ──► CloseBuildingPort(Building, Port)
                              └► if still inside the other port box: open that one
 build menu / backpack / placement closes ──► ReopenPortUnderPawn
 building EndPlay ──► HandleBuildingRemoved closes the screen
```

The port screen does **not** block gameplay input — walking out is how it closes. Panels return
`Handled` on mouse down so clicks on the UI do not attack.

**Demolition** (`EndPlay` with `Destroyed`): production stops first (refunding the running cycle into
Import when `bRefundInputsOnRemove`), then both port storages spill onto the ground at their boxes.

---

## 8. Production

`UYogProductionComponent`, added per building Blueprint.

| Property | Default | Notes |
| --- | --- | --- |
| `DefaultRecipe` | None | Auto-starts on placement |
| `bRepeatDefaultRecipe` | true | |
| `RetryIntervalMinutes` | 30 | Game minutes, for time-based blocks |
| `bRefundInputsOnRemove` | true | |
| `OverflowDropRadius` | 150 cm | Fallback mode only |

**Containers used:**

| Side | Building with that port enabled | Otherwise |
| --- | --- | --- |
| Inputs | `ImportStorage` | Player backpack |
| Outputs | `ExportStorage` — cycle will not start unless `CanFitAll(Outputs)` | Player backpack, overflow dropped on the ground |

**Start checks, in order** → `EYogProductionResult`:

| Result | Cause | Self-healing? |
| --- | --- | --- |
| `Busy` | A cycle is running | — |
| `UnknownRecipe` | Not in the table (or dropped as malformed) | No — repeat stops |
| `NotPlaced` | Owner building not placed | No |
| `WrongBuilding` | `Recipe.Building` ≠ `BuildingId` | No |
| `DayLocked` | Day < `MinDay` | Retry timer |
| `OutsideHours` | Hour outside window | Retry timer |
| `MissingInputs` | Input container short | Retry on port change + timer |
| `OutputFull` | Export port cannot hold outputs | Retry on port change + timer |

A repeat cycle that cannot start broadcasts `OnProductionBlocked(RecipeId, Reason)` and waits; any
`OnSlotChanged` on either port triggers an immediate retry (guarded against the component's own input
removal). Inputs are consumed at cycle start, outputs delivered at cycle end. Cycle timing uses game
minutes, so fast-forward applies.

| API | |
| --- | --- |
| `StartRecipe(Id, bRepeat)`, `CanStartRecipe(Id)`, `StopProduction(bRefund)` | |
| `IsProducing`, `IsWaitingToRetry`, `GetActiveRecipeId`, `GetCycleProgress`, `GetCycleRemainingMinutes` | |
| `OnProductionStarted`, `OnProductionCompleted`, `OnProductionBlocked` | |

---

## 9. UI widgets

All three screens build a default layout in C++ when they have no widget tree, so they work without a
WBP. A WBP subclass may provide the `BindWidgetOptional` pieces instead.

| Class | Optional bindings | Used for |
| --- | --- | --- |
| `UYogItemSlotWidget` | `SizeBox`, `SlotBorder`, `IconImage`, `NameText`, `CountText` | One cell; drag source / target |
| `UYogItemContainerWidget` | `SlotGrid`, `TitleText`, `HintText` | Any container panel |
| `UYogItemBackpackWidget` | (inherits) | Full backpack screen; defaults to the player's backpack |
| `UYogBuildingPortWidget` | `PortPanel`, `BackpackPanel` | Port screen; `OnPortShown` BP event |

| Interaction | Handling |
| --- | --- |
| Drag | `DetectDragIfPressed` on LMB; Shift = half stack; `UYogItemDragOperation` carries source container, slot, count, player |
| Drop on a cell | `TransferSlot`, always returns handled (a refused move never throws the stack away) |
| Drop on panel background / port-screen backing | Handled, no-op |
| Drop where no widget accepts (`DragCancelled`) | `DropSlotAtCursor` → ground item |
| Re-open | `NativeConstruct` re-binds and calls `ResetInteractionState` on every cell (a cell under the cursor at close never got mouse-leave) |

### Controller wiring (`AYogBuildPlayerController`)

| Property | Default |
| --- | --- |
| `ItemBackpack` | Component, 25 x 10 |
| `Input_ToggleItemBackpack` | Assign `IA_ToggleItemBackpack` (mapped to Tab in `IMC_Build`) |
| `ItemBackpackWidgetClass` | `UYogItemBackpackWidget` |
| `BuildingPortWidgetClass` | `UYogBuildingPortWidget` |

When `Input_ToggleItemBackpack` is set, `SetupInputComponent` clears the inherited `Input_OpenBackpack`
before calling `Super`, so `Tab` (still mapped to `IA_OpenBackback` in the commandlet-owned
`IMC_YogPlayerBase`) opens only the item backpack on building maps. The backpack and build menu block
gameplay input; opening one closes the other and the port screen.

---

## 10. Known gaps

| Gap | Note |
| --- | --- |
| No save / load | Clock, backpack, ports and ground items reset on level change |
| No level-placed ground item marker | Use `DropItem` from a script for now |
| `IA_TimeScale` / `IA_ToggleClockPause` assets not created | Bindings exist on the controller |
| No floating label on ground items | Removed with the per-item actor |
| Single-player assumptions | `GetPlayerBackpack` and production fallback use the first player controller |
