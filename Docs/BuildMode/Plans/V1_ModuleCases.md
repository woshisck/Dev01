---
status: draft
type: plan
owner: programming
updated: 2026-12-16
---

# Ark Workshop V1 — Module Cases

> **Scope:** a short case for each of the 26 V1 modules: what the player does, the rules that matter, and when it counts as done.
> **Audience:** programmers, designers.
> **Companion docs:** [V1_UE_DevelopmentPlan](V1_UE_DevelopmentPlan.md) (milestones, gap analysis),
> [V1_Progress_Journey](../Journey/V1_Progress_Journey_2026-12-08_to_12-16.md) (status per module),
> [BuildMode README](../README.md).
> **Last updated:** 2026-12-16

Source: the design repo's module cards, `D:\CodeDev\TheFourthCalamity\docs\AI\V1\V1-01` to `V1-26`, translated and shortened.
Package IDs (A1, N3, C4 ...) are the design's work packages in `制作计划` / `交付与验收/岗位与工作量.md`.
"Now" is the UE state from the progress journey: read from code, not compiled or played.

## Overview

| Group | Modules | Scope |
| --- | --- | --- |
| Foundation | V1-01 controls, V1-02 time, V1-25 save, V1-26 tools | Core |
| World and goods | V1-03 scene, V1-04 workshop, V1-05 inventory, V1-06 industry, V1-07 minigames, V1-08 equipment | Core |
| Money | V1-14 wallet, V1-15 costs | Core |
| Market (top priority) | V1-09 market, V1-10 procurement, V1-11 free trade, V1-12 stall, V1-13 channels and listings | Core |
| People | V1-17 hiring, V1-18 job assignment, V1-16 NPC behaviour, V1-19 growth | Core, V1-16 and V1-19 suggested |
| Events and UI | V1-21 events, V1-22 wristband, V1-23 goals, V1-20 relations, V1-24 relocation | Core, V1-20 and V1-24 suggested |

Suggested modules (V1-16, 19, 20, 24) are cuttable; only their basic parts ship with the core packages. If relocation is cut, the game ends on the deposit target.

---

## Foundation

### V1-01 Player and controls

| | |
| --- | --- |
| Case | Walk to the food counter, enter its range, open the equipment panel, pick a task and who does it, walk to the operating spot |
| Rules | Reuse WASD plus overlap first. Dispatched work must walk the full path and recheck on arrival. Click-to-move is later. **Ask the project lead** before building the interact prompt (key and name above the object, or icon plus bottom text, and whether it is configurable) |
| Done when | The prompt disappears on leaving. An unreachable or invalidated target does not run |
| Packages | A1, B1, C9 |
| Now | Partial: hold-E interact, overlap ports, build menu |

### V1-02 Time, power and sleep

| | |
| --- | --- |
| Case | Check the time, switch on a light, try hand work and powered work at night, then sleep or stay up |
| Rules | Power is off 22:00 to 06:00 by default (configurable). Spans across midnight follow a `DaySchedule`; pause sources are independent. Sleeping jumps to the next morning; staying up affects the player's own selling, labour and minigames. Saving happens only on waking |
| Done when | Sleep length does not change the outcome tier. A blackout keeps progress. Hand delivery and gang delivery share the same stock |
| Packages | A2, N1, B3 |
| Now | Partial: clock, timers, 1x-5x. Missing counted pause sources, same-instant order, schedule, sleep |

### V1-25 Save and system

| | |
| --- | --- |
| Case | Go to bed, handle the overnight and wake-up steps, see "saved", quit, continue |
| Rules | Autosave only when the player truly wakes up; no manual save. Keep GM test snapshots isolated. What happens to the save after a win or loss is undecided |
| Done when | Continue restores the last wake-up. Staying up, events or quitting do not save. Restoring never charges twice |
| Packages | A2, N1, D1, D2 |
| Now | Partial: async save queue with retry; data is combat state, no building-mode section |

### V1-26 Test and authoring tools

