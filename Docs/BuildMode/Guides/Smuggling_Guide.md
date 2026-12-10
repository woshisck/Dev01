---
status: current
type: guide
owner: design
updated: 2026-12-09
---

# Smuggling — Configuration Guide

> **Scope:** NPC conversations, faction reputation / NPC trust, NPC demand lists, contraband.
> **Audience:** designers, writers, technical designers.
> **Companion docs:** [Smuggling_Technical](../Technical/Smuggling_Technical.md) (code reference),
> [BuildingEconomy_Guide](BuildingEconomy_Guide.md) (items, item lists, game clock), [BuildMode README](../README.md).
> **Last updated:** 2026-12-09

> **Status:** the C++ has not been compiled yet. The DataTable assets and widgets below can only be
> created after the first build.

---

## 1. The loop

```text
 talk to NPC ──> "Got any work?" ──> demand board ──> Accept
      ^                                                  |
      |                                                  v
 rep / trust go up <── Deliver at the same NPC <── get the goods (build, buy, smuggle)
      |
      └── higher rep unlocks better demands and new dialogue; contraband pays more,
          but Security NPCs can inspect and confiscate it
```

| Piece | What it is |
| --- | --- |
| Faction rep | One number per faction (Crew, Security, Syndicate), clamped per faction. Delivering an NPC's demand raises their faction. |
| NPC trust | One number per NPC, -100..100. Personal; gates personal favours and lies. |
| Demand | "Bring me 3 Spice, get 150 Credits." Posted by one NPC, delivered back to the same NPC. |
| Conversation | Table-driven dialogue with conditions and effects. |
| Contraband | Item-table column. Demands for it pay more; `Contraband` conditions and `Confiscate` effects let Security react. |
| Credits | Normal item (`Credits` row). Rewards go into the item backpack; overflow drops at the player's feet. |

## 2. Where things are configured

| What | Where |
| --- | --- |
| Faction / NPC / demand / dialogue tables, max active demands | Project Settings > Yog > **Smuggling** |
| Optional restyled answer list / demand board widgets | Project Settings > Yog > **Smuggling \| UI** (empty = built-in) |
| Contraband flag, Credits item | Item table (`bContraband` column) |
| Dialogue flags | Gameplay tags, `Config/Tags/SmugglingTag.ini` (`Story.Smuggle.*`) |
| Source CSVs | `SourceData/Smuggling/DT_Factions.csv`, `DT_Npcs.csv`, `DT_Demands.csv`, `DT_Dialogue.csv` |

**First-time setup**

1. Build the C++, then reimport `SourceData/Economy/DT_Items.csv` into the item table (new `bContraband` column, new Credits / Spice / StimPack / ForgedPermit / SpareParts / MedSupplies rows).
2. Create four DataTables (e.g. in `/Game/Building/Smuggling/`) with row structs `YogFactionRow`, `YogNpcRow`, `YogDemandRow`, `YogDialogueRow`, and import the matching CSV into each.
3. Assign them in Project Settings > Yog > Smuggling.
4. Nothing to author for the UI: conversation lines use the existing speech-bubble system, and the answer list and demand board have built-in layouts. Create `WBP_Conversation` / `WBP_DemandBoard` (section 7) only to restyle them.
5. Place a Blueprint subclass of `YogNpcCharacter` in a room, give it a mesh, and set **Npc Id** (`Vex`, `Mara` or `Hale` from the sample data).

## 3. Faction table (`YogFactionRow`)

Row name = faction id.

| Column | Meaning |
| --- | --- |
| DisplayName | Name shown in UI. |
| StartRep | Rep at the start of a new game. |
| MinRep / MaxRep | Clamp range. |
| Notes | Free text. |

## 4. NPC table (`YogNpcRow`)

Row name = NPC id, used by `AYogNpcCharacter.NpcId`, demands and dialogue.

| Column | Meaning |
| --- | --- |
| DisplayName | Speaker name in the conversation box. |
| Faction | Faction whose rep this NPC's demands move. Empty = trust only. |
| Conversation | Conversation id started when the player talks to this NPC. |
| Portrait | Optional texture passed to the conversation widget. |
| StartTrust | Trust at the start of a new game. |
| MaxOffers | Demands this NPC posts per game day. 0 = never posts (e.g. a guard). |

## 5. Demand table (`YogDemandRow`)

Row name = demand id. Item lists use the recipe format: `Spice:3; Food` (missing count = 1).

| Column | Meaning |
| --- | --- |
| Npc | NPC that posts the demand and takes the delivery. |
| DisplayName / Description | Board text. |
| Wants | Items taken from the backpack on delivery. |
| Reward | Items given on delivery (usually `Credits:N`). |
| RepReward / TrustReward | Added to the NPC's faction / the NPC on delivery. |
| FailRepPenalty / FailTrustPenalty | Subtracted when the demand expires or is abandoned. |
| MinRep / MinTrust | Only offered while the NPC's faction rep / the NPC's trust is at least this. |
| Condition | Extra condition text (section 8) that must pass for it to be offered. |
| DurationDays | Days to deliver, counting the accept day. 1 = before midnight. 0 = no deadline. |
| Weight | Chance weight in the daily roll. **0 = never rolled**; only an `Offer:<id>` effect posts it (story demands). |
| bRepeatable | Can be offered again after completion or failure. |

