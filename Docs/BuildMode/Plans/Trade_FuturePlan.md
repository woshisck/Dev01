---
status: draft
type: plan
owner: programming
updated: 2026-12-15
---

# Trading — Future Plan

> **Scope:** what the trade component deliberately does not do yet, and where each piece would plug in.
> **Audience:** programmers, designers.
> **Companion docs:** [Trade_Guide](../Guides/Trade_Guide.md), [V1 plan](V1_UE_DevelopmentPlan.md) (package A5),
> [Smuggling_Guide](../Guides/Smuggling_Guide.md).
> **Last updated:** 2026-12-15

**Status:** nothing here is built. The current system is the deal panel in [Trade_Guide](../Guides/Trade_Guide.md).

## 1. Runtime management by AI (first priority after the panel works)

NPCs will later manage their own trade at runtime: restock, change prices, hold or pay out Gold, and decide what they
take. The component keeps its state in plain fields, so the AI needs small setters rather than a redesign.

| Need | Where it plugs in | Work |
| --- | --- | --- |
| Change prices | `PriceList` rows (`BuyPrice`, `SellPrice`) | `SetPrice(Item, Buy, Sell)` that broadcasts `OnTradeChanged` so an open panel redraws |
| Change what is taken | `AllowedItems` | `SetAllowedItems`; the open sending grid copies it at open time, so reapply on change |
| Change stock | the stock grid (`AddItem` / `RemoveItem`) | Already possible; AI calls them and the panel updates through the slot events |
| Change cash | `Budget` / `LiveBudget` | `SetBudget` / `AddBudget` that broadcast `OnTradeChanged` |
| Decide per deal | `OnDealCompleted`, plus a new "before confirm" hook | A `CanAcceptDeal(Deal)` interface the AI implements, called in `EvaluateDeal` so it can refuse with a reason |
| Counter-offer / haggling | the deal draft | See section 3 |

Open question: should the AI act only between visits, or while a panel is open? Between visits is much simpler (the
panel never sees a price change mid-deal). The panel already re-evaluates on every change, so mid-deal edits are safe
once the setters broadcast.

## 2. The three trade kinds from the design

| Kind | Design source | State | Missing |
| --- | --- | --- | --- |
| Street stall | V1-12 stall business, V1-11 free trade | Works as a priced stock | Opening hours, a stall keeper who sells for you, occupying listed batches (V1-05), night closing |
| Offering | gifts for reputation or rewards | Works as an unpriced trader that takes gifts | A reward on `OnDealCompleted` (reputation, item, story flag); a per-item "value" for reputation instead of Gold |
| Quest item demand | V1-13 orders, the existing demand board | Not in the panel | A demand list on the trader (wanted item + count + reward); the panel marks wanted items and the deal pays the reward when the offer covers the demand |

The demand board (`UYogDemandSubsystem`) already posts per-NPC demands with deadlines. Decision to make: let the trade
panel read the NPC's active demands and offer to settle them in the same deal, or keep demands on their own board and
have trade stay purely commercial. Settling in the panel feels more natural for "bring me 3 Wood" requests.

## 3. Deal depth taken from V1-11

| Item | Design text | Plan |
| --- | --- | --- |
| Fees | Net settled "with fees" | A fee rate on the component applied to Net; shown as its own summary line |
| Counter-offer | NPC purchase judgment and haggling (FNC-02-026) | After Confirm the trader may answer with a different Net once; reject = nothing moves and the draft is kept, never re-rolled |
| Small deals auto-accept | "small amounts automatic, special deals get one re-quote" | A threshold under which the trader accepts without judging |
| Two lists stored apart | "net is not a unit price" | Already true: `Receive` and `Send` stay separate in `FYogTradeDeal` |
| Goods become invalid | "either side's goods invalid: whole deal does not move" | Already true for stock and space; freshness and batches need A4 |
| Reference prices by permission | V1-05: show reference prices only with market access | Hide the price rows unless the player has the permission |

## 4. Other follow-ups

| Item | Note |
| --- | --- |
| Persist stock, prices and `Budget` | Needs the save system to cover actor-owned containers |
| Drag from Their goods | The stock grid is click-only on purpose; dragging would imply taking without paying |
| Pause rules | V1-05: formal trade forces a pause; hook into the game clock pause sources |
| Gamepad | The panel needs focus navigation; clicks and drags are mouse-only |
| Panel layout | The built-in layout is a code fallback; a designer WBP can replace it (`WidgetClass`, `GridWidgetClass`) |
