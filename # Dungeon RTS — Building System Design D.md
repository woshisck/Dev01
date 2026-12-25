# Dungeon RTS — Building System Design Document

> Design a dungeon that heroes want to enter, but cannot afford to leave.

---

## Document Information

| Property | Description |
|---|---|
| Document | Building System Design |
| Project | Dungeon RTS |
| Version | 0.1 |
| Status | Concept Design / Prototype |
| Genre | RTS / Dungeon Management / Strategy |
| Perspective | Top-down |
| Player Role | Dungeon Master |
| Related Systems | Combat, Navigation, Hero AI, Economy, Resource Collection |

---

# Table of Contents

1. Design Overview
2. Design Pillars
3. Map Architecture
4. Construction System
5. Room System
6. Building Categories
7. Walls and Doors
8. Trap System
9. Attraction and Deception
10. Hero AI Integration
11. Loot and Economy
12. Collector System
13. Building Automation
14. Dungeon Reputation
15. Construction UI/UX
16. Gameplay Strategies
17. Gameplay Examples
18. Balance and Anti-Exploit Design
19. Technical Architecture Recommendations
20. MVP Development Plan
21. Playtest and Evaluation
22. Future Expansion

---

# 1. Design Overview

## 1.1 High-Level Concept

The player assumes the role of a Dungeon Master responsible for
constructing, managing, defending and expanding a dungeon.

Unlike traditional RTS games, where construction primarily serves
to prevent enemies from entering a player's territory, this game
encourages players to manipulate enemy movement and voluntarily
allow enemies into their dungeon.

Adventurers enter the dungeon seeking treasure, equipment,
knowledge, glory and other rewards.

The Dungeon Master uses architecture, monsters, traps and
economic incentives to exploit these motivations.

The player must balance three competing objectives:

- Attract adventurers.
- Prevent valuable dungeon assets from escaping.
- Generate sufficient profit to maintain and expand the dungeon.

The dungeon is simultaneously a fortress, a hunting ground,
a production facility and a business.

---

## 1.2 Traditional RTS vs Dungeon RTS

| Traditional RTS | Dungeon RTS |
|---|---|
| Prevent enemy invasion | Encourage controlled invasion |
| Protect all resources | Expose resources as bait |
| Block enemy movement | Manipulate enemy movement |
| Eliminate enemies immediately | Eliminate enemies at profitable moments |
| Enemy units represent threats | Enemy units represent threats and income |
| Expand to acquire resources | Expand to increase hunting capacity |
| Defensive walls protect territory | Defensive walls influence decisions |
| Enemy escape has limited consequences | Enemy escape affects the economy |
| Enemy intelligence is a challenge | Enemy psychology is exploitable |

---

## 1.3 Core Gameplay Loop

```mermaid
flowchart TD
    A[Construct Dungeon] --> B[Invest Treasure]
    B --> C[Attract Adventurers]
    C --> D[Manipulate Movement]
    D --> E[Initiate Combat or Ambush]
    E --> F{Hero Outcome}
    F -->|Defeated| G[Collect Equipment and Gold]
    F -->|Escaped| H[Lose Assets and Spread Information]
    G --> I[Process Resources]
    H --> J[Adapt Dungeon Design]
    I --> K[Upgrade and Expand]
    J --> K
    K --> A
```

---

## 1.4 Player Fantasy

The building system should allow the player to fulfill four roles.

### Architect

Design interconnected rooms, corridors, gates and defensive
structures.

### Manipulator

Influence adventurer decisions through treasure, information,
environmental presentation and perceived danger.

### Commander

Manage monsters and respond to unexpected combat situations
in real time.

### Business Owner

Maintain a profitable dungeon by recovering equipment,
managing resources and attracting new adventurers.

---

# 2. Design Pillars

## 2.1 Architecture Is a Weapon

Every meaningful construction decision should influence
adventurer movement or battlefield conditions.

Walls, doors, lighting, treasure and room connections should
be strategically important alongside combat units.

A building does not need to deal damage to have combat value.

Examples:

- A wall redirects enemies into an ambush.
- A reinforced gate discourages exploration.
- An open entrance encourages investigation.
- A corridor restricts enemy formations.
- A hidden passage enables flanking attacks.
- A treasure chest changes enemy priorities.

---

## 2.2 Open and Block Are Equally Valid Strategies

The system should support two fundamental construction
philosophies.

### Block

Prevent, delay or resist adventurer progress through physical
defenses.

### Open

Encourage adventurers to enter deliberately designed kill zones
through incentives and deception.

Neither strategy should universally outperform the other.

Players should be able to combine them into hybrid strategies.

---

## 2.3 Greed Is a Resource

Adventurer motivation is a resource that the Dungeon Master
can manipulate.

Treasure is not exclusively something to protect.

It can also function as:

- Bait.
- A navigation incentive.
- A distraction.
- A trigger condition.
- A reputation generator.
- A strategic investment.

More valuable bait should provide greater strategic influence
while creating greater financial exposure.

---

## 2.4 Information Is Part of Construction

Adventurers should make decisions based on perceived information
rather than perfect knowledge of the dungeon.

Players should be able to manipulate:

- What adventurers can see.
- What adventurers believe.
- What adventurers remember.
- What adventurers expect.
- What adventurers consider dangerous.

Hidden traps and secret passages are valuable because of the
information difference between the player and the adventurers.

---

## 2.5 Failure Creates New Opportunities

A failed ambush should not necessarily result in immediate defeat.

Escaping adventurers may:

- Steal treasure.
- Reveal dungeon information.
- Increase dungeon fame.
- Attract stronger visitors.
- Return with better equipment.
- Organize rescue expeditions.

The dungeon should continuously evolve in response to previous
encounters.

---

# 3. Map Architecture

## 3.1 Recommended Solution: Hybrid Room + Grid

The recommended construction architecture combines:

- Macro-level room construction.
- Micro-level grid construction.
- Continuous real-time combat.

Rooms determine the strategic structure of the dungeon.

Grid cells determine the tactical structure of each room.

The room system should not interrupt movement or combat.

All rooms exist within the same continuous battlefield.

---

## 3.2 Macro-Level Room Structure

Example dungeon:

```text
┌────────────┐ ┌────────────┐ ┌────────────┐
│            │ │            │ │            │
│   Vault    ├─┤   Arena    ├─┤    Nest    │
│            │ │            │ │            │
└────────────┘ └─────┬──────┘ └────────────┘
                     │
┌────────────┐ ┌─────┴──────┐ ┌────────────┐
│            │ │            │ │            │
│   Prison   ├─┤    Hall    ├─┤ Trap Room  │
│            │ │            │ │            │
└────────────┘ └─────┬──────┘ └────────────┘
                     │
                  Entrance
```

Macro-level decisions include:

- Room expansion.
- Room ownership.
- Room connectivity.
- Room functionality.
- Major treasure locations.
- Dungeon depth.
- Reinforcement routes.
- Separation of economic and combat areas.

---

## 3.3 Micro-Level Construction Grid

Each room contains a construction grid.

Recommended initial room dimensions:

| Property | Prototype Value |
|---|---:|
| Room Width | 12 Cells |
| Room Height | 12 Cells |
| Internal Construction Area | 144 Cells |
| Standard Unit Footprint | Approximately 1 Cell |
| Standard Door Width | 2 Cells |
| Standard Corridor Width | 2–3 Cells |
| Large Corridor Width | 4–6 Cells |

Room boundaries are separate from the internal construction area.

All values are provisional and should be validated against the
existing unit movement and combat system.

Example:

```text
      ┌─────────────────────────┐
      │ . . . . . . . . . . . . │
      │ . M . . . . . . . . M . │
      │ . . . . . . . . . . . . │
      │ # # # # . . . . # # # # │
      │ . . . T . . . . T . . . │
      │ . . . . . G G . . . . . │
──────┤ . . . . . G G . . . . . ├──────
      │ . . . T . . . . T . . . │
      │ # # # # . . . . # # # # │
      │ . . . . . . . . . . . . │
      │ . M . . . . . . . . M . │
      │ . . . . . . . . . . . . │
      └───────────┬───┬─────────┘
                  │   │

. = Walkable Cell
# = Wall
M = Monster
T = Trap
G = Treasure
```

Micro-level decisions include:

- Individual wall placement.
- Trap placement.
- Treasure positioning.
- Combat formation.
- Chokepoint creation.
- Line-of-sight control.
- Monster deployment.
- Ambush positioning.

---

## 3.4 Map Scale

Recommended development progression:

| Development Stage | Room Layout | Room Count |
|---|---|---:|
| Combat Integration Test | 1 × 2 | 2 |
| Construction Prototype | 3 × 3 | 9 |
| Vertical Slice | 4 × 4 | 16 |
| Standard Map | 5 × 5 | 25 |
| Large Map | 7 × 7 | 49 |

The initial prototype should prioritize gameplay readability
over map size.

Larger maps should only be introduced after validating navigation,
performance and player management workload.

---

## 3.5 Room Connectivity

Rooms are connected through explicitly constructed openings.

Connection types include:

- Open archways.
- Standard doors.
- Reinforced gates.
- Secret passages.
- One-way passages.
- Destructible walls.
- Conditional gates.

Neighboring rooms share a boundary.

The boundary should have a single shared state to prevent
inconsistent connections between adjacent rooms.

Example:

```text
Room A           Room B

┌──────────┐     ┌──────────┐
│          │     │          │
│          ├─────┤          │
│          │Door │          │
│          ├─────┤          │
│          │     │          │
└──────────┘     └──────────┘
```

---

## 3.6 Continuous Battlefield Rules

Rooms should not function as isolated combat instances.

The following interactions must remain possible:

- Monsters pursuing heroes between rooms.
- Heroes retreating through previously explored rooms.
- Reinforcements arriving from adjacent rooms.
- Projectiles traveling through open doorways.
- Multiple simultaneous battles.
- Collectors moving between combat and storage areas.

Room boundaries primarily support construction, navigation,
information management and player readability.