**Daily cycle:** at the start of every game day, expired demands fail, then each NPC posts up to
`MaxOffers` eligible demands picked by Weight. Unaccepted offers from the previous day are replaced.
Story offers from `Offer:<id>` stay until accepted. The player can hold at most **MaxActiveDemands** at once.

## 6. Dialogue table (`YogDialogueRow`)

Row name = node id. Row **order matters**: it is the Entry priority and the Choice order.

| Column | Meaning |
| --- | --- |
| Conversation | Groups the rows of one conversation. |
| Type | `Entry`, `Line` or `Choice`. |
| Parent | Choice rows: the Line they answer. |
| Speaker | Line rows: empty / `Self` = the NPC being talked to, `Player`, `Narrator`, or another NPC id. |
| Text | Spoken line or answer text. |
| Next | Line shown next. Empty or `End` closes the conversation. |
| Condition | Entry: must pass to start here. Line: when it fails the line is **skipped** to its Next. Choice: hidden while it fails. |
| Effects | Run when the entry is taken, the line is shown, or the choice is picked. |

**How a conversation runs**

```text
StartConversation(Vex)
  └─ first Entry (table order) whose Condition passes ──Next──> Line
        Line shown (its Effects run)
          ├─ has visible Choices ──> player picks one ──> Choice Effects ──> Choice.Next
          └─ no visible Choices ──> interact key / Advance ──> Line.Next
        Next empty or End ──> conversation closes
```

Always end an Entry list with an unconditional Entry, or the NPC says nothing when no condition passes.

## 7. What the player sees

| Part | Shown by | Notes |
| --- | --- | --- |
| Spoken line | Speech bubble (`UYogBubbleSubsystem`) above the speaker | NPC lines above the NPC, `Player` lines above the player pawn, `Narrator` (or an NPC that is not in the level) in the screen corner. Falls back to the screen corner when the speaker is off screen. Bubble look comes from the existing `WBP` for bubbles. |
| Answers | `YogConversationWidget`, built-in column of numbered buttons at the bottom centre | Only visible while the line has answers. Click to choose. |
| Demand board | `YogDemandBoardWidget`, built-in centred panel | Offers with Accept, your accepted jobs with Deliver / Abandon, Close. Accept is greyed out at the active-demand cap, Deliver while the backpack lacks the goods. |

The interact key advances lines that have no answers. Answers need a mouse click (no gamepad focus yet).

**Restyling (optional).** Create a Widget Blueprint with parent `YogConversationWidget` or `YogDemandBoardWidget`, lay it out, and assign it under Project Settings > Yog > Smuggling | UI. A WBP with a root widget replaces the built-in layout completely.

| Widget | Implement | Call |
| --- | --- | --- |
| `YogConversationWidget` | **On Node Shown** (Node: SpeakerName, Portrait, Text, Choices): draw your own answer buttons. **On Demand Board Cover** (bCovered). | **Choose**(index), **Advance**, **End Conversation**. |
| `YogDemandBoardWidget` | **On Board Refreshed** (Npc, Offers, Active), called again after every change. | **Accept Demand**, **Deliver Demand**, **Abandon Demand**, **Can Deliver**, **Get Deadline Day**, **Close Board**. |

### Talking through objects

Besides `YogNpcCharacter`, you can place a **`YogConversationInteractable`** (Place Actors, or make a Blueprint subclass for the look) to start a conversation by interacting with an object: a terminal, radio, notice board.

| Setting | Meaning |
| --- | --- |
| Npc Id | NPC table row that speaks. The object can front for a person who is not in the level. |
| Conversation Override | Start this conversation instead of the NPC row's. |
| Open Demand Board Only | Skip the dialogue and open the NPC's demand board directly (a notice board). |
| Single Use | Works once per level load. |

Give it a mesh in its Mesh component and resize the Interact Box to set the reach. Same hold-to-interact key and prompt as NPCs. From a Lua map script, **Set Interaction Enabled** turns it on or off. Bubble lines appear above the object.

## 8. Condition syntax

Entries are separated by `;` and must **all** pass. Prefix `!` to negate one entry.
Comparisons: `>=  >  <=  <  =  ==  !=`.

| Condition | Passes when |
| --- | --- |
| `Rep:Syndicate>=20` | Faction rep compares true. |
| `Trust>=10` / `Trust:Hale>=10` | Trust of the NPC being talked to (or the named NPC) compares true. |
| `Item:Spice>=3` / `Item:Spice` | Backpack holds that many (no comparison = at least 1). |
| `Flag:Story.Smuggle.MetVex` | Story flag (gameplay tag) is set. |
| `Day>=3` / `Hour>=20` | Game clock day / hour compares true. |
| `DemandActive:Vex_Permit` | That demand is accepted and not yet delivered. |
| `DemandDone:Vex_Permit` | That demand has been delivered at least once. |
| `CanDeliver` / `CanDeliver:Mara` | The NPC has an active demand the backpack can fulfil now. |
| `HasOffers` / `HasOffers:Mara` | The NPC is offering at least one demand. |
| `Contraband` | Backpack holds any contraband item. |

