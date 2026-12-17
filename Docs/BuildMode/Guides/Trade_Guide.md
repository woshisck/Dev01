---
status: draft
type: guide
owner: programming
updated: 2026-12-16
---

# Trading — Guide

> **Scope:** `UYogTradeComponent` (an item container that can trade, for any actor), `AYogTradeStation` (ready-made
> trading object) and the trade panel `UYogTradeWidget`.
> **Audience:** designers, programmers.
> **Companion docs:** [Trade_FuturePlan](../Plans/Trade_FuturePlan.md), [BuildingEconomy_Technical](../Technical/BuildingEconomy_Technical.md),
> [GoldCurrency_Technical](../Technical/GoldCurrency_Technical.md), [Smuggling_Guide](Smuggling_Guide.md),
> [V1 plan](../Plans/V1_UE_DevelopmentPlan.md) (package A5).
> **Last updated:** 2026-12-16

> **Status:** the two-offer deal model (items + Gold on both sides) is written, **not compiled or play-tested**.

## The model

Trading is a **deal** between two offers: the player builds a draft, looks at the verdict, then confirms. Confirm is all
or nothing (design: V1-11 free trade, "draft, quote, confirm").

Each side puts **items and Gold** on the table, and everything has a value in Gold, so the whole deal is one comparison:

```text
 YOUR OFFER                                  THEIR OFFER
 items from your bag  (value = SellPrice)    items from their stock  (value = BuyPrice)
 + Gold you add                              + Gold they add
 = YourTotal                                 = TheirTotal

 YourTotal >= TheirTotal  and  both offers fit  ->  the deal goes through
   YourTotal < TheirTotal   "Your offer is short by N Gold"   (Confirm greyed out)
   YourTotal = TheirTotal   Ready to trade
   YourTotal > TheirTotal   still allowed; the extra is a gift to the trader
```

Your items leave the bag when you add them and come back if you take them out again or cancel. Their items stay in the
stock until Confirm. On Confirm: their items go to your bag, your items go to their stock, you pay `YourGold` and they
pay `TheirGold`.

| Piece | Role |
| --- | --- |
| `UYogTradeComponent` | A `UYogItemContainerComponent` subclass: its grid is the trader's stock, plus the price list, deal rules and panel. One component per trader |
| `AYogTradeStation` | An object with a mesh, interact box and one Trade component |
| `UYogTradeWidget` | The panel, two offers side by side: Your offer (blue) and Their offer (green), each with an item grid, a Gold stepper, a total value and a shelf of what that side could still add. Below: you will receive / give, the verdict, Cancel, Confirm. Layout reference: `当面交易.html` (`SUB-02-05_买卖与议价/交互`) |

The trade option is **always** offered while `bTradingEnabled` is on. It does not depend on prices or stock.

## Making a trade component the player's backpack

`UYogTradeComponent` derives from `UYogItemBackpackComponent`, so one component class can be a trader's stock or the
player's own bag.

| Step | Detail |
| --- | --- |
| 1 | Add a Yog Trade component to the **player character** Blueprint (`BP_PlayerCharacterBase`) |
| 2 | Tick **Is Player Backpack**. Set `Columns` / `Rows` (the default is 6 x 4; the old backpack was 25 x 10) and `InitialItems` |
| 3 | Play. Tab, ground pickups, building ports, fishing, production and the trade panel's "From your bag" shelf all use this component |

Without the tick, a trade component on the player is just another container and nothing reads it: the player's bag
stays the default `ItemBackpack` on the controller. The bag is looked up through `UYogItemBackpackComponent::FindOnPlayer`
(pawn first, then controller, then player state). The component on the pawn is rebuilt when the pawn respawns, so its
items do not survive a respawn; the controller's default bag does. `StartingStock` from Project Settings is only added when
`Seed Starting Stock` is ticked on the component (off by default on trade components).

## Using the panel

| Action | Result |
| --- | --- |
| Click an item in the shelf under **Their offer** ("From their goods") | +1 of it in their offer. **All** adds everything left. Unlimited-stock rows are listed too |
| Click an item in the shelf under **Your offer** ("From your bag") | Moves 1 from your bag into your offer. **All** moves the whole stack |
| Click an item inside either offer grid | Takes 1 back out (Shift = the whole stack) |
| **-10 / - / + / +10** or type in a **Gold** box | Sets the Gold that side adds. Yours is capped by your wallet, theirs by their cash (`Budget`) |
| **Confirm trade** | Settles. Greyed out when the deal cannot go through; the verdict line says why |
| **Cancel** | Cancels the deal: everything in Your offer returns to your bag |

Each offer holds at most `SendColumns x SendRows` cells (default 5 x 2 = 10), counted in stacks. A deal is refused, and
nothing moves, when: your total is below theirs, an item they give is not for sale, the stock is short, you lack the
Gold, they cannot pay their Gold, your bag cannot hold what you receive, or their stock grid cannot hold what you give.

## Component fields