| | |
| --- | --- |
| Case | Pick a config and a seed in a dev build, run the same inputs, compare logs, rerun in the release build with no tools |
| Rules | Deliver with build, input, evidence and retest IDs. Browser calculators do not replace UE acceptance |
| Done when | Real trades and test funding are separate, and a sample can be traced to the exact settlement that produced it |
| Packages | A1, A3, B7, D1, N9, D2 |
| Now | Partial: gold and clock console commands, Lua hot reload. Missing seed, config rollback, log export, GM panel |

---

## World and goods

### V1-03 Slum scene

| | |
| --- | --- |
| Case | From spawn find the food counter, set up the door stall, visit the street shop, go home to bed |
| Rules | Only the slum district loads; other regions exist as data. Validate the route on the existing whitebox first |
| Done when | A player can buy, process, sell and find the bed unaided |
| Packages | A1, C11 |
| Now | Partial: test maps and Ark cruiser levels, not the slum district |

### V1-04 Single room and workshop

| | |
| --- | --- |
| Case | Pick a facility, see its footprint, rotate, check the operating side, place it |
| Rules | One room, ground grid. Height and load capacity are data only. The wristband cannot place things remotely |
| Done when | Ground layout supports the whole flow. Stacking and load surfaces wait |
| Packages | A1, C9 |
| Now | Partial: placement, rotate, confirm. Missing move and stow, reach check |

### V1-05 Goods and inventory

| | |
| --- | --- |
| Case | Click a stack of fresh fish, expand its batches, change the source, arrange a refill |
| Rules | Whole items. Usable batches nearest to expiry go first. Listed, in-transit, loaded or customer-held goods cannot be reused |
| Done when | A listed, in-process or held item cannot be traded twice |
| Packages | A4, B1, C2, C9 |
| Now | Partial: grid containers, 25 x 10 backpack, ground items. Stacks are `{Item, Count}` only: no batch, freshness or reservation |

### V1-06 Industry and services

| | |
| --- | --- |
| Case | Pick the food counter and a quantity, choose a worker or do it yourself, see where the output goes. Customer items arrive through a commission |
| Rules | Single-step food first, then water treatment, scrap and customer repair. Material can come from the customer, the workshop, or both; quote after inspection, haggling allowed |
| Done when | Three physical routes check out on output. Repair produces only a service receipt and a fee |
| Packages | B1, C2, N7 |
| Now | Partial: item and recipe CSVs, production component |

### V1-07 Production and minigames

| | |
| --- | --- |
| Case | At a machine choose "do it myself", play, submit a score. For teaching: pick a machine step, pick one worker, demonstrate |
| Rules | Reuse the existing framework. De-duplicate by task and portion. Teaching also checks the trainee. The actual minigames are left as empty slots for design |
| Done when | One completion gives one output and one labour time. Only teaching tasks add a trainee bonus |
| Packages | N2, N6, N7 |
| Now | Partial: widget base, Tetris, Jewel Crash, kitchen WBP. No business ID, so a repeat score could pay twice |

### V1-08 Equipment and consumables

| | |
| --- | --- |
| Case | See the machine's remaining material, the owner tops it up, start it, watch progress, collect output, arrange carrying when it is full |
| Rules | Own equipment has no durability, wear, breakage or repair cost. Auto-store and buffer are configurable. Running does not depend on a worker's shift |
| Done when | A blackout stops only powered steps; insufficient funds pause paid appliances together. Old damage fields cannot block V1 |
| Packages | N1, B1, C2, C4 |
| Now | Partial: buildings with ports, production start and stop. Missing power, consumables, shortage states |

---

## Money

### V1-14 Wallet and finance

| | |
| --- | --- |
| Case | Tap the balance, see claimable amounts, claim one or all, expand the ledger, read the weekly report |
| Rules | One shared wallet for personal and business money. Available, frozen, escrow and pending are separate; only available counts. Income enters the report only when actually paid |
| Done when | Prepayment and pending money cannot pay the ticket. Commission and net payout agree |
| Packages | A4, C3, C10 |
| Now | Partial: one `int32` Gold with add, spend and restore. Missing the four-way split and the ledger |

### V1-15 Operating costs

