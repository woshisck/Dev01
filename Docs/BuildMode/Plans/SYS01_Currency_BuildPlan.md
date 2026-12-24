---
status: draft
type: plan
owner: programming
updated: 2026-12-17
---

# SYS-01 Currency Economy — Build Plan

> **Scope:** building the V1 wallet, ledger, bills and pending-money system (design system SYS-01) in the DevKit project.
> **Audience:** programmers, designers.
> **Companion docs:** [V1_UE_DevelopmentPlan](V1_UE_DevelopmentPlan.md), [V1_ModuleCases](V1_ModuleCases.md) (V1-14, V1-15),
> [GoldCurrency_Technical](../Technical/GoldCurrency_Technical.md), [Trade_Guide](../Guides/Trade_Guide.md).
> **Last updated:** 2026-12-17

Source: `D:\CodeDev\TheFourthCalamity\docs\GameDesign\系统\SYS-01_货币经济系统` (all 21 feature pages, the task page and the rules page were read).
Numbers in "Check" columns are the design's own test examples, not balanced config.
Nothing below is built, compiled or tested yet.

## 1. What SYS-01 is

One shared wallet in credit points (CP) for personal and business money, with these parts:

| Part | Design sub-system | Covers |
| --- | --- | --- |
| Wallet | SUB-01-04 | Balance, frozen money, spendable amount, pay and receive |
| Pending money | SUB-01-05 | Seller money not yet claimed, claiming it into the wallet |
| Ledger and report | SUB-01-07 | Income and expense lines, weekly report, source lookup, retention |
| Bills | SUB-01-01 | 18:00 daily ticket, weekly land tax and turf fee, wages |
| Goods summary | SUB-01-08 | Read-only stock statistics from SYS-03 |
| Events and debug | SUB-01-09 | Penalties, external requests, debug query |

## 2. Rules the code must enforce

| Rule | Meaning |
| --- | --- |
| Spendable = balance - frozen | Pending money and escrowed (already transferred) money are never spendable |
| Business ID | Every payment carries one. A repeat returns the old receipt: no second charge, no second ledger line |
| Atomic | A failed payment changes nothing. No overdraft, no automatic claiming of pending money |
| Net amounts | A 50 payment with a 5 fee that arrives as 45 is income 45; the 5 is not booked again as expense |
| Ticket | Due 18:00 daily, forced pause. First shortfall gets one grace day. Next day the old ticket, the fine and the new ticket merge; short by 1 CP ends the run |
| Weekly land tax | Paid weekly; a single-room player who cannot pay loses. No grace, no reduction |
| Technical errors | A missing config or failed query is never "zero balance" and never ends the run |
| Reload | Loading a save never replays a completed settlement |
| HUD | Shows only spendable CP. No low-balance warning colour before payment |

## 3. Feature list

Phase and package come from `功能与任务映射.csv`. "Now" is the state in this project.

| ID | Feature | Phase | Package | Priority | Now |
| --- | --- | --- | --- | --- | --- |
| FNC-01-001 | Query funds (spendable amount, with a "query failed" state) | M0 | A4 | P0 | Partial: `GetGold()` only |
| FNC-01-002 | Receive and pay (business ID, idempotent) | M0 | A4 | P0 | Partial: `AddGold` / `SpendGold`, no IDs |
| FNC-01-004 | Income and expense records, categories | M0 | A4 | P0 | None |
| FNC-01-031 | Debug query (before / after per business ID) | M0 | A3 | P0 | None |
| FNC-01-006 | Generate bills (18:00 ticket, one per target and period) | M1 | B3 | P0 | None |
| FNC-01-007 | Bill display and reminders | M1 | B3 | P0 | None |
| FNC-01-008 | Pay a bill (forced pause window) | M1 | B3 | P0 | None |
| FNC-01-009 | Arrears and due check (one grace day, next-day merge) | M1 | B3 | P0 | None |
| FNC-01-028 | Request and apply a penalty | M1 | B3 | P0 | None |
| FNC-01-003 | Freeze and release (and forfeit) | M2 | N4 | P0 | None |
| TASK-SYS-01-01 | Prepayment and deposit interface for buy listings | M2 | N4 | P0 | None |
| FNC-01-010 | Fee rule switching (new rate applies to new periods only) | M3 | C1 | P1 | None |
| FNC-01-030 | External changes (tax, turf fee, events) | M3 | C1 | P1 | None |
| FNC-01-011 | Create pending receivable records | M3 | C3 | P1 | None |
| FNC-01-012 | Claim into the wallet | M3 | C3 | P1 | None |
| FNC-01-015 | Simple weekly report | M3 | C10 | P1 | None |
| FNC-01-024 | Look up a transaction's source | M3 | C10 | P1 | None |
| FNC-01-025 | Detail retention and cleanup (14 game days) | M3 | C10 | P1 | None |
| FNC-01-026 | Read goods overview (from SYS-03) | M3 | C10 | P1 | None |
| FNC-01-027 | View production and reservations | M3 | C10 | P1 | None |
| FNC-01-005 | Other spendable balances | Deferred | - | P2/P3 | Not planned |
| FNC-01-029 | Clear records and relief | Deferred | - | P2/P3 | Not planned |

## 4. Where things stand in code

