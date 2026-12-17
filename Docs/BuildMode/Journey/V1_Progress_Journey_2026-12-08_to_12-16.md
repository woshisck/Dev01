---
status: current
type: journey
owner: programming
updated: 2026-12-16
---

# Ark Workshop V1 — Progress Journey, 2026-12-08 to 2026-12-16

> **Scope:** what the V1 design asks for, what the UE project already has, and what is missing, module by module.
> **Audience:** programmers, designers, producers.
> **Companion docs:** [V1_UE_DevelopmentPlan](../Plans/V1_UE_DevelopmentPlan.md) (milestones, gap analysis),
> [BuildMode_Journey_2026-12-11_to_12-16](BuildMode_Journey_2026-12-11_to_12-16.md) (commit-by-commit record),
> [BuildMode README](../README.md).
> **Last updated:** 2026-12-16

> **How far to trust this:** statuses come from reading headers and `.cpp` files, plus the 2026-12-14 code audit in the V1
> plan. Nothing was compiled or played for this document. UI widgets, Lua scripts, smuggling and fishing were not re-read
> in depth. "Partial" means code or assets exist; it does **not** mean any V1 acceptance case passes.

## 1. Where we are

The building-mode foundation is in place (placement, items, recipes, production, clock, containers, trade panel,
minigame widgets). The V1 *game* is not: the market, wallet rules, fees, sleep and save, staff, events and wristband are
all still to build. In the design's terms the project sits **before P0**: the P0 foundation tasks have not started, and
M0 (the first trade) cannot pass yet.

```text
  design side   [###################]  V1 docs, 26 module cards, 203 catalogue entries, 155 QA cases (0 run)
  UE side       [####.................]  building-mode base + trade panel; 14 of 26 modules partial, 1 reuse candidate, 11 not started

  P0 foundation --> M0 first trade --> M1 solo MVP --> M2 fulfilment --> M3 full demo --> M4 playtest
  (not started)     (not passable)     (-)             (-)               (-)              (-)
```

| Measure | Value | Source |
| --- | --- | --- |
| V1 modules (V1-01 to V1-26) | 26: 22 core, 4 suggested | 制作计划/README.md |
| Catalogue entries (features + legacy tasks) | 203 (178 FNC, 25 tasks) | 功能与任务映射.csv |
| Catalogue by first phase | M0 40, M1 46, M2 33, M3 57, M4 1, deferred 19, later 7 | same |
| Catalogue by priority | P0 121, P1 56, P2/P3 26 | same |
| QA cases | 155, all `未执行` (not run) | 验收记录.csv |
| Design estimate, programmer hours | 449 to 826 h for M0-M4 (assumes more UE coverage than we have) | 岗位与工作量.md |
| UE modules by status | 14 partial, 1 reuse candidate, 11 not started, 0 done | section 3 |

## 2. What the game is (requirements in brief)

Design repo: `D:\CodeDev\TheFourthCalamity\docs\GameDesign` (entry: `README.md`, plan: `制作计划/README.md`).

| Item | Requirement |
| --- | --- |
| Game | Single-player trading and workshop sim in one slum district of the Ark. Real-time with a game clock |
| Loop | Buy goods, process them in the workshop, sell at a stall or by listing, pay the 18:00 ticket, sleep, repeat |
| Win | Reach a deposit target (relocation purchase is an optional, cuttable ending) |
| Lose | Second arrears on the ticket |
| Length | 3 to 5 hours is the experience target |
| Top priority | The market and trade core (V1-09 to V1-13): finite stock, budgets, floating quotes, partial fills, escrow, delivery |
| Rules that shape code | Integer items and money; "submit once" for every commit; same seed gives the same result; autosave only on real wake-up, no manual save |
| Not in V1 | Loans, asset valuation, food and daily-supply consumption, other regions (data only), tutorial, durability on own equipment |

Five systems plus a base layer:

| System | Covers | Design file count |
| --- | --- | --- |
| SYS-01 Currency | Wallet (available / frozen / escrow / pending), bills, ticket, weekly report | 21 features |
| SYS-02 Market and trade | Price model, channels, haggling, listings, orders, contacts, futures | 39 features |
| SYS-03 Production and goods | Items, batches, equipment, recipes, minigames, inventory, transport, tech | 38 features |
| SYS-04 NPC staffing | Hiring, contracts, jobs, schedules, skills | 29 features |
| SYS-05 Society and region | Events, wristband, tax, reputation, policy, scripts, endings | 40 features |
| BASE | Time and schedule, input/notify/save, goals | 11 features |