| | |
| --- | --- |
| Case | The 18:00 pop-up: pay, or choose "no money" the first time, then see the next day's total |
| Rules | Ticket at 18:00 daily. First arrears gets a grace period to the same time next day, with no early repayment. Weekly land tax and turf fee, plus contract wages |
| Done when | Ticket arrears are forgiven once. A short single-room land tax is a failure. Refusing the turf fee goes through an event |
| Packages | B3, C1, C10 |
| Now | None |

---

## Market (top priority)

### V1-09 Market economy

| | |
| --- | --- |
| Case | Tap a goods item, compare this quote with the reference price, open the history, change the business decision |
| Rules | Valid demand, real supply, finite stock and budgets drive floating valuation. Only real deliveries update history. Fixed ticks and big events merge at the same instant. Depth level A first |
| Done when | A high asking price does not change history. Supply and demand still evolve when nobody trades. Example to hit: demand 90, supply 30 gives a valuation of 115 |
| Packages | B2, N3, B6, C3 |
| Now | None. Prices exist only in a trader's list. Formula spec and `market.js` exist in the design repo |

### V1-10 Procurement

| | |
| --- | --- |
| Case | Tap the shop, see what is for sale, pick a count, check what you actually pay, receive the goods |
| Rules | Limited by budget, stock, time window and access. A new purchase never cancels an earlier agreement |
| Done when | Buying a batch lowers the sellable amount; restock does not arrive early |
| Packages | A5, C3, C6 |
| Now | Partial: trade station with finite stock and cash cap. No permits, restock, suppliers or quote recheck |

### V1-11 Free trade

| | |
| --- | --- |
| Case | Choose buy and sell lists with the same merchant, see the difference, confirm the exchange |
| Rules | Funds are checked on the net amount including fees. Both directions keep their own lines; the net is not a unit price. Small deals are automatic; a special deal gets one re-quote |
| Done when | A short budget can only reduce quantity or refuse. A refusal leaves no ledger entry |
| Packages | A5, B2, N3, N8 |
| Now | Partial: two-offer deal panel (uncompiled, not play-tested). Missing NPC decision, haggling, fee preview, idempotent confirm |

### V1-12 Stall

| | |
| --- | --- |
| Case | Open the door stall: pick batch and quantity, set a price, assign a stall keeper, open |
| Rules | A listed batch is reserved. Normal trade closes at night; special visits use their own channel |
| Done when | The same customers buy different amounts at two prices, and the revenue can be compared |
| Packages | B2, B5, N8, C4 |
| Now | None |

### V1-13 Channels, listings and fulfilment

| | |
| --- | --- |
| Case | Choose sell or buy, confirm the freeze and fees, match and get the first payment, deliver in several trips, accept, collect the balance |
| Rules | Price first, then time; the earlier listing sets the price. Deposit and per-order prepayment are separate. The buyer's money is fully escrowed, a match trades at once, the seller gets a first payment and the rest after acceptance |
| Done when | Withdrawing an unmatched remainder does not touch locked orders. Fees are never charged twice. 100 listed with 30 matched leaves 70 to withdraw |
| Packages | N4, N5, C3, N8 |
| Now | None |

---

## People

### V1-17 Hiring

| | |
| --- | --- |
| Case | Talk in person, see wage, hours and rough skill, sign, check the shift |
| Rules | In-person hiring first, wristband next, posted ads later. Target 3 to 5 staff. No origin gate for ordinary labourers |
| Done when | Three workers run in parallel; a five-worker test never grabs the same goods twice |
| Packages | B5, N6, C4 |
| Now | None |

### V1-18 Job assignment

| | |
| --- | --- |
| Case | Pick a main and secondary job, read the task order, find out why a task is blocked, set overtime by hand |
| Rules | Same priority: nearer deadline first, then registration time. Main job first, blocked work falls to the secondary job. Matrices and drag ordering come later |
| Done when | A workstation has one valid operator at a time. Over-limit proxy work is refused |
| Packages | B5, N6, C4, C9 |
| Now | None |

### V1-16 NPC basic behaviour (suggested)

