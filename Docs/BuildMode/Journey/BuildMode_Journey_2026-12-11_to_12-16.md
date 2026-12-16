---
status: current
type: journey
owner: programming
updated: 2026-12-16
---

# Build Mode Journey — 2026-12-11 to 2026-12-16

> **Scope:** the three commits `30a658a5` .. `1e8bde91` on `main`: what each one contained, grouped by topic, plus what happened after them.
> **Audience:** programmers, designers, anyone catching up on how the building mode got here.
> **Companion docs:** [BuildMode README](../README.md), [BuildingEconomy_Technical](../Technical/BuildingEconomy_Technical.md),
> [Smuggling_Technical](../Technical/Smuggling_Technical.md), [Trade_Guide](../Guides/Trade_Guide.md), [V1 plan](../Plans/V1_UE_DevelopmentPlan.md).
> **Last updated:** 2026-12-16

History was not rewritten: this file only reorganises the record. All three commits are by `woshisck`.

## At a glance

| Commit | Date | Message | Files | Lines | What it really was |
| --- | --- | --- | --- | --- | --- |
| `30a658a5` | 2026-12-11 | add stuff and code base | 162 | +20,686 / -4 | The whole building mode lands: grid building, economy, inventory, smuggling, minigames, Ark maps, water plugin, localization |
| `5133d76d` | 2026-12-12 | update fishing and lake state | 38 | +2,172 | Fishing system, four fish models, the lake in `BuildTest` |
| `1e8bde91` | 2026-12-16 | update trading system | 60 | +2,713 / -155 | Trade system and docs, fishing loot moved to Lua, old prototype assets removed |

```text
2026-12-11  30a658a5  building mode + economy + smuggling + Ark + water   (the base)
     |
2026-12-12  5133d76d  fishing + fish assets + lake
     |
2026-12-16  1e8bde91  trading + docs + fishing loot to Lua + cleanup
     |
 (uncommitted)        trade panel redesigned as two offers (see "After the range")
```

## 1. `30a658a5` — the base (2026-12-11)

The commit message undersells it: this is the first commit of the grid-building game mode. No building, economy or
inventory code exists in the commit before it (`61dfd109`).

| Area | What was added | Key files |
| --- | --- | --- |
| Grid building | Mouse placement on a grid, build menu, building base class, data assets, build game mode and player controller | `Building/YogBuildGrid`, `YogBuildPlacementComponent`, `YogBuildingBase`, `YogBuildingDataAsset`, `GameModes/YogBuildGameMode`, `UI/YogBuildMenuWidget` |
| Economy | Item and recipe tables, production component, buildings' input/output ports | `Economy/YogEconomyTypes`, `YogProductionComponent`, `YogRecipeSubsystem`, `UI/YogBuildingPortWidget`, `SourceData/Economy/DT_Items.csv`, `DT_Recipes.csv` |
| Inventory | Grid item containers, the 25 x 10 item backpack, ground items, slot widgets | `Inventory/YogItemContainerComponent`, `YogItemBackpackComponent`, `YogGroundItemSubsystem`, `UI/YogItemContainerWidget`, `YogItemSlotWidget`, `YogItemBackpackWidget` |
| Time | Game clock with fast-forward | `Time/YogGameClockSubsystem` |
| Lua buildings | Buildings scripted in Lua | `Content/Script/Buildings/BuildingBase.lua`, `Example_Pulse.lua` |
| Smuggling | NPC conversations, faction reputation, demand lists, contraband rules, NPC character, demand board and conversation widgets | `Smuggling/*` (7 classes), `UI/YogConversationWidget`, `YogDemandBoardWidget`, `SourceData/Smuggling/DT_*.csv` (demands, dialogue, factions, NPCs), `Config/Tags/SmugglingTag.ini` |
| Minigames | A minigame base widget with Tetris and Jewel Crash variants; a kitchen minigame widget Blueprint | `UI/YogMinigameWidget`, `YogTetrisMinigameWidget`, `YogJewelCrashMinigameWidget`, `Content/Building/UI/WBP_Minigame_Kitchen` |
| Ark cruiser map | `lvl_Ark_Main` plus one level per room and per deck spine (Bridge, CrewQuarters, Hangar, Cargo, Engine, MedBay, two Spines) | `Content/Building/Map/**` |
| NPC Blueprints | A base NPC and three characters | `Content/Building/NPC/BP_NPC_Base`, `_Hale`, `_Mara`, `_Vex` |
| Water plugin | `SantiagoWater`: an ocean simulation module, a water volume, materials, shaders, PCG, tooling and two design docs | `Plugins/SantiagoWater/**` (26 files) |
| Localization | Gather/export/import config and generated `en` and `zh-Hans` `.po` / archives | `Config/Localization/*`, `Content/Localization/Game/**` |
| Docs | The first BuildMode docs: README, economy and smuggling guides and technical notes | `Docs/BuildMode/**` (5 files) |
| Config | Editor, engine and game ini changes; `DevKit.uproject` plugin entry | `Config/Default*.ini`, `DevKit.uproject` |