---

# 4. Construction System

## 4.1 Construction Workflow

```mermaid
flowchart TD
    A[Select Building] --> B[Preview Placement]
    B --> C[Validate Placement]
    C --> D{Valid?}
    D -->|No| E[Display Invalid Reason]
    E --> B
    D -->|Yes| F[Confirm Placement]
    F --> G[Reserve Resources and Cells]
    G --> H[Construction Process]
    H --> I[Activate Building]
    I --> J[Update Navigation and Room Data]
```

---

## 4.2 Construction Operations

The player should be able to:

- Place buildings.
- Rotate buildings.
- Construct wall segments.
- Construct multiple buildings.
- Cancel construction.
- Demolish buildings.
- Repair damaged buildings.
- Upgrade buildings.
- Configure building behavior.
- Enable or disable mechanisms.

Potential later features:

- Copy room layouts.
- Save construction blueprints.
- Mirror layouts.
- Replace buildings.
- Renovate existing rooms.

---

## 4.3 Placement Validation

A building placement is valid when all applicable requirements
are satisfied.

| Requirement | Description |
|---|---|
| Ownership | The player controls the construction area |
| Resources | Sufficient construction resources exist |
| Footprint | Required construction cells are available |
| Terrain | The building supports the underlying terrain |
| Occupancy | No conflicting units or buildings occupy the footprint |
| Room Rules | Room-specific requirements are satisfied |
| Connection | Doors and passages connect valid spaces |
| Combat Restrictions | Construction cannot unfairly trap occupied units |

The system should distinguish between:

- Invalid placement.
- Valid but strategically dangerous placement.
- Valid placement.

For example, completely sealing a room may be strategically
dangerous but should not automatically be prohibited if gameplay
systems support it.

---

## 4.4 Construction Layers

Different building types should occupy different construction
layers.

| Layer | Examples |
|---|---|
| Terrain | Ground, water, lava |
| Floor | Decorative tiles, pressure plates, floor traps |
| Structure | Walls, pillars, solid buildings |
| Boundary | Doors, gates, room connections |
| Furniture | Chests, beds, workbenches |
| Attachment | Wall torches, dart launchers |
| Ceiling | Falling rocks, ceiling traps |
| Unit | Monsters, heroes, collectors |

Buildings on different layers may coexist when compatible.

Examples:

- A ceiling trap above a walkable corridor.
- A wall-mounted dart launcher attached to a wall.
- A pressure plate underneath a passing unit.
- A torch attached to a room boundary.

---

## 4.5 Building Lifecycle

```text
Blueprint
    ↓
Under Construction
    ↓
Operational
    ↓
Damaged / Disabled
    ↓
Repaired / Reactivated
    ↓
Destroyed / Demolished
```

Each building may contain the following properties:

| Property | Purpose |
|---|---|
| Construction Cost | Initial investment |
| Construction Time | Time required to build |
| Maintenance Cost | Long-term operating expense |
| Health | Damage resistance |
| Armor | Damage mitigation |
| Footprint | Occupied construction cells |
| Passability | Movement permissions |
| Visibility | Detection and concealment |
| Attraction | Influence on hero interest |
| Danger | Perceived threat |
| Suspicion | Influence on hero caution |
| Activation Cost | Resources consumed when activated |
| Cooldown | Delay between activations |
| Upgrade Level | Current building progression |

---

## 4.6 Construction During Combat

The Dungeon Master should retain construction capabilities
during combat.

However, construction should not allow instant and unavoidable
enemy imprisonment.

Recommended rules:

- Construction requires time.
- Solid structures cannot activate while units occupy their cells.
- New walls begin as non-blocking construction sites.
- Construction sites can be interrupted or destroyed.
- Gates have activation animations and delays.
- Emergency abilities require additional resources or cooldowns.

The player should be rewarded for preparation rather than
instant reactive wall placement.

---

## 4.7 Demolition and Renovation

Players should be encouraged to experiment with dungeon layouts.

Recommended initial refund values:

| Situation | Refund |
|---|---:|
| Cancel Unstarted Construction | 100% |
| Demolish Undamaged Building | 75% |
| Demolish Damaged Building | 25–50% |
| Destroyed Building | 0% |
| Relocate Treasure | 100% of physically recovered contents |

Values are provisional.

Renovation should be affordable enough to support experimentation
without removing the significance of construction decisions.

---

# 5. Room System

## 5.1 Room Design Philosophy

Rooms should begin as flexible construction spaces rather than
permanently predetermined building types.

Players determine room functionality through:

- Furniture.
- Monsters.
- Treasure.
- Traps.
- Environmental modifications.
- Structural design.

A room may fulfill multiple functions.

Example:

```text
Empty Room
    │
    ├── Treasure Chest + Display Stand
    │       └── Treasure Room
    │
    ├── Monster Beds + Food Supply
    │       └── Monster Nest
    │
    ├── Pressure Plates + Damage Traps
    │       └── Trap Chamber
    │
    ├── Workbench + Salvage Storage
    │       └── Workshop
    │
    └── Cells + Restraints
            └── Prison
```

---

## 5.2 Room Properties

| Property | Description |
|---|---|
| Room ID | Unique room identifier |
| Coordinates | Room position in the dungeon |
| Ownership | Current controller |
| Connections | Adjacent room entrances |
| Internal Grid | Construction and navigation cells |
| Building List | Buildings inside the room |
| Unit List | Units currently occupying the room |
| Room Tags | Functional classifications |
| Treasure Value | Total exposed treasure |
| Danger | Potential visible combat threat |
| Suspicion | Environmental warning indicators |
| Cleanliness | Corpse, debris and blood conditions |
| Lighting | Visibility conditions |
| Combat State | Current combat activity |

---

## 5.3 Room Archetypes

| Room Type | Primary Function | Special Mechanic |
|---|---|---|
| Entrance Hall | Receive adventurers | First impression |
| Treasure Vault | Store exposed wealth | Strong attraction |
| Monster Nest | House monsters | Recovery and reinforcement |
| Trap Chamber | Damage invaders | Trap efficiency |
| Arena | Encourage combat | Attract glory-seeking heroes |
| Maze | Delay enemies | Navigation uncertainty |
| Prison | Hold captured heroes | Ransom and recruitment |
| Workshop | Process equipment | Improved salvage |
| Graveyard | Store corpses | Undead production |
| Mimic Room | Deceive adventurers | Treasure ambush |
| Flood Chamber | Control movement | Environmental changes |
| Sacrifice Chamber | Process defeated heroes | Magical resource generation |
| Hidden Barracks | Conceal defenders | Surprise deployment |
| Treasure Gallery | Display valuable items | Increased attraction |
| Dungeon Heart | Critical objective | Dungeon survival |

---

## 5.4 Room Classification

Rooms can receive functional tags based on their contents.

Example:

| Room Tag | Example Requirement |
|---|---|
| Treasury | At least one active treasure container |
| Nest | Monster accommodation and supply |
| Trap Chamber | At least three operational traps |
| Workshop | Operational salvage workbench |
| Prison | At least one operational containment cell |
| Guard Room | Assigned defenders and guard post |

Tags may unlock specialized bonuses.

Example:

- Trap Chamber: Reduced trap rearming time.
- Nest: Increased monster recovery.
- Workshop: Improved salvage efficiency.
- Treasury: Increased treasure visibility.

Room bonuses should be conservative to avoid forcing players
into rigid layouts.

---

## 5.5 Room Ownership and Expansion

Recommended room ownership states:

```text
Unexplored
    ↓
Discovered
    ↓
Claimable
    ↓
Owned
    ↓
Contested
    ↓
Secured / Lost
```

Expansion may require:

- Excavation.
- Construction resources.
- Clearing hostile creatures.
- Establishing a connection.
- Maintaining a supply route.

For the MVP, all rooms may initially be available to reduce
implementation complexity.

---

# 6. Building Categories

Buildings are classified by how they influence gameplay rather
than exclusively by their physical appearance.

| Category | Purpose |
|---|---|
| Block | Prevent or delay movement |
| Guide | Influence movement direction |
| Lure | Encourage investigation |
| Punish | Damage or weaken adventurers |
| Control | Manipulate battlefield conditions |
| Harvest | Convert adventurers into resources |
| Support | Maintain dungeon operations |

---

## 6.1 Block Buildings

| Building | Function |
|---|---|
| Stone Wall | Prevents normal movement |
| Reinforced Wall | Resists demolition |
| Barricade | Low-cost temporary obstruction |
| Iron Gate | Controls access |
| Defensive Pillar | Breaks movement formations |
| Reinforced Door | Delays adventurers |
| Magical Barrier | Requires specific countermeasures |

Design objective:

Provide defensive value while influencing the perceived cost
of different routes.

---

## 6.2 Guide Buildings

| Building | Function |
|---|---|
| Open Archway | Encourages passage |
| One-Way Door | Restricts return movement |
| Bridge | Creates controlled crossings |
| Secret Passage | Conceals alternative routes |
| Moving Wall | Dynamically changes navigation |
| Directional Gate | Controls movement direction |
| Narrow Corridor | Restricts formation width |

Design objective:

Allow players to manipulate where adventurers move without
directly controlling them.

---

## 6.3 Lure Buildings

| Building | Function |
|---|---|
| Treasure Chest | Attracts treasure-seeking heroes |
| Gold Display | Creates visible wealth |
| Artifact Pedestal | Attracts specialized heroes |
| Fake Chest | Generates deceptive attraction |
| Treasure Map | Encourages targeted exploration |
| Magical Shrine | Attracts magical adventurers |
| Rare Monster Display | Attracts monster hunters |
| Decoy Vault | Redirects adventurer objectives |

Design objective:

Allow economic investment and deception to influence navigation.

---

## 6.4 Punish Buildings

| Building | Function |
|---|---|
| Spike Trap | Direct physical damage |
| Dart Launcher | Directional ranged damage |
| Flame Trap | Area damage |
| Poison Vent | Damage over time |
| Falling Rocks | Delayed area damage |
| Crushing Wall | Corridor damage |
| Explosive Barrel | Chain reaction damage |
| Pit Trap | Damage and temporary removal |

Design objective:

Reward effective positioning, timing and interaction between
multiple buildings.

---

## 6.5 Control Buildings

| Building | Function |
|---|---|
| Slow Trap | Reduces movement speed |
| Darkness Generator | Reduces visibility |
| Silence Field | Restricts spellcasting |
| Fear Totem | Reduces morale |
| Alarm Bell | Attracts reinforcements |
| Magnetic Floor | Disrupts armored units |
| Mud Floor | Restricts movement |
| Illusion Generator | Creates false information |

Design objective:

Create tactical opportunities for monsters and other traps.

---

## 6.6 Harvest Buildings

| Building | Function |
|---|---|
| Collector Station | Deploys collection units |
| Salvage Workshop | Processes recovered equipment |
| Storage | Stores resources |
| Prison | Holds captured adventurers |
| Corpse Storage | Stores defeated units |
| Equipment Workshop | Repairs recovered equipment |
| Merchant Facility | Sells recovered goods |

Design objective:

Connect combat outcomes with long-term economic progression.

---

## 6.7 Support Buildings

| Building | Function |
|---|---|
| Monster Nest | Houses defensive units |
| Barracks | Produces or recruits monsters |
| Healing Pool | Restores health |
| Kitchen | Supplies monsters |
| Repair Station | Repairs buildings |
| Research Chamber | Unlocks technology |
| Mana Generator | Supplies magical mechanisms |
| Dungeon Heart | Central critical structure |

Design objective:

Support long-term dungeon operation and specialization.

---

# 7. Walls and Doors

## 7.1 Wall Design Philosophy

Walls should serve more purposes than damage absorption.

A wall can:

- Block movement.
- Redirect movement.
- Conceal information.
- Restrict enemy formations.
- Create chokepoints.
- Protect collectors.
- Separate adventurer parties.
- Increase the perceived cost of a route.

A successful wall may never receive damage.

---

## 7.2 Wall Types

| Wall Type | Durability | Cost | Special Function |
|---|---|---|---|
| Wooden Wall | Low | Low | Temporary construction |
| Stone Wall | Medium | Medium | Standard defense |
| Reinforced Wall | High | High | Breach resistance |
| Illusion Wall | None | Medium | Concealment |
| Hidden Wall | Medium | High | Secret passage |
| Retractable Wall | Medium | High | Dynamic route modification |

---

## 7.3 Door Design Philosophy

Walls determine space.

Doors determine the relationship between spaces.

Doors should be among the most strategically important buildings
in the game.

---

## 7.4 Door Types

| Door | Function |
|---|---|
| Open Archway | Unrestricted movement |
| Wooden Door | Cheap and breakable |
| Iron Gate | Strong defensive barrier |
| Locked Door | Requires unlocking or destruction |
| One-Way Door | Controls movement direction |
| Secret Door | Conceals routes |
| Monster Door | Allows designated friendly units |
| Portcullis | Separates enemy formations |
| Illusion Door | Creates false expectations |
| Conditional Door | Responds to trigger conditions |
| Magical Seal | Requires magical interaction |

---

## 7.5 Door States

```text
Open
Closed
Opening
Closing
Locked
Jammed
Disabled
Destroyed
```

Door properties may include:

- Opening duration.
- Closing duration.
- Health.
- Access permissions.
- Detection requirements.
- Manual control.
- Automatic trigger conditions.
- Activation cooldown.
- Emergency override.

---

## 7.6 Door Interaction Rules

Adventurers may:

- Open unlocked doors.
- Pick locks.
- Destroy doors.
- Search for keys.
- Find alternative routes.
- Retreat from suspicious doors.
- Disable mechanisms.

A closing door should not instantly overlap units.

The collision system must resolve occupied doorways through
delayed closing, obstruction or another clearly communicated rule.

---

# 8. Trap System

## 8.1 Trap Design Philosophy

Traps should reward preparation, interaction and timing rather
than exclusively raw damage output.

An effective trap system combines:

- Enemy positioning.
- Enemy behavior.
- Environmental conditions.
- Monster support.
- Activation timing.
- Escape route control.

---

## 8.2 Trap Components

Each trap contains up to four functional components.

```text
Detection → Trigger → Effect → Recovery
```

### Detection

Identifies valid targets or events.

### Trigger

Determines whether the effect should activate.

### Effect

Applies damage, status effects or environmental changes.

### Recovery

Determines when the trap becomes operational again.

---

## 8.3 Trap Trigger Types

| Trigger | Description |
|---|---|
| Pressure | Unit steps onto a cell |
| Proximity | Unit enters detection range |
| Timer | Activates after a delay |
| Manual | Player activates the trap |
| Treasure Theft | Treasure is removed |
| Door Interaction | A door changes state |
| Enemy Count | A specified number of enemies enter |
| Health Threshold | A unit reaches a health threshold |
| Retreat | An adventurer begins escaping |
| Linked Mechanism | Another mechanism activates |

---

## 8.4 Trap Recovery Types

| Recovery | Description |
|---|---|
| Automatic | Recover after cooldown |
| Ammunition | Requires available ammunition |
| Manual Rearming | Requires a worker |
| Magical | Consumes magical energy |
| Single Use | Destroyed after activation |
| Repair | Requires restoration |

For the MVP, most traps should use automatic cooldown recovery.

---

## 8.5 Trap Visibility

Recommended trap detection states:

```text
Hidden → Suspicious → Detected → Disabled
```

Detection depends on:

- Hero intelligence.
- Hero equipment.
- Previous knowledge.
- Lighting.
- Trap concealment.
- Environmental evidence.
- Nearby corpses.
- Previous activation.

Detected traps may still provide strategic value by influencing
movement decisions.

---

## 8.6 Trap Combinations

### Combination A: Slow + Damage

```text
Entrance
    ↓
Slow Floor
    ↓
Spike Trap
    ↓
Ranged Monsters
```

Slowing enemies increases their exposure to damage.

### Combination B: Treasure + Lockdown

```text
Open Gate
    ↓
Treasure Chest
    ↓
Chest Opened
    ↓
Gate Closes
    ↓
Monsters Enter
```

Treasure creates the conditions for an ambush.

### Combination C: Formation Separation

```text
Frontline passes through gate
    ↓
Gate closes
    ↓
Healers remain outside
    ↓
Monsters attack isolated frontline
```

The trap creates a tactical advantage rather than directly
dealing damage.

### Combination D: Return Journey Trap

```text
Hero enters safely
    ↓
Hero steals treasure
    ↓
Entrance mechanisms activate
    ↓
Hero encounters danger while escaping
```

The same corridor has different gameplay functions depending
on the direction of travel.

---

# 9. Attraction and Deception

## 9.1 Attraction

Attraction represents an adventurer's interest in investigating
a location.

Sources include:

- Visible wealth.
- Valuable artifacts.
- Unexplored rooms.
- Personal objectives.
- Rare monsters.
- Magical objects.
- Rumors.
- Known treasure locations.

Attraction must be evaluated from the adventurer's available
information.

Hidden treasure does not automatically attract heroes unless
they have another source of information about it.

---

## 9.2 Suspicion

Suspicion represents an adventurer's expectation of hidden danger.

Sources include:

- Visible corpses.
- Bloodstains.
- Repeated trap patterns.
- Suspiciously valuable treasure.
- Unnatural room layouts.
- Recently triggered mechanisms.
- Previous survivor reports.
- Unexplained monster movement.

---

## 9.3 Example Attraction Values

Values below are illustrative prototype parameters.

| Room Condition | Attraction | Suspicion |
|---|---:|---:|
| Empty Corridor | 5 | 5 |
| Small Gold Pile | 30 | 5 |
| Large Treasure Chest | 80 | 25 |
| Treasure Surrounded by Corpses | 80 | 90 |
| Treasure Guarded by Weak Monsters | 80 | 15 |
| Legendary Artifact in Empty Room | 100 | 60 |
| Previously Identified Fake Chest | 5 | 95 |

Actual values should vary according to adventurer personality
and information.

---

## 9.4 Deception Mechanics

The Dungeon Master may deliberately create misleading information.

Examples:

- Weak monsters guarding valuable treasure.
- Fake treasure behind an open doorway.
- Reinforced gates protecting empty rooms.
- Hidden reinforcements.
- Concealed traps.
- False escape routes.
- Outdated dungeon maps.

Deception should have counterplay.

Experienced adventurers may recognize repeated patterns or
investigate suspicious situations.

---

## 9.5 Environmental Evidence

The results of previous battles should influence future visitors.

Potential evidence includes:

- Corpses.
- Dropped equipment.
- Blood.
- Destroyed furniture.
- Broken traps.
- Damaged doors.

Collectors and workers can remove evidence during cleanup.

This creates a strategic relationship between combat efficiency,
recovery time and future attraction.

---

# 10. Hero AI Integration

## 10.1 Design Requirement

The building system depends on adventurers having independent
motivations.

Adventurers must not exclusively follow the shortest path toward
the Dungeon Heart.

The AI should distinguish between:

- Where the hero wants to go.
- How the hero reaches that location.
- Whether the hero should continue the expedition.

---

## 10.2 Recommended AI Structure

Use Utility AI for strategic target selection and standard RTS
pathfinding for movement.

```mermaid
flowchart TD
    A[Observe Environment] --> B[Update Hero Knowledge]
    B --> C[Generate Available Objectives]
    C --> D[Evaluate Objective Utility]
    D --> E[Select Objective]
    E --> F[Calculate Navigation Path]
    F --> G[Execute Movement or Action]
    G --> H{Important State Change?}
    H -->|Yes| A
    H -->|No| G
```

---

## 10.3 Hero Personality Attributes

| Attribute | Influence |
|---|---|
| Greed | Desire to acquire valuable treasure |
| Courage | Willingness to confront danger |
| Caution | Sensitivity to suspicious conditions |
| Curiosity | Interest in unexplored areas |
| Loyalty | Willingness to assist teammates |
| Intelligence | Ability to identify deception |
| Confidence | Perceived combat capability |
| Morale | Willingness to continue |
| Satisfaction | Desire to return with existing loot |

---

## 10.4 Objective Evaluation

Initial simplified formula:

```text
Objective Utility =
    Perceived Treasure × Greed
  + Exploration Value × Curiosity
  + Personal Objective Value
  + Combat Reward × Courage
  - Perceived Danger × Risk Aversion
  - Suspicion × Caution
  - Travel Cost
```

The formula is a starting point rather than a final balance model.

All inputs should use compatible normalized scales.

Higher utility objectives should generally receive priority.

Objectives can include:

- Explore room.
- Open treasure chest.
- Attack monster.
- Rescue teammate.
- Destroy gate.
- Disarm trap.
- Investigate artifact.
- Retreat to entrance.

Use decision thresholds and minimum commitment durations to
prevent unstable switching between objectives.

---

## 10.5 Hero Archetypes

| Hero | Motivation | Typical Behavior |
|---|---|---|
| Thief | Wealth | Avoids combat and searches for treasure |
| Knight | Glory | Challenges strong monsters |
| Mercenary | Profit | Evaluates reward against risk |
| Mage | Knowledge | Searches for magical objects |
| Dwarf | Minerals | Breaks weak walls |
| Priest | Purification | Targets undead and cursed structures |
| Monster Hunter | Hunting | Pursues rare monsters |
| Explorer | Discovery | Investigates unknown rooms |
| Veteran | Survival | Recognizes common traps |

---

## 10.6 Hero Knowledge

Each hero or adventuring party maintains an independent knowledge
state.

Potential knowledge includes:

- Explored rooms.
- Known room connections.
- Known treasure locations.
- Known monsters.
- Detected traps.
- Recently observed environmental changes.
- Known escape routes.

The AI should not automatically receive information about:

- Unexplored rooms.
- Hidden traps.
- Hidden monsters.
- Secret doors.
- Undiscovered treasure.
- Future building activation conditions.

---

## 10.7 Hero Expedition State

```text
Arrive
    ↓
Explore
    ↓
Discover Objective
    ↓
Approach Objective
    ↓
Fight / Investigate / Loot
    ↓
Reevaluate Expedition
    ↓
Continue Exploring / Retreat
    ↓
Escape / Death / Capture
```

---

## 10.8 Retreat Behavior

Adventurers should change behavior after acquiring valuable loot.

Retreat priority may increase when:

- Carried loot reaches a target value.
- Health becomes low.
- Morale becomes low.
- Party members are defeated.
- Supplies are depleted.
- An artifact objective is completed.
- Unexpected danger is discovered.

During retreat, adventurers should prioritize:

- Known escape routes.
- Avoiding unnecessary combat.
- Protecting valuable equipment.
- Opening blocked exits.
- Regrouping with surviving party members.

This creates two separate tactical phases:

1. Hunting incoming adventurers.
2. Preventing successful escape.

---

# 11. Loot and Economy

## 11.1 Treasure as Investment

Treasure placed inside the dungeon should represent real economic
investment.

The player cannot generate unlimited attraction through free
treasure containers.

Example:

```text
Total Wealth:       1,000 Gold

Available Gold:       700
Exposed Treasure:     300
```

Exposed treasure is unavailable for normal construction until
it is physically recovered or returned to storage.

---

## 11.2 Treasure Ownership States

```text
Stored
    ↓
Exposed
    ↓
Carried by Adventurer
    ↓
Dropped / Escaped
    ↓
Recovered / Permanently Lost
```

The system must prevent duplicated resources during transitions.

Every item or currency amount should have a single valid owner
or container at a time.

---

## 11.3 Successful Hunt Example

```text
Initial Dungeon Wealth:      1,000

Available Gold:                700
Exposed Treasure:              300

Hero steals treasure:          300
Hero personal gold:            100
Hero equipment value:          150

Hero defeated.

Recovered treasure:            300
Recovered personal gold:       100
Recovered equipment value:     150

Final potential wealth:      1,250
Gross profit:                  250
```

The final value assumes equipment can be sold at its estimated
value.

Operating expenses, repairs and processing costs reduce net profit.

---

## 11.4 Failed Hunt Example

```text
Initial Dungeon Wealth:      1,000
Exposed Treasure:              300

Hero steals treasure.
Hero escapes successfully.

Remaining Dungeon Wealth:      700
Permanent Loss:                300
```

The loss may be partially offset by reputation benefits.

---

## 11.5 Bait Investment Levels

Illustrative values:

| Investment | Potential Visitors | Potential Acquired Wealth | Risk |
|---|---|---:|---|
| 20 Gold | Weak thieves | 30–60 | Very Low |
| 100 Gold | Adventurers | 100–200 | Low |
| 300 Gold | Mercenary parties | 250–500 | Medium |
| 800 Gold | Elite adventurers | 600–1,200 | High |
| Legendary Artifact | Legendary heroes | Unique equipment | Extreme |

Visitor quality should depend on reputation, rumors and dungeon
progression in addition to exposed wealth.

---

## 11.6 Profit Evaluation

A simplified expected profit model:

```text
Expected Profit =
    Probability of Defeat × Recoverable Enemy Wealth
  - Probability of Escape × Expected Stolen Wealth
  - Average Operating Costs
```

Example:

```text
Defeat Probability:          80%
Escape Probability:         20%
Enemy Wealth:               200 Gold
Exposed Treasure:           300 Gold
Operating Costs:             40 Gold

Expected Profit =
    0.8 × 200
  - 0.2 × 300
  - 40

Expected Profit = 60 Gold
```

This model assumes exposed treasure is recovered whenever the
hero is defeated.

Its purpose is to guide economic balancing rather than determine
AI decisions directly.

---

## 11.7 Equipment Processing

Recovered equipment may be used in multiple ways.

| Action | Result |
|---|---|
| Sell | Gain currency |
| Recycle | Gain construction materials |
| Equip Monster | Improve defensive strength |
| Display | Increase attraction |
| Use as Bait | Attract specialized visitors |
| Research | Unlock technologies |
| Resell to Adventurers | Generate income and stronger future enemies |

---

# 12. Collector System

## 12.1 Design Philosophy

Collectors are physical RTS units responsible for recovering
resources after combat.

Loot should not automatically teleport into storage.

Physical collection creates:

- Logistics gameplay.
- Vulnerable economic units.
- Supply route considerations.
- Post-combat tactical decisions.
- Competition over dropped equipment.

---

## 12.2 Collector Responsibilities

Collectors may:

- Retrieve dropped gold.
- Retrieve equipment.
- Remove corpses.
- Clean bloodstains.
- Transport materials.
- Rearm traps.
- Deliver damaged equipment.
- Transport captured adventurers.

The MVP should initially support only resource recovery and
storage delivery.

---

## 12.3 Collector Workflow

```mermaid
flowchart TD
    A[Collector Idle] --> B[Find Available Collection Job]
    B --> C[Reserve Target]
    C --> D[Move to Target]
    D --> E{Safe to Collect?}
    E -->|Yes| F[Collect Resources]
    E -->|No| G[Wait or Retreat]
    G --> B
    F --> H[Return to Storage]
    H --> I[Deposit Resources]
    I --> A
```

---

## 12.4 Collector Properties

| Property | Purpose |
|---|---|
| Movement Speed | Recovery efficiency |
| Carrying Capacity | Maximum transported resources |
| Collection Duration | Time required to retrieve items |
| Health | Survivability |
| Courage | Willingness to enter dangerous rooms |
| Job Priority | Determines task selection |
| Assigned Area | Restricts operating location |

---

## 12.5 Collection Priority

Players should be able to prioritize:

1. Stolen dungeon treasure.
2. Legendary equipment.
3. Valuable equipment.
4. Gold.
5. Construction materials.
6. Corpse cleanup.
7. Environmental cleanup.

Priority management can initially use automatic rules.

---

## 12.6 Collector Risks

Collectors may be interrupted by:

- Newly arriving adventurers.
- Remaining hostile units.
- Closed gates.
- Destroyed routes.
- Active traps.
- Environmental hazards.

If a collector is defeated, its carried resources should remain
physically recoverable.

---

## 12.7 Equipment Recycling Loop

```mermaid
flowchart TD
    A[Adventurer Defeated] --> B[Equipment Dropped]
    B --> C[Collector Retrieval]
    C --> D[Salvage Workshop]
    D --> E[Repair]
    D --> F[Recycle]
    D --> G[Research]
    E --> H[Equipment Storage]
    F --> I[Construction Materials]
    G --> J[Technology Unlock]
    H --> K[Merchant]
    K --> L[New Adventurers]
    L --> A
```

---

# 13. Building Automation

## 13.1 Design Philosophy

The Dungeon Master should be able to create automated mechanical
interactions through simple configuration.

The system should feel like dungeon engineering without requiring
the player to understand programming.

---

## 13.2 Automation Structure

Each automation rule contains:

```text
WHEN [Event]
IF   [Condition]
THEN [Action]
```

Example:

```text
WHEN Treasure Chest Opened
IF   Enemy Count >= 2
THEN Close Iron Gate
```

---

## 13.3 Trigger Events

- Unit enters room.
- Unit leaves room.
- Treasure is taken.
- Chest is opened.
- Door changes state.
- Monster is defeated.
- Hero begins retreating.
- Trap activates.
- Timer completes.
- Alarm activates.

---

## 13.4 Conditions

- Enemy count.
- Friendly unit count.
- Unit classification.
- Hero health.
- Carried treasure value.
- Door state.
- Trap availability.
- Room combat state.

---

## 13.5 Actions

- Open gate.
- Close gate.
- Lock gate.
- Activate trap.
- Disable trap.
- Summon reinforcements.
- Activate alarm.
- Change lighting.
- Release monsters.
- Activate environmental objects.

---

## 13.6 Example Automation Rules

### Treasure Lockdown

```text
WHEN Treasure Taken
THEN Close Entrance Gate
```

### Full Party Ambush

```text
WHEN Unit Enters Room
IF Enemy Count >= 4
THEN Release Monsters
```

### Emergency Escape

```text
WHEN Friendly Monster Health Changes
IF Health < 30%
THEN Open Secret Passage
```

### Return Journey Trap

```text
WHEN Hero Starts Retreating
IF Carried Gold >= 100
THEN Arm Entrance Traps
```

---

## 13.7 Automation UI Example

```text
┌──────────────────────────────────────┐
│ IRON GATE                            │
├──────────────────────────────────────┤
│                                      │
│ Default State:        [ Open     ▼ ] │
│                                      │
│ Trigger:                             │
│ [ Treasure is stolen             ▼ ] │
│                                      │
│ Condition:                           │
│ [ Enemy count >= 2               ▼ ] │
│                                      │
│ Action:                              │
│ [ Close gate                     ▼ ] │
│                                      │
│ Delay:                [ 2.0 sec    ] │
│ Cooldown:             [ 15 sec     ] │
│ Auto Reset:           [ Enabled    ] │
│                                      │
│          [ Apply Settings ]          │
└──────────────────────────────────────┘
```

---

## 13.8 Automation Balance

Automation should have meaningful requirements.

Potential limitations:

- Mechanism construction costs.
- Activation delays.
- Energy consumption.
- Limited activation range.
- Cooldowns.
- Physical connection requirements.
- Destructible control mechanisms.

Automation must not create infinite activation loops.

The implementation should include event limits, cooldowns and
conflicting-command resolution.

For the MVP, predefined trigger presets are sufficient.

---

# 14. Dungeon Reputation

## 14.1 Reputation Overview

The dungeon should maintain two independent reputation values.

### Fame

How famous and potentially rewarding the dungeon is believed
to be.

### Danger

How dangerous the dungeon is believed to be.

These values influence the quantity and quality of future
adventurers.

---

## 14.2 Reputation Events

| Event | Fame | Danger |
|---|---|---|
| Hero escapes with treasure | Increase | Potential decrease |
| Hero escapes badly injured | Slight increase | Increase |
| Entire party disappears | Limited information | Gradual increase |
| Famous hero disappears | Increase | Significant increase |
| Legendary artifact discovered | Significant increase | Variable |
| Trap successfully identified | Minimal change | Information revealed |
| Many heroes return safely | Increase | Decrease |

---

## 14.3 Intentional Escape

The player may deliberately allow selected adventurers to escape.

Potential benefits:

- Increased dungeon reputation.
- More frequent visitors.
- Increased treasure rumors.
- Attraction of stronger adventurers.

Potential costs:

- Lost treasure.
- Revealed room layouts.
- Revealed traps.
- Better prepared future visitors.

This creates an advertising-like economic decision.

---

## 14.4 Survivor Information

Escaping adventurers may produce reports.

Example:

```text
ADVENTURER REPORT

✓ Treasure located in Eastern Wing.
✓ Goblin nest discovered.
✓ Spike trap identified.
✓ Iron gate closes after treasure theft.
? Northern Wing remains unexplored.
```

Future adventurers may acquire this information.

The player can respond by:

- Relocating traps.
- Rebuilding walls.
- Changing room connections.
- Moving treasure.
- Changing automation rules.

This encourages dungeon renovation and discourages permanent
optimal layouts.

---

# 15. Construction UI/UX

## 15.1 Construction Menu

Recommended menu hierarchy:

```text
Construction
│
├── Architecture
│   ├── Walls
│   ├── Doors
│   ├── Floors
│   └── Passages
│
├── Traps
│   ├── Damage
│   ├── Control
│   └── Detection
│
├── Treasure
│   ├── Chests
│   ├── Displays
│   └── Decoys
│
├── Monsters
│   ├── Nests
│   ├── Barracks
│   └── Recovery
│
├── Economy
│   ├── Collectors
│   ├── Storage
│   └── Workshops
│
└── Utility
    ├── Automation
    ├── Repair
    └── Demolition
```

---

## 15.2 Construction Preview

During placement, display:

- Building footprint.
- Resource cost.
- Construction time.
- Valid placement indicators.
- Rotation direction.
- Effect range.
- Trigger range.
- Navigation changes.
- Room classification changes.
- Relevant warnings.

---

## 15.3 Visualization Modes

### Construction View

Displays:

- Grid cells.
- Room boundaries.
- Building footprints.
- Construction validity.
- Available connections.

### Attraction View

Displays perceived attraction from a selected hero or representative
hero archetype.

### Danger View

Displays:

- Visible monsters.
- Known traps.
- Environmental threats.
- Estimated combat difficulty.

### Suspicion View

Displays:

- Corpses.
- Bloodstains.
- Suspicious objects.
- Known deception.
- Detected mechanisms.

### Logistics View

Displays:

- Storage locations.
- Collector assignments.
- Collection routes.
- Uncollected equipment.
- Dangerous transport routes.

### Automation View

Displays:

- Trigger connections.
- Linked mechanisms.
- Signal directions.
- Disabled mechanisms.
- Activation conditions.

### Navigation View

Displays:

- Walkable cells.
- Blocked cells.
- Door permissions.
- Potential routes.
- Selected unit path.
- Alternative routes.

---

## 15.4 Hero Inspection Panel

The player should understand why heroes make decisions.

Example:

```text
┌───────────────────────────────────┐
│ Cedric — Human Thief              │
├───────────────────────────────────┤
│ Current Goal: Find Treasure       │
│ Current State: Exploring          │
│                                   │
│ Confidence:          75%          │
│ Greed:               90%          │
│ Suspicion:           25%          │
│ Morale:              80%          │
│                                   │
│ Carried Loot:        120 Gold     │
│ Desired Loot:        300 Gold     │
├───────────────────────────────────┤
│ Current Thoughts                  │
│                                   │
│ "That gate looks dangerous."      │
│ "I can see gold ahead."           │
│ "The eastern route looks safer."  │
└───────────────────────────────────┘
```

Thoughts should reflect actual AI evaluation rather than
unrelated decorative dialogue.

---

## 15.5 Predicted Route Preview

When modifying the dungeon layout, the player may preview how
a representative adventurer could react.

Example:

```text
CURRENT ROUTE

Entrance → Hall → Vault


AFTER WALL PLACEMENT

Entrance → Hall → Trap Chamber → Vault
```

Predictions should respect the hero's current knowledge.

They should be presented as estimates rather than guaranteed
behavior when uncertainty exists.

---

# 16. Gameplay Strategies

## 16.1 Fortress Strategy

### Concept

Prevent enemy progress through defensive construction.

### Primary Buildings

- Reinforced walls.
- Defensive gates.
- Monster barracks.
- Ranged positions.
- Repair stations.

### Advantages

- Predictable combat.
- Strong asset protection.
- Lower strategic uncertainty.

### Disadvantages

- High maintenance.
- Reduced attraction.
- Vulnerability to concentrated breaches.
- Potentially lower hunting profit.

---

## 16.2 Hunting Strategy

### Concept

Encourage adventurers to enter profitable ambush locations.

### Primary Buildings

- Treasure displays.
- Concealed traps.
- Hidden barracks.
- Conditional gates.
- Secret passages.

### Advantages

- High profit potential.
- Efficient trap utilization.
- Reduced structural damage.

### Disadvantages

- Requires exposed wealth.
- Sensitive to hero behavior.
- Greater losses when ambushes fail.

---

## 16.3 Deception Strategy

### Concept

Manipulate adventurer decisions through false information and
perceived alternatives.

### Primary Buildings

- Fake treasure.
- Illusion walls.
- Decoy vaults.
- Reinforced defensive routes.
- Hidden passages.

### Advantages

- High influence over adventurer movement.
- Potentially low direct combat requirements.
- Strong synergy with other strategies.

### Disadvantages

- Experienced heroes may detect deception.
- Survivor reports reduce effectiveness.
- Requires ongoing renovation.

---

## 16.4 Attrition Strategy

### Concept

Gradually reduce enemy combat capabilities before the decisive
battle.

### Primary Buildings

- Poison vents.
- Slow traps.
- Minor monster encounters.
- Environmental hazards.
- Long corridors.

### Advantages

- Effective against powerful adventurers.
- Reduces final combat risk.

### Disadvantages

- Heroes may retreat early.
- Requires maintenance.
- Excessive route length reduces attraction.

---

## 16.5 Escape Interception Strategy

### Concept

Allow adventurers to collect treasure before activating defensive
mechanisms.

### Primary Buildings

- Treasure vaults.
- Return journey traps.
- Conditional doors.
- Hidden monsters.
- Alternative reinforcement routes.

### Advantages

- Exploits predictable retreat behavior.
- Encourages deeper exploration.
- Creates high-value recovery opportunities.

### Disadvantages

- Requires successful interception.
- High financial exposure.
- Alternative exits may undermine the strategy.

---

# 17. Gameplay Examples

## 17.1 Example A: The False Choice

```text
                    Entrance
                       │
                  ┌────┴────┐
                  │         │
                  │  Hall   │
                  │         │
                  └────┬────┘
               ┌───────┴───────┐
               │               │
         ┌─────┴─────┐   ┌─────┴─────┐
         │ Reinforced│   │   Open    │
         │   Gate    │   │   Door    │
         └─────┬─────┘   └─────┬─────┘
               │               │
         ┌─────┴─────┐   ┌─────┴─────┐
         │           │   │           │
         │ Real Vault│   │ Fake Loot │
         │           │   │   Trap    │
         └───────────┘   └───────────┘
```

### Intended Behavior

1. Adventurers enter the hall.
2. They evaluate both routes.
3. The reinforced gate increases the cost of the left route.
4. The open route appears more attractive.
5. Adventurers voluntarily enter the trap room.
6. The Dungeon Master initiates an ambush.