## 3. Module status

Legend: **Partial** = something usable exists in UE, **None** = nothing yet, **Reuse?** = existing code may serve.

| Module | Scope | Phase | Status | What exists in UE | What is missing |
| --- | --- | --- | --- | --- | --- |
| V1-01 Player and controls | Core | M0, M1, M3 | Partial | `IYogInteractable` (hold E, one winner by priority), building ports open on overlap, build menu, mouse placement | Unified panel and multi-target list, auto-walk to a task, arrival recheck, WASD cancel. Prompt style (card Q04-1) still undecided |
| V1-02 Time, power, sleep | Core | M0, M1 | Partial | `UYogGameClockSubsystem`: day and hour events, game timers, 1x-5x, debug commands | Counted pause sources (one `bool` today), deterministic order for same-instant timers, DaySchedule, 18:00 and power-off events, sleep jump, set-time and timer restore for load |
| V1-03 Slum scene | Core | M0, M3 | Partial | `BuildTest` map (with lake), `lvl_Ark_Main` and per-room Ark levels, SantiagoWater plugin | The playable slum district: home, door stall, street, shop, residents. Current maps are test and cruiser content |
| V1-04 Single room, workshop | Core | M0, M3 | Partial | `YogBuildGrid`, placement preview, rotate, confirm, building data assets, refunds on demolish | Move and stow, interaction-spot reachability check, height and load data, "must be present to place", single-property rule |
| V1-05 Goods and inventory | Core | M0, M1, M3 | Partial | Grid containers, 25 x 10 backpack, drag and drop, ground items, port storages | Batch model (quality, freshness, owner), reservations, spoilage, auto-sort, hands, shared zone stock, transport tasks. Stack is `{Item, Count}` today |
| V1-06 Industry and services | Core | M1, M3 | Partial | Item and recipe CSVs, `UYogProductionComponent` (inputs at start, outputs by timer, auto-repeat) | Fish-processing flow with an executor, water treatment, scrap disassembly, mechanic repair orders, customer-supplied material quotes |
| V1-07 Minigames | Core | M1, M2, M3 | Partial | `UYogMinigameWidget` base, Tetris, Jewel Crash, kitchen WBP; clock paused while playing | Business ID so a score settles once, per-portion pause and settle, quit-to-normal, time skip, wiring to `小游戏配置.csv`, teaching score |
| V1-08 Equipment and consumables | Core | M0, M1, M3 | Partial | Buildings with import / export ports, production start and stop | Power and energy, consumables, manual switch, standby billing, shortage and blackout states, owner top-up. (No durability needed for own equipment) |
| V1-09 Market economy | Core, top priority | M1, M2, M3 | None | Nothing. Item table has no price column; prices live only in a trader's `PriceList` | Supply and demand, reference price, quote smoothing, deal records, representative price, shocks and recovery, market page. Formula spec and `market.js` exist in the design repo |
| V1-10 Procurement | Core | M0, M3 | Partial | `AYogTradeStation` with finite stock, `Budget` cash cap, per-item buy price | Official shop rules (permit, restock), suppliers, quote recheck, repeat-confirm protection. Stock and prices reset on level reload |
| V1-11 Free trade | Core | M0, M1, M3 | Partial | `UYogTradeComponent` and `UYogTradeWidget`: two-offer deal (items + Gold both sides, `YourTotal >= TheirTotal`), atomic confirm, Trade option in NPC conversations. **Uncompiled, not play-tested** | NPC buy decision and haggling, last counter-offer, fee and settlement preview, idempotent confirm, staff trade limits |
| V1-12 Stall | Core | M1, M2, M3 | None | `AYogTradeStation` is the nearest piece | Listing and withdrawing, own pricing, customer traffic, sales sampling, unsold stock, staffed stall |
| V1-13 Channels, listings, fulfilment | Core | M2, M3 | None | Nothing | Two-way listings, matching, partial fills, amend and cancel, deposits, prepay escrow, multi-trip delivery, pending collection, default handling, black market, consignment |
| V1-14 Wallet and finance | Core | M0, M3 | Partial | `UYogRunEconomySubsystem`: one `int32` Gold, add, spend, restore, console commands, saved as `CurrentGold` | Available / reserved / escrow / pending split, ledger with business IDs, HUD rules, claim-pending, weekly report. Gold resets on death today |
| V1-15 Operating costs | Core | M1, M3 | None | Nothing | 18:00 ticket, grace and fine, next-day merge, weekly land tax and turf fee, wages, failure ending |
| V1-16 NPC basic behaviour | Suggested | M1, M2, M3 | Partial | `AYogNpcCharacter`, three NPC Blueprints, conversation widget | Customers, merchants, visitors, schedules, background crowd |
| V1-17 Hiring | Core | M2, M3 | None | Nothing | On-site hiring, candidate pool, contract, wages and arrears, dismissal and handover |
| V1-18 Job assignment | Core | M2, M3 | None | Nothing | Main / secondary jobs, task pool and priority, owner restock, auto-carry, authorisation, resume by the same worker |
| V1-19 Growth and teaching | Suggested | M1, M2 | None | Nothing | Single-lesson scoring first; growth curves later |
| V1-20 Relations and contacts | Suggested | M3 | Reuse? | `UYogReputationSubsystem` (faction reputation, NPC trust), demand board | Group reputation spread, merchant intel, introductions, personality response |
| V1-21 Regional events | Core | M2, M3 | None | Nothing (the combat-era level flow is unrelated) | Event queue with deadlines and pauses, beast raid, three-stage radiation tide, conflict, result de-duplication |
| V1-22 Wristband and info | Core | M3 | None | Nothing | Home panel, app navigation, pinned goals, shared business data, remote operation |
| V1-23 Goals and to-do | Core | M1, M3 | None | Smuggling demand board is a loose analogue | Goal list with pin / unpin, to-do jump with return position, deposit-win condition |
| V1-24 Relocation | Suggested | M1, M2 | None | Nothing | Eligibility, total price preview, property swap, final settlement. Cut by default |
| V1-25 Save and system | Core | M0, M4 | Partial | `UYogSaveSubsystem` async write queue with retry and failure events, Gold persisted | Building-mode data section, clock and timer restore, wake-only autosave, no `QuickSave` in this path, main menu, pause, settle, restart |
| V1-26 Test and authoring tools | Core | M0, M2, M4 | Partial | `Yog_AddGold` and clock debug commands, Lua hot reload, CSV item and recipe tables | Seeded RNG, config validation that keeps the last good version (`ReloadTables` clears first today), log export, test-funds flag, GM panel, joint economy sandbox |

