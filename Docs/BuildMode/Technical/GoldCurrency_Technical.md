---
status: current
type: technical
owner: programming
updated: 2026-12-14
---

# Gold Currency — Technical Reference

> **Scope:** the existing per-run Gold currency (`UYogRunEconomySubsystem`), where it is used, and how it
> relates to Credits and the building-mode item economy.
> **Audience:** programmers.
> **Companion docs:** [BuildingEconomy_Technical](BuildingEconomy_Technical.md),
> [Smuggling_Technical](Smuggling_Technical.md), [BuildMode README](../README.md).
> **Last updated:** 2026-12-14

Found by a header read and a grep on 2026-12-14. The `.cpp` and the building-mode economy were not read,
so any link between Gold and `YogRecipeSubsystem` is unverified.

---

## 1. Summary

A Gold subsystem already exists. Do not add a second one.

| Item | Value |
| --- | --- |
| Class | `UYogRunEconomySubsystem` (`UGameInstanceSubsystem`) |
| Header | `Source/DevKit/Public/System/YogRunEconomySubsystem.h` |
| Source | `Source/DevKit/Private/System/YogRunEconomySubsystem.cpp` |
| Lifetime | GameInstance, so Gold survives the `OpenLevel` of every room transition |
| Scope | Per run. `ResetForNewRun()` zeroes it; `UYogGameInstanceBase::ClearRunState` calls that on death and hub return |
| Persistence | Delegated to `UYogSaveSubsystem` through `FRunCheckpointData::CurrentGold` |

---

## 2. API

| Function | Exposure | Behavior |
| --- | --- | --- |
| `GetGold()` | BlueprintPure | Current balance |
| `CanAfford(Cost)` | BlueprintPure | `Gold >= Cost` |
| `AddGold(Amount)` | BlueprintCallable | Grants gold and records lifetime earnings. Ignores `Amount <= 0` |
| `SpendGold(Amount)` | BlueprintCallable | Returns `false` and leaves Gold untouched when the balance is insufficient |
| `RestoreGold(Amount)` | C++ only | Writes Gold directly without touching lifetime earnings. For checkpoint restore and cheats |
| `ResetForNewRun()` | C++ only | Zeroes Gold |
| `OnGoldChanged(int32 NewGold)` | BlueprintAssignable | `FOnGoldChanged` dynamic multicast |

---

## 3. Persistence

| Field | Location | Meaning |
| --- | --- | --- |
| `CurrentGold` | `FRunCheckpointData` (`YogSaveGame.h`) | Per-run balance |
| `TotalGoldEarned` | `YogSaveGame.h` | Lifetime statistic, written by `UYogSaveSubsystem::RecordGoldEarned()` from `AddGold` |

`RestoreGold` skips `RecordGoldEarned` on purpose. Re-recording on restore would inflate the lifetime total.

---

## 4. Where Gold is used

| Area | Files / symbols |
| --- | --- |
| Loot | `ELootType::Gold` and its `Amount` edit condition (`LevelFlowTypes.h`); `ARewardPickup` (`GoldImmediateGrantFX`, `GoldImmediateGrantIcon`, `K2_OnGoldLootGranted`); `UYogLootSubsystem` |
| Shop / runes | `RuneConfig.GoldCost` (`RuneDataAsset.h`), sell price = `GoldCost / 2` via `GetSellPrice()`; `UBackpackGridComponent` selling refunds `GoldCost / 2`; `ShopDataAsset` (`OverrideGoldCost`); `ShopSelectionWidget` (`RefreshGoldText`) |
| HUD | `PlayerCommonInfoWidget` (`SetGold`, `HandleGoldChanged`, `GoldRow` / `GoldIcon` / `GoldText`) |
| Item backpack screen | `UYogItemBackpackWidget` shows a `Gold  N` row under the grid, bound to `OnGoldChanged`. The default code-built layout adds it; a WBP subclass can place its own `GoldText` TextBlock. Display only, not compile-verified |
| Cheat | `Yog_SetGold(int32)` in `Cheater.h` |

---

## 5. Related currencies and economies (not Gold)

| System | Relationship |
| --- | --- |
| Credits | Separate smuggling currency. It is an item in the item backpack (`Credits` at `YogSaveGame.h:160`; `Give:Credits:50` in `YogSmugglingRules.h`). Not routed through `UYogRunEconomySubsystem` |
| Building economy | Items and recipes live in `YogRecipeSubsystem` and `DT_Items.csv` (see [BuildingEconomy_Technical](BuildingEconomy_Technical.md)). No Gold link was checked |
| Meta progression | `YogMetaProgressionSubsystem` and `MetaTypes.h` matched the grep for currency terms. Not inspected, so do not assume it shares Gold |

---

## 6. Open questions

| Question | Why it matters |
| --- | --- |
| Is Gold meant to be per-run in building mode? | `ResetForNewRun` zeroes it on death and hub return. A persistent build-mode economy may want a different owner |
| Should Gold and Credits be unified or stay separate? | Two currencies with different storage (subsystem vs backpack item) |
| Does building production or selling touch Gold? | Not checked |