### Alternative Outcomes

- A courageous knight challenges the gate.
- A thief detects the false treasure.
- A scout identifies the ambush.
- A dwarf destroys a connecting wall.

The layout should remain playable even when the intended
behavior does not occur.

---

## 17.2 Example B: The Return Journey Trap

```text
               Entrance / Exit
                       │
                ┌──────┴──────┐
                │ Escape Trap │
                │  Inactive   │
                └──────┬──────┘
                       │
                ┌──────┴──────┐
                │    Light    │
                │  Resistance │
                └──────┬──────┘
                       │
                ┌──────┴──────┐
                │   Treasure  │
                │    Vault    │
                └─────────────┘
```

### Intended Behavior

1. Adventurers enter safely.
2. They defeat weak defenders.
3. They collect treasure.
4. Treasure theft activates the entrance trap.
5. Adventurers begin retreating.
6. The Dungeon Master intercepts the escaping party.
7. Collectors recover all available equipment.

---

## 17.3 Example C: Integrated Dungeon Layout

```text
                         ENTRANCE
                            │
                     ┌──────┴──────┐
                     │ Welcome Hall│
                     │ Small Gold  │
                     └──────┬──────┘
                            │
             ┌──────────────┴──────────────┐
             │                             │
      ┌──────┴──────┐               ┌──────┴──────┐
      │ Strong Gate │               │ Open Route  │
      │   Guards    │               │ Small Chest │
      └──────┬──────┘               └──────┬──────┘
             │                             │
      ┌──────┴──────┐               ┌──────┴──────┐
      │ Real Vault  │               │ Bait Vault  │
      │             │               │ Valuable Loot│
      └──────┬──────┘               └──────┬──────┘
             │                             │
      ┌──────┴──────┐               ┌──────┴──────┐
      │   Monster   │               │   Ambush    │
      │   Barracks  ├─Secret Door───┤   Chamber   │
      └──────┬──────┘               └──────┬──────┘
             │                             │
      ┌──────┴──────┐               ┌──────┴──────┐
      │   Dungeon   │               │   Salvage   │
      │    Heart    │               │   Workshop  │
      └─────────────┘               └─────────────┘
```

### Intended Gameplay

1. Adventurers enter the welcome hall.
2. They collect a small amount of accessible gold.
3. They discover two possible routes.
4. The left route appears heavily defended.
5. The right route appears profitable and relatively safe.
6. Greedy adventurers choose the right route.
7. They encounter limited resistance.
8. They discover valuable exposed treasure.
9. Taking the treasure activates a lockdown.
10. Monsters emerge through a secret passage.
11. Adventurers attempt to escape.
12. The Dungeon Master manages real-time combat.
13. Collectors retrieve dropped equipment.
14. Workers restore the dungeon for the next expedition.

The dungeon plan represents strategy.

Responding when the plan fails represents tactics.

---

# 18. Balance and Anti-Exploit Design

## 18.1 Potential Exploits

| Exploit | Recommended Countermeasure |
|---|---|
| Completely sealed dungeon | Visitors leave or attempt breaches; income stops |
| Excessively long maze | Travel costs, declining interest and wall breaching |
| Unlimited trap stacking | Maintenance, cooldowns and operating costs |
| Entrance farming | Increased danger reputation and stronger countermeasures |
| Unlimited fake treasure | Detection and increased suspicion |
| Permanent optimal layout | Survivor information and adaptive visitors |
| Permanent gate imprisonment | Breakable gates and rescue behavior |
| Instant combat wall placement | Construction times and occupancy rules |
| Hidden treasure generating attraction | Knowledge-based attraction |
| All monsters in one room | Congestion, visibility and area damage |
| Farming weak visitors forever | Increasing upkeep and progression requirements |
| Instant resource collection | Physical collector logistics |

---

## 18.2 Soft Restrictions vs Hard Restrictions

Prefer natural gameplay consequences over arbitrary limitations.

Example:

Instead of limiting the player to 20 walls, allow unlimited walls
within available space and resources.

Excessive walls may result in:

- Increased construction expense.
- Higher maintenance.
- Reduced adventurer interest.
- Longer collector routes.
- Slower monster reinforcement.
- Increased breach attempts.

Hard restrictions should primarily protect technical integrity,
readability and unavoidable gameplay problems.

---

## 18.3 Strategy Diversity

The system should support multiple viable playstyles.

A balanced dungeon should not require one specific solution.

Potential balance metrics:

- Profit per expedition.
- Average asset loss.
- Construction investment.
- Maintenance cost.
- Hero escape rate.
- Adventurer arrival frequency.
- Structural damage.
- Recovery duration.
- Player interaction frequency.

---

## 18.4 Preventing Excessive Automation

Automation should reward planning without eliminating gameplay.

Unexpected events may include:

- Adventurers disabling traps.
- Early retreat.
- Multiple adventuring parties.
- Equipment theft.
- Alternate route discovery.
- Gate destruction.
- Emergency reinforcement requests.
- Collector interruption.

The player should remain responsible for responding to situations
that exceed the dungeon's automated preparation.

---

# 19. Technical Architecture Recommendations

## 19.1 Architectural Principle

The building system should extend the existing RTS combat system.

It should not replace the combat simulation with isolated
room-based encounters.

Recommended separation:

```text
Dungeon System
│
├── Grid System
│   ├── Cell Data
│   ├── Occupancy
│   └── Coordinate Conversion
│
├── Room System
│   ├── Room Ownership
│   ├── Room Connections
│   └── Room Properties
│
├── Construction System
│   ├── Placement Validation
│   ├── Building Lifecycle
│   └── Resource Reservation
│
├── Building System
│   ├── Building Definitions
│   ├── Building Instances
│   └── Functional Components
│
├── Navigation System
│   ├── Room Graph
│   ├── Local Pathfinding
│   └── Dynamic Obstacles
│
├── Mechanism System
│   ├── Triggers
│   ├── Conditions
│   └── Actions
│
├── Hero Decision System
│   ├── Knowledge
│   ├── Objective Evaluation
│   └── Target Selection
│
├── Economy System
│   ├── Resource Ledger
│   ├── Loot Ownership
│   └── Equipment Processing
│
└── Logistics System
    ├── Collection Jobs
    ├── Transport
    └── Storage
```

---

## 19.2 Recommended Data Structures

The following structures are engine-independent pseudocode.

### Grid Cell

```text
GridCell
{
    CellID
    GridPosition
    RoomID
    TerrainType
    Walkable
    Buildable
    MovementCost
    FloorBuildingID
    StructureBuildingID
    CeilingBuildingID
    OccupyingUnitIDs
}
```

### Room

```text
Room
{
    RoomID
    RoomPosition
    OwnerID

    CellIDs[]
    ConnectionIDs[]
    BuildingIDs[]
    UnitIDs[]

    RoomTags[]

    ExposedTreasureValue
    BaseDanger
    EnvironmentalSuspicion
    Cleanliness
    Lighting

    CombatState
}
```

### Room Connection

```text
RoomConnection
{
    ConnectionID

    RoomA
    RoomB

    ConnectionType
    DoorBuildingID

    WorldPosition
    Width

    TraversalCost
    AccessPermissions
    ConnectionState
}
```

### Building Definition

```text
BuildingDefinition
{
    DefinitionID
    DisplayName
    Category

    Footprint
    ConstructionLayer
    RotationOptions

    ConstructionCost
    ConstructionDuration

    MaxHealth
    Armor

    BlocksMovement
    BlocksVision

    ComponentDefinitions[]
}
```

### Building Instance

```text
BuildingInstance
{
    InstanceID
    DefinitionID

    OwnerID
    RoomID
    GridPosition
    Rotation

    CurrentHealth
    ConstructionProgress
    OperationalState

    ComponentStates[]
    LinkedMechanismIDs[]
}
```

### Treasure Container

```text
TreasureContainer
{
    ContainerID

    GoldAmount
    EquipmentIDs[]

    EstimatedValue
    DisplayValue

    Visibility
    LockState

    IsDecoy
}
```

### Mechanism Rule

```text
MechanismRule
{
    RuleID

    TriggerSourceID
    TriggerEvent

    Conditions[]

    TargetBuildingIDs[]
    ActionType

    ActivationDelay
    Cooldown

    Enabled
}
```

---

## 19.3 Component-Based Building Design

Avoid creating a completely independent implementation for every
building type.

Instead, construct buildings using reusable functional components.

Potential components:

```text
HealthComponent
FootprintComponent
ObstacleComponent
DoorComponent
TrapComponent
DetectionComponent
DamageComponent
StatusEffectComponent
TreasureComponent
StorageComponent
ProductionComponent
AttractionComponent
VisibilityComponent
AutomationComponent
```

Example building composition:

### Stone Wall

```text
Stone Wall
├── HealthComponent
├── FootprintComponent
└── ObstacleComponent
```

### Treasure Chest

```text
Treasure Chest
├── HealthComponent
├── FootprintComponent
├── TreasureComponent
├── AttractionComponent
└── AutomationComponent
```

### Spike Trap

```text
Spike Trap
├── FootprintComponent
├── DetectionComponent
├── TrapComponent
├── DamageComponent
├── VisibilityComponent
└── AutomationComponent
```

### Iron Gate

```text
Iron Gate
├── HealthComponent
├── FootprintComponent
├── ObstacleComponent
├── DoorComponent
└── AutomationComponent
```

This approach supports future building combinations without
requiring a new building architecture for each feature.

---

## 19.4 Navigation Architecture

Use two levels of navigation where appropriate.

### Macro Navigation

Determine which rooms and connections provide an accessible route.

```text
Entrance → Room A → Room B → Room C
```

### Micro Navigation

Determine movement between individual positions.

```text
Current Position
    ↓
Local Grid Path
    ↓
Doorway
    ↓
Next Room
    ↓
Target Position
```

The room graph assists strategic evaluation while local pathfinding
handles actual unit movement.

If the existing RTS navigation system already performs well,
retain it initially and add room-level evaluation separately.

---

## 19.5 Dynamic Navigation Updates

Navigation data should update when relevant changes occur.

Examples:

- Wall construction completes.
- Wall is destroyed.
- Gate opens.
- Gate closes.
- Building is demolished.
- Room connection changes.
- Environmental hazard changes.

Prefer updating affected regions rather than rebuilding the entire
navigation representation after every modification.

Units should reevaluate paths when their current route becomes
invalid or a meaningful alternative becomes available.

---

## 19.6 Important Gameplay Events

Recommended event examples:

```text
OnBuildingPlaced
OnConstructionCompleted
OnBuildingDamaged
OnBuildingDestroyed
OnBuildingDemolished

OnDoorOpened
OnDoorClosed
OnDoorLocked

OnTrapTriggered
OnTrapRearmed
OnTrapDetected
OnTrapDisabled

OnUnitEnteredRoom
OnUnitExitedRoom

OnTreasureDiscovered
OnTreasureTaken
OnTreasureDropped
OnTreasureRecovered

OnHeroStartedRetreating
OnHeroEscaped
OnHeroDefeated

OnCollectorAssigned
OnResourceCollected
OnResourceDeposited

OnRoomStateChanged
OnNavigationChanged
```

The event system should allow components to communicate without
creating unnecessary direct dependencies.

---

## 19.7 Data-Driven Building Configuration

Example configuration:

```json
{
  "id": "spike_trap_basic",
  "displayName": "Spike Trap",
  "category": "Punish",
  "footprint": [1, 1],
  "layer": "Floor",
  "constructionCost": {
    "gold": 50
  },
  "constructionTime": 3.0,
  "blocksMovement": false,
  "components": {
    "trap": {
      "trigger": "Pressure",
      "activationDelay": 0.4,
      "cooldown": 10.0,
      "autoRearm": true
    },
    "damage": {
      "amount": 30,
      "type": "Physical"
    },
    "visibility": {
      "initialState": "Hidden",
      "detectionDifficulty": 40
    }
  }
}
```

Configuration files should separate balance values from runtime
implementation wherever practical.

---

# 20. MVP Development Plan

## 20.1 Prototype Name

**The Hunting Box**

---

## 20.2 Primary Development Objective

Validate whether manipulating autonomous adventurers through
construction is enjoyable.

The MVP should answer the following question:

> Is it more enjoyable to influence where enemies choose to go
> than simply prevent them from entering?

The prototype does not need complete dungeon management,
reputation or external economy systems.

---

## 20.3 MVP Map

| Property | Value |
|---|---|
| Room Layout | 3 × 3 |
| Total Rooms | 9 |
| Room Dimensions | 12 × 12 Internal Cells |
| Entrances | 1 |
| Exits | 1 Shared Entrance |
| Dungeon Hearts | 1 |
| Starting Visibility | Full for Player |
| Combat Simulation | Continuous Real-Time |

---

## 20.4 MVP Buildings

| ID | Building | Category | Priority |
|---|---|---|---|
| B001 | Stone Wall | Block | P0 |
| B002 | Iron Gate | Guide / Block | P0 |
| B003 | Treasure Chest | Lure | P0 |
| B004 | Spike Trap | Punish | P0 |
| B005 | Slow Trap | Control | P1 |
| B006 | Monster Nest | Support | P1 |
| B007 | Storage | Harvest | P0 |
| B008 | Collector Station | Harvest | P1 |

Priority definitions:

- P0: Required for core gameplay validation.
- P1: Required for complete MVP.
- P2: Optional improvements.
- P3: Future development.

The Dungeon Heart and Entrance are initially preplaced objects.

---

## 20.5 MVP Hero Types

| Hero | Primary Behavior |
|---|---|
| Thief | Prioritizes treasure and avoids danger |
| Warrior | Prioritizes combat and accepts danger |
| Cautious Adventurer | Avoids suspicious routes |

Existing combat units can be reused with different decision-making
parameters.

---

## 20.6 MVP Resources

The initial prototype should use:

- Gold.
- Construction materials.

Construction materials may be omitted from the first iteration
if a single-currency economy is sufficient for testing.

---

## 20.7 MVP Starting Balance

All parameters are placeholders for playtesting.

| Parameter | Initial Value |
|---|---:|
| Starting Gold | 500 |
| Wall Cost | 10 |
| Gate Cost | 30 |
| Chest Construction Cost | 10 |
| Spike Trap Cost | 50 |
| Slow Trap Cost | 40 |
| Monster Nest Cost | 100 |
| Storage Cost | 50 |
| Collector Station Cost | 75 |
| Collector Recruitment Cost | 30 |
| Treasure Investment | 25–200 |
| Hero Equipment Value | 40–120 |
| Spike Trap Cooldown | 10 Seconds |
| Gate Activation Delay | 2 Seconds |
| Wall Construction Duration | 2 Seconds |
| Collector Capacity | 100 Gold Equivalent |

---

## 20.8 MVP Hero State Machine

```text
Spawn
    ↓
Enter Dungeon
    ↓
Explore
    ↓
Evaluate Objective
    ↓
Move to Target
    ↓
Fight / Loot
    ↓
Reevaluate
    ↓
Continue / Escape
    ↓
Dead / Escaped
```

---

## 20.9 MVP Victory Conditions

Example playtest scenario:

- Survive 15 adventuring parties.
- Accumulate a target amount of wealth.
- Protect the Dungeon Heart.
- Maintain sufficient resources to continue operating.

---

## 20.10 MVP Defeat Conditions

- Dungeon Heart destroyed.
- Bankruptcy with no recoverable assets or available income.

Bankruptcy rules should avoid ending the game while recoverable
resources, pending sales or viable recovery options exist.

---

## 20.11 Development Milestones

### Milestone 01 — Grid Construction

Objective: Establish basic construction.

- [ ] Convert world positions to grid coordinates.
- [ ] Display construction grid.
- [ ] Implement building footprints.
- [ ] Implement placement preview.
- [ ] Implement placement validation.
- [ ] Implement resource deduction.
- [ ] Implement construction completion.
- [ ] Implement building demolition.
- [ ] Implement wall placement.
- [ ] Update navigation after construction.

Acceptance Criteria:

- Walls can be freely placed and removed.
- Units navigate around constructed obstacles.
- Invalid placement is communicated clearly.
- Existing combat behavior remains functional.

---

### Milestone 02 — Room Architecture

Objective: Establish macro dungeon structure.

- [ ] Implement room identifiers.
- [ ] Implement room boundaries.
- [ ] Implement shared room connections.
- [ ] Implement room entry detection.
- [ ] Implement room exit detection.
- [ ] Implement open archways.
- [ ] Implement controllable gates.
- [ ] Implement gate destruction.
- [ ] Display room selection information.

Acceptance Criteria:

- Units move continuously between rooms.
- Closed gates block appropriate units.
- Destroyed gates restore accessible routes.
- Multiple simultaneous room battles are possible.

---

### Milestone 03 — Attraction and Hero Decisions

Objective: Validate the primary design innovation.

- [ ] Implement treasure containers.
- [ ] Implement treasure investment.
- [ ] Implement hero perception.
- [ ] Implement perceived treasure value.
- [ ] Implement perceived danger.
- [ ] Implement travel cost evaluation.
- [ ] Implement target utility evaluation.
- [ ] Implement hero personality modifiers.
- [ ] Implement objective selection.
- [ ] Display AI decisions for debugging.

Acceptance Criteria:

- Moving treasure affects hero navigation.
- Different hero types prefer different routes.
- Heroes do not automatically know hidden information.
- A reinforced route can discourage exploration.
- An open route can attract adventurers.

---

### Milestone 04 — Traps and Ambushes

Objective: Validate tactical dungeon design.

- [ ] Implement spike traps.
- [ ] Implement slow traps.
- [ ] Implement trap detection areas.
- [ ] Implement activation delay.
- [ ] Implement cooldown recovery.
- [ ] Implement hidden trap state.
- [ ] Implement manual gate control.
- [ ] Implement treasure-triggered gate control.
- [ ] Integrate monster ambushes.

Acceptance Criteria:

- Adventurers can voluntarily enter trapped areas.
- Treasure interactions activate mechanisms.
- Gates can separate enemy formations.
- Trap timing influences combat outcomes.
- Adventurers retain meaningful counterplay.

---

### Milestone 05 — Loot and Escape

Objective: Implement economic risk and reward.

- [ ] Implement treasure theft.
- [ ] Implement carried loot.
- [ ] Implement retreat decisions.
- [ ] Implement escape navigation.
- [ ] Implement escaped treasure loss.
- [ ] Implement equipment drops.
- [ ] Implement dropped treasure.
- [ ] Implement resource ownership tracking.
- [ ] Display exposed and stolen wealth.

Acceptance Criteria:

- Heroes change behavior after acquiring treasure.
- Escaping heroes permanently remove carried resources.
- Defeated heroes drop recoverable resources.
- Resource duplication does not occur.

---

### Milestone 06 — Collector Logistics

Objective: Complete the economic gameplay loop.

- [ ] Implement collector units.
- [ ] Implement collection job generation.
- [ ] Implement item reservation.
- [ ] Implement collection duration.
- [ ] Implement collector carrying capacity.
- [ ] Implement storage delivery.
- [ ] Implement collector retreat.
- [ ] Implement collection priority.
- [ ] Implement equipment sale.

Acceptance Criteria:

- Resources must physically reach storage.
- Multiple collectors do not duplicate jobs.
- Collectors can be interrupted by combat.
- Recovered equipment generates income.
- The dungeon can fund additional construction through hunting.

---

### Milestone 07 — Gameplay Validation

Objective: Evaluate the complete MVP.

- [ ] Implement adventurer arrival pacing.
- [ ] Implement basic victory conditions.
- [ ] Implement defeat conditions.
- [ ] Implement dungeon economy summary.
- [ ] Implement navigation debugging.
- [ ] Implement attraction visualization.
- [ ] Implement hero inspection.
- [ ] Conduct structured playtests.
- [ ] Record balance metrics.
- [ ] Refine building costs.

