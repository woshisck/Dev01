Absolutely. I would suggest keeping this document as the **master technical design document (TDD)** in your Unreal Engine project repository.

It will serve as the starting point for development, architectural decisions, onboarding, technical discussions, and future implementation references. You can also use it as project context for AI coding assistants such as GitHub Copilot, Cursor, Claude Code, or ChatGPT.

I recommend the following documentation structure:

```text
DungeonRTS/
├── Config/
├── Content/
├── Source/
├── Docs/
│   ├── 00_Project_Overview.md
│   ├── 01_Dungeon_Grid_Framework.md
│   ├── 02_Unit_Simulation_Framework.md
│   ├── 03_Navigation_Framework.md
│   ├── 04_Unit_Command_And_AI.md
│   ├── 05_RPG_Attribute_Framework.md
│   ├── 06_Rendering_Framework.md
│   ├── 07_Combat_And_Ability_Framework.md
│   ├── 08_Multiplayer_Framework.md
│   ├── 09_Performance_Optimization.md
│   └── 10_Development_Roadmap.md
├── README.md
└── DungeonRTS.uproject
```

For now, I've consolidated our discussions into a single master Markdown document. We can extract individual chapters into dedicated documents as we begin implementing each system.

I cannot directly attach a downloadable file in this interface, but the following is ready to save as **`Docs/00_Project_Overview.md`**.

````markdown
# Dungeon RTS — Master Technical Design Document

> Project Codename: DungeonRTS  
> Document Type: Game & Technical Design Overview  
> Version: 0.1.0  
> Status: Pre-production / Architecture Planning  
> Engine: Unreal Engine 5  
> Primary Language: C++  
> Secondary Language: Blueprint  
> Multiplayer: Future Cooperative PvE  
> Target Platforms: PC, Steam Deck, Nintendo Switch 2

---

# Table of Contents

1. Project Overview
2. Game Design Pillars
3. Core Gameplay Loop
4. Technical Requirements
5. Architecture Principles
6. Overall System Architecture
7. Dungeon Grid Framework
8. Unit Simulation Framework
9. Navigation Framework
10. Unit Commands and Autonomous AI
11. RPG Attributes and Character Persistence
12. Combat and Ability Framework
13. Dungeon Construction and Siege
14. Economy and Task Management
15. Rendering Framework
16. Simulation Update Architecture
17. Multiplayer Architecture
18. Save and Load Architecture
19. Performance Requirements
20. Unreal Engine Integration
21. Project Directory Structure
22. Development Roadmap
23. Testing and Debugging
24. Technical Risks
25. Architecture Decision Records
26. Open Design Questions
27. Development Guidelines
28. First Playable Definition

---

# 1. Project Overview

## 1.1 Game Concept

DungeonRTS is a dungeon management and real-time strategy game
featuring persistent RPG characters, autonomous monster behavior,
dynamic dungeon construction, and siege-based combat.

The player assumes the role of a Dungeon Lord responsible for
protecting a valuable relic located inside their dungeon.

The player constructs and expands the dungeon, recruits monsters,
develops defenses, manages resources, and attracts adventurers
into the dungeon.

Defeated adventurers provide resources, equipment, and other
rewards that allow the player to further expand their dungeon
and strengthen their monsters.

The game combines direct RTS controls with autonomous simulation
to reduce unnecessary micromanagement while maintaining player
agency.

## 1.2 Genre

- Real-Time Strategy
- Dungeon Management
- Colony Simulation
- Tower Defense
- RPG Character Progression
- Resource Management
- Cooperative PvE (Future)

## 1.3 Gameplay References

The project takes inspiration from familiar gameplay mechanics
found in the following genres and games.

| Reference | Relevant Mechanics |
|---|---|
| Warcraft | Direct RTS controls and unit combat |
| Manor Lords | Settlement simulation and individual behavior |
| Dungeon management games | Dungeon construction and monster management |
| Colony simulation games | Individual needs, personalities and relationships |
| Tower defense games | Enemy routing and defensive planning |
| RPG games | Equipment, character progression and permanent death |

The final game should establish its own identity, characters,
visual design, world, and gameplay systems.

## 1.4 Player Fantasy

The player should feel like an intelligent Dungeon Lord managing
a living underground ecosystem rather than simply commanding
an army of disposable units.

The dungeon should feel alive, reactive, and increasingly
personal to the player.

---

# 2. Game Design Pillars

## 2.1 Direct RTS Control

Players must have responsive and predictable control over their
monsters.

Supported commands should eventually include:

- Select unit
- Box selection
- Control groups
- Move
- Attack
- Attack move
- Hold position
- Patrol
- Defend
- Follow
- Retreat
- Queue commands
- Assign work
- Rally

Explicit player commands should normally take priority over
autonomous behavior.

## 2.2 Autonomous Monster Behavior

Monsters should be capable of making meaningful decisions when
not receiving explicit player commands.

Examples:

- Seek food when hungry.
- Rest when exhausted.
- Defend assigned rooms.
- Attack nearby adventurers.
- Perform assigned jobs.
- Collect resources.
- Train.
- Socialize.
- Return to assigned duties.
- Retreat when critically injured, if permitted.

Autonomous behavior must reduce micromanagement without making
the player feel that units are ignoring their instructions.

## 2.3 Persistent Individual Characters

Monsters, particularly heroes and important individuals, should
have persistent identities.

Potential persistent properties include:

- Name
- Species
- Experience
- Level
- Equipment
- Personality
- Traits
- Hunger
- Happiness
- Loyalty
- Relationships
- Achievements
- Battle history
- Permanent injuries
- Permanent death

The final attribute list is not yet locked.

Every additional attribute should provide meaningful gameplay
value rather than existing solely for simulation complexity.

## 2.4 Dynamic Dungeon Construction

Players should be able to modify the dungeon during gameplay.

Supported construction concepts:

- Digging underground rock.
- Constructing walls.
- Removing walls.
- Building rooms.
- Placing doors.
- Placing traps.
- Reinforcing structures.
- Constructing storage areas.
- Creating defensive corridors.
- Placing predefined room modules.
- Building bridges and tunnels.

Construction is grid-based.

## 2.5 Intelligent Dungeon Siege

Invading adventurers should evaluate dungeon defenses rather
than treating every wall as an absolute obstacle.

Enemies may:

- Walk around walls.
- Attack destructible walls.
- Destroy doors.
- Avoid known traps.
- Seek alternative routes.
- Steal treasure.
- Retreat with collected loot.
- Pursue the relic.
- Cooperate with party members.

Dungeon layout should influence enemy decisions.

## 2.6 Emergent Gameplay

Interesting gameplay should emerge from interactions between
simple, understandable systems.

Example:

A greedy adventurer leaves their party to pursue treasure.

The treasure room contains a hidden trap.

The trap injures the adventurer.

Nearby monsters respond to the disturbance.

The remaining adventurers must decide whether to rescue their
teammate or continue toward the relic.

These interactions should not require dedicated scripts for
every possible situation.

---

# 3. Core Gameplay Loop

## 3.1 Primary Gameplay Loop

```mermaid
flowchart TD
    A[Construct Dungeon] --> B[Recruit and Develop Monsters]
    B --> C[Increase Dungeon Value]
    C --> D[Attract Adventurers]
    D --> E[Adventurers Enter Dungeon]
    E --> F[Defend Dungeon]
    F --> G[Collect Resources and Equipment]
    G --> H[Upgrade Monsters and Buildings]
    H --> I[Expand Dungeon]
    I --> A
```

## 3.2 Secondary Gameplay Loops

### Character Progression

    Recruit Monster
        -> Perform Tasks
        -> Participate in Combat
        -> Gain Experience
        -> Level Up
        -> Obtain Equipment
        -> Develop Personality and Relationships

### Resource Management

    Acquire Resources
        -> Transport Resources
        -> Store Resources
        -> Construct Buildings
        -> Upgrade Dungeon
        -> Increase Production

### Defense

    Discover Threat
        -> Prepare Defenses
        -> Position Monsters
        -> Activate Traps
        -> Defeat Invaders
        -> Repair Damage

### Dungeon Attraction

    Increase Dungeon Wealth
        -> Generate Adventurer Interest
        -> Attract Stronger Parties
        -> Increase Potential Rewards
        -> Increase Dungeon Difficulty

---

# 4. Technical Requirements

## 4.1 Target Platforms

| Platform | Priority | Target |
|---|---|---|
| Mid-range PC | Primary | 60 FPS |
| Low-end PC | Primary | 30–60 FPS |
| Steam Deck | Primary | 30 FPS minimum target |
| Nintendo Switch 2 | Planned | 30 FPS initial target |
| High-end PC | Secondary | Enhanced graphics |

Platform performance targets must be validated on actual
hardware and appropriate development kits.

## 4.2 Unit Scale

| Property | Target |
|---|---:|
| Minimum supported active units | 500 |
| Expected active units | 500–2,000 |
| Primary maximum design target | 2,000 |
| Stress test target | 3,000+ |
| Expected visible units | To be measured |
| Worst-case visible stress test | 2,000 |
| Character screen height | 40–100 pixels |

The primary architecture should support 2,000 active units
without requiring a redesign.

Support for tens of thousands of units is not an initial goal.

## 4.3 World Requirements

| Feature | Requirement |
|---|---|
| World representation | 2.5D |
| Visual representation | 3D |
| Navigation | Primarily 2D |
| Construction | Grid-based |
| Destructible walls | Required |
| Dynamic construction | Required |
| Multiple elevation layers | Future support |
| Bridges | Future support |
| Tunnels | Future support |
| Fully volumetric terrain | Not required |
| Physics-based destruction | Not required |
| Continuous unit movement | Required |

## 4.4 Multiplayer Requirements

Initial development:

- Single-player.
- Local authoritative simulation.
- Command-based architecture.

Future development:

- Cooperative PvE.
- Server-authoritative simulation.
- Listen server support.
- Possible dedicated server support.
- Compressed state replication.