| Field | Meaning |
| --- | --- |
| `Columns` / `Rows` / `InitialItems` / `DisplayName` | Inherited from the container: stock grid size (default 6 x 4), starting stock, panel title |
| `AllowedItems` | Inherited. For a trader it is the filter for what the player may send. Empty = anything |
| `PriceList` | Optional prices, see below |
| `bUnpricedItemsFree` | Stock without a price (or buy price 0) can be taken for free. Off = not for sale |
| `Budget` | The trader's cash: the most Gold it can add to its offer. -1 = unlimited (capped at 999999 in the panel). Rises by the Gold you add, falls by the Gold they add |
| `bTradingEnabled` | The one switch for the trade option. `SetTradingEnabled` at runtime |
| `SendColumns` / `SendRows` | Size of **both** offer grids (default 5 x 2 = 10 cells). The most either side can put on the table |
| `TradeEventName` | Conversation effect `Event:<name>` that also opens the panel. Default `OpenTrade`. None = off |
| `ConversationOptionText` | Text of the Trade answer in conversation, default "Trade" |
| `WidgetClass` | Blueprint subclass of the panel. Empty = built-in layout |

| Price field | Meaning |
| --- | --- |
| `Item` | Row name in the item table (`DT_YogItem`) |
| `BuyPrice` | Value of one unit when it is in **their** offer. 0 = cannot be taken |
| `SellPrice` | Value of one unit when it is in **your** offer. 0 = a gift, worth nothing |
| `bUnlimitedStock` | Always available whatever the grid holds (vending machine). Units sent for such a row are not stored |

The component's stock never accepts drops from the player directly (`bPlayerCanInsert` is off, no dropping on the
ground); items only enter it through a confirmed deal.

## Three kinds of trader

| Kind | Setup |
| --- | --- |
| Street stall / vending machine | `InitialItems` = the goods, `PriceList` = prices. Works now |
| Offering (shrine, gift box) | Empty `PriceList`, `AllowedItems` = what it takes. The player sends items and takes nothing. React in `OnDealCompleted` |
| Quest item demand | Not in the panel yet, see [Trade_FuturePlan](../Plans/Trade_FuturePlan.md). Today the demand board handles demands |

`OnDealCompleted(Deal)` fires after every settled deal with both item lists, both Gold amounts, both totals and `Net`
(`YourGold - TheirGold`), so quests, reputation or rewards can hook in without changing the component.

## Reaching the panel

| Actor | Setup |
| --- | --- |
| Object (vending machine, counter) | Place `AYogTradeStation`. Hold interact opens the panel |
| Character | Add `YogTradeComponent` to the character Blueprint. A **Trade** answer is added to its conversation automatically |
| Anything else | Add the component and call `OpenTrade(Player)`. `UYogTradeComponent::FindTradeOn(Actor)` finds it |

### Character: trade in conversation

With a Trade component on the character, a **Trade** answer is added to every dialogue line that has answers while the
player talks to it. A closing line (no answers, ends the conversation) becomes a **Trade / Leave** menu, so the option is
never skipped. Picking Trade opens the panel on top of the conversation; the answers underneath hide and return when the
panel closes. No dialogue table edit is needed. The character must be an `AYogNpcCharacter` with an Npc Id that has a
dialogue. To place the option yourself, add a choice with effect `Event:OpenTrade` (`TradeEventName`).

## Station setup (quick test)

1. Place `AYogTradeStation` (or a Blueprint of it); set a static mesh.
2. Select its Trade component: `InitialItems` = `Wood x50`, `PriceList` = `Wood`, BuyPrice 5, SellPrice 2.
3. Play, run `Yog_SetGold 100`, hold interact in the box.

| Check | Expected |
| --- | --- |
| Click Wood in "From their goods" 4 times | Their offer: Wood x4, TOTAL VALUE 20 Gold. Verdict: "Your offer is short by 20 Gold". Nothing moved yet |
| Type 20 in YOU ADD GOLD | Both totals 20, verdict "Ready to trade", Confirm enabled |
| Confirm | Gold 100 -> 80, 4 Wood in the bag, stock 46 |
| Click Wood in "From your bag" 3 times | Your offer: Wood x3, TOTAL 6 Gold. Their total 0: allowed, the 6 is a gift |
| Put Wood x4 in their offer, Wood x3 in yours, add 14 Gold | 20 = 20: Ready. You pay 14 net |
| Put 5 Gold in THEY ADD GOLD, offer Wood x3 (6 Gold) | Your 6 >= their 5: Ready. Confirm: Gold +5 |
| Add stock with no price | Shown as "not for sale" (turn `bUnpricedItemsFree` on to take it) |
| Fill Your offer, then Cancel | Everything returns to the bag |
| `Budget` 5, try THEY ADD GOLD 50 | The box stops at 5 (their cash) |
| `bUnlimitedStock` | Listed as "(unlimited)" in their shelf; their grid still holds only the cells you added |

Every settled deal logs `DEAL` in `LogYogTrade`. The station logs why its prompt shows or hides (`LogYogTradeStation`).

## Limits

| Limit | Note |
| --- | --- |
| Stock, prices and `Budget` are not saved | Reset on level reload |
| No quality, freshness, batches or fees | The container has no such data yet (see plan, A4) |
| Prices are fixed per trader | Runtime adjustment by AI is future work, see [Trade_FuturePlan](../Plans/Trade_FuturePlan.md) |
| A deal that only fits after their items leave the stock is refused | The check is conservative: their grid must hold your offer right now |
| No drag and drop into the panel | Items are added by clicking the shelves (the bag is 25 x 10, too big to show inside the panel). The shelves list items by name, without icons |
| Both prices come from one list | An item has a `BuyPrice` (its value on their side) and a `SellPrice` (its value on yours); with equal prices the trade is symmetric |
| Overpaying is allowed | `Surplus > 0` is accepted as a gift. To require an exact match, refuse `Surplus != 0` in `EvaluateDeal` |