| Piece | State |
| --- | --- |
| `UYogRunEconomySubsystem` | One `int32` Gold, add / spend / restore, resets per run. Used by the trade panel, backpack widget, shop, loot and the save (`CurrentGold`) |
| `Content/Script/Harbor/Accounts.lua` | Draft of the wallet rules: cash, frozen, escrow, pending, ledger, receipts, weekly report, batches. Not called by anything |
| Clock, save | Single pause flag, no schedule, save holds combat state only. Both block the ticket and wake-up save |

## 5. Approach

Build the wallet as a C++ game-instance subsystem, `UYogWalletSubsystem`, because the trade panel, UI and save are C++.
Use `Accounts.lua` as the reference for expected numbers and behaviour, not as a second runtime.
Keep `UYogRunEconomySubsystem` for the combat game; building-mode code moves to the wallet.

## 6. Plan

### Step 0 — Decisions

- [ ] Wallet owner: C++ subsystem (recommended) or Lua host
- [ ] Integer CP with one rounding rule; whether Gold is renamed or stays combat-only
- [ ] Placeholder config values: ticket amount, fine, land tax (final values come from number config and SYS-05)

### Step 1 — Wallet core (M0, packages A4 and A3)

- [ ] `UYogWalletSubsystem`: balance, frozen amount, spendable amount, query result with a failure state
- [ ] Pay and receive with a business ID; receipt map so a repeat returns the old result
- [ ] Atomic change: validate, then apply, never partial
- [ ] Ledger line per real payment: ID, time, counterparty, purpose, signed amount, category, report flag
- [ ] Changed event for the HUD, trade panel and goals
- [ ] Debug log per business ID (before / after, first run or blocked repeat); test funding marked so it never counts as real income
- [ ] Move the trade component, backpack widget and HUD to the wallet

Check: spendable 79 with 5 pending: paying 80 fails and nothing changes. Spendable 80, buy 60 gives 20, and a repeated receipt still gives 20.

### Step 2 — Save (needs the V1-02 and V1-25 work)

- [ ] Save balance, frozen money, receipts and ledger in the building-mode save section, only on wake-up
- [ ] Reload test: no completed settlement is replayed

### Step 3 — Bills and ticket (M1, package B3)

- [ ] Prerequisite: clock with counted pause sources, same-instant ordering and an 18:00 schedule event
- [ ] Bill record: target, rule, period, amounts, deadline; one per target and period, ignored on replay
- [ ] Forced 18:00 payment window: payable, spendable, shortfall, breakdown; cannot be closed
- [ ] Pay: whole amount only, release only this window's pause
- [ ] First shortfall: "no money" choice, one grace day, penalty applied once (value from config)
- [ ] Next day: merge old ticket, fine and new ticket; exact pay clears, 1 short ends the run
- [ ] Bill list with risk-first and time-first sorting, filters change display only
- [ ] Config error is a developer error, not an ending

Check: ticket 10 and fine 3. With 23 CP available the run continues at 0; with 22 CP it ends, even with 10 CP pending.

### Step 4 — Freeze, deposits, prepayment (M2, package N4)

- [ ] Freeze, release and forfeit with reason and release condition; release and forfeit cannot both succeed
- [ ] Prepayment and listing deposit recorded as real payments, separate from freeze
- [ ] Move an unmatched prepayment to the matched order; refund the rest

Check: wallet 100, freeze 20 leaves 80 spendable. Releasing twice restores at most 100. Prepay 500, cancel 100, the other 400 cannot be taken back.

### Step 5 — Pending money, reports, rules (M3, packages C3, C1, C10)

- [ ] Pending record per order and stage, created only on full acceptance, unique
- [ ] Claim one or all; skip in-transit and already claimed; claiming twice adds once
- [ ] Weekly report: income, expense, balance, pending listed separately
- [ ] Source lookup, 14-day detail retention with summaries kept
- [ ] Goods overview and production views read SYS-03; no second inventory
- [ ] Fee rule switching and external requests (land tax, turf fee) with their own dedup

Check: contract 300, first payment 120, commission 30 gives one claimable 150 and spendable money does not change until claimed. Income 60, expense 100, pending 30 gives a weekly balance of -40.

### Deferred

- [ ] Other balances (FNC-01-005): keep a balance-type extension point that rejects unknown types
- [ ] Clear records and relief (FNC-01-029): no panel, no generic "clear accounts" call

## 7. Open numbers (not in the design yet)

| Value | Owner |
| --- | --- |
| Ticket amount, money precision, detail row cap, weekly report retention, category scheme | SYS-01 number config |
| Fine amount and scheme, gang fees and their arrears effects | SYS-05 event config |
| Wage and weekly fee times, reminder lead time, default order for same-instant settlements | BASE-01 and business config |
| Tax rate, platform fee, net settlement, collection conditions | SYS-02 |
| Log capacity and debug switches | TOOL-01 |

## 8. Acceptance checklist (design's minimum list)

- [ ] 18:00 ticket pops up and pauses; nothing is deducted before the click; with money you can only pay; with none you enter arrears
- [ ] A new arrears counts once and fines once; next day all three items clear together or the run ends
- [ ] Late payment does not reset the count; no early repayment
- [ ] Pending goods money is never auto-converted; claiming twice adds once
- [ ] Shared wallet categorises the report correctly; net fees are not deducted twice
- [ ] Cleaning old details does not change balance or weekly totals
- [ ] Reload does not replay finished settlements
- [ ] Goods pages do not double count and do not treat expected output as stock