Deterministic lockstep is not currently required.

---

# 5. Architecture Principles

## 5.1 Simulation Is the Source of Truth

Gameplay state must be owned by the simulation rather than
visual Actors or animation components.

Example:

    Simulation resolves death
        -> Update persistent character state
        -> Release tasks
        -> Drop equipment
        -> Remove combat participation
        -> Publish death event
        -> Play visual death animation

An animation should not be required for authoritative gameplay
to progress.

## 5.2 Data-Oriented Design

Frequently accessed simulation data should be stored in
contiguous memory.

Prefer:

- TArray
- Small purpose-specific structures
- Stable handles
- Shared definitions
- Centralized processors
- Batched operations
- Dirty flags

Avoid unnecessary:

- UObject allocations per attribute
- Actor components per gameplay feature
- Individual Actor ticks
- Per-frame dynamic allocation
- Pointer-heavy data structures
- Full-world searches

## 5.3 Separate Static and Runtime Data

Separate gameplay data into:

1. Definition data.
2. Persistent character data.
3. Runtime simulation data.
4. Presentation data.

Definition data is shared.

Persistent data represents long-term individual identity.

Runtime data represents active gameplay.

Presentation data represents visual and audio state.

## 5.4 Command-Based Interaction

Player input should create commands rather than directly
modifying simulation state.

    Input
        -> Command
        -> Validation
        -> Simulation
        -> Event
        -> Presentation

This architecture supports:

- Multiplayer
- Replays
- Automated testing
- Save and load
- AI players
- Debugging

## 5.5 Event-Driven Gameplay

Avoid continuous polling when a gameplay event can provide
the required update.

Examples:

- Equipment changed.
- Character leveled up.
- Wall destroyed.
- Monster died.
- Task completed.
- Resource delivered.
- Relationship changed.
- Attribute modifier added.
- Dungeon ownership changed.

## 5.6 Optimize Based on Profiling

Performance optimization must be driven by measurements.

Primary tools:

- Unreal Insights
- GPU Visualizer
- Stat Unit
- Stat GPU
- Stat Game
- Memory Insights
- Platform-specific profiling tools

Do not introduce unnecessary multithreading, complex memory
allocators, or custom engine modifications without evidence
that they solve a measured bottleneck.

---

# 6. Overall System Architecture

## 6.1 Architecture Layers

```mermaid
flowchart TB
    P[Presentation Layer]
    G[Gameplay Layer]
    S[Simulation Layer]
    D[Data Layer]

    P -->|Player Commands| G
    G -->|Validated Actions| S
    S -->|Read and Write| D
    S -->|Events and Snapshots| P
```

### Presentation Layer

Responsible for:

- Unreal Actors
- Rendering
- Animation
- VFX
- Audio
- Camera
- UI
- Selection
- Input
- Visual interpolation

### Gameplay Layer

Responsible for:

- Commands
- Abilities
- Equipment
- Progression
- Dungeon ownership
- Economy
- Construction rules
- Gameplay validation

### Simulation Layer

Responsible for:

- Movement
- Collision
- Navigation
- AI
- Combat
- Task execution
- Attribute updates
- Status effects
- Siege logic
- Perception

### Data Layer

Responsible for:

- Dungeon grid
- Unit storage
- Persistent characters
- Buildings
- Item records
- Resource data
- Spatial indexing
- Definition references

## 6.2 Technology Selection

| System | Proposed Technology |
|---|---|
| Engine | Unreal Engine 5 |
| Gameplay core | C++ |
| Content authoring | Blueprint and Data Assets |
| Unit simulation | Specialized data-oriented C++ |
| Alternative unit framework | Mass Entity |
| World grid | Custom layered grid |
| Navigation | A* and shared flow fields |
| Local avoidance | Spatial grid and 2D steering |
| AI | Utility AI and state machines |
| Attributes | Cached custom attribute system |
| Abilities | Lightweight data-driven ability system |
| Classification | Gameplay Tags |
| Environment rendering | ISM / HISM |
| Unit rendering | GPU animation and selective skeletal meshes |
| UI | UMG |
| VFX | Niagara |
| Multiplayer | Server-authoritative command architecture |

The final choice between custom unit storage and Mass Entity
should be validated through an early prototype.

---

# 7. Dungeon Grid Framework

## 7.1 Objective

The dungeon grid is the authoritative representation of the
gameplay environment.

It must support:

- Terrain
- Construction
- Occupancy
- Destruction
- Navigation
- Rooms
- Ownership
- Resource locations
- Visibility
- Influence maps

## 7.2 World Scale

| Property | Initial Value |
|---|---:|
| Unreal unit | 1 cm |
| Humanoid height | 180 cm |
| Small monster radius | 30 cm |
| Standard monster radius | 40 cm |
| Large monster radius | 75 cm |
| Construction cell size | 200 cm |
| Navigation cell size | 100–200 cm |
| Spatial partition size | 200–400 cm |
| Chunk size | 16 × 16 cells |
| Prototype grid | 128 × 128 |
| Expanded grid | 256 × 256 |
| Initial layers | 1 |

All values should be configurable.

## 7.3 Grid Types

### Construction Grid

Stores:

- Terrain
- Buildings
- Walls
- Rooms
- Ownership
- Resources
- Construction reservations

### Navigation Grid

Stores or derives:

- Walkability
- Movement cost
- Clearance
- Navigation connectivity
- Destructible obstacles
- Navigation links
- Traversal profiles

### Spatial Grid

Stores:

- Current unit positions
- Nearby unit references
- Local collision candidates
- Combat query candidates

These grids may use different resolutions.

Units move continuously rather than snapping between grid cells.

## 7.4 Grid Coordinates

```cpp
struct FDungeonGridCoord
{
    int32 X = 0;
    int32 Y = 0;
    int32 Layer = 0;
};
```

Layer support should be included from the beginning.

## 7.5 Grid Storage

Use a flat contiguous array.

```cpp
TArray<FDungeonGridCell> Cells;
```

Index conversion:

```cpp
Index =
    X
    + Y * Width
    + Layer * Width * Height;
```

Avoid nested arrays unless required by a specific use case.

## 7.6 Terrain Types

```cpp
enum class EDungeonTerrainType : uint8
{
    Void,
    SolidRock,
    ReinforcedRock,
    DirtFloor,
    StoneFloor,
    Water,
    Lava,
    Bridge,
    Ramp
};
```

## 7.7 Grid Cell Data

Initial conceptual structure:

```cpp
struct FDungeonGridCell
{
    int32 StructureID = INDEX_NONE;
    int32 RoomID = INDEX_NONE;

    uint16 TerrainDurability = 0;
    uint16 BaseMovementCost = 100;

    uint16 Flags = 0;

    uint8 TerrainType = 0;
    uint8 OwnerID = 0;
};
```

Possible cell flags:

- Walkable
- Buildable
- Diggable
- Destructible
- BlocksVision
- BlocksMovement
- HasTrap
- HasResource
- Reserved
- Claimed

Separate additional data into optional grid layers when needed.

## 7.8 Terrain and Structure Separation

Terrain and structures must be represented independently.

Example:

    Terrain: StoneFloor
    Structure: WoodenWall

After destruction:

    Terrain: StoneFloor
    Structure: None

Do not unnecessarily replace terrain data when constructing
or destroying a structure.

## 7.9 Grid Memory Estimation

Assuming 16 bytes per base grid cell:

| Grid Size | Cells | Memory |
|---|---:|---:|
| 64 × 64 | 4,096 | 64 KB |
| 128 × 128 | 16,384 | 256 KB |
| 256 × 256 | 65,536 | 1 MB |
| 512 × 512 | 262,144 | 4 MB |
| 1024 × 1024 | 1,048,576 | 16 MB |

These estimates exclude auxiliary grids and navigation data.

## 7.10 Grid Chunks

Divide the dungeon into independently updated chunks.

Each chunk tracks:

- Navigation revision
- Visual revision
- Occupancy revision
- Dirty flags
- Associated visual instances

Example:

```cpp
struct FDungeonChunk
{
    uint32 NavigationRevision = 0;
    uint32 VisualRevision = 0;

    bool bNavigationDirty = false;
    bool bVisualDirty = false;
};
```

## 7.11 Grid Modification Pipeline

All grid modifications should use controlled APIs.

    Validate Modification
        -> Modify Grid Data
        -> Update Occupancy
        -> Increment Revision
        -> Mark Neighboring Cells
        -> Invalidate Navigation
        -> Update Visual Chunks
        -> Publish Gameplay Event

Avoid allowing arbitrary gameplay systems to directly mutate
grid cell data without notifying dependent systems.

## 7.12 Multiple Elevation Layers

Use a layered 2.5D navigation representation.

Examples:

- Dungeon floor
- Bridge
- Underground tunnel
- Elevated platform

Explicit connections represent:

- Stairs
- Ramps
- Ladders
- Portals
- Secret passages

Spatial queries and collision must account for layers.

---

# 8. Unit Simulation Framework

## 8.1 Overview

The unit framework should support a maximum normal gameplay
target of approximately 2,000 active units.

The preferred implementation is a specialized data-oriented
simulation using Unreal containers and plain C++ systems.

Do not build a complete generic ECS framework.

## 8.2 Unit Data Categories

    Unit
        ├── Unit Definition
        ├── Persistent Character Record
        ├── Runtime Simulation Data
        └── Presentation Data

## 8.3 Unit Definition

Use UPrimaryDataAsset for designer-authored unit definitions.

Example definition:

    DA_Unit_GoblinWarrior

    Species: Goblin
    BaseHealth: 80
    BaseDamage: 12
    BaseArmor: 3
    BaseMovementSpeed: 320
    CollisionRadius: 35

    StartingAbilities
    EquipmentRestrictions
    PreferredJobs
    PersonalityDistribution
    AnimationLibrary
    VisualVariants

Definitions must be shared rather than duplicated per unit.

## 8.4 Persistent Character Record

