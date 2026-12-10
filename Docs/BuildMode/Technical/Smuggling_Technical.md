---
status: current
type: technical
owner: programming
updated: 2026-12-09
---

# Smuggling — Technical Reference

> **Scope:** conversation, reputation and demand subsystems; condition / effect rules; NPC actor; widget bases.
> **Audience:** programmers.
> **Companion docs:** [Smuggling_Guide](../Guides/Smuggling_Guide.md) (designer setup and syntax),
> [BuildingEconomy_Technical](BuildingEconomy_Technical.md) (items, backpack, game clock).
> **Last updated:** 2026-12-09

> **Status:** written, **not compiled yet**.

---

## 1. Files

| File | Contents |
| --- | --- |
| `Smuggling/YogSmugglingTypes.h` | Row structs (`FYogFactionRow`, `FYogNpcRow`, `FYogDemandRow`, `FYogDialogueRow`), parsed structs (`FYogDemand`, `FYogDemandStatus`, `FYogDialogueNode`), condition / effect structs, `LogYogSmuggling`. |
| `Smuggling/YogSmugglingRules.h` | `YogSmuggling::` parse / evaluate / apply, `GiveItemsToPlayer`, `ConfiscateContraband`; `UYogSmugglingLibrary` (BP / Lua). |
| `Smuggling/YogReputationSubsystem.h` | `UYogReputationSubsystem` (GameInstance): faction + NPC tables, rep, trust. |
| `Smuggling/YogDemandSubsystem.h` | `UYogDemandSubsystem` (GameInstance): demand table, offers, accept / deliver / fail, day roll. |
| `Smuggling/YogConversationSubsystem.h` | `UYogConversationSubsystem` (World, Game / PIE only): dialogue table, session, widgets, player hold. |
| `Smuggling/YogNpcCharacter.h` | `AYogNpcCharacter`: `ACharacter` + `IYogInteractable`, interact box, prompt. |
| `Smuggling/YogConversationInteractable.h` | `AYogConversationInteractable`: any object (mesh + box + prompt) that starts a conversation or opens a demand board on interact. Registration needs an actor that implements `IYogInteractable`, so it is an actor, not a component. |
| `UI/YogConversationWidget.h`, `UI/YogDemandBoardWidget.h`, `UI/YogUiClickProxy.h` | Answer list and demand board. Built-in code layout when no WBP root widget exists; `UYogUiClickProxy` lets code-built buttons run lambdas. |
| Touched | `YogSettings.h` (Smuggling section), `FYogItemRow::bContraband`, `UYogRecipeSubsystem::IsContraband`, `YogInteractPriority::Npc = 35`. |

## 2. Architecture

```text
                    Project Settings > Yog > Smuggling
                    (Faction / Npc / Demand / Dialogue tables)
                                    |
        +---------------------------+------------------------------+
        v                           v                              v
UYogReputationSubsystem     UYogDemandSubsystem            UYogConversationSubsystem
 (GameInstance)              (GameInstance)                  (World)
  RepValues, TrustValues      Statuses per demand             Rows / Entries / ChoicesByParent
  OnRepChanged                OnDemandStateChanged            OnNodeShown, OnConversationEvent
  OnTrustChanged              OnOffersRefreshed               owns WBP instances, holds the player
        ^                      ^        |  HandleDayStarted            |
        |                      |        +<--- UYogGameClockSubsystem   |
        +------- YogSmuggling::EvaluateConditions / ApplyEffects <-----+
                  (also reads UYogItemBackpackComponent, UStoryEngineSubsystem flags,
                   UYogRecipeSubsystem contraband, UYogGroundItemSubsystem overflow)

AYogNpcCharacter --TryInteract--> StartConversationWithNpc(NpcId)
AYogPlayerControllerBase::OnInteractPressedRaw --> Advance()
```

**Why the scopes:** rep, trust and demand progress must survive Ark room streaming and level travel,
so they live on the game instance. A conversation is bound to the pawn, the controller and widgets
in one world, so it is a world subsystem.

## 3. Conditions and effects