## 4. Work-package view

Package IDs are the design's (`岗位与工作量.md`). Status is what the project can show today.

| Phase | Package | Deliverable | Status | Note |
| --- | --- | --- | --- | --- |
| P0 | Audit | Resolve uncompiled code, seeded RNG, ledger, config validation, clock fixes, test-funds flag | Not started | Audit read-through done on 2026-12-14; fixes not made |
| M0 | A1 | Project check, one recorded route | Partial | Gap analysis written; no clean package run recorded |
| M0 | A2 | Time and recovery | Not started | Needs pause sources, same-instant order, set-time, wake-save hook |
| M0 | A3 | Reproducible tools | Not started | No seed, no config rollback |
| M0 | A4 | Funds and inventory | Not started | Gold only; batch inventory and reservations not built |
| M0 | A5 | First trade | Partial | Trade panel exists (uncompiled); acceptance needs finite stock, quote recheck, one exchange |
| M0 | N1 | Sleep and power-off | Not started | |
| M1 | B1 | Fish processing | Partial | Fish items, fishing, recipes and production exist; executor, dispatch and cancel missing |
| M1 | B2 | Retail and customers | Not started | |
| M1 | N3 | Price and face-to-face trade | Not started | Price model absent |
| M1 | B3 | Ticket and failure | Not started | |
| M1 | B4 | Deposit win | Not started | |
| M1 | N2 | Minigame hook | Partial | Widgets exist; no business ID |
| M2 | N4, N5 | Listings, matching, fulfilment | Not started | |
| M2 | B5, N6 | First employee, parallel staff | Not started | |
| M2 | B6, B7 | First tide, three routes | Not started | |
| M3 | C1-C11, N7, N8 | Full demo packages | Not started | |
| M4 | D1, N9, D2 | Balance, extension acceptance, release candidate | Not started | |

## 5. Built but outside the V1 design

