# Dungeon RTS — Implementation Status

| Field | Value |
|---|---|
| Scope | Vertical slice of `Manual_DungeonRTS.md`, roadmap phases 0–5 plus basic economy and RPG persistence |
| Audience | Programmers, then designers tuning waves and units |
| Companion | `Manual_DungeonRTS.md` (the Master TDD this slice follows) |
| Source | `Source/DevKit/{Public,Private}/DungeonRTS/`, tests in `Private/Tests/DungeonTests.cpp` |
| Status | UE 5.8 DevKitEditor built. All 32 dungeon tests passed headlessly. |
| Last updated | 2026-12-31 |

## 1. How to launch

### Runtime castle prototype

Follow the [castle playtest guide](DungeonRTS_CastlePlaytest.md) to build and verify the stair underpass.

Room placement includes walls at no additional cost. The cutaway refreshes the placed room and its neighbors using the same deck links as movement. Shared edges become partitions except at linked doorways. The exterior follows the combined footprint, with battlements, corner towers and a gatehouse facing the main entrance. Changing the lowest floor also refreshes the foundations and terrain.

Play `/Game/RTS/RTS_Castle`. The castle starts paused with the keep closed. Click or press **F5** for the interior cutaway, then press **Space** to run. **F5** switches views without changing simulation speed. The optional `-CastleCutaway` launch argument starts in the running interior view. The Raven map uses its existing floor sections.

The gatehouse follows the outer end of the first branch. Invaders spawn at its interior landing and return there with loot. The other three branches provide room connections. The bridge and gatehouse are visual geometry outside the simulation grid.

Hold **F4** for controls. Hover over a room card to see its effect and size. Select a unit for HP, attack, armor and experience progress. The HUD shows up to three recent events.

Choose a bottom card or press Q (corridor), Z (treasury), V (kitchen), N (bedroom), M (barracks), I (mine), J (resource room), U (stairs up) or L (stairs down). Cover an open doorway, press R to rotate the footprint or E to turn the next doorway, then click to build. Hold Shift to place multiple rooms. Right-click to cancel. Space pauses waves while you build.

Stairs change the branch elevation by 360 cm. Each overlapping tile needs 260 cm between floor surfaces, so a crossing can pass under a raised gallery or the high end of a stair. The low end blocks construction. A* and invader flow fields follow the room's floor and its doorway links. Movement orders on overlapping tiles select the upper surface. To send a guard underneath, target the exposed floor beyond the crossing.

The grassy terrain, river and trees are decorative. They do not create extra entrances or walkable cells.

`/Game/RTS/RTS_Dungeon` uses the castle interior. On start and restart, the simulation reads the axis-aligned static mesh slabs tagged `DungeonCastleFloor`. Keep their edges on 200 cm boundaries and preserve the entrance, lair, relic and hoard locations in DungeonGenerator.cpp. The internal movement and placement cells are invisible. Areas outside the slabs block movement, sight and digging. Maps without tagged slabs use the original generated rooms.

### Quick defense playtest

The editor, game and [PlayDungeonRTS.bat](../../PlayDungeonRTS.bat) default to `RTS_Castle`; the launcher compiles DevKitEditor and starts a standalone window. To test Raven, open `RTS_Dungeon` and press Play, or close the editor and run `.\PlaytestMain.bat -Branch DungeonRTS` from the Dev01 directory. That launcher builds DevKitEditor first and opens the castle map in a standalone window when it is present; older checkouts without the map use the generated dungeon on `/Engine/Maps/Entry`. Add `-CheckOnly` to inspect the chosen map and editor without compiling. Set `DUNGEON_MAP=RTS_Dungeon` before running `PlayDungeonRTS.bat`, or set `DUNGEON_UE_ROOT` to use another matching engine installation.

1. Press **Home** to center on the lair. Box-select the goblins and right-click the approach between the entrance and the relic.
2. Note the gold counter. Hover over open ground near the defenders, open the console and run `DungeonSpawnKnight`. Press **F** to follow the knight's location. With default stats, killing this knight adds 14 gold.
3. Press **F1** with at least 50 gold. Check that a warrior appears near the lair and gold drops by 50. An unaffordable order should leave the balance and army unchanged.
4. Press **F6** during the countdown to test the formation against a full wave. Watch whether any adventurers reach the relic. Use **Space** to pause and **Tab** to change speed.

| Method | Steps |
|---|---|
| Console / PIE URL | Open any map with `?game=/Script/DevKit.DungeonGameMode` |
| World setting | Set the map's **GameMode Override** to `DungeonGameMode` |

Tunables live in **Project Settings > Game > Dungeon RTS** (`FDungeonSimSettings`): grid size, economy, wall health, wave sizes, `WavesToWin`, `bInstantConstruction` (skip workers while prototyping).
Unit stats come from built-in defaults unless `UDungeonUnitDefinition` assets are listed in the same settings page.

### Room bonuses and income

A bonus applies to the player's units while they stand inside a built room, and ends when they leave. The throne room grants none. Values live in the room table in `DungeonRooms.cpp`.

| Room | Bonus |
|---|---|
| Corridor | +30% move speed |
| Treasury | +3 armor |
| Kitchen | +1 HP per second |
| Bedroom | +20% attack speed |
| Barracks | +5 attack damage |
| Mine (`I`, 3×3, 20 stone) | +10 stone and +10 gold per second, per room |
| Resource Room (`J`, 3×3, 8 stone) | +1 stone per second, per room |

Each income room pays after its first full simulation second and every second thereafter, regardless of occupancy.

Workers are disabled (`bWorkersEnabled` off): they cannot be recruited, none start in the dungeon, and dig and build orders complete instantly.

### Hero looter raid (not yet compiled or tested)

Open a map with `?game=/Script/DevKit.DungeonLooterGameMode` or set it as the GameMode Override. Each wave is one `HeroLooter`, 25% tougher every raid. The hero empties chests first, then takes stockpile gold at the throne, and runs for the entrance. Killing the hero returns the gold. The player loses when `LooterGoldToLose` gold has left the dungeon (or the relic breaks) and wins after `WavesToWin` raids.

| Skill | Trigger | Effect | Cooldown |
|---|---|---|---|
| Charge | Target 200-700 cm away, in sight | 3x speed for up to 0.8 s, double-damage hit | 8 s |
| Shield | Enemy within 300 cm | 80% less damage from the front 120 degrees for 3 s | 10 s |
| Heal | Below 45% health | Stands for 1.5 s, restores 35% of max health | 15 s |

Building a room no longer spawns a unit. Recruit with F1 and F2.

## 2. Controls

| Input | Action |
|---|---|
| Arrow keys / screen edge / mouse wheel | Pan / pan / zoom |
| Left click, drag | Select, box select (Shift adds) |
| Double click a unit | Select every unit of the same type visible on screen (Shift keeps the current selection) |
| Ctrl+0–9 / 0–9 | Save / recall control group |
| Right click | Move, or attack an enemy under the cursor (Shift queues) |
| A, P | Armed attack-move, armed patrol (then left click the destination) |
| H, S, X | Hold position, stop, retreat to lair |
| D, W, E, T | Dig, wall, reinforced wall, trap (left drag a rectangle) |
| R, C | Remove structure or chest, cancel designation |
| G | Build an iron gate (drag across a doorway; built open) |
| O | Open or close the gate under the cursor, with every connected gate cell |
| B | Place a treasure chest; click it again to add gold |
| F1, F2, F3 | Recruit goblin warrior, goblin archer, goblin worker |
| Space, Tab | Pause, cycle speed 1x/2x/3x |
| F10 | Debug statistics and path overlay |
| F | Jump the camera to the next living hero (press again to cycle) |
| Home | Jump the camera to the lair |
| F6 | Beta test: start the next wave now |
| Enter | Restart after victory or defeat |
| Esc | Leave the current build mode |

Beta-test console commands. Units appear free at the cursor cell, or at the lair if the cursor is off the map. `Count` is optional (default 1, max 30), and groups fan out around the cursor.

| Command | Spawns |
|---|---|
| `DungeonSpawn <UnitID> [Count]` | Any unit by ID: `GoblinWarrior`, `GoblinArcher`, `Worker`, `Knight`, `HumanArcher`, `Sapper`, `Thief`, `Looter` |
| `DungeonSpawn Looter` | Treasure hunter with 100 HP. From wave 2, one Looter replaces the first thief each wave. Below 60% HP it automatically casts Second Wind once, healing 30% of max HP even during escape. Watch the event log for the cast. |
| `DungeonSpawnGoblinWarrior [Count]` | Goblin warrior (monster side) |
| `DungeonSpawnGoblinArcher [Count]` | Goblin archer (monster side) |
| `DungeonSpawnKnight [Count]` | Hero knight |
| `DungeonSpawnHumanArcher [Count]` | Hero archer |
| `DungeonAddStone [Amount]` | Add stone (default 500, negative removes) |
| `DungeonAddGold [Amount]` | Add gold (default 500, negative removes) |
| `DungeonAddResources [Stone] [Gold]` | Add both (500 each with no arguments) |

Input is polled from raw keys, so no Input Mapping Context assets are needed.
Move and attack-move request paths on the first simulation step that processes the order. Autonomous AI still runs once every four steps. Groups use up to four destinations per walkable cell (100 units apart by default). Oversized units cause the group to use one destination per cell. Workers move without engaging on attack-move.
If a CommonUI root widget is active in the viewport it may swallow keys; this mode does not create one.

## 3. Architecture

```
Presentation   UDungeonPresentationSubsystem   chunked ISM geometry, pooled unit ISMs, interpolation
               ADungeonHUD / ADungeonPlayerController / ADungeonCameraPawn
Gameplay       ADungeonGameMode               start, restart, camera framing
               UDungeonSimulationSubsystem    owns the sim, fixed-step tick, event delegate
Simulation     FDungeonSimulation (plain C++) 20 Hz step, 15 ordered phases (manual 16.3)
               FDungeonNavigation             A*, flow fields, request queue, path pool
               FDungeonUnitStorage            SoA + generational handles
               FDungeonCharacterManager       persistent monster identity, XP, levels
Data           FDungeonGrid                   flat cells, chunks, grid + navigation revisions
               FDungeonStructureStore         walls, traps, relic, treasure
               UDungeonSettings / UDungeonUnitDefinition
```

Rules the slice keeps:

| Rule | Where |
|---|---|
| The simulation never touches UObjects or actors, so it runs headless in tests | `FDungeonSimulation` |
| Input only produces `FDungeonCommand`; the sim validates and executes it at the start of a step | `ADungeonPlayerController` |
| Presentation never writes back into the simulation | `UDungeonPresentationSubsystem` |
| Terrain and structure are separate; terrain cannot change under a structure | `FDungeonGrid::SetTerrain` |
| Unit handles carry a generation; stale handles are dropped at command time | `FUnitHandle` |
| Subsystems stay dormant until `StartSimulation`, so other maps pay nothing | `IsTickable` overrides |

Units are rendered as one instanced component per unit definition. Dungeon geometry is one instanced component per chunk per layer, rebuilt only when the grid marks the chunk dirty.

## 4. Manual coverage

| Manual area | Roadmap phase | Status |
|---|---|---|
| Grid, chunks, revisions, controlled mutation | 1 | Built |
| Chunked instanced rendering, camera, selection | 1–2 | Built (placeholder shapes) |
| Unit storage, handles, spatial buckets | 2 | Built |
| A*, flow fields, siege-aware costs, path queue | 3 | Built |
| Orders, queued orders, formation, utility AI with hysteresis | 4 | Built |
| Melee and ranged combat, projectiles, armor, death, XP | 5 | Built |
| Traps (hidden until fired, then penalised in routing) | 5 | Built |
| Digging, building, worker task manager with reservations | 5–6 | Built |
| Economy (stone from digging, gold from kills, recruit cost) | 6 | Built, global stockpile only |
| Adventurer parties (relic / treasure / retreat by greed), waves, win and loss | 5–7 | Built |
| Character persistence (name, level, XP, kills) | 8 | In-memory only |
| Debug overlay (manual 23.3) | 1 | Built (counts, step timings, revisions) |
| Save and load | 9 | **Not built** |
| Multiplayer | 10 | **Not built** |
| GPU vertex animation, dungeon lighting texture, LOD tiers | 7 | Not built |
| Needs (hunger, fatigue, happiness, loyalty), relationships, equipment, traits | 8 | Not built |
| Character inspection screen | 8 | Not built (selection card shows the basics) |
| Influence maps | 6 | Not built |
| Resource transport and storage | 6 | Not built |
| Iron gates (delayed open/close, bashable by any adventurer) | 6 | Built |
| Player-funded treasure chests | 6 | Built |
| Repair tasks, multiple layers, corpses, congestion cost | 6–7 | Not built |
| Rooms (boundaries, connections, entry detection) | 6 | Not built |
| Benchmark maps and scenarios | 10 | Not built |

### Gates and chests

Source: `# Dungeon RTS — Building System Design D.md`, priorities 04 and 05.

| Rule | Value (`FDungeonSimSettings`) |
|---|---|
| Gate cost / health | `GateCostStone` 10, `GateHealth` 450 |
| Gate delay; a closing gate also waits for the doorway to clear | `GateToggleSeconds` 2 |
| Damage to a closed gate from adventurers that cannot breach walls | `GateBashDPS` 6 |
| Chest cost / gold per order / cap | `ChestCostStone` 4, `TreasureDeposit` 50, `TreasureMaxPerChest` 200 |
| Withdrawal (R) refused while an adventurer is within | `TreasureWithdrawSafeRadius` 600 cm |
| Starting hoards | Locked: cannot be withdrawn or topped up |

## 5. Deviations from the manual

| Manual | Slice | Reason |
|---|---|---|
| Enhanced Input assets | Raw key polling | No asset creation was possible, and the mode must work on any map |
| Authored art and materials | Engine `BasicShapes` with tinted dynamic materials | Same |
| Authored map | Generated starter dungeon (`FDungeonGenerator`) | Same |
| Resources carried to storage | Credited globally on mining and kills | Transport is out of scope for the slice |
| Class names | `Dungeon*` prefix, not the project's `Yog*` | Follows the manual; keeps the mode separable from the roguelike code |

## 6. Tests

`Private/Tests/DungeonTests.cpp`, run from Session Frontend > Automation, filter `DevKit.Dungeon`.

| Test | Covers |
|---|---|
| `Defense.KnightBountyFundsReinforcement` | Three warriors start one knight bounty short of another warrior. Recruitment fails, the defenders kill the knight, then the same order succeeds and leaves zero gold. |
| `Grid.IndexConversionAndBounds` | Index round trip, invalid cells |
| `Grid.RevisionsTrackChanges` | Revision bumps, dirty chunk reporting |
| `Structures.PlacementValidationAndRemoval` | Placement rules, navigation invalidation |
| `Units.StaleHandlesAreRejectedAfterSlotReuse` | Generational handles |
| `Navigation.PathsAvoidSolidRock` | A* around an obstacle, sealed map |
| `Navigation.SiegeUnitsBreachWhenFasterThanTheDetour` | Breach versus detour per profile |
| `Tasks.CancelReleasesClaimsAndReservations` | Claim and reservation cleanup |
| `Orders.NewPlayerOrderReplacesCurrentOrder` | Order interruption, stale handles in commands |
| `Orders.ImmediateCompactGroupMove` | Four warriors move on the command step and settle in one cell without overlapping. |
| `Structures.GateOpensAndCloses` | Gate delay, connected cells, navigation cost per faction |
| `Economy.ChestGoldMovesWithoutDuplication` | Deposit and withdrawal keep the gold total |
| `Characters.ExperienceRaisesLevelAndStats` | XP and level curve |
| `Castle.SingleGate` | A four-hero wave uses the main gate branch after the player turns the entrance and adds a side room. |
| `Castle.StairUnderpass` | Builds a crossing under the top stair, checks floor separation and both navigation systems, then moves a guard through it. |
| `Castle.ResourceRoomIncome` | Checks Mine stone and gold income. |
| `Castle.StoneRoomIncome` | Checks separate Resource Room payout times, rejected placement and repeated income. |
| `Castle.RoomBonuses` | Checks kitchen healing, barracks damage and enemy exclusion. |
| `Combat.LooterSecondWind` | Checks that the Looter saves its heal until wounded and only casts once. |
| `Combat.MinionsKillALoneHeroInOpenGround` | Three goblin warriors engage and kill a marching knight; at least one minion survives |
| `Debug.SpawnHeroAndStartWaveCommands` | Spawn a knight, reject an unknown unit and start the wave early. |
| `Waves.FirstWaveFightsTheStarterMinions` | Starter minions attack-move toward the entrance, fight the first party and resolve the wave within 300 s. Idle defenders can miss the party. |
| `Waves.UndefendedRelicIsReachedAndHit` | Starter dungeon with no minions: heroes path from the entrance to the relic and damage it |

The combat and wave tests print a summary line (kills, damage events, peak heroes) through `AddInfo`; read it in the automation report.

Not covered: flow-field behaviour in isolation, saving, balance (the wave test only asserts that the wave resolves, not who wins).

## 7. First things to check after compiling

1. `Cube`, `Cylinder` and `Sphere` load from `/Engine/BasicShapes/`, and the `Color` parameter on `BasicShapeMaterial` tints them. If the dungeon is white, that parameter name is the suspect.
2. Camera framing: pitch -58, yaw 90 puts +Y at the top of the screen. The entrance is at the bottom and the relic at the top.
3. Wave pacing: first wave after 45 s, then 25 s rests. Lower `FirstWaveDelay` while testing.
4. The siege test depends on wall health 300 and the Light/Heavy breach rates (8 and 45 DPS); retune the test if those change.