| | |
| --- | --- |
| Case | A customer walks up, looks, buys, haggles or leaves |
| Rules | Merchants, customers, staff and visitors are business dependencies. Rich wandering, routines and ambient acting can wait |
| Done when | With background simulation off, trading, hiring and receiving visitors still work |
| Packages | B2, B5, C11 |
| Now | Partial: NPC character, three NPC Blueprints, conversations |

### V1-19 Growth and teaching (suggested)

| | |
| --- | --- |
| Case | Equipment panel, Teach, pick a machine step, pick one worker, demonstrate, read the combined result |
| Rules | A single demonstration and score is core (module 07). Ordinary labourers can become specialists by demonstration plus work. Whether the skill cap is uniform is undecided |
| Done when | Ordinary labourers can be trained. No origin or job template sets a permanent cap |
| Packages | N2, N6 |
| Now | None |

---

## Events and UI

### V1-21 Regional events

| | |
| --- | --- |
| Case | Receive intel, an important event pauses the game, check blocked orders, choose a substitute purchase or reroute |
| Rules | Radiation tide first, then beast raid, then conflict. Choices only write behaviour. Minor events queue by deadline; per-category auto-ignore is a development target |
| Done when | Each of the three events can be reproduced alone and recovers. Outcomes depend on relations and personality. Clearing one pause does not consume remaining time |
| Packages | B6, C5, C6, C7, C8, C10 |
| Now | None |

### V1-22 Wristband and info

| | |
| --- | --- |
| Case | Open the wristband, see to-dos, open a pinned or any app, enter an object, return |
| Rules | Ten entries (wallet, market, inventory, orders, workshop, staff, contacts, messages, tasks, identity) share permissions and state. The wristband reads data by business ID and copies no inventory or money |
| Done when | Market history is hidden until the service is enabled. Viewing at night does not allow trading |
| Packages | C9, C10 |
| Now | None |

### V1-23 Goals and to-do

| | |
| --- | --- |
| Case | See the goal on the home page, open the gap, pin it to the main screen, close the wristband, unpin |
| Rules | Deposit win first; the amount is to be balanced. Pending money not yet claimed does not count. A solo player can win; tutorial is separate |
| Done when | A single player can reach the chosen win. Two goals never settle twice |
| Packages | B4, C10 |
| Now | None. The smuggling demand board is only a loose analogue |

### V1-20 Relations and contacts (suggested)

| | |
| --- | --- |
| Case | Open a contact, read recent dealings, see a message's source and age, ask a local merchant |
| Rules | Basic relations and personality come with events. Group reputation, contacts and intel come in later steps; serious events fade more slowly |
| Done when | The same request gets different replies under two relationship sets. A message is not a trade |
| Packages | C8 |
| Now | Reuse candidate: reputation subsystem and demand board from the smuggling code |

### V1-24 Identity and relocation (suggested)

| | |
| --- | --- |
| Case | Optional relocation script: check eligibility and price, confirm who comes along, verify the total, register and settle |
| Rules | Optional, after the solo deposit version. One room, no next playable district, no multi-property management. Deposit win and relocation win are an either-or per run |
| Done when | The simple version has no purchase, move or follower prerequisites and no virtual house payment |
| Packages | B4, B5 |
| Now | None |

---

## Recommended build order

| Step | Modules | Why |
| --- | --- | --- |
| 1 | V1-26 (seed, ledger, config rollback), V1-02 (clock fixes), V1-14 (wallet), V1-05 (batch inventory) | Every acceptance case is "same seed, compare"; later systems sit on these |
| 2 | V1-10, V1-11, V1-25 | First trade (M0): shop, quote recheck, one exchange, wake-only save |
| 3 | V1-09, V1-12, V1-06, V1-07, V1-08, V1-15, V1-23 | Solo loop (M1): price model, stall, processing, ticket, deposit win |
| 4 | V1-13, V1-17, V1-18, V1-21 (tide) | Fulfilment and labour (M2) |
| 5 | V1-21 (rest), V1-22, V1-03, V1-16 and the suggested modules | Full demo (M3) |