Composition: 61 C++ files, 40 files under `Content/Building`, 26 in the water plugin, 9 new + 3 modified config files,
7 localization files, 6 data tables, 5 docs, 2 Lua scripts.

## 2. `5133d76d` — fishing and the lake (2026-12-12)

| Area | What was added | Key files |
| --- | --- | --- |
| Fishing logic | Hold the left button over water to cast, wait for a bite, react to catch. The component is added to the player the first time they enter a shore zone, and claims the primary action only while the cursor is over valid water in reach | `Fishing/YogFishingComponent` (601 lines), `YogFishableWater`, `YogFishingTypes` |
| Fishing visuals | Procedural rod, line and float; a HUD with hint, cursor ring, status and toasts | `Fishing/YogFishingRig`, `UI/YogFishingHudWidget` |
| Settings | Rod, line, float meshes, socket, lengths and the like in Project Settings > Yog | `System/YogSettings.h` (+84), `YogPlayerControllerBase` (primary action handler hook), `DevKit.Build.cs` |
| Data | A fishing loot table (later replaced, see below) and four fish items | `SourceData/Fishing/DT_FishingLoot.csv`, `DT_Items.csv` (+4) |
| Fish assets | Carp, Minnow, Salmon, Tuna: a static mesh each plus color / normal / ORM textures and materials (named `tripo_material_*`, so likely generated) | `Content/Building/Fish/**` (20 files) |
| Level | The lake added to the test map (`BuildTest.umap` grew from 76 KB to 122 KB) | `Content/Building/BuildTest.umap` |

## 3. `1e8bde91` — trading, loot to Lua, cleanup (2026-12-16)

| Area | What changed | Key files |
| --- | --- | --- |
| Trade system | A trade component that is itself the trader's stock container, a ready-made station, shared types, and the first deal panel (order from stock, send items from the bag, settle the Gold difference on Confirm) | `Trade/YogTradeComponent`, `YogTradeStation`, `YogTradeTypes`, `UI/YogTradeWidget`, `Content/Building/BP_TradeMachine` |
| Trade integration | A Trade answer is added to NPC conversations; gold debug console commands (`Yog_AddGold` and friends) on the run economy; container and backpack widget touch-ups; `GetItemIdsByCategory` on the recipe subsystem (the fishing Lua uses it) | `Smuggling/YogConversationSubsystem` (+67), `System/YogRunEconomySubsystem` (+67), `Inventory/YogItemContainerComponent`, `UI/YogItemBackpackWidget` (+82), `Economy/YogRecipeSubsystem` |
| Fishing loot to Lua | The loot DataTable (`FYogFishingLootRow`, `YogFishingTypes.cpp`, `DT_FishingLoot.csv`) was removed. The water now binds a Lua module (`LuaModule = "Fishing.Default"`) that builds the pool from items with `Category = Fish`, with per-item weight, count and roughness limits | `Content/Script/Fishing/Default.lua`, `Fishing/YogFishableWater` |
| Item table | Rewritten (34 lines changed) | `SourceData/Economy/DT_Items.csv`, `Content/Building/DT_YogItem.uasset` |
| Docs | Trade guide and future plan, V1 development plan, gold currency technical note, README rows, and the Feishu-linked game design index | `Docs/BuildMode/**` (5 files), `Docs/GameDesign.md` |
| Cleanup | Removed 13 old `Content/Blueprints` assets (animation modifiers, a JigSaw inventory prototype, one gameplay effect) and 3 auto-generated IK / retarget assets | `Content/Blueprints/**`, `Content/IK_AutoGenerated*`, `Content/RTG_AutoGenerated` |
| Incidental | `.modules` files of four plugins and one weapon data asset changed along the way | see "Housekeeping" |