- Parsed once at table load (`ReloadTables`) into `FYogCondition` / `FYogEffect`. A row whose text
  fails to parse is dropped with an error. `OnPostDataImport` reports the same errors in the CSV
  reimport dialog.
- Flags are `UStoryEngineSubsystem` flags (`EStoryFlagScope::Save`) keyed by gameplay tag. Parsing
  rejects unregistered tags.
- `ApplyEffects` never touches UI. It returns `FYogEffectSignals` (`OpenDemandsNpc`, `Events`). The
  caller handles them *after* moving to the next node, so a board opened by a choice sits on top of
  the following line.
- Context NPC: `Trust`, `CanDeliver`, `HasOffers`, `Deliver` and `OpenDemands` without a key use the NPC being talked to (`ResolveNpc`).

## 4. Demand state machine

```text
 None ──roll / Offer──> Offered ──Accept──> Active ──Deliver──> Completed (TimesCompleted++)
  ^                      |  (unpinned offers     |                   |
  |                      |   reset each day)     +──Abandon / deadline──> Failed
  +──────────────────────+                                            |
          bRepeatable: Completed / Failed may be offered again <──────+
```

| Rule | Where |
| --- | --- |
| Day roll: expire overdue, then re-roll unpinned offers per NPC (weighted, without replacement, `MaxOffers` minus pinned) | `HandleDayStarted` → `ExpireOverdue`, `RollOffers` |
| First roll | `FWorldDelegates::OnWorldInitializedActors` for the first game world (`LastRolledDay == 0`) |
| Eligibility | not Active, `CanTakeAgain`, faction rep ≥ MinRep, trust ≥ MinTrust, `Conditions` pass |
| Deadline | `AcceptedDay + DurationDays - 1`; fails at the first day start greater than it |
| Delivery | `RemoveItems(Wants)` (all or nothing) → `GiveItemsToPlayer(Reward)` → rep / trust |

## 5. Conversation session

| Step | Behaviour |
| --- | --- |
| Start | First passing Entry; `HoldPlayer(true)` → `EnterConversationMode` and bind `OnInteractPressedRaw`; answer widget created (settings class or built-in) and added at Z 20. |
| GoTo | Line with failing Condition → skip to its Next (depth guard 32). Otherwise run Effects, rebuild node (visible choices), show the bubble, update the answer widget, broadcast, then handle signals. |
| Choose | Re-checks the choice condition (state may have changed); on failure it only redraws. |
| Demand board | Z 30. Covers the conversation and redraws the current node on close. Opening one standalone also holds the player. No widget class = not opened (it could never be closed). |
| End | Board closed, widget removed, `ExitConversationMode`, `OnConversationEnded`. `AYogNpcCharacter::EndPlay` ends a conversation with itself (room streamed out). |

### Lines as bubbles

`PresentLineBubble` calls `UYogBubbleSubsystem::RequestBubbleText` with `YogBubblePriority::Story`, anchor `Auto`, and a 3600 s duration; the previous line's bubble is dismissed first (`DismissBubbleFor`, bubbles are keyed per speaker). **Blocking bubbles are not used on purpose:** `FinishBlocking` calls `ExitConversationMode`, which would release the player between lines of one conversation. The bubble subsystem's own interact binding is inert unless a blocking bubble runs, so only this subsystem advances.

Speaker actor: `Player` → first controller's pawn; the active NPC → `ActiveNpcActor`; another NPC id → the `AYogNpcCharacter` with that `NpcId`; `Narrator` / unknown → null (screen corner).

## 6. Known gaps

| Gap | Note |
| --- | --- |
| Save / load | Rep, trust and demand statuses are not written to `UYogSaveGame` yet; story flags are. Add serialization when the Ark save format is decided. |
| Gamepad choice navigation | Interact advances lines; choosing needs mouse or WBP focus handling. |
| Security inspections | Only through dialogue (Hale sample). No automatic patrols or scans yet. |
| Localization | Table `FText` columns are localizable; the CSV pipeline does not gather them yet. |
| Multiplayer | Single local player assumed (`GetFirstPlayerController`). |