Persistent records contain long-term character information.

```cpp
struct FMonsterCharacterRecord
{
    FGuid PersistentID;

    FString GivenName;

    int32 UnitDefinitionID = INDEX_NONE;

    int32 Experience = 0;
    int32 Level = 1;

    int32 KillCount = 0;
    int32 BattlesSurvived = 0;

    bool bDead = false;
};
```

Additional persistent data:

- Personality
- Equipment
- Traits
- Relationships
- Permanent injuries
- Personal history
- Long-term needs

## 8.5 Runtime Unit Handles

Use stable generational handles instead of raw unit pointers.

```cpp
struct FUnitHandle
{
    int32 Index = INDEX_NONE;
    uint32 Generation = 0;
};
```

When a slot is released:

1. Mark the slot inactive.
2. Increment its generation.
3. Return the slot to the free list.
4. Reject references containing the old generation.

Runtime handles are used for:

- Combat targets
- Selection
- Movement
- Temporary reservations
- Delayed abilities
- Projectiles

Persistent IDs are used for:

- Long-term relationships
- Save games
- Character history
- Permanent identity

## 8.6 Runtime Data Layout

```cpp
struct FUnitMovementData
{
    FVector2f Position;
    FVector2f Velocity;
    FVector2f DesiredVelocity;

    float MovementSpeed;
    float Radius;

    int32 CurrentCell;
    int32 PathID;

    int16 Layer;
};
```

```cpp
struct FUnitCombatData
{
    float CurrentHealth;
    float MaxHealth;

    float AttackDamage;
    float AttackRange;
    float Armor;
    float AttackCooldown;
};
```

```cpp
struct FUnitNeedsData
{
    float Hunger;
    float Fatigue;
    float Happiness;
    float Loyalty;
};
```

Example storage:

```cpp
struct FUnitSimulationStorage
{
    TArray<FUnitMovementData> Movement;
    TArray<FUnitCombatData> Combat;
    TArray<FUnitNeedsData> Needs;
};
```

Runtime structures must be initialized before use.

## 8.7 Hot and Cold Data Separation

Hot data:

- Position
- Velocity
- Health
- Movement speed
- Current target
- Current action

Cold data:

- Name
- Biography
- Relationships
- Equipment history
- Personal achievements
- Cosmetic preferences

Movement processing should not load unrelated RPG data.

## 8.8 Unit Lifecycle

    Create Character Record
        -> Allocate Runtime Slot
        -> Initialize Attributes
        -> Initialize Simulation State
        -> Register Spatial Position
        -> Create Visual Representation
        -> Simulate Gameplay
        -> Resolve Death or Despawn
        -> Release Runtime Slot
        -> Preserve Required Character History

Death and despawning must be treated as separate operations.

A character can become temporarily inactive without being dead.

---

# 9. Navigation Framework

## 9.1 Navigation Strategy

Use custom grid-based navigation for ordinary gameplay units.

Primary algorithms:

- A* pathfinding
- Shared flow fields
- Spatial partitioning
- Local steering
- Clearance checks
- Navigation connectivity regions

Unreal NavMesh may be retained for specialized use cases.

## 9.2 A* Pathfinding

Use A* for units with individual destinations.

Examples:

- Mining
- Construction
- Resource transportation
- Returning to assigned rooms
- Individual movement orders
- Seeking food
- Seeking equipment
- Special adventurer objectives

Pathfinding requests must be centralized and budgeted.

Avoid allowing every unit to synchronously execute a full
pathfinding search in the same frame.

## 9.3 Flow Fields

Use shared flow fields when many units share a destination.

Examples:

- Adventurers attacking the relic.
- Monsters defending a rally point.
- Adventurers escaping through an entrance.
- Groups approaching a treasure room.

Flow field data may include:

- Traversal cost field
- Integration field
- Direction field
- Interaction action field

Fields should be cached and shared by compatible units.

## 9.4 Navigation Profiles

Potential navigation profiles:

- Standard infantry
- Large creature
- Siege specialist
- Cautious adventurer
- Flying creature
- Ethereal creature
- Worker

Each profile defines:

- Radius
- Clearance requirements
- Movement capabilities
- Destruction capabilities
- Hazard tolerance
- Terrain restrictions

Do not generate a unique flow field for every unit unless
profiling and gameplay requirements justify it.

## 9.5 Siege-Aware Pathfinding

Navigation obstacles can be:

1. Walkable.
2. Destructible.
3. Impassable.

A destructible wall is an expensive route rather than an
automatically invalid route for appropriate units.

Estimated traversal cost:

    Total Cost =
        Movement Time
        + Breach Time
        + Interaction Time
        + Danger Penalty
        + Congestion Penalty

Movement time:

    Distance / Movement Speed

Breach time:

    Wall Health / Effective Siege DPS

A unit that cannot destroy a specific wall must treat that
route as blocked unless supported by an explicit cooperation
mechanic.

Use compatible cost units and nonnegative traversal costs.

## 9.6 Navigation Actions

A navigation path may contain interaction instructions.

```cpp
enum class ENavigationAction : uint8
{
    None,
    Move,
    OpenDoor,
    BreakWall,
    UseStairs,
    UsePortal,
    Wait
};
```

Example path:

    Move
    Move
    BreakWall
    Move
    OpenDoor
    Move
    AttackRelic

Units must not physically cross a wall before it is destroyed.

## 9.7 Local Avoidance

Use lightweight two-dimensional collision and steering.

Initial implementation:

- Circle-based unit collision
- Uniform spatial grid
- Nearby unit queries
- Separation steering
- Desired velocity
- Penetration correction
- Static obstacle constraints
- Maximum movement limits

Avoid relying on full rigid-body physics for normal unit
movement.

Special attention must be given to:

- Narrow corridors
- Doorways
- Large crowds
- Wall attack positions
- Units of different sizes
- Opposing groups
- Formation arrival

## 9.8 Navigation Invalidation

When the dungeon changes:

- Update affected cell costs.
- Update navigation connectivity.
- Increment navigation revisions.
- Invalidate affected paths.
- Schedule flow field refreshes.
- Reconsider routes when shortcuts appear.

Do not recalculate all navigation fields every time a wall
takes damage.

Use scheduled updates and meaningful thresholds to prevent
excessive recalculation.

## 9.9 Influence Maps

Potential influence fields:

- Treasure attraction
- Danger
- Combat noise
- Darkness
- Trap suspicion
- Monster threat
- Dungeon corruption
- Resource attraction

Use these fields to influence objective selection and routing.

Adventurers should not automatically possess complete knowledge
of hidden traps and unexplored dungeon rooms.

---

# 10. Unit Commands and Autonomous AI

## 10.1 Control Philosophy

Direct player control is the foundation of gameplay.

Autonomous behavior supplements direct control and reduces
micromanagement.

AI should normally operate within the boundaries of the
current player order.

## 10.2 Orders and Actions

An order defines the intended objective.

An action defines the current execution step.

Example:

    Order: Defend Treasure Room

        Action: Move To Room
        Action: Acquire Target
        Action: Attack Enemy
        Action: Return To Guard Position
        Action: Idle

## 10.3 Order Types

```cpp
enum class EUnitOrderType : uint8
{
    None,
    Move,
    AttackTarget,
    AttackMove,
    HoldPosition,
    Patrol,
    Guard,
    Retreat,
    Work,
    Follow
};
```

## 10.4 Order Sources

```cpp
enum class EOrderSource : uint8
{
    Autonomous,
    TaskManager,
    PartyLeader,
    Player,
    Forced
};
```

## 10.5 Example Priority System

| Priority | Source |
|---:|---|
| 100 | Forced gameplay states |
| 90 | Explicit player commands |
| 80 | Emergency response |
| 70 | Assigned duties |
| 60 | Autonomous combat |
| 50 | Critical needs |
| 40 | Work assignments |
| 30 | Ordinary needs |
| 20 | Social activity |
| 10 | Idle behavior |

Orders should define explicit interruption rules rather than
relying solely on numerical priority.

## 10.6 Command Behavior

| Command | Autonomous Combat | Chase | Needs |
|---|---|---|---|
| Move | No | No | No |
| Attack Move | Yes | Limited | No |
| Attack Target | Focus target | Yes | No |
| Hold Position | In range | No | No |
| Guard | Yes | Limited | Conditional |
| Patrol | Yes | Limited | Conditional |
| Idle | Yes | Personality-based | Yes |

## 10.7 Utility AI

When there is no overriding order, evaluate valid objectives.

Possible actions:

- Attack
- Defend
- Eat
- Rest
- Work
- Train
- Socialize
- Wander
- Retreat

Example scoring:

    EatScore =
        Hunger * HungerWeight

    AttackScore =
        EnemyThreat * Aggression

    RetreatScore =
        Danger * (1 - Courage)

    WorkScore =
        TaskPriority * WorkMotivation

Use normalized input values where appropriate.

Introduce hysteresis and minimum commitment times to prevent
constant behavior switching.

## 10.8 Worker AI

Workers should obtain work through a centralized task manager.

Example:

    Player Designates Wall
        -> Mining Task Created
        -> Available Worker Selected
        -> Work Position Reserved
        -> Worker Navigates
        -> Worker Mines Wall
        -> Task Completes
        -> Resources Generated

## 10.9 Monster AI

Monster AI combines:

- Current player order
- Assigned duty
- Utility AI
- Combat state machine
- Personality
- Needs
- Local perception

## 10.10 Adventurer Party AI

Adventurers may enter the dungeon in parties.

Party-level responsibilities:

- Strategic objective
- Dungeon knowledge
- Route selection
- Shared threat information
- Retreat decisions
- Formation behavior

Individual responsibilities:

- Target acquisition
- Combat abilities
- Local avoidance
- Survival behavior
- Personal objectives

Potential adventurer archetypes:

- Knight
- Archer
- Healer
- Wizard
- Thief
- Mercenary
- Berserker
- Explorer
- Siege specialist

