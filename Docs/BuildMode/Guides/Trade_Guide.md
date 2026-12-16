---
status: draft
type: guide
owner: programming
updated: 2026-12-15
---

# Trading — Guide

> **Scope:** `UYogTradeComponent` (an item container that can trade, for any actor), `AYogTradeStation` (ready-made
> trading object) and the trade panel `UYogTradeWidget`.
> **Audience:** designers, programmers.
> **Companion docs:** [Trade_FuturePlan](../Plans/Trade_FuturePlan.md), [BuildingEconomy_Technical](../Technical/BuildingEconomy_Technical.md),
> [GoldCurrency_Technical](../Technical/GoldCurrency_Technical.md), [Smuggling_Guide](Smuggling_Guide.md),
> [V1 plan](../Plans/V1_UE_DevelopmentPlan.md) (package A5).
> **Last updated:** 2026-12-15

> **Status:** written, **not compiled or play-tested** after the deal-panel redesign.

## The model

Trading is a **deal**: the player builds a draft, looks at the Gold difference, then confirms. Nothing changes hands
before Confirm, and Confirm is all or nothing (design: V1-11 free trade, "draft, quote, confirm").

```text
 Their goods (stock grid of the component) --click--> ORDER (what you receive)
 Your bag --drag--> Your offer (sending grid)         (what you send)

 Net Gold = value of the order - value of the offer
   Net > 0  you pay Net          Net < 0  they pay you          Net = 0  no Gold moves
 Confirm deal: order goes to your bag, offer goes to their stock, Net settles in Gold
```

| Piece | Role |
| --- | --- |
| `UYogTradeComponent` | A `UYogItemContainerComponent` subclass: its grid is the trader's stock, plus the price list, deal rules and panel. One component per trader |
| `AYogTradeStation` | An object with a mesh, interact box and one Trade component |
| `UYogTradeWidget` | The panel: three grids (their goods, your offer, your bag), a summary, Confirm / Clear order / Cancel |

The trade option is **always** offered while `bTradingEnabled` is on. It does not depend on prices or stock.

## Using the panel

| Action | Result |
| --- | --- |
| Click a stack in **Their goods** | +1 to your order (Shift+click = whole stack, right-click = -1) |
| **+1** next to a price row | +1 to your order (also works for unlimited-stock rows, which have no cell) |
| **-1** next to an order line | Takes one back out of the order |
| Drag from **Your bag** into **Your offer** | Sends the stack. Drag it back out to take it back |
| **Confirm deal** | Settles. Greyed out when the deal cannot go through; the reason is shown under the totals |
| **Clear order** | Empties the order (your offer stays) |
| **Cancel and close** | Cancels the deal: everything in Your offer returns to your bag |

A deal is refused, and nothing moves, when: an ordered item is not for sale, the stock is short, you lack the Gold, your
bag cannot hold the order, they cannot afford to pay Net, or their stock grid cannot hold your offer.

## Component fields

| Field | Meaning |
| --- | --- |
| `Columns` / `Rows` / `InitialItems` / `DisplayName` | Inherited from the container: stock grid size (default 6 x 4), starting stock, panel title |
| `AllowedItems` | Inherited. For a trader it is the filter for what the player may send. Empty = anything |
| `PriceList` | Optional prices, see below |
| `bUnpricedItemsFree` | Stock without a price (or buy price 0) can be taken for free. Off = not for sale |
| `Budget` | Gold the trader can pay out when the player comes out ahead. -1 = unlimited. Rises when the player pays |
| `bTradingEnabled` | The one switch for the trade option. `SetTradingEnabled` at runtime |
| `SendColumns` / `SendRows` | Size of the sending grid (default 5 x 3) |
| `TradeEventName` | Conversation effect `Event:<name>` that also opens the panel. Default `OpenTrade`. None = off |
| `ConversationOptionText` | Text of the Trade answer in conversation, default "Trade" |
| `WidgetClass` | Blueprint subclass of the panel. Empty = built-in layout |

| Price field | Meaning |
| --- | --- |
| `Item` | Row name in the item table (`DT_YogItem`) |
| `BuyPrice` | Gold the player pays per unit taken. 0 = cannot be taken |
| `SellPrice` | Gold the trader pays per unit sent. 0 = a gift, worth nothing |
| `bUnlimitedStock` | Always available whatever the grid holds (vending machine). Units sent for such a row are not stored |

The component's stock never accepts drops from the player directly (`bPlayerCanInsert` is off, no dropping on the
ground); items only enter it through a confirmed deal.

## Three kinds of trader

| Kind | Setup |
| --- | --- |
| Street stall / vending machine | `InitialItems` = the goods, `PriceList` = prices. Works now |
| Offering (shrine, gift box) | Empty `PriceList`, `AllowedItems` = what it takes. The player sends items and takes nothing. React in `OnDealCompleted` |
| Quest item demand | Not in the panel yet, see [Trade_FuturePlan](../Plans/Trade_FuturePlan.md). Today the demand board handles demands |

`OnDealCompleted(Deal)` fires after every settled deal with both lists and the Net, so quests, reputation or rewards can
hook in without changing the component.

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
| Click Wood in Their goods 4 times | Order: Wood x4 = 20 Gold. Net: you pay 20. Nothing moved yet |
| Confirm | Gold 100 -> 80, 4 Wood in the bag, stock 46 |
| Drag 3 Wood from the bag into Your offer | Send: Wood x3 = 6 Gold. Net: they pay you 6 |
| Confirm | Gold +6, stock back up by 3 |
| Order 4 and send 3 | Net 14: you pay 14 |
| Add stock with no price, click it | "Not for sale." (turn `bUnpricedItemsFree` on to take it) |
| Fill Your offer, then Cancel | Everything returns to the bag |
| `Budget` 5, send goods worth more | "They cannot afford that." |
| `bUnlimitedStock`, click +1 a lot | Stock shows unlimited, grid unchanged |

Every settled deal logs `DEAL` in `LogYogTrade`. The station logs why its prompt shows or hides (`LogYogTradeStation`).

## Limits

| Limit | Note |
| --- | --- |
| Stock, prices and `Budget` are not saved | Reset on level reload |
| No quality, freshness, batches or fees | The container has no such data yet (see plan, A4) |
| Prices are fixed per trader | Runtime adjustment by AI is future work, see [Trade_FuturePlan](../Plans/Trade_FuturePlan.md) |
| A deal that only fits after the order leaves their stock is refused | The check is conservative: their grid must hold your offer right now |
| The bag grid is drawn small | A 25 x 10 bag is large; the panel draws it at 30 px per cell |