## Decisions along the way

| Decision | Where it shows | Why |
| --- | --- | --- |
| The game is now the grid-building mode; combat code stays but is not the focus | 30a658a5 | The 2026-12-08 pivot: menu and mouse placement, Lua buildings, recipe CSV economy |
| Buildings, fishing loot and (planned) quest demand are scripted or data-driven, not hard-coded | Lua buildings, `Fishing/Default.lua` | Designers can add a fish by adding an item row; nothing in C++ changes |
| Trade does not depend on prices or an `Offers` list | 1e8bde91 | The trade option is shown whenever trading is enabled; what a deal means is left to the data |
| The trade component is the stock container | 1e8bde91 | One component per trader, so a stall, a character or a shrine use the same mechanism |
| AI that adjusts stock, prices and cash is a future plan | `Plans/Trade_FuturePlan.md` | Not built yet on purpose |
| Docs for the building mode live in `Docs/BuildMode/`, not the old numbered folders | README | Keeps the combat-roguelike docs separate |

## After the range (not committed yet)

| Change | State |
| --- | --- |
| Trade panel and logic redesigned as **two offers**: items plus Gold on both sides, valued in Gold; the deal passes when `YourTotal >= TheirTotal` and both offers fit. Layout follows `当面交易.html` | Edited in the working tree: `YogTradeComponent`, `YogTradeTypes`, `YogTradeWidget`, `Trade_Guide.md`. Compile fix applied; not play-tested |
| `当面交易.html` (in the TheFourthCalamity repo) rewritten to the same two-grid design | Done, in that repo |
| `TradeLayout.png` (the reference picture) | Untracked at the repo root |

## Housekeeping worth doing

| Item | Note |
| --- | --- |
| Commit messages | The three messages say little. Suggested regrouping below |
| Large binaries | The four fish static meshes are 41 to 44 MiB each (about 168 MiB together) and the textures add about 37 MB. Consider Git LFS for `Content/**/*.uasset` and `.umap` |
| Build artifacts | `Plugins/*/Binaries/Win64/UnrealEditor.modules` changed in 1e8bde91. These are generated; consider ignoring `Plugins/*/Binaries` |
| Generated assets | `Content/IK_AutoGenerated*` and `RTG_AutoGenerated` were removed here. Their names say they are tool output, so check whether the editor recreates them |
| Docs index | `Docs/INDEX.md` does not mention `Docs/BuildMode/`; the folder is only reachable through its own README |

### If the range were arranged by topic

A suggested split (nothing has been rewritten; this is for future commits or a deliberate history cleanup):

| # | Proposed commit | Contents |
| --- | --- | --- |
| 1 | `Add grid building mode, economy and item inventory` | Building, Economy, Inventory, Time, Lua buildings, `DT_Items` / `DT_Recipes`, Build menu and port widgets |
| 2 | `Add smuggling: conversations, reputation, demands` | `Smuggling/*`, conversation and demand widgets, smuggling CSVs, tag ini, NPC Blueprints |
| 3 | `Add minigame widgets` | Minigame base, Tetris, Jewel Crash, kitchen WBP |
| 4 | `Add Ark cruiser maps` | `lvl_Ark_Main` and the room / spine levels |
| 5 | `Add SantiagoWater plugin` | `Plugins/SantiagoWater/**` |
| 6 | `Add localization setup (en, zh-Hans)` | `Config/Localization/*`, `Content/Localization/**` |
| 7 | `Add fishing system` | Fishing C++, HUD, settings, controller hook |
| 8 | `Add fish assets and lake` | `Content/Building/Fish/**`, `BuildTest.umap` |
| 9 | `Add trade system` | `Trade/*`, `YogTradeWidget`, conversation and gold integration, `BP_TradeMachine` |
| 10 | `Move fishing loot to Lua` | `Fishing/Default.lua`, removal of the loot row and CSV |
| 11 | `Remove unused prototype assets` | `Content/Blueprints/**`, IK / RTG auto-generated |
| 12 | `Add BuildMode docs and V1 plan` | `Docs/BuildMode/**`, `Docs/GameDesign.md` |

## How this record was made

`git log 30a658a5^..1e8bde91` and `git show --stat` per commit, plus reading the files named above. Counts are from git:
162 + 38 + 60 files changed.