## 10.11 Adventurer Personality

Potential personality attributes:

- Greed
- Courage
- Curiosity
- Intelligence
- Loyalty

Example treasure objective utility:

    TreasureUtility =
        TreasureValue * Greed
        - TravelCost
        - PerceivedDanger * FearWeight

The player should be able to manipulate adventurer behavior
through dungeon design.

---

# 11. RPG Attributes and Character Persistence

## 11.1 Attribute Categories

| Category | Examples |
|---|---|
| Identity | Name, species, age |
| Progression | Experience, level |
| Combat | Health, armor, damage |
| Movement | Speed, radius |
| Needs | Hunger, fatigue |
| Emotional | Happiness, loyalty |
| Personality | Aggression, courage |
| Social | Friendship, rivalry |
| Work | Mining, crafting |
| Equipment | Weapons, armor |
| History | Kills, achievements |

## 11.2 Recommended MVP Attributes

### Combat

- Health
- Maximum health
- Attack damage
- Attack interval
- Armor
- Attack range
- Movement speed

### Simulation

- Hunger
- Happiness
- Loyalty
- Work efficiency

### Personality

- Aggression
- Courage
- Greed
- Sociability

### Progression

- Experience
- Level
- Traits

Additional attributes should be introduced only when their
gameplay purpose is established.

## 11.3 Personality and Current State

Personality represents relatively stable character tendencies.

Current state represents temporary conditions.

Example:

    Personality:
        Aggression
        Courage
        Greed

    Current State:
        Hunger
        Happiness
        Fear
        Fatigue

The same AI implementation should produce different behavior
based on these values.

## 11.4 Attribute Sources

Final attributes may be influenced by:

- Base unit definition
- Character level
- Equipment
- Traits
- Dungeon research
- Room bonuses
- Auras
- Buffs
- Debuffs
- Injuries

Final attributes should be cached and recalculated when
relevant sources change.

Do not recalculate every derived attribute every frame.

## 11.5 Equipment

Potential equipment slots:

- Main hand
- Off hand
- Helmet
- Body armor
- Accessory
- Special item

The final equipment system is subject to gameplay and visual
customization requirements.

## 11.6 Relationships

Use sparse relationships rather than a complete relationship
matrix.

```cpp
struct FCharacterRelationship
{
    FGuid OtherCharacterID;

    int16 Friendship = 0;
    int16 Respect = 0;

    int32 LastInteractionDay = 0;
};
```

Relationships are created through meaningful events.

Examples:

- Fighting together.
- Saving another monster.
- Working together.
- Sharing a room.
- Competing for equipment.
- Witnessing death.
- Experiencing a shared event.

Long-term relationships must use persistent character IDs.

## 11.7 Permanent Death

Permanent death may result in:

- Character removal from active simulation.
- Equipment drops.
- Corpse creation.
- Relationship updates.
- Happiness and morale changes.
- Historical record creation.
- Task reassignment.
- Player notification.

Permanent death must be resolved by the simulation before
presentation effects are processed.

---

# 12. Combat and Ability Framework

## 12.1 Combat Design

Combat should support:

- Melee attacks
- Ranged attacks
- Area damage
- Projectiles
- Healing
- Buffs
- Debuffs
- Crowd control
- Siege damage
- Traps
- Active abilities
- Passive abilities

## 12.2 Ability Architecture

Use a lightweight data-driven ability system.

Borrow useful concepts from Unreal Gameplay Ability System
without requiring a full Ability System Component on every
ordinary unit.

Full GAS may be evaluated for special characters if justified.

## 12.3 Ability Definition

Example:

    DA_Ability_Fireball

    Damage: 50
    DamageType: Fire
    ManaCost: 20
    Cooldown: 5 seconds
    CastTime: 0.8 seconds
    Range: 1000
    Radius: 250
    TargetType: Ground
    ProjectileType: Fireball
    AppliedEffect: Burning
    VisualEffect: Niagara Fireball

## 12.4 Ability Execution

    Ability Request
        -> Validate Requirements
        -> Reserve or Consume Resources
        -> Begin Casting
        -> Resolve Target
        -> Execute Gameplay Effects
        -> Publish Visual Events
        -> Apply Cooldown

## 12.5 Gameplay Tags

Potential Gameplay Tags:

    Unit.Monster.Undead
    Unit.Monster.Demon
    Unit.Adventurer.Knight

    Status.Stunned
    Status.Poisoned
    Status.Burning

    Damage.Fire
    Damage.Physical
    Damage.Holy

    Ability.Melee.Attack
    Ability.Magic.Fireball

    Room.Crypt
    Room.Treasury
    Room.Training

Frequently queried classifications may be compiled into compact
runtime IDs or flags if profiling requires it.

## 12.6 Animation Independence

Gameplay damage timing must be driven by the simulation.

Animation Notifies may be used for presentation synchronization
but must not be the only mechanism responsible for authoritative
damage.

This allows consistent combat behavior across:

- Skeletal mesh units
- GPU-animated units
- Off-screen units
- Dedicated server simulation

---

# 13. Dungeon Construction and Siege

## 13.1 Construction Types

- Digging
- Wall placement
- Wall reinforcement
- Door placement
- Floor construction
- Room creation
- Trap placement
- Building placement
- Bridge construction
- Tunnel construction

## 13.2 Construction Validation

Before accepting a construction command, validate:

- Grid boundaries
- Terrain compatibility
- Occupancy
- Ownership
- Resource availability
- Building footprint
- Rotation
- Construction permissions
- Active unit overlap
- Special gameplay restrictions

Blocking the relic route may be permitted when enemies have
a valid siege capability.

Whether completely sealed dungeons are allowed remains an
open gameplay decision.

## 13.3 Construction Pipeline

    Player Placement Preview
        -> Create Build Command
        -> Validate Command
        -> Reserve Resources
        -> Create Construction Task
        -> Assign Worker
        -> Deliver Materials
        -> Complete Construction
        -> Update Grid
        -> Update Navigation
        -> Update Presentation

Instant construction may be supported for prototype testing.

## 13.4 Destruction Pipeline

    Structure Receives Damage
        -> Resolve Remaining Health
        -> Structure Destroyed
        -> Remove Structure Occupancy
        -> Restore Underlying Terrain Access
        -> Update Navigation
        -> Update Visual Chunk
        -> Spawn Destruction Effects
        -> Notify AI

Avoid full Chaos destruction simulation for ordinary walls.

Use grid replacement and lightweight visual effects.

---

# 14. Economy and Task Management

## 14.1 Potential Resource Types

The final resource economy is not yet determined.

Potential resources:

- Gold
- Stone
- Ore
- Food
- Mana
- Monster essence
- Equipment
- Construction materials
- Adventurer loot

## 14.2 Task Types

```cpp
enum class EDungeonTaskType : uint8
{
    None,
    MineWall,
    Build,
    Repair,
    HaulResource,
    CollectCorpse,
    DeliverResource,
    OperateMachine,
    Patrol
};
```

## 14.3 Task Data

```cpp
struct FDungeonTask
{
    int32 TaskID;
    int32 TargetCell;

    FUnitHandle AssignedUnit;

    float Priority;
    float RemainingWork;

    EDungeonTaskType TaskType;
};
```

## 14.4 Task Responsibilities

The task manager handles:

- Task creation
- Priority
- Worker eligibility
- Work position reservation
- Resource reservation
- Assignment
- Cancellation
- Completion
- Failure
- Reassignment

## 14.5 Reservation System

Reservations prevent:

- Multiple workers collecting the same resource.
- Multiple units occupying one work position.
- Duplicate transportation tasks.
- Workers attempting impossible construction.
- Resources being spent multiple times.

Reservations must be released when:

- A task completes.
- A task is cancelled.
- A worker dies.
- A target is destroyed.
- A player interrupts a worker.
- A task becomes invalid.

---

# 15. Rendering Framework

## 15.1 Rendering Objective

Maintain readable, visually appealing characters while
supporting medium-scale battles on constrained hardware.

Typical characters will occupy approximately 40–100 pixels
of screen height.

Prioritize:

- Strong silhouettes
- Readable animation
- Distinct weapons
- Recognizable equipment
- Faction colors
- Character individuality
- Consistent art direction

## 15.2 Unit Representation Tiers

| Tier | Usage | Technology |
|---|---|---|
| 0 | Dungeon Lord, unique bosses | Skeletal Mesh |
| 1 | Important heroes | Skeletal Mesh or GPU animation |
| 2 | Ordinary monsters | ISM + GPU animation |
| 3 | Distant units | Simplified GPU animation |
| 4 | Very distant units | Impostors or simplified meshes |
| 5 | Invisible units | No representation |

Representation transitions must not change gameplay state.

## 15.3 Initial Geometry Budgets

| Asset | Triangle Budget |
|---|---:|
| Ordinary unit LOD0 | 3,000–6,000 |
| Ordinary unit LOD1 | 1,500–3,000 |
| Ordinary unit LOD2 | 500–1,000 |
| Elite unit LOD0 | 8,000–15,000 |
| Weapon | 200–800 |
| Dungeon prop | 100–2,000 |

These are initial art budgets, not guaranteed performance limits.

## 15.4 Animation Technologies

Evaluate:

- Skeletal Mesh
- Animation Budget Allocator
- Animation Sharing
- AnimToTexture
- Vertex Animation Textures
- Bone animation textures

Benchmark three implementations:

1. Optimized skeletal meshes.
2. Instanced GPU-animated meshes.
3. Hybrid representation.

Do not commit the entire production art pipeline before these
tests are completed on target hardware.

## 15.5 Character Customization

Potential individual visual properties:

- Body variant
- Head variant
- Skin color
- Armor variant
- Weapon
- Helmet
- Shoulder decorations
- Scars
- Personal color palette

Use predefined variants and per-instance material parameters
where possible.

Avoid excessive independent skeletal components per unit.

## 15.6 Character Inspection