| Built | In the V1 design? | Suggested handling |
| --- | --- | --- |
| Fishing (cast, bite, catch, Lua loot pool, four fish) | Only as a production minigame; "active gathering" is low priority; fish are content in CD-03-01 | Keep as the raw-material source for B1 fish processing; do not expand further before M0 |
| Smuggling (conversations, faction reputation, demand board, contraband column) | No mention of smuggling | Freeze out of the V1 path; mine the reputation and conversation code for V1-20 and V1-16 |
| Ark cruiser maps, SantiagoWater ocean plugin | No: the design is one slum district | Keep as test content; the slum scene (V1-03) is still to build |
| Combat-roguelike code (GAS, BuffFlow, camera, rooms) | No | Leave alone |

## 6. Journey so far

| Date | Where | What happened |
| --- | --- | --- |
| 2026-12-06 | Design repo | Ark port project organised; 10-day trial, design and editor tools archived |
| 2026-12-07 | Design repo | Lower-city shack trial with a physical backpack and workstation actions saved |
| 2026-12-08 | UE | Pivot to the grid-building mode: menu and mouse placement, Lua buildings, recipe CSV economy |
| 2026-12-09 | UE | Smuggling systems and first BuildMode docs |
| 2026-12-11 | UE | `30a658a5` the base: building, economy, inventory, smuggling, minigames, Ark maps, water, localization |
| 2026-12-12 | UE | `5133d76d` fishing and the lake |
| 2026-12-12 to 12-15 | Design repo | About 50 commits turn the old web-trial docs into the V1 production set |
| 2026-12-14 | UE | V1 development plan and code gap analysis written |
| 2026-12-16 | UE | `1e8bde91` trade system; fishing loot to Lua; cleanup. Then the trade panel was redesigned as two offers (uncommitted) |

## 7. What is missing, in build order

The design ranks the market and trade core first, and almost every acceptance case ends in "same seed, compare", so the
foundations below come before more features.

| # | Work | Why first | Unblocks |
| --- | --- | --- | --- |
| 1 | You compile the editor build and play `BuildTest`; record what works | Smuggling, fishing and the new trade panel are uncompiled | Every status above becomes verified or corrected |
| 2 | Seeded RNG service and a ledger with business IDs | Every acceptance case compares results for one seed; many cards say "submit once" | A3, A4, A5, N3 |
| 3 | Clock: counted pause sources, same-instant order, DaySchedule, set-time | Build menu, minigame and manual pause overwrite each other today | A2, N1, B3 |
| 4 | `ReloadTables` keeps the last good data on failure | A bad table currently leaves nothing loaded | A3 |
| 5 | Wallet (available / reserved / escrow / pending) separate from Gold | Gold is one number with no reserve | A4, N4, N5, C3 |
| 6 | Batch inventory `{Item, Count, Quality, Freshness, Owner}` with reserve and release | Biggest rework; every later system stacks on it | A4, B1, C2, C9 |
| 7 | Market price model, ported from `market.js` and the formula spec | Top-priority module; nothing exists | N3, B2, B6 |
| 8 | Shop with finite stock and quote recheck on top of the trade panel | M0 pass condition | A5, then M1 |

## 8. Open decisions

These are listed in the V1 plan, section 3, and are still open in the docs.

| # | Decision | Recommendation in the plan |
| --- | --- | --- |
| 1 | Inventory model | Batch model; growing the stack struct would be rewritten twice |
| 2 | Currency | Wallet is a number, not an item; keep the smuggling `Credits` item out of it; decide whether Gold stays combat-only |
| 3 | Idempotency | One business-ID registry that every commit goes through |
| 4 | Seeded RNG and ledger | Build before any economy code |
| 5 | Reference rules | Port pricing from the formula spec and `market.js`; fees and production from the JS rules |
| 6 | Interact prompt style | Ask the project lead (style B or C) before building V1-01 |

Also open on the design side: whether individual skill caps are uniform, and the tutorial (explicitly "discuss later").

## 9. Sources

| What | Path |
| --- | --- |
| Design entry, plan, packages | `D:\CodeDev\TheFourthCalamity\docs\GameDesign\README.md`, `制作计划/README.md`, `交付与验收/岗位与工作量.md` |
| Catalogue and QA | `交付与验收/功能与任务映射.csv`, `验收记录.csv` (counts computed with a script) |
| AI module cards | `D:\CodeDev\TheFourthCalamity\docs\AI\V1\START_HERE.md` (cards V1-01 to V1-26 not read individually) |
| UE state | `Source/DevKit/**` headers (clock, run economy, trade, containers, production), `Docs/BuildMode/Plans/V1_UE_DevelopmentPlan.md` |

The 155 QA cases and the 25 per-package task cards were not read one by one; only their counts and the package summary
were used.