Example: `Trust>=5; !DemandDone:Vex_Permit; !DemandActive:Vex_Permit`

## 9. Effect syntax

Entries are separated by `;` and run in order.

| Effect | Does |
| --- | --- |
| `Rep:Security+5` / `Rep:Syndicate-5` | Change faction rep. Faction ids cannot contain `+` or `-`. |
| `Trust+3` / `Trust:Hale-2` | Change trust of the NPC being talked to (or the named NPC). |
| `Give:Credits:50` / `Give:Spice` | Add items (overflow drops at the player's feet). |
| `Take:Credits:50` | Remove items. Gate it with an `Item:` condition: a short backpack skips it with a log warning. |
| `Flag:<tag>` / `ClearFlag:<tag>` | Set / clear a story flag (saved scope). The tag must exist in a tag ini. |
| `Offer:<demand>` | Post a demand on its NPC's board now, ignoring Weight (story demands). |
| `Accept:<demand>` | Accept a demand directly, without the board. |
| `Deliver` / `Deliver:<demand>` | Deliver everything deliverable for this NPC / one specific demand. |
| `OpenDemands` / `OpenDemands:Mara` | Open the demand board for this NPC / the named NPC, on top of the conversation. |
| `Confiscate` | Remove every contraband item from the backpack. |
| `Event:<name>` | Fire `OnConversationEvent` for Blueprint / Lua (alarms, spawns, cutscenes). |

Lua or Blueprint can run the same text with `UYogSmugglingLibrary::CheckConditions` / `RunEffects`.

## 10. Test steps (sample data)

1. Place three `YogNpcCharacter` subclasses with Npc Id `Vex`, `Mara`, `Hale`. Give the player some Spice through Starting Stock (`Spice:5; Credits:100`).
2. Talk to **Vex**: the intro bubble plays once (flag `Story.Smuggle.MetVex`), then the hub. "Got any work?" opens the board with up to 3 offers. Accept **Spice Run**.
3. Choose "I have your goods." (visible only while you hold 3 Spice): the Spice is taken, 150 Credits are added, and Syndicate rep +5.
4. Talk to **Hale** while carrying Spice: the inspection branch appears. Try the bribe (needs 50 Credits) and the surrender options.
5. Talk to **Mara** while carrying Spice: she warns you (trust -1) before the hub.
6. Fast-forward past a demand's deadline: it fails at the next day start, and rep and trust drop.

## 11. Common mistakes

| Symptom | Cause |
| --- | --- |
| Talking does nothing | NpcId missing or not in the NPC table, its Conversation has no Entry rows, or no Entry condition passed. Check the `LogYogSmuggling` output. |
| Row missing at runtime | A condition / effect did not parse. The CSV reimport dialog and the log name the row and the bad entry. |
| `flag '...' is not a registered gameplay tag` | Add the tag to `Config/Tags/SmugglingTag.ini` and restart the editor. |
| No bubble appears | Check `LogYogBubble`. A bubble anchored to the screen corner needs `AYogHUD` as the level's HUD class. |
| Choice never shows | Its Condition fails, or Parent does not match the Line row name. |

## 12. Localization

Everything the player reads is `FText`, so it goes through the normal UE gather / translate / compile flow. Source language stays English.

| Text | Where it lives | How it gets translated |
|---|---|---|
| Dialogue lines, answers (`Text`) | `DT_Dialogue` | Gather from assets |
| NPC names (`DisplayName`) | `DT_Npcs` | Gather from assets |
| Demand titles (`DisplayName`) | `DT_Demands` | Gather from assets |
| Item names (`DisplayName`) | `DT_YogItem` | Gather from assets |
| "You", answer numbering, demand board labels and buttons | C++ `LOCTEXT` in `YogConversation` / `YogDemandBoard` namespaces | Gather from source code |

Setup (once):

1. Window > Localization Dashboard > Add New Target, name it `Game`, load policy `Game`.
2. Gather Text from Source Files: include `Source/DevKit`, extensions `h; cpp`.
3. Gather Text from Assets: include `/Game/Building`, extension `uasset; umap`. Tick "Skip gather cache" the first time.
4. Add Native Culture `English (en)`, then Add New Culture `Chinese (Simplified) (zh-Hans)`.
5. Gather Text, then Export All Cultures (PO) and translate `Content/Localization/Game/zh-Hans/Game.po`, or use the Translation Editor in the dashboard.
6. Import All Cultures, Compile Text.

After editing a CSV, reimport it, then Gather again so new rows show up as untranslated.

Test: in PIE use the console `culture=zh-Hans` (or Editor Preferences > Region & Language). Row text in the tables is only replaced once a translation exists; missing entries fall back to English.

Fonts: the engine default font falls back to a system CJK face, which is fine for testing. A project font used for bubbles or widgets must contain the target glyphs before shipping.