A detailed character inspection screen may use a dedicated
skeletal mesh preview.

    World Representation:
        Optimized GPU-animated character

    Inspection Representation:
        Detailed skeletal mesh
        Equipment
        Character-specific pose
        Facial detail

The inspection representation should be created only when
required or replaced with cached portraits.

## 15.7 Dungeon Rendering

Use chunk-based ISM or HISM components.

Example chunk:

    DungeonChunk
        ├── Floor ISM
        ├── Wall ISM
        ├── Corner Wall ISM
        ├── Pillar ISM
        ├── Decoration ISM
        └── Trap ISM

Avoid creating an Actor for every dungeon tile.

Maintain mappings between grid structures and visual instances.

Batch transform changes and instance updates where possible.

## 15.8 Lighting

Baseline lighting recommendations:

| Feature | Initial Recommendation |
|---|---|
| Lumen | Disabled for baseline |
| Hardware ray tracing | Disabled |
| Dynamic shadow lights | Strict budget |
| Torch flames | Niagara or animated materials |
| Unit shadows | Blob shadows |
| Room lighting | Simplified lighting |
| Ambient occlusion | Affordable techniques |
| Reflections | Simplified |
| Fog | Lightweight |
| Emissive materials | Supported |

## 15.9 Dungeon Lighting Texture

Evaluate a low-resolution dynamic lighting texture based on
the dungeon grid.

Potential channels:

| Channel | Data |
|---|---|
| R | Warm torch influence |
| G | Cold magical influence |
| B | Corruption influence |
| A | Visibility |

Materials sample the texture using dungeon-relative world XY
coordinates.

Additional logic will be required for wall occlusion, multiple
layers, and lighting transitions.

---

# 16. Simulation Update Architecture

## 16.1 Fixed Timestep

Initial simulation frequency:

    20 Hz
    50 ms per simulation step

Rendering remains independent:

    30–60 FPS

Movement and combat may increase to 30 Hz following profiling
and responsiveness testing.

## 16.2 Update Frequencies

| System | Frequency |
|---|---:|
| Player input | Every rendered frame |
| Player commands | 20 Hz |
| Movement | 20 Hz |
| Collision | 20 Hz |
| Local avoidance | 10–20 Hz |
| Combat | 20 Hz |
| Projectiles | 20 Hz |
| Target acquisition | 5–10 Hz |
| Autonomous AI | 2–5 Hz |
| Task assignment | 2–5 Hz |
| Hunger | 1 Hz |
| Happiness | 0.5–1 Hz |
| Loyalty | 0.2–1 Hz |
| Relationships | Event-driven |
| Attribute calculation | Event-driven |
| Navigation | Request-driven |
| Dungeon attraction | 0.2–1 Hz |

Expensive low-frequency systems should stagger unit updates
across simulation steps.

## 16.3 Simulation Order

    01. Process Player Commands
    02. Apply Pending World Changes
    03. Update Attributes and Effects
    04. Update Needs and AI Decisions
    05. Assign Tasks and Orders
    06. Process Navigation Requests
    07. Refresh Spatial Index
    08. Calculate Desired Movement
    09. Resolve Local Avoidance
    10. Integrate Movement
    11. Refresh Spatial Positions
    12. Resolve Combat and Interactions
    13. Resolve Death and Destruction
    14. Publish Gameplay Events
    15. Publish Presentation Snapshot

The simulation execution order should be explicit and
documented.

## 16.4 Presentation Interpolation

Store previous and current simulation transforms.

Interpolate visual transforms using the simulation accumulator.

    RenderPosition =
        Lerp(
            PreviousPosition,
            CurrentPosition,
            InterpolationAlpha
        )

Player selection feedback and order markers should be displayed
immediately without waiting for a simulation update.

## 16.5 Simulation Overload

Define a maximum number of simulation steps per rendered frame.

Avoid an uncontrolled catch-up loop.

A production overload policy must determine whether to:

- Reduce optional AI work.
- Defer expensive navigation requests.
- Temporarily slow simulation.
- Limit accumulated simulation backlog.
- Request authoritative resynchronization in multiplayer.

## 16.6 Multithreading

Start with a predictable single-threaded implementation.

Introduce parallel processing only after profiling.

Potential parallel candidates:

- Independent pathfinding requests
- Flow field generation
- Influence map generation
- Read-only AI evaluation
- Desired velocity calculation
- Attribute recalculation batches

Worker threads should operate on explicitly owned or immutable
simulation data.

Do not directly modify Unreal Actors or components from worker
threads unless the relevant API explicitly supports it.

---

# 17. Multiplayer Architecture

## 17.1 Networking Model

Future multiplayer will use server-authoritative cooperative PvE.

The simulation should be designed to run independently from
local player presentation.

## 17.2 Authority

Server responsibilities:

- Player command validation
- Unit movement
- Combat
- AI
- Resource ownership
- Construction
- Dungeon destruction
- Loot generation
- Character progression

Client responsibilities:

- Camera
- Input
- Selection
- UI
- Rendering
- Animation
- Audio
- VFX
- State interpolation

## 17.3 Player Commands

Example:

```cpp
struct FDungeonBuildCommand
{
    int32 BuildingTypeID;

    FIntPoint GridPosition;

    uint8 Rotation;
};
```

In multiplayer, the server derives the requesting player's
identity from the authenticated connection and validates the
command against permissions and available resources.

## 17.4 Replication Strategy

Avoid individually replicating every property of every unit
every frame.

Evaluate:

- Batched unit snapshots
- Quantized positions
- Delta compression
- Grid modification events
- Attribute change events
- Idle unit update reduction
- Client interpolation
- Relevancy filtering
- Periodic authoritative correction

## 17.5 Bandwidth Example

Uncompressed example:

    2,000 units
    × 32 bytes
    × 20 updates per second

    = 1,280,000 bytes per second
    = 10.24 Mbps per client

This excludes networking overhead.

The actual bandwidth target must be established through
multiplayer prototyping.

## 17.6 Determinism

Strict cross-platform deterministic lockstep is not currently
required.

Nevertheless, predictable update ordering and explicitly
managed random seeds are recommended for:

- Testing
- Debugging
- Replays
- Reproducible gameplay issues

---

# 18. Save and Load Architecture

## 18.1 Save Data Categories

Save data should contain sufficient state to resume the game
coherently.

Required categories:

- Save format version
- Simulation time
- Random generator state where applicable
- Dungeon grid
- Terrain modifications
- Buildings
- Rooms
- Resources
- Player progression
- Persistent character records
- Equipment
- Relationships
- Active units
- Current health
- Active orders
- Active gameplay effects
- Construction progress
- Pending tasks

## 18.2 Data That Can Be Reconstructed

Rebuild derived runtime data when loading where practical:

- Spatial index
- Navigation fields
- Cached paths
- Cached attributes
- Rendering instances
- Animation state
- Temporary visual effects
- Dirty flags

## 18.3 Stable Identifiers

Save files must not rely on:

- Raw memory pointers
- UObject memory addresses
- Temporary array indices
- Runtime ISM instance indices
- Unversioned internal definition indices

Use stable identifiers and explicit reference reconstruction.

## 18.4 Save Versioning

All save files should include a format version.

Future updates should support migration where practical.

Save and load testing must begin during early development,
not after all gameplay systems are implemented.

---

# 19. Performance Requirements

## 19.1 Frame Budgets

| Target | Frame Budget |
|---|---:|
| 30 FPS | 33.33 ms |
| 40 FPS | 25.00 ms |
| 60 FPS | 16.67 ms |

## 19.2 Initial Simulation CPU Targets

Proposed CPU budgets for a 2,000-unit stress test:

| System | Target Cost per Simulation Step |
|---|---:|
| Movement | 0.5–1.0 ms |
| Local avoidance | 0.5–1.5 ms |
| Pathfinding | 0.5–1.5 ms |
| Combat | 0.5–1.0 ms |
| AI decisions | 0.5–1.0 ms |
| Task management | 0.2–0.5 ms |
| Attributes | 0.1–0.3 ms |
| Grid updates | 0.1–0.5 ms |
| Total | 2.9–7.3 ms |

These are engineering targets and have not been benchmarked.

Rendering submission, instance transform updates, UI, audio,
and other engine systems require additional budgets.

## 19.3 Graphics Profiles

| Feature | Performance | Quality |
|---|---|---|
| FPS target | 30 | 60 |
| Resolution baseline | 720p–800p | 1080p |
| Dynamic lighting | Minimal | Limited |
| Skeletal characters | Strict budget | Increased budget |
| Unit shadows | Blob | Selected dynamic |
| Animation detail | Reduced | Higher |
| VFX density | Reduced | Normal |
| Post-processing | Minimal | Moderate |

## 19.4 Memory Principles

- Share definition assets.
- Avoid duplicating static unit data.
- Separate hot and cold simulation data.
- Use sparse relationships.
- Pool temporary projectiles and visual effects if required.
- Avoid unbounded event queues.
- Avoid unnecessary per-unit dynamic allocations.
- Cache navigation fields with explicit memory limits.
- Validate asset streaming and animation texture memory.

---

# 20. Unreal Engine Integration

## 20.1 Main Unreal Systems

Initial Unreal-facing architecture:

### UDungeonSimulationSubsystem

Responsible for:

- Simulation clock
- Simulation execution order
- Unit management
- Gameplay systems
- Simulation event publication

Suggested base class:

    UTickableWorldSubsystem

### UDungeonGridSubsystem

Responsible for:

- Grid lifetime
- Grid initialization
- World-coordinate conversion
- Grid queries
- Controlled grid modifications
- Grid debugging

Suggested base class:

    UWorldSubsystem

### UDungeonPresentationSubsystem

Responsible for:

- Unit representations
- Environment representations
- Visual interpolation
- Instance management
- Presentation event processing

### UDungeonDefinitionSubsystem

Responsible for:

- Unit definitions
- Building definitions
- Item definitions
- Ability definitions
- Runtime definition lookup

Potential base class:

    UGameInstanceSubsystem

### ADungeonPlayerController

Responsible for:

- Player input
- Camera control
- Unit selection
- Construction preview
- Command generation
- UI interaction

## 20.2 Internal Simulation Systems

The simulation subsystem may own the following plain C++
systems.

    FDungeonSimulation
        ├── FUnitManager
        ├── FCharacterManager
        ├── FCommandSystem
        ├── FAttributeSystem
        ├── FOrderSystem
        ├── FTaskSystem
        ├── FUtilityAISystem
        ├── FNavigationSystem
        ├── FSpatialGrid
        ├── FMovementSystem
        ├── FAvoidanceSystem
        ├── FCombatSystem
        ├── FRelationshipSystem
        ├── FNeedsSystem
        ├── FEquipmentSystem
        ├── FDeathSystem
        └── FSimulationEventQueue

These systems should be created incrementally.

Not every system requires a UObject or Unreal subsystem.

## 20.3 Unreal Features to Reuse

- Primary Data Assets
- Asset Manager
- Gameplay Tags
- Enhanced Input
- Unreal Tasks
- Instanced Static Meshes
- Hierarchical Instanced Static Meshes
- AnimToTexture
- Niagara
- UMG
- Animation Blueprints
- Unreal Insights
- Unreal Automation Testing
- SaveGame infrastructure
- Unreal networking transport

## 20.4 Features to Avoid Initially

- ACharacter for every ordinary unit.
- A dedicated AIController for every unit.
- Behavior Tree per ordinary unit.
- Full GAS stack per ordinary unit.
- Individual Actor ticks for simulation units.
- Actor per dungeon tile.
- Physics-based ordinary unit collision.
- Physics-based wall destruction.
- Individual Actor replication for every unit.
- Unnecessary engine source modifications.
- A fully generic custom ECS.

These are default architectural recommendations, not absolute
restrictions.

Exceptions should be justified by gameplay requirements or
profiling evidence.

---

# 21. Project Directory Structure

## 21.1 Source Structure

```text
Source/
└── DungeonRTS/
    ├── DungeonRTS.Build.cs
    ├── DungeonRTS.h
    ├── DungeonRTS.cpp
    │
    ├── Core/
    │   ├── DungeonGameMode
    │   ├── DungeonGameState
    │   ├── DungeonPlayerController
    │   ├── DungeonTypes
    │   └── DungeonSettings
    │
    ├── Simulation/
    │   ├── DungeonSimulationSubsystem
    │   ├── DungeonSimulation
    │   ├── SimulationClock
    │   ├── SimulationEvents
    │   └── SimulationSnapshot
    │
    ├── Grid/
    │   ├── DungeonGridSubsystem
    │   ├── DungeonGrid
    │   ├── DungeonGridCell
    │   ├── DungeonGridCoord
    │   ├── DungeonGridLayer
    │   ├── DungeonGridChunk
    │   └── DungeonGridConnection
    │
    ├── Units/
    │   ├── UnitHandle
    │   ├── UnitManager
    │   ├── UnitStorage
    │   ├── UnitDefinition
    │   ├── UnitAttributes
    │   ├── UnitMovementSystem
    │   └── UnitProgressionSystem
    │
    ├── Characters/
    │   ├── CharacterRecord
    │   ├── CharacterManager
    │   ├── PersonalityData
    │   ├── RelationshipSystem
    │   └── NeedsSystem
    │
    ├── Navigation/
    │   ├── NavigationSystem
    │   ├── GridPathfinder
    │   ├── FlowField
    │   ├── NavigationProfile
    │   ├── InfluenceMap
    │   ├── SpatialGrid
    │   ├── LocalAvoidance
    │   └── PathRequestQueue
    │
    ├── AI/
    │   ├── WorkerAI
    │   ├── MonsterAI
    │   ├── AdventurerAI
    │   ├── AdventurerParty
    │   ├── UtilityAI
    │   └── TaskManager
    │
    ├── Combat/
    │   ├── CombatSystem
    │   ├── DamageSystem
    │   ├── AbilitySystem
    │   ├── AbilityDefinition
    │   ├── StatusEffectSystem
    │   └── ProjectileSystem
    │
    ├── Dungeon/
    │   ├── BuildingSystem
    │   ├── RoomSystem
    │   ├── TrapSystem
    │   ├── ResourceSystem
    │   ├── MiningSystem
    │   └── AttractionSystem
    │
    ├── Items/
    │   ├── ItemDefinition
    │   ├── ItemRecord
    │   ├── InventorySystem
    │   └── EquipmentSystem
    │
    ├── Rendering/
    │   ├── DungeonPresentationSubsystem
    │   ├── DungeonChunkRenderer
    │   ├── UnitInstanceRenderer
    │   ├── UnitAnimationSystem
    │   ├── DungeonLightingSystem
    │   └── VisualEffectManager
    │
    ├── Commands/
    │   ├── PlayerCommand
    │   ├── BuildCommand
    │   ├── MoveCommand
    │   ├── MiningCommand
    │   └── CommandProcessor
    │
    ├── Networking/
    │   ├── SimulationReplicator
    │   ├── UnitSnapshot
    │   └── GridReplication
    │
    ├── Save/
    │   ├── DungeonSaveGame
    │   ├── SaveData
    │   └── SaveVersion
    │
    ├── Debug/
    │   ├── GridDebugRenderer
    │   ├── NavigationDebugRenderer
    │   ├── AIDebugRenderer
    │   └── SimulationProfiler
    │
    └── Tests/
        ├── GridTests
        ├── NavigationTests
        ├── UnitHandleTests
        ├── SimulationTests
        └── SaveLoadTests
```

The directory structure is a proposed organization.

Do not generate empty classes or systems simply to satisfy
the directory structure.

## 21.2 Content Structure

```text
Content/
└── DungeonRTS/
    ├── Art/
    │   ├── Characters/
    │   ├── Environment/
    │   ├── Buildings/
    │   ├── Weapons/
    │   └── Props/
    ├── Animations/
    ├── Audio/
    ├── Blueprints/
    ├── Data/
    │   ├── Units/
    │   ├── Buildings/
    │   ├── Items/
    │   ├── Abilities/
    │   ├── Traits/
    │   └── Settings/
    ├── Materials/
    ├── Maps/
    │   ├── Development/
    │   ├── Benchmark/
    │   └── Gameplay/
    ├── Textures/
    ├── UI/
    └── VFX/
```

## 21.3 Asset Naming Convention

| Asset | Prefix |
|---|---|
| Blueprint | BP_ |
| Data Asset | DA_ |
| Data Table | DT_ |
| Static Mesh | SM_ |
| Skeletal Mesh | SK_ |
| Material | M_ |
| Material Instance | MI_ |
| Texture | T_ |
| Animation Sequence | AS_ |
| Animation Blueprint | ABP_ |
| Niagara System | NS_ |
| Widget Blueprint | WBP_ |
| Input Action | IA_ |
| Input Mapping Context | IMC_ |
| Level | L_ |

Example names:

    DA_Unit_GoblinWarrior
    DA_Building_WoodenWall
    DA_Ability_Fireball
    SM_Dungeon_Wall_A
    SK_Monster_Goblin
    M_Unit_GPUAnimation
    WBP_UnitInspection
    L_Benchmark_2000Units

---

# 22. Development Roadmap

## Phase 0 — Project Initialization

Goal: Establish the development environment.

- [ ] Create Unreal Engine C++ project.
- [ ] Select and record the engine version.
- [ ] Configure source control.
- [ ] Configure large binary asset storage.
- [ ] Create the Docs directory.
- [ ] Establish naming conventions.
- [ ] Create a development test map.
- [ ] Create a benchmark map.
- [ ] Implement an RTS camera.
- [ ] Configure Enhanced Input.
- [ ] Establish profiling workflow.
- [ ] Verify packaged development build.

Exit criteria:

A packaged development build can run with a functional RTS
camera and basic input.

## Phase 1 — Dungeon Grid Framework

Goal: Establish the world foundation.

- [ ] Implement grid coordinates.
- [ ] Implement flat grid storage.
- [ ] Implement coordinate conversion.
- [ ] Implement grid subsystem.
- [ ] Implement configurable grid size.
- [ ] Implement terrain types.
- [ ] Implement grid flags.
- [ ] Implement mouse cell selection.
- [ ] Implement grid debug visualization.
- [ ] Implement floor rendering.
- [ ] Implement wall rendering.
- [ ] Implement grid chunks.
- [ ] Implement wall placement.
- [ ] Implement wall removal.
- [ ] Implement rock digging.
- [ ] Implement grid revision tracking.

Exit criteria:

The player can generate, inspect and modify a dungeon grid
without creating an Actor for every tile.

## Phase 2 — Unit Simulation Framework

Goal: Establish scalable unit storage and simulation.

- [ ] Implement unit definitions.
- [ ] Implement generational unit handles.
- [ ] Implement unit storage.
- [ ] Implement unit creation.
- [ ] Implement unit removal.
- [ ] Implement slot recycling.
- [ ] Implement fixed timestep simulation.
- [ ] Implement simulation events.
- [ ] Implement basic visual representation.
- [ ] Implement unit selection.
- [ ] Implement box selection.
- [ ] Implement basic move commands.
- [ ] Spawn 2,000 test units.

Exit criteria:

2,000 lightweight units can be created, selected, moved and
removed while maintaining valid runtime references.

## Phase 3 — Navigation

Goal: Establish intelligent dungeon traversal.

- [ ] Implement walkability queries.
- [ ] Implement A* pathfinding.
- [ ] Implement path request queue.
- [ ] Implement flow field integration.
- [ ] Implement direction field.
- [ ] Implement navigation profiles.
- [ ] Implement spatial grid.
- [ ] Implement local separation.
- [ ] Implement static obstacle collision.
- [ ] Implement siege-aware path costs.
- [ ] Implement dynamic path invalidation.
- [ ] Implement navigation debugging.
- [ ] Test narrow corridors.
- [ ] Test dynamic wall placement.