---

## 20.12 Features Excluded from MVP

The following features should remain outside the initial scope:

- External adventurer town.
- Advanced reputation simulation.
- Procedural dungeon generation.
- Complex room bonuses.
- Hero recruitment.
- Prison management.
- Advanced equipment crafting.
- Dynamic diplomacy.
- Full automation editor.
- Large-scale research trees.
- Multiple dungeon floors.
- Advanced environmental simulation.
- Persistent survivor stories.
- Multiplayer.

These systems should only be introduced after validating the
core construction and hunting gameplay.

---

# 21. Playtest and Evaluation

## 21.1 Primary Design Questions

1. Is allowing adventurers inside more interesting than blocking
   them completely?

2. Can players intentionally influence adventurer movement?

3. Do players understand why adventurers choose particular routes?

4. Is investing valuable treasure an interesting decision?

5. Does an escaping adventurer create meaningful consequences?

6. Are traps more interesting when combined with other buildings?

7. Does the room structure support RTS combat?

8. Is resource collection strategically meaningful?

9. Does the player have enough time to react to unexpected events?

10. Can players develop multiple viable dungeon strategies?

---

## 21.2 Functional Playtest Scenarios

| ID | Test | Expected Result |
|---|---|---|
| T01 | Block all entrances | Heroes breach, wait or leave |
| T02 | Open an alternative route | Appropriate heroes reconsider movement |
| T03 | Move exposed treasure | Hero target selection changes |
| T04 | Increase treasure investment | Greedy heroes accept greater risk |
| T05 | Hide a trap | Unaware heroes do not automatically avoid it |
| T06 | Trigger a trap | Heroes react to newly discovered danger |
| T07 | Steal treasure | Hero retreat priority increases |
| T08 | Escape with treasure | Dungeon loses carried assets |
| T09 | Defeat a looting hero | Stolen resources become recoverable |
| T10 | Send a collector | Resources physically return to storage |
| T11 | Destroy a gate | Navigation updates correctly |
| T12 | Close a gate during combat | Units resolve the blocked route |
| T13 | Use different hero types | Identical layouts generate different outcomes |
| T14 | Build an ambush | Heroes can be successfully manipulated |
| T15 | Fail an ambush | Player experiences meaningful consequences |

---

## 21.3 Strategy Comparison Test

Players should complete the same scenario using three different
strategies.

### Test A: Fortress

- Strong walls.
- Minimal exposed treasure.
- Concentrated defenders.

### Test B: Hunting

- Open routes.
- Valuable bait.
- Hidden traps.
- Conditional gates.

### Test C: Hybrid

- Protected treasury.
- Exposed decoy treasure.
- Defensive fallback positions.
- Ambush chambers.

Record the following:

| Metric | Fortress | Hunting | Hybrid |
|---|---:|---:|---:|
| Initial Investment | | | |
| Gross Income | | | |
| Treasure Lost | | | |
| Repair Cost | | | |
| Net Profit | | | |
| Hero Defeat Rate | | | |
| Hero Escape Rate | | | |
| Average Expedition Duration | | | |
| Player Commands | | | |
| Player Enjoyment | | | |

The objective is not necessarily equal profit across all strategies.

Each strategy should have meaningful advantages, disadvantages
and appropriate situations.

---

## 21.4 Core Telemetry

Recommended events to record:

```text
BuildingPlaced
BuildingRemoved
HeroEnteredDungeon
HeroObjectiveSelected
HeroRouteChanged
HeroEnteredRoom
TreasureDiscovered
TreasureStolen
TrapTriggered
HeroStartedRetreating
HeroEscaped
HeroDefeated
LootRecovered
ResourceSpent
ResourceLost
```

Useful aggregated metrics include:

- Average dungeon profit.
- Average hero survival time.
- Frequency of room visits.
- Trap activation effectiveness.
- Percentage of recovered loot.
- Most frequently constructed buildings.
- Percentage of heroes reaching treasure.
- Percentage of heroes escaping with treasure.
- Average time between layout changes.

---

## 21.5 Prototype Success Criteria

The prototype is considered promising if players naturally:

- Build open routes to attract enemies.
- Move treasure to influence enemy decisions.
- Create ambushes instead of exclusively defensive walls.
- Change dungeon layouts after failures.
- Protect collectors during recovery.
- Experience tension when heroes begin escaping.
- Understand the relationship between construction and AI behavior.
- Develop different solutions to the same scenario.

If the most successful and enjoyable strategy is always building
a single long corridor of damage traps, the attraction, economy
and hero decision systems require further iteration.

---

# 22. Future Expansion

## 22.1 Adventurer Town

The Dungeon Master may secretly operate businesses outside the
dungeon.

Potential buildings:

| Building | Function |
|---|---|
| Tavern | Spread dungeon rumors |
| Blacksmith | Repair and resell equipment |
| Merchant | Sell adventuring supplies |
| Quest Board | Influence adventurer objectives |
| Cartographer | Sell dungeon maps |
| Inn | Increase visitor frequency |
| Adventurer Guild | Attract specialized parties |

This creates a self-sustaining economic cycle.

---

## 22.2 Persistent Adventurers

Surviving heroes may:

- Return with better equipment.
- Form stronger parties.
- Remember previously discovered traps.
- Seek revenge.
- Attempt rescue missions.
- Become recurring rivals.

---

## 22.3 Advanced Dungeon Engineering

Potential mechanics:

- Signal networks.
- Power generation.
- Mechanical connections.
- Programmable trap sequences.
- Moving rooms.
- Retractable floors.
- Flooding systems.
- Environmental chain reactions.
- Multi-floor logistics.
- Automated repair networks.

---

## 22.4 Advanced Construction

Potential features:

- Modular room expansion.
- Combined rooms.
- Irregular room shapes.
- Excavation.
- Vertical construction.
- Underground rivers.
- Bridges.
- Large monster chambers.
- Underground transportation.
- Blueprint management.

---

## 22.5 Advanced Hero Behavior

Potential behaviors:

- Sending scouts.
- Separating party members.
- Marking dangerous locations.
- Sharing information.
- Rescuing teammates.
- Using siege equipment.
- Disarming traps.
- Creating temporary camps.
- Negotiating with dungeon inhabitants.
- Competing with other adventuring parties.

---

# Appendix A — Design References

| Reference | Design Area |
|---|---|
| Dungeon Keeper 2 | Dungeon construction and room functionality |
| Dungeons 3 / 4 | Dungeon management and RTS combat |
| War for the Overworld | Grid-based dungeon construction |
| Evil Genius 2 | Infiltration, deception and trap interactions |
| Legend of Keepers | Room-based encounters |
| RimWorld | Logistics and emergent storytelling |
| Oxygen Not Included | Building automation and interactions |
| Orcs Must Die! | Trap combinations |
| Meet Your Maker | Player-designed infiltration challenges |
| Majesty | Indirect AI control through incentives |
| Recettear | Equipment economy and shop management |
| Prison Architect | Room designation, access control and logistics |

References are intended for studying individual design principles
rather than reproducing existing games.

---

# Appendix B — Open Design Questions

The following questions require prototype validation.

- [ ] Should rooms have fixed or expandable dimensions?
- [ ] Should players construct room boundaries manually?
- [ ] Should adventurers arrive in waves or continuously?
- [ ] Should the player be able to pause during construction?
- [ ] Should all rooms initially be available?
- [ ] Should walls consume maintenance resources?
- [ ] Should heroes permanently remember dungeon layouts?
- [ ] Should treasure attract heroes before discovery?
- [ ] How should rumors reveal hidden treasure?
- [ ] Should monsters be directly controlled or autonomous?
- [ ] Should collectors perform automatic cleanup?
- [ ] Should adventurers be able to steal dropped equipment?
- [ ] Should heroes be able to excavate alternative routes?
- [ ] Should traps damage friendly units?
- [ ] Should multiple adventuring parties compete?
- [ ] Should room bonuses be automatic or manually assigned?
- [ ] Should the Dungeon Heart always be an adventurer objective?
- [ ] Should escaping heroes cause direct damage in addition to theft?

---

# Appendix C — Final Design Summary

## Core Design Statement

Build a dungeon that heroes want to enter, but cannot afford
to leave.

## Three Primary Design Pillars

### Architecture Is a Weapon

Every construction decision can influence enemy behavior and
battlefield conditions.

### Greed Is a Resource

Adventurers represent both enemies and potential economic income.

### Failure Creates Opportunities

Escaping heroes create economic consequences, spread information
and influence future expeditions.

## Recommended Construction Architecture

- Hybrid room and grid construction.
- Continuous RTS battlefield.
- Flexible room functionality.
- Dynamic room connections.
- Physical resource transportation.
- Knowledge-based adventurer AI.
- Treasure-driven movement incentives.
- Event-driven building automation.

## Primary Design Goal

The player should not simply ask:

"How do I prevent enemies from entering my dungeon?"

The player should instead ask:

"How do I make my dungeon look safe enough to enter,
valuable enough to explore, and dangerous enough that
nobody gets out with my money?"

---

# Document Revision History

| Version | Description |
|---|---|
| 0.1 | Initial building system concept and prototype specification |

---

# PRIORITY
01	Grid placement and building footprint	🔴 Essential
02	Wall construction and dynamic navigation	🔴 Essential
03	Room boundaries and connections	🔴 Essential
04	Openable and destructible gates	🔴 Essential
05	Treasure placement and investment	🔴 Essential
06	Hero target evaluation	🔴 Essential
07	Hero looting and escape	🔴 Essential
08	Trap placement and activation	🔴 Essential
09	Collector and storage	🟠 Important
10	Building trigger automation	🟠 Important
11	Room specialization	🟡 Secondary
12	Reputation and survivor knowledge	🟡 Secondary
13	Equipment recycling economy	🟡 Secondary
14	External adventurer town	🟢 Future

END OF DOCUMENT