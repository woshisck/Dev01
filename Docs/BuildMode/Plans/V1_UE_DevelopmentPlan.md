---
status: draft
type: plan
owner: programming
updated: 2026-12-14
---

# Ark Workshop V1 — UE Development Milestones

> **Scope:** mapping the V1 gameplay design (single-player slum-district trading sim) onto the DevKit building mode.
> **Audience:** programmers, designers.
> **Companion docs:** [BuildingEconomy_Technical](../Technical/BuildingEconomy_Technical.md),
> [GoldCurrency_Technical](../Technical/GoldCurrency_Technical.md), [Smuggling_Technical](../Technical/Smuggling_Technical.md),
> [BuildMode README](../README.md).
> **Last updated:** 2026-12-14

> **Verification status (2026-12-14):** section 2 was verified by reading the `.cpp` files for the clock, containers,
> production, placement, save queue and run economy. UI widgets, the Lua layer, smuggling and fishing were **not**
> read, and nothing was compiled or run. The Godot / JS reference rules were audited by a subagent from structure and
> test names only; its test suites were not executed.

---

## 1. Source design

The design lives in a separate repo: `D:\CodeDev\TheFourthCalamity`. An engine-neutral production plan already exists
there; this file only maps it onto UE.

| What | Path (in the design repo) |
| --- | --- |
| AI entry and 26 module cards (V1-01 to V1-26) | `docs/AI/V1/START_HERE.md`, `docs/AI/V1/README.md` |
| Production plan, packages A1-D2 / N1-N9 | `docs/GameDesign/Planning/V1/Production/README.md`, `M0.md` to `M4.md` |
| Package list, requirement map, acceptance table | `docs/GameDesign/Planning/V1/V1制作清单.csv`, `V1需求映射.csv`, `V1验收.csv` |
| Hour estimates | `docs/GameDesign/Planning/V1/工作量与依赖.md` |
| Reference rules | `game/systems/` (JS, main reference), `godot/systems/` (second opinion), `tests/*.cjs`; formula spec and `市场试算/market.js` under Planning/V1 and Systems/SYS-02 |

The design plan estimates 449-826 programmer hours in total. Those numbers assume more existing UE coverage than the
table below shows, so re-estimate after P0.

---

## 2. Gap analysis (verified by code read)

| V1 need | DevKit today | Verdict |
| --- | --- | --- |
| Game clock, ordered timers (V1-02) | `UYogGameClockSubsystem`: stop-by-stop advance (hour boundaries, timer deadlines), 1-5x scale, debug commands | **Extend.** Pause is one `bool` (`SetClockPaused`), and the build controller sets and clears it for minigames and manual toggle, so sources overwrite each other. Timers due at the same instant fire in undefined order (`FindEarliestTimerIndex` picks strict `<`, `RemoveAtSwap` reorders). `NowMinutes` and timers cannot be saved or set. No DaySchedule, no 18:00 / power-out events |
| Wallet (V1-14) | `UYogRunEconomySubsystem`: one `int32` Gold, add / spend / restore, no reserve or escrow. Run-scoped, reset on death | **New** wallet subsystem; do not extend Gold |
| Inventory (V1-05) | `UYogItemContainerComponent`: cells of `{FName Item, int32 Count}`; `RemoveItem` takes from the last cells; no quality, freshness, owner or reservation | **Rework** (biggest gap). Drag / drop rules and ground items are reusable |
| Storage boxes, hands, temp space | Import / export port storages on buildings; 25x10 backpack | **New** on top of the container |
| Production (V1-06 / 08) | `UYogProductionComponent`: inputs consumed at cycle start, outputs delivered at end by a clock timer; auto-repeat and retry; refunds on demolish | **Extend.** No reservation, no executor (player or worker), no business ID. Timer state is not saved |
| Minigames (V1-07) | `UYogMinigameWidget` with Tetris and JewelCrash subclasses; controller pauses the clock and holds input; result goes to `NotifyMinigameFinished(bSuccess, Score)` | **Reuse**, but the callback has no business ID, so a repeated score is not rejected |
| Placement (V1-04) | `UYogBuildPlacementComponent`: preview, rotate, confirm; `AYogBuildGrid::CanPlaceArea` checks bounds and occupancy only | **Extend.** No interaction-spot validation (Q04-4). No player move / stow command found in the Building headers or build controller header |
| Interaction (V1-01 Q04/Q05) | `IYogInteractable`: hold-to-interact on E, one winner by priority. Building ports open on overlap | **Rework.** V1 wants a unified panel and a multi-target list with wheel selection |
| Market, stall, customers, listings (V1-09 to 13) | none | **New** |
| Hiring, job assignment (V1-17 / 18) | none | **New** |
| Save (V1-25) | `UYogSaveSubsystem` has a good async write queue: in-memory snapshot, failed writes retained, retry, `OnSaveOperationFailed`. Data model is combat run state (`FRunCheckpointData`). `QuickSave` is called from the backpack UI | **Extend.** Reuse the queue and failure events; add a building-mode data section; keep `QuickSave` out of the building path |
| Config validation (A3) | `UYogRecipeSubsystem::ReloadTables` resets items and recipes before loading. A wrong row struct or empty table leaves nothing; only individual bad recipe rows are dropped | **Fix:** keep the last good data on failure |
| Wristband, goals, events UI (V1-21 to 23) | none | **New** |
| NPC dialogue, reputation, demand boards | Smuggling subsystems, uncompiled; not read | **Possible reuse**, unverified |

### Reference rules (Godot / JS repo)

Audited by a subagent from file structure and test names. Test suites were not run.

| Finding | Detail |
| --- | --- |
| Best reference is the JS side | `game/systems/*.js` (about 6.1k lines, 8 `.cjs` test files); logic only, but one shared mutable state object and Chinese UI text inside rule code. Port the numbers and state transitions, not the functions |
| Godot side is a divergent rewrite | About 2.8k lines in `godot/systems/`, own rules (pressure-based price, string-hash RNG, not reproducible outside Godot). Use as a second opinion |
| Formula spec with worked numbers exists | `docs/GameDesign/Systems/SYS-02/参考与配置/V1价格与成交试算.md` (price `T=(0.7B+0.3R)(1+0.6x)`, `x=(D-S)/(D+S)`, quote smoothing, reference price, spreads, haggling, escrow and prepay matching) and `docs/GameDesign/Planning/V1/市场试算/market.js` with integer-exact `test.cjs` |
| Fee rules | `十日棚费.js` (85 lines, pure): tiers, raid on non-payment, weekly rent, eviction. It models a midnight shift settlement, not the V1 18:00 ticket, so the schedule must be re-specified |
| Seeded RNG | JS LCG in `十日工坊.js` lines 105-107 is portable to C++ |
| Missing in code, present only in docs | Available / reserved / escrow / pending wallet, quality tiers, supply / demand formula in the old code |

---

## 3. Decisions to settle before M0

| # | Decision | Recommendation |
| --- | --- | --- |
| 1 | Inventory model | Batch model `FYogItemBatch { Item, Count, Quality, FreshnessTimestamp, Owner }`. Lowest-freshness merge, reservations and "10 listed, 4 held, process 7" need it. Growing `FYogItemStack` would be rewritten twice. |
| 2 | Currency | Wallet is a number, not an item. Keep the smuggling `Credits` item out of it. Decide whether old Gold stays combat-only. |
| 3 | Idempotency | One business-ID registry that every commit goes through. Many cards require "submit once". |
| 4 | Seeded RNG and ledger | Build before any economy code. Every acceptance test is "same seed, compare". |
| 5 | Reference rules | Port pricing from the docs formula spec and `market.js` (integer-exact tests exist). Use the JS rules for fees and production, and its LCG for seeding. Re-run the JS tests before relying on them as fixtures. |
| 6 | Interact prompt style | Design card V1-01 Q04-1: ask the project lead (style B or C) before implementing. |

---

## 4. Milestones

Package IDs match the design repo (A1... D2, N1... N9).

### P0 — Foundation (A1, A3)

| Task | Notes |
| --- | --- |
| Audit pass | Code read done for clock, containers, production, placement, save, run economy. Remaining: UI widgets, Lua layer, smuggling, fishing, and a run of the JS reference tests |
| Resolve uncompiled code | Compile smuggling and fishing, or freeze them out of the V1 path |
| Seeded RNG service | One source for market, customers, events |
| Ledger log | Every money / goods change with a business ID |
| Config validation | Make `UYogRecipeSubsystem::ReloadTables` build into temporaries and swap only on success, so a bad table keeps the last good data and logs the failure |
| Clock fixes (small, early) | Deterministic tie-break for same-instant timers (fire time, then creation order); counted pause sources replacing the single bool, so build menu, minigame and manual pause stop overwriting each other |
| Test-mode flag | Test funding never counts as real trade or a win |

**Exit:** clean package launches; one recorded whitebox route from spawn to shop to bed.

### M0 — First trade (A2, A4, A5, N1)

| Package | Work |
| --- | --- |
| A2 | Clock: DaySchedule data table, set-time and timer state for load, wake-save hook (pause sources and tie-break already done in P0) |
| A4 | Wallet subsystem; batch inventory with reserve / release; ledger |
| A5 | Shop with finite stock and budget, quote recheck, one exchange |
| N1 | Lights, power, sleep jumps to next morning, overnight does not save |

**Exit:** buy from the shop once, money and goods balance, a repeated confirm changes nothing, same input reproduces.

### M1 — Solo MVP (B1-B4, N2, N3)

| Package | Work |
| --- | --- |
| B1 | Fish processing: reserve, dispatch with auto-walk, WASD cancel, commit once on completion |
| B2 | Stall, budgets, demand, customer sampling |
| N3 | Price formula (demand 90 / supply 30 example gives 115), net-settlement trade, final requote |
| B3 | 18:00 ticket, first-arrears grace, fine, next-day merge, failure ending |
| B4 | Deposit win, final settlement submitted once |
| N2 | Minigame hook: one real task, one score, settled once |

**Exit:** no GM: buy, process, sell, pay, sleep, reload, win; one separate run that fails on arrears.

### M2 — Fulfilment and labour (N4-N6, B5-B7)

| Package | Work |
| --- | --- |
| N4 | Two-way listings, deposits, per-order prepayment, reserve, amend / cancel remainder |
| N5 | Matching, partial fills, multi-trip delivery, whole-order acceptance, default handling |
| B5 / N6 | One employee with main / secondary job, own-progress resume, concurrency |
| B6 | Seeded tide event with a same-seed control run |

**Exit:** one partially filled order accepted once across several deliveries; an employee produces without the player.

### M3 — Full demo (C1-C11, N7, N8)

Remaining channels (street vendor, black market, consignment), four industry routes, scrap and mechanic orders,
three regional events, wristband and goal pinning, remaining NPC behaviour. Detail per package is in the design
repo's `Production/M3.md`.

**Exit:** the main loop completes with every optional module switched off.

### M4 — Playtest (D1, D2, N9)

Regression across overnight, reload and both win conditions; clean-install run without GM; record first-order time,
deposit-goal time and blockers.

**Exit:** one win and one loss on a clean install.

---

## 5. Build order

The market and trade core (A4, A5, N3, N4, N5) is the spine, since the design ranks it top priority. UI stays on the
existing code-built widgets until M1 is stable. The design's P2 items (V1-16, 19, 20, 24) wait.

## 6. Risks

| Risk | Mitigation |
| --- | --- |
| The batch inventory rework touches backpack, ports, ground items, production and existing UI | Do it in M0, before more systems depend on stacks |
| Design hour estimates assume more existing UE coverage than is verified | Re-estimate after P0 and again after A5 |
| V1 save rule (autosave only on waking, nothing on quit) differs from checkpoint saves | Separate save slot owned by the building mode |
| Uncompiled smuggling and fishing code may block builds | Resolve in P0 |
| Minigame results have no business ID, so a repeated score can pay twice | Add the business-ID registry (decision 3) before N2 |
| Save data model is combat run state | Add a building-mode section and bump `SaveFormatVersion` with a migration step |

## 7. Next step

1. You compile the editor build and play the building map (smuggling and fishing are uncompiled); record what works and what breaks.
2. Finish the audit gaps listed in P0 (UI, Lua, smuggling, fishing, JS tests).
3. Start the two small P0 fixes: `ReloadTables` last-good retention and the clock pause and tie-break fixes.
4. Settle decisions 1-3 in section 3, then begin M0.