Exit criteria:

Large groups can navigate the dungeon and choose between
walking around walls and destroying them.

## Phase 4 — Direct Control and AI

Goal: Combine responsive controls with autonomy.

- [ ] Implement command queue.
- [ ] Implement order state.
- [ ] Implement Move.
- [ ] Implement Attack.
- [ ] Implement Attack Move.
- [ ] Implement Hold Position.
- [ ] Implement Guard.
- [ ] Implement command interruption.
- [ ] Implement autonomous utility evaluation.
- [ ] Implement worker task manager.
- [ ] Implement reservations.
- [ ] Implement adventurer objectives.

Exit criteria:

Player commands are responsive and predictable, and idle units
can perform autonomous duties.

## Phase 5 — Combat

Goal: Establish playable battles.

- [ ] Implement target acquisition.
- [ ] Implement melee attacks.
- [ ] Implement ranged attacks.
- [ ] Implement damage calculation.
- [ ] Implement health and death.
- [ ] Implement projectile simulation.
- [ ] Implement wall damage.
- [ ] Implement traps.
- [ ] Implement basic abilities.
- [ ] Implement status effects.
- [ ] Implement loot drops.

Exit criteria:

Monsters can defend the dungeon from adventurers, including
enemies attempting to breach walls.

## Phase 6 — Rendering Validation

Goal: Validate visual quality and performance.

This phase should begin in parallel with early simulation
development when art assets are available.

- [ ] Prototype skeletal mesh rendering.
- [ ] Prototype instanced GPU animation.
- [ ] Prototype hybrid rendering.
- [ ] Benchmark animation texture memory.
- [ ] Implement character variants.
- [ ] Implement unit LOD.
- [ ] Implement visual interpolation.
- [ ] Prototype dungeon lighting.
- [ ] Test 2,000 visible characters.
- [ ] Profile target hardware.

Exit criteria:

Select a production rendering pipeline based on measured
performance and visual quality.

## Phase 7 — RPG Simulation

Goal: Establish character individuality.

- [ ] Implement persistent character IDs.
- [ ] Implement character records.
- [ ] Implement names.
- [ ] Implement experience.
- [ ] Implement levels.
- [ ] Implement personality.
- [ ] Implement hunger.
- [ ] Implement happiness.
- [ ] Implement loyalty.
- [ ] Implement equipment.
- [ ] Implement traits.
- [ ] Implement sparse relationships.
- [ ] Implement permanent death.
- [ ] Implement character inspection UI.

Exit criteria:

The player can identify, develop and lose persistent individual
monsters.

## Phase 8 — Dungeon Economy

Goal: Complete the management gameplay loop.

- [ ] Implement resources.
- [ ] Implement storage.
- [ ] Implement resource transportation.
- [ ] Implement construction tasks.
- [ ] Implement mining.
- [ ] Implement dungeon rooms.
- [ ] Implement recruitment.
- [ ] Implement dungeon upgrades.
- [ ] Implement treasure attraction.
- [ ] Implement adventurer parties.
- [ ] Implement dungeon progression.

## Phase 9 — Save and Load

Save/load infrastructure should begin earlier with the grid
and unit frameworks.

This phase completes integration across all gameplay systems.

- [ ] Implement save format versioning.
- [ ] Serialize grid state.
- [ ] Serialize structures.
- [ ] Serialize characters.
- [ ] Serialize equipment.
- [ ] Serialize active orders.
- [ ] Serialize tasks.
- [ ] Reconstruct runtime references.
- [ ] Rebuild navigation.
- [ ] Test saving during combat.
- [ ] Test saving during construction.

## Phase 10 — Cooperative Multiplayer

Goal: Validate future cooperative PvE.

- [ ] Implement server command submission.
- [ ] Implement command validation.
- [ ] Implement authoritative simulation.
- [ ] Implement initial world synchronization.
- [ ] Implement batched unit snapshots.
- [ ] Implement grid replication.
- [ ] Implement gameplay event replication.
- [ ] Implement client interpolation.
- [ ] Test packet loss.
- [ ] Test latency.
- [ ] Test join-in-progress.
- [ ] Profile bandwidth.

A small networking proof of concept should be considered
before all single-player systems are complete.

---

# 23. Testing and Debugging

## 23.1 Permanent Benchmark Scenarios

| ID | Scenario |
|---|---|
| BENCH-001 | 2,000 idle units |
| BENCH-002 | 2,000 moving units |
| BENCH-003 | 1,000 defenders versus 1,000 invaders |
| BENCH-004 | 500 units entering a narrow corridor |
| BENCH-005 | 200 units attacking walls |
| BENCH-006 | Dynamic construction during navigation |
| BENCH-007 | 500 simultaneous unit deaths |
| BENCH-008 | 2,000 visible animated units |
| BENCH-009 | 1,000 autonomous workers |
| BENCH-010 | Save and load during siege |
| BENCH-011 | Large dungeon navigation rebuild |
| BENCH-012 | Repeated unit creation and destruction |

## 23.2 Debug Visualization

Create debug tools for:

- Grid coordinates
- Terrain types
- Cell ownership
- Structure occupancy
- Walkability
- Movement costs
- A* paths
- Flow field directions
- Navigation regions
- Spatial partition cells
- Collision circles
- Desired velocity
- Actual velocity
- AI current state
- Current order
- Task reservations
- Utility scores
- Threat fields
- Character relationships

## 23.3 Simulation Statistics

Display at runtime:

    Active Units
    Visible Units
    Active Characters
    Active Buildings
    Active Tasks
    Pending Path Requests
    Navigation Time
    Movement Time
    Avoidance Time
    Combat Time
    AI Time
    Simulation Step Time
    Simulation Backlog
    Draw Calls
    Animation Instance Count
    Memory Usage

## 23.4 Automated Tests

Initial automated tests should include:

- Grid coordinate conversion.
- Invalid grid access.
- Structure placement validation.
- Grid modification revision tracking.
- Unit handle invalidation.
- Unit slot recycling.
- Navigation around obstacles.
- Siege route selection.
- Task reservation release.
- Player order interruption.
- Permanent death.
- Attribute recalculation.
- Save and load consistency.

---

# 24. Technical Risks

| Risk | Impact | Mitigation |
|---|---|---|
| Crowd congestion | High | Prototype narrow corridors early |
| Dynamic navigation | High | Revision tracking and shared fields |
| GPU animation quality | High | Early rendering benchmarks |
| Equipment customization | High | Shared materials and visual variants |
| Simulation complexity | High | Incremental development |
| Autonomous AI conflicts | High | Explicit order interruption rules |
| Lower-end GPU performance | High | Profile target hardware early |
| Multiplayer restructuring | High | Command architecture from beginning |
| Save compatibility | Medium | Stable identifiers and versioning |
| Excessive RPG attributes | Medium | Introduce mechanics incrementally |
| Relationship memory | Medium | Sparse relationship storage |
| Dungeon lighting cost | High | Strict lighting budgets |
| Engine upgrades | Medium | Isolate engine-specific integration |

## 24.1 Highest Priority Risks

The following risks must be evaluated before committing to
full production:

1. Crowd movement through narrow dungeon corridors.
2. Siege-aware navigation under dynamic construction.
3. Rendering 2,000 characters on target hardware.
4. Combining direct player commands with autonomous AI.
5. Supporting persistent character customization efficiently.

---

# 25. Architecture Decision Records

## ADR-001 — Grid-Based World

Status: Accepted

Use a custom grid as the authoritative dungeon representation.

Reason:

The world is grid-based, dynamically constructed and destructible.

## ADR-002 — Continuous Unit Movement

Status: Accepted

Units move continuously inside a grid-based environment.

Reason:

Direct RTS controls require smooth movement, combat positioning
and natural group behavior.

## ADR-003 — Custom Unit Simulation

Status: Proposed

Use a specialized data-oriented C++ simulation.

Reason:

The expected scale is moderate, and the game requires extensive
custom character, navigation and persistence mechanics.

Validation:

Benchmark against a small Mass Entity prototype before making
a final commitment if framework choice remains uncertain.

## ADR-004 — Custom Navigation

Status: Proposed

Use A* and shared flow fields as primary navigation methods.

Reason:

The game requires grid construction, dynamic destruction,
siege-aware routing and shared destinations.

## ADR-005 — Fixed Simulation Timestep

Status: Proposed

Start with a 20 Hz simulation independent of rendering.

Validation:

Measure movement responsiveness and combat quality.

## ADR-006 — Hybrid Unit Rendering

Status: Proposed

Use GPU animation for ordinary units and skeletal meshes for
selected important characters.

Validation:

Compare animation quality, CPU time, GPU time and memory usage.

## ADR-007 — Server-Authoritative Multiplayer

Status: Proposed

Use command-based server-authoritative multiplayer for future
cooperative PvE.

Reason:

Avoid strict deterministic lockstep requirements and maintain
clear gameplay authority.

## ADR-008 — Persistent Character Identity

Status: Accepted

Separate persistent character IDs from runtime unit handles.

Reason:

Characters retain history and relationships beyond their
temporary simulation lifecycle.

## ADR-009 — Simulation and Presentation Separation

Status: Accepted

Gameplay simulation owns authoritative state.

Presentation responds through events and snapshots.

Reason:

Supports simulation scalability, headless operation, rendering
LOD, save/load and future multiplayer.

## ADR-010 — Lightweight Ability System

Status: Proposed

Use a custom lightweight data-driven ability framework for
ordinary units.

Reason:

Avoid unnecessary per-unit framework overhead while preserving
ability and modifier flexibility.

---

# 26. Open Design Questions

The following questions remain unresolved.

## Gameplay

- Is the Dungeon Lord a directly controllable character?
- Can the relic be moved?
- Does losing the relic immediately end the game?
- Can adventurers escape with stolen resources?
- Can monsters betray the Dungeon Lord?
- Can monsters refuse explicit player commands?
- Can heroes be resurrected?
- Are ordinary monsters and heroes fundamentally different?
- How are new monsters recruited?
- Is there a dungeon population limit?
- Does the game support multiple dungeon entrances?

