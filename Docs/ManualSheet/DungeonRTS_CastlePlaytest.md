# Castle playtest — stairs and underpasses

Allow about five minutes. Start with a fresh castle. The goal is to send the same guard **under the staircase** and then **up to the gallery** without jumping between floors.

## 1. Open the castle

In Unreal Editor, open `/Game/RTS/RTS_Castle` and press **Play**. The castle starts paused. Look for the large arched gate, bridge, towers and roofed keep. The throne and basement should be hidden. Click to enter or press **F5**. Leave the simulation paused while building.

Alternatively, run this in PowerShell on the development PC with an already built DevKitEditor.

```powershell
Set-Location D:\Dev01
& 'D:\Dev02\UnrealEngine-5.8\Engine\Binaries\Win64\UnrealEditor.exe' 'D:\Dev01\DevKit.uproject' /Game/RTS/RTS_Castle -game -windowed -ResX=1600 -ResY=900
```

The current checkout is missing `PlayDungeonRTS.bat`, which `PlayCastle.bat` calls. Use either route above.

**Visual check** — In cutaway view, look for a 5×5 throne room inside the walls with a relic, one guard and four construction doors. The orange minimap marker is the main gate landing. The other three are interior expansion points. Press **F5** to inspect the intact castle again. Switching views preserves the current pause state. Press **Space** to resume when ready.

### Check automatic walls

On a fresh paused castle, press **Z** and place a Treasury centered on the main gate, three tiles outward from the relic. The stone balance should drop from 60 to 52. Check for a single doorway where the gate used to be, a partition on each side and a new gate at the far end. Order the guard into the Treasury and resume with **Space**. The guard should use the doorway.

Press **F5** to check that the gatehouse and bridge moved to the new wall and the roof hides both rooms. Toggle back, extend a side branch, and check that the main gate stays put. Restart before testing the crossing below.

## 2. Build the crossing while paused

Use **60 starting stone**. The layout costs **54 stone**. Press the room key again for each row, then press **E** the indicated number of times before left-clicking. Each fresh selection resets the turn. Leave **Shift** and **R** alone for this test. Right-click cancels a preview.

**Direction key** — The table and diagram follow the minimap. Build in the main view, starting at the near door at the bottom of the courtyard. Use the left door for step 3. Follow the floor edges to account for camera tilt. The white line shows the door to cover and the orange line shows the next entrance.

Every room below is 3×3. Count **room centers** in floor tiles from the relic. The last column gives the exact center on the default 128×128 grid for debugging. No console input is required.

| Step | Key | E presses | Placement by minimap direction, counted from the relic | Grid center |
|---|---|---|---|---|
| 1 | U · Stairs Up | 0 | 4 down, centered on the bottom door | (64, 60) |
| 2 | Z · Treasury | 0 | 7 down, on the raised landing | (64, 57) |
| 3 | Z · Treasury | 2 | 4 left. Turn the new door down | (68, 64) |
| 4 | Z · Treasury | 0 | 4 left, 3 down | (68, 61) |
| 5 | Z · Treasury | 2 | 4 left, 6 down. Turn the new door right | (68, 58) |
| 6 | Z · Treasury | 0 | 1 left, 6 down. Pass beneath the gallery and high stair | (65, 58) |
| 7 | Z · Treasury | 0 | 2 right, 6 down. Leave the far end exposed | (62, 58) |

Plan view, with one digit per tile and room numbers matching the table. The ground plan shows the stair footprint only where the lower rooms do not cover it.

```text
   Ground route       Upper gallery
   .....TTTTT..       ............
   ..333TTTTT..       ............
   ..333TTRTT..       ............  R = relic, T = throne room
   ..333TTTTT..       ............
   ..444TTTTT..       ............
   ..444.111...       ............
   ..444.111...       ............
   ..555666777.       ......111...  high end of stairs
   ..555666777.       ......222...
   ..555666777.       ......222...
   ............       ......222...
```

**Pass** — All seven placements succeed, 6 stone remains and the gallery stays above the new passage. Each floor is 360 cm apart. Overlap needs at least 260 cm of clearance at every tile.

**Optional rejection check** — Before placing step 6, shift its preview one tile up toward the throne while still covering the right-facing door. Expect a red clearance warning and no stone spent if you click. Move back to the indicated center to continue.

## 3. Verify movement and invasions

1. Cancel build mode, select the guard and press **Space** to resume. Right-click the **rightmost exposed tile of room 7**, at (61, 58). Clicking directly on the overlap targets the top surface.
2. Watch the guard leave by the left door and follow **3 → 4 → 5 → 6 → 7**. The roof may briefly hide the guard. It should reappear on the far side at ground level.
3. Right-click the center of room 2. The guard should retrace the lower route to the courtyard, then climb room 1. It should never jump straight up from room 6.
4. Press **F6** to start the next wave while running. Press **F** to cycle through live invaders. All should enter at the orange gate landing on room 2 and descend the stair toward the throne. No invader should spawn at the end of room 7. **Home** returns the camera to the lair.

**Fail** if a unit changes floors at the crossing, walks through a closed side wall, gets stuck at an open door, or attacks through a solid floor. Record the room number, order destination, screenshot and whether the unit was a guard or invader.

## 4. Repeat or run automated checks

Stop Play and press Play again for a clean layout. In standalone mode, close the game and relaunch. **Enter** restarts after victory or defeat.

In Unreal Editor, open **Tools → Session Frontend → Automation**. Select the local editor session, filter for `DevKit.Dungeon.Castle.StairUnderpass`, tick the test and click **Start Tests**. It builds the crossing, checks both navigation systems, verifies floor separation and moves a guard through the passage.

For wider coverage, run `DevKit.Dungeon`. Look for `StairsRaiseTheNextRoom`, `StairPicking` and `ArrowsStopAtThinWalls`. The automated tests do not check the appearance of the landscape or mouse placement.

See also [DungeonRTS implementation status](DungeonRTS_ImplementationStatus.md).