## Construction

- Can players fully seal the dungeon?
- Can structures be constructed during combat?
- Can walls be built instantly?
- Must workers transport construction materials?
- Can players construct multiple dungeon floors?
- Can existing rooms be reassigned?
- How are enclosed rooms detected?

## Character Simulation

- Which attributes are mandatory?
- Does every monster have persistent individuality?
- Which characters support equipment?
- How detailed should relationships be?
- Do monsters require sleep?
- Can monsters develop permanent injuries?
- How frequently should personality change?

## Navigation

- How wide should standard corridors be?
- Can friendly units pass through each other?
- Can enemies push friendly units?
- How do large monsters traverse narrow corridors?
- Can multiple units attack the same wall?
- How does party coordination affect siege costs?
- Can flying units bypass walls?

## Rendering

- Final art style.
- Maximum camera zoom.
- Maximum expected visible unit count.
- Equipment customization requirements.
- Number of unique character archetypes.
- Lighting quality targets.
- Animation texture memory budget.

## Multiplayer

- Maximum cooperative player count.
- Independent or shared dungeon ownership.
- Shared or individual resource pools.
- Player permissions and unit ownership.
- Listen server versus dedicated server.
- Multiplayer save ownership.

---

# 27. Development Guidelines

## 27.1 C++ Guidelines

- Follow Unreal Engine coding conventions.
- Prefer explicit system ownership.
- Keep gameplay simulation independent of presentation.
- Use clear, descriptive names.
- Avoid unnecessary inheritance.
- Prefer composition where appropriate.
- Minimize runtime allocation in frequently executed systems.
- Avoid storing raw pointers into resizable arrays.
- Validate unit handles before use.
- Clearly distinguish persistent and runtime identifiers.
- Add profiling scopes to expensive simulation systems.
- Keep complex operations testable outside visual Actors.

## 27.2 Blueprint Guidelines

Blueprint should primarily handle:

- Content configuration
- UI
- Visual effects
- Audio
- Presentation
- Designer-authored definitions
- High-level scripted events

Avoid Blueprint implementations of:

- Per-unit movement loops
- Large-scale pathfinding
- Spatial partition updates
- Per-unit collision resolution
- Full simulation update loops
- Large-scale attribute processing

Expose focused Blueprint APIs through Unreal-facing systems.

Do not expose unnecessary internal simulation storage.

## 27.3 Data Ownership Rules

| Data | Owner |
|---|---|
| Dungeon terrain | Dungeon Grid |
| Structure records | Building System |
| Unit transforms | Unit Simulation |
| Character identity | Character Manager |
| Current combat state | Combat System |
| Equipment records | Item System |
| Task reservations | Task Manager |
| Navigation cache | Navigation System |
| Visual instances | Presentation System |
| Input selection | Player Controller |

Every important gameplay property should have one authoritative
owner.

Avoid duplicating mutable gameplay state across multiple systems.

## 27.4 Implementation Rules

Before implementing a new feature:

1. Define its gameplay purpose.
2. Identify the authoritative data owner.
3. Define input commands.
4. Define simulation processing.
5. Define state changes.
6. Define gameplay events.
7. Define presentation requirements.
8. Define save/load requirements.
9. Consider multiplayer implications.
10. Add validation and profiling.

## 27.5 Engine Version Policy

Use a stable Unreal Engine 5 release supported by the required
plugins and target platforms.

Record the exact engine version in the repository.

Avoid automatically upgrading to every newly released version.

Before an engine upgrade:

- Create a separate upgrade branch.
- Verify plugin compatibility.
- Compile the C++ project.
- Execute automated tests.
- Compare benchmark results.
- Verify packaged builds.
- Validate platform support.

## 27.6 Architectural Scope

Do not introduce systems simply because they may be useful
in the future.

Build the simplest implementation that supports current
gameplay requirements while preserving clear extension points.

Avoid premature abstraction.

---

# 28. First Playable Definition

The first playable milestone should demonstrate the complete
core gameplay loop using placeholder art where necessary.

## 28.1 Required Features

### Dungeon

- 128 × 128 dungeon grid.
- Destructible rock.
- Constructible walls.
- Dungeon entrance.
- Relic room.
- Treasure room.
- Basic traps.

### Player

- RTS camera.
- Single selection.
- Box selection.
- Move command.
- Attack command.
- Attack move command.
- Wall construction.
- Mining designation.

### Monsters

- Worker.
- Melee defender.
- Ranged defender.
- Persistent character name.
- Health.
- Experience.
- Basic autonomous behavior.

### Adventurers

- Melee adventurer.
- Ranged adventurer.
- Siege-capable adventurer.
- Basic party objective.
- Relic targeting.
- Treasure targeting.
- Destructible wall interaction.

### Economy

- One construction resource.
- One recruitment resource.
- Resource collection.
- Resource storage.
- Monster recruitment.

### Combat

- Melee attack.
- Ranged attack.
- Damage.
- Death.
- Loot collection.
- Wall destruction.
- Basic trap activation.

## 28.2 First Playable Gameplay Loop

    Start Dungeon
        -> Dig Rooms
        -> Construct Walls
        -> Recruit Monsters
        -> Place Treasure
        -> Attract Adventurers
        -> Defend Relic
        -> Collect Loot
        -> Expand Dungeon
        -> Repeat

## 28.3 Success Criteria

The first playable is successful when:

- The player can create a meaningful dungeon layout.
- Monsters respond predictably to direct commands.
- Monsters perform useful autonomous behavior.
- Adventurers can navigate and siege the dungeon.
- Wall placement changes enemy routing.
- Combat produces resources and progression.
- The player can expand the dungeon using earned resources.
- Persistent monsters can gain experience and permanently die.
- The simulation can be profiled at 2,000 active units.
- Gameplay can be saved and restored.
- The architecture supports future expansion without requiring
  fundamental restructuring.

The first playable does not require final art, complete RPG
systems, advanced multiplayer, or production-quality lighting.

---

# 29. Documentation Roadmap

This master document will be expanded into separate technical
design documents.

| Document | Purpose | Status |
|---|---|---|
| 00_Project_Overview.md | Master design and architecture | Draft |
| 01_Dungeon_Grid_Framework.md | Grid implementation | Next |
| 02_Unit_Simulation_Framework.md | Unit storage and simulation | Planned |
| 03_Navigation_Framework.md | Pathfinding and avoidance | Planned |
| 04_Unit_Command_And_AI.md | Direct control and autonomous AI | Planned |
| 05_RPG_Attribute_Framework.md | Character progression | Planned |
| 06_Rendering_Framework.md | GPU animation and rendering | Planned |
| 07_Combat_And_Ability_Framework.md | Combat and abilities | Planned |
| 08_Multiplayer_Framework.md | Cooperative networking | Planned |
| 09_Performance_Optimization.md | Profiling and budgets | Planned |
| 10_Development_Roadmap.md | Milestones and tasks | Planned |

Each implementation-focused document should eventually contain:

- Technical objectives
- Requirements
- Architecture diagrams
- Class responsibilities
- Data structures
- C++ implementation
- Blueprint integration
- API reference
- Memory considerations
- Performance considerations
- Debug tools
- Automated tests
- Multiplayer considerations
- Save/load considerations
- Acceptance criteria

---

# 30. Document History

| Version | Description |
|---|---|
| 0.1.0 | Initial master game and technical design document |

---

# Project Philosophy

Build a living dungeon, not simply a battlefield.

The player should feel that every room has a purpose, every
monster has an identity, and every invading adventurer creates
a new story.

Use Unreal Engine for the systems it already provides well,
and build specialized gameplay simulation systems where the
game's unique mechanics require them.

The architecture should prioritize:

1. Gameplay responsiveness.
2. Maintainability.
3. Performance on target hardware.
4. Character individuality.
5. Extensibility.
6. Designer accessibility.
7. Future multiplayer support.

A technically simple system that produces interesting gameplay
is preferable to a technically sophisticated system that does
not improve the player experience.

---
````

---

## How I recommend using this document

I would treat this as a **living technical design document**, rather than a fixed specification that can never change.

I've deliberately separated architectural decisions into different statuses:

| Status | Meaning |
|---|---|
| **Accepted** | Fundamental design decisions that we are reasonably confident about. |
| **Proposed** | Recommended technical solutions that still require validation. |
| **Open** | Gameplay or technical decisions that have not been finalized. |
| **Planned** | Systems that will be developed in future milestones. |

For example, I wouldn't commit permanently to a custom simulation over Mass Entity until we have tested the implementation. Similarly, GPU animation should be validated before committing to the entire character production pipeline.

## Recommended implementation sequence

For the beginning of this project, I would focus exclusively on the following five documents and their corresponding implementations:

| Order | Document | Priority |
|---:|---|---|
| 00 | `00_Project_Overview.md` | ✅ Draft completed |
| 01 | `01_Dungeon_Grid_Framework.md` | 🔴 Critical |
| 02 | `02_Unit_Simulation_Framework.md` | 🔴 Critical |
| 03 | `03_Navigation_Framework.md` | 🔴 Critical |
| 04 | `04_Unit_Command_And_AI.md` | 🔴 Critical |
| 05 | `05_RPG_Attribute_Framework.md` | 🟠 High |

I would also establish an independent rendering prototype in parallel, rather than waiting for all gameplay systems to be completed.

**Our next document should be `01_Dungeon_Grid_Framework.md`.** Unlike this master overview, that document should be implementation-oriented, including actual compilable Unreal C++ header and source files, module dependencies, subsystem initialization, coordinate conversion, chunk management, grid modification APIs, mouse selection, debug visualization, and automation tests.

The immediate objective should be to get from an empty Unreal C++ project to an interactive, dynamically destructible dungeon grid that will become the foundation for everything else.