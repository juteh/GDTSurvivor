# GDTSurvivor Architecture

This document defines **who is responsible for what**, **who may talk to whom**, and **what is stored where**.
It describes the *target* architecture. Places where the project does not follow it yet are listed in
[Migration status](#7-migration-status). New code must follow this document; old code is moved over step by step.

---

## 1. Overview

```
 ┌──────────────────────────── GameInstance (whole app session) ────────────────────────────┐
 │  Subsystems: MetaProgression, RunState, Settings, Highscore   ← the only owners of saves │
 └───────────────────────────────────────────────────────────────────────────────────────────┘
        ▲ read / call                                     ▲ read / call
 ┌──────┴────────── Level (one map) ─────────────────────┴──────────────────────────────────┐
 │  GameMode (server)  ──spawns / decides──▶  GameState (replicated, shared match data)     │
 │       │                                                                                   │
 │       ▼ possesses                                                                         │
 │  PlayerController (owner client + server) ──creates──▶ HUD / Widgets (local only)        │
 │       │                                                   ▲ listen to events              │
 │       ▼                                                   │                               │
 │  Pawn ── components (Stats, Weapons, Magnet …) ──events───┘                               │
 │  PlayerState (replicated, survives the pawn) ──events──▶ HUD                             │
 └───────────────────────────────────────────────────────────────────────────────────────────┘
```

Rule of thumb: **calls go down, events go up.**

---

## 2. Responsibilities

Each class has one job. "Must not" lists the most common ways to break that.

### GameInstance + GameInstance Subsystems
*Lives for the whole app session, across map changes. Exists locally on every machine.*

| | |
|---|---|
| **Owns** | Everything that must survive a map change: meta progression, the current run between levels, settings, highscores. |
| **May** | Load and save SaveGames. Provide data and operations to everyone (`GetGameInstance()->GetSubsystem<…>()`). Broadcast change events. |
| **Must not** | Hold references to actors or widgets of a level. Contain gameplay rules. |

Use one **subsystem per topic** (e.g. `UMetaProgressionSubsystem`) instead of growing the GameInstance Blueprint.

### GameMode
*Server only. Clients never have a GameMode, so nothing on a client may depend on it.*

| | |
|---|---|
| **Owns** | The rules of a match: start, win/lose conditions, when a level-up happens, which enemies spawn. |
| **May** | Spawn and possess pawns. Change GameState and PlayerState. Ask subsystems for data (e.g. permanent upgrades). |
| **Must not** | Create or update widgets (`CreateWidget`, `UpdatePlayerHUD`). Store data that clients need to see (that goes to GameState / PlayerState). Load SaveGames directly. |

### GameState
*Exists on server and all clients, replicated. Shared data of the match.*

| | |
|---|---|
| **Owns** | Match-wide state everyone can see: timer, current objective and its progress, difficulty/intensity, list of players (`PlayerArray`). |
| **May** | Hold data and broadcast events like `OnTimerChanged`, `OnObjectiveUpdated`. |
| **Must not** | Make rule decisions (that is the GameMode). Hold PlayerControllers (they do not exist on other clients; use `PlayerArray`). |

### PlayerController
*Exists on the owning client and the server. The player's "will".*

| | |
|---|---|
| **Owns** | Input, the HUD and all menus of this player, pause, mouse/input mode. |
| **May** | Create widgets. Send the player's choices to the server (Server RPCs, e.g. "picked level-up option X"). |
| **Must not** | Contain gameplay rules or stat values. |

Menu maps (`Main_Menu`, `Ship_Menu`) use `AGDTMenuPlayerController`: the map's GameMode override picks a Blueprint
subclass (`PC_Player`, `PC_ShipMenu`), and that subclass only sets `MenuWidgetClass`, the menu stack opened at
begin play.

### Menus and UI actions
Menu buttons have no click logic in graphs. `WBP_ButtonBase` (C++ parent `UGDTButton`) carries a **Click Action**
(`UGDTUIAction` subclass: Open Level, Show Menu, Switch Screen, Close Menu, Quit Game, New Game) and an optional
**Enabled Condition** (`UGDTUICondition`), set per button in the designer. Menus derive from `UGDTMenuWidget`
(open/close animation, start focus, runs the actions); screens holding CommonUI stacks derive from
`UGDTMenuRootWidget`. The menu player controller shows one screen at a time (`SwitchMenuWidget`). In a level, the pause menu is such a screen (`WBP_PauseMenuStack`, C++ parent `UGDTPauseScreenWidget`):
`AShipPlayerController` shows it and continues the game when its last menu closes (Resume, Back). Menus wait for
their close animation in real time, so they also work while the game is paused.
Button looks are CommonUI style assets (variants such as `Style_ButtonBase`), set in the button's **Style**; a
style's text styles also style the label (`UGDTButton` → `ButtonBaseText`). No per-button colors in graphs.
One highlight for every input: hovering moves the focus, so mouse, keyboard and controller always mark the same
button. The focused `UGDTButton` shows its optional `FocusFrame` and the style's hovered text style, and its
**Description** appears in the menu's optional `DescriptionText`. The main menu's Continue is a `UGDTContinueCard`
(pilot, money, bought upgrade levels; collapsed without a run). Settings are `UGDTOptionRow`s (`WBP_OptionRow`):
a row "Label < Value >" for a list of choices or a number range; Left/Right change the value while the row has
focus, the arrows do it for the mouse, and the menu listens to `OnValueChanged`. No dropdowns or sliders in menus. Menu styles and textures live in
`Content/GDTSurvivor/UI/Menu/`; designs are drafted first in `Tools/UIMockups`.
Lists that depend on data are filled at runtime, never placed by hand: the upgrade shop creates one
`WBP_ShopUpgradeRow` per permanent upgrade, the level-up selection one `WBP_LevelUpCard` per option (both
`UGDTUpgradeButton`: icon, name, info line, level pips), the result board one `WBP_ResultMineralRow` per
delivered mineral type (`UGDTResultBoardWidget`, color from `UMineralDefinition.Color`).
Step-by-step: [Guides/AddingAUIAction.md](Guides/AddingAUIAction.md).

### Loading screen
`UGDTLoadingScreenSubsystem` (GameInstance subsystem) shows the loading screen on every map change through the
engine's movie player. Nobody else shows a loading screen; menus just call `OpenLevel`. The widget and minimum
display time are set in Project Settings > Game > GDTSurvivor > Loading. It does not show in PIE, only in
Standalone and packaged builds.

### PlayerState
*Exists on server and all clients, replicated. Survives the pawn (death, respawn).*

| | |
|---|---|
| **Owns** | What the player has earned **in this run**: experience, level, chosen level-up upgrades, score, player name. |
| **May** | Hold data and broadcast events (`OnExperienceChanged`, `OnUpgradesChanged`, `OnScoreChanged`). |
| **Must not** | Hold the current health/shield (that belongs to the pawn). Talk to widgets directly. |

### Pawn (`APlayerSpaceShipPawn`) and its components
*The ship in the world. Can die and be replaced.*

| | |
|---|---|
| **Owns** | Movement, shooting, collision, and the **current** combat values via components (health, shield, fire rate, damage, pickup range). |
| **May** | Call its own components directly. Apply damage to other actors (`ApplyDamage`). Broadcast events (`OnHealthChanged`, `OnDeath`). |
| **Must not** | Load SaveGames. Know about widgets. Decide win/lose (it reports `OnDeath`, the GameMode decides). |

The stats component calculates every value as **base value + modifiers**. Each modifier has a source
(level-up, permanent upgrade, later buffs), so the pawn never has to know where a bonus came from.

### HUD and Widgets
*Local only. Pure presentation.*

| | |
|---|---|
| **Owns** | Showing data and turning clicks into requests. |
| **May** | Read data from PlayerState, GameState, pawn components and subsystems. Listen to their events. Call actions like `BuyUpgrade` or "choose option". |
| **Must not** | Change gameplay values directly. Be updated by other classes from the outside (no `GameMode → HUD.UpdateHealthUI`); a widget updates **itself** by listening to events. |

### Other actors (enemies, pickups, projectiles, asteroids)

| | |
|---|---|
| **May** | Deal damage via `ApplyDamage`. Give rewards through the receiving player's PlayerState or pawn component (e.g. XP pickup → `PlayerState.AddExperience`). Report important events (enemy destroyed) via events or the GameMode on the server. |
| **Must not** | Use `GetPlayerPawn(0)` / `GetPlayerController(0)`; use the actor that actually overlapped/hit/instigated. |

### Data Assets / DataTables
Definitions that designers tune: upgrades (stat, value per stack, max stacks, cost, name, icon), minerals and
zones, enemy types, tiles. Code reads them; nobody hardcodes these values in graphs.

---

## 3. Communication rules

1. **Calls go down.** An owner may call what it owns directly: GameMode → GameState, Pawn → its components, PlayerController → its widgets.
2. **Events go up and sideways.** A component never calls its owner or the HUD. It broadcasts an event (multicast delegate / event dispatcher) and whoever cares subscribes.
3. **Widgets update themselves.** They subscribe to events in `NativeConstruct` and unsubscribe in `NativeDestruct`.
4. **One source of truth per value.** Every value has exactly one owner (see [section 4](#4-what-is-stored-where)). Everybody else reads it or listens to it, nobody keeps a copy.
5. **No `GetPlayerPawn(0)` / `GetPlayerController(0)` in gameplay code.** Use the owner, the instigator or the overlapping actor. (Index 0 only works in single player.)
6. **No casts to the GameMode from client-side code** (widgets, PlayerController visuals, pawn visuals). The GameMode is server only.
7. **Only subsystems touch SaveGames.** No `LoadGameFromSlot` / `SaveGameToSlot` anywhere else.
8. **C++ first.** New logic is written in C++. Blueprints are for assets, layout, tuning values and thin subclasses of C++ classes.
9. **Data over branches.** No `if Type == 0 … else if Type == 1 …` chains or string keys for upgrade types; look the definition up in data.

---

## 4. What is stored where

### Runtime ownership

| Data | Lifetime | Owner | Why there |
|---|---|---|---|
| Money, permanent upgrades | Forever | `UMetaProgressionSubsystem` | Must survive app restarts and all maps. |
| Settings: volumes, anti-aliasing, gamma | Forever | `UUserSettingsSubsystem` | Needed before any level is loaded. |
| Settings: resolution, window mode, VSync, quality | Forever | Engine `UGameUserSettings` (only changed through `UUserSettingsSubsystem`) | The engine stores them in `GameUserSettings.ini` and applies them at startup. |
| Highscores | Forever | Highscore subsystem | Shared by all runs, shown in menus. |
| Current run (started, pilot name) | One run, across maps | `RunState` subsystem | Must survive the map change; the PlayerState is destroyed with the level. |
| Experience, level, chosen level-ups, score | One run inside a level | PlayerState | Replicated to everyone (player list), survives pawn death. |
| Current health/shield, final combat values | One life | Pawn stats component | Belongs to the body in the world; recalculated from base + modifiers. |
| Timer, objective, intensity | One match | GameState | Shared by all players, replicated. |
| Match rules state (pending level-ups, spawn logic) | One match | GameMode | Only the server decides. |
| Widget-only state (open tab, hover) | While visible | Widget | Pure presentation. |

### Save slots

| Slot | SaveGame class | Owner | Contents | Written when |
|---|---|---|---|---|
| `metaprogression` | `UMetaProgressionSaveGame` | `UMetaProgressionSubsystem` | Money, spent money, upgrade levels | Immediately on every change |
| `runstate` | `URunStateSaveGame` | `URunStateSubsystem` | Player name | New game, name entered |
| `usersettings` | `UUserSettingsSaveGame` | `UUserSettingsSubsystem` | Music/effects volume, anti-aliasing, gamma | Settings menu closed (only if something changed) |
| `highscore` | `HighscoreSave` (BP) | → Highscore subsystem (planned) | Name + score list | Run finished |

**Applying saved data at level start:** the subsystem only *provides* data. The owner of the value asks for it
**once**, at a single, documented place, when it begins play: `UShipStatsComponent` takes the permanent upgrades.
Loading the same slot in several classes leads to values overwriting each other (this happened with the
permanent health/shield upgrades).

---

## 5. Upgrades and stats (target model)

```
UpgradeDefinition (Data Asset)          PlayerState                 Pawn: ShipStatsComponent
  Stat = MaxHealth                        chosen level-ups  ──┐       base values
  ValuePerStack = 5                                           ├──▶    + modifiers (source, stat, value)
  MaxStacks = 10, Cost = 100           MetaProgression       ─┘       = current values ──event──▶ HUD
  Name, Icon                             permanent upgrades
```

- A level-up and a permanent upgrade use the **same definition and the same code path**; only the source differs.
- Adding a new upgrade = creating a `UUpgradeDefinition` asset with a unique `UpgradeId` and adding it to
  `DA_UpgradeCatalog` (+ a new `EShipStat` if it changes a new kind of value). Never change an existing
  `UpgradeId`: save games store it. Step-by-step: [Guides/AddingAnUpgrade.md](Guides/AddingAnUpgrade.md).
- The ship's level-up modifiers are derived from the player state: `AShipPlayerState.OnUpgradesChanged` →
  `APlayerSpaceShipPawn::HandleUpgradesChanged` → `UShipStatsComponent::SetModifiersForSource`.
- This model maps closely to the Gameplay Ability System (AttributeSet + GameplayEffects), which is planned
  for buffs and abilities later.

## 5a. Enemies and spawning (target model)

```
DA_EnemySpawnPlan (designer)              GameMode: UGDTEnemySpawnerComponent      AGDTEnemy (server logic)
  Entries: enemy type, tier, weight,        count = curve(intensity) × players     tier values from its definition
           intensity range                  ring around each player, outside view  UGDTEnemyMovementComponent:
  Count curve, max, ring radius             never inside another player's ring      steer, avoid, separate, sweep
DA_Enemy_* (UGDTEnemyDefinition)            enemies left far behind → ring ahead    subclass behaviour (TickBehavior)
  EnemyClass + tiers (health, speed …)
```

- Enemies appear on a ring just outside the view and fly straight at the nearest player. No AI controller, no
  behaviour tree, no navigation mesh.
- Movement is kinematic (no physics simulation) but swept against the world: enemies steer around obstacles,
  take damage when they crash into one, push each other only softly and still block the player ship.
- No friendly fire: enemy shots ignore the `Pawn` channel (enemies), enemies ignore damage caused by enemies.
- Each enemy type is a `UGDTEnemyDefinition` with tiers (health, speed, damage, size, experience); the archetype
  (standard ship, turret, mine) is a C++ subclass of `AGDTEnemy` with a thin Blueprint for mesh and effects.
- The spawn plan is set on `BP_GameMode_Base` > EnemySpawner. The intensity is still read from `BP_GameState_Base`.

## 5b. Minerals and zones (target model)

```
Tile map (designer)                    DA_MineralCatalog (designer)            Tile at runtime (server)
  AsteroidPlacement: Markers/Random      Minerals: DA_Mineral_* (id, value)      zone = ring by distance
  MineralAsteroidSpawnPoint markers      Sizes: Small … Huge                     → mineral + size per asteroid
  Min/Max random asteroids               Zones: rings around the base            → spawns AsteroidClass
         WHERE / HOW MANY                       WHAT / HOW VALUABLE
```

- The tile decides **where** asteroids can be, the zone decides **which** mineral and size. No game-design
  numbers in the spawn code.
- Markers placed by hand always win over the zone: a marker always spawns, with a size from its own
  Min/Max range. The zone only picks the mineral (unless the marker has a Fixed Mineral).
- Zones are rings: straight-line distance from the base tile center to the tile center, so a tile is always
  in exactly one zone.
- The value of a mineral only matters in the **evaluation at the end of the level**. During the level, only
  *which* minerals were delivered is counted.
- Step-by-step: [Guides/MineralsAndTileAsteroids.md](Guides/MineralsAndTileAsteroids.md).

---

## 6. Naming and placement

- C++ follows Epic's module layout ([Modules](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-modules),
  [Coding Standard](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine)):
  headers in `Source/GDTSurvivor/Public/<Feature>/`, sources in `Source/GDTSurvivor/Private/<Feature>/`, with the
  same feature folders on both sides. Include project headers with the feature path: `#include "Ship/ShipStatsComponent.h"`.

  | Folder | Contains |
  |---|---|
  | `Game/` | GameMode, GameState, PlayerController, PlayerState, project settings |
  | `Ship/` | Player ship pawn and its components |
  | `Combat/` | Projectiles and damage |
  | `Enemies/` | Enemy behaviour, spawning |
  | `Upgrades/` | Upgrade definitions and catalog |
  | `Minerals/` | Mineral definitions, catalog with sizes and zones |
  | `Progression/` | Meta progression and the current run: subsystems and their save games |
  | `UserSettings/` | Player settings (audio, graphics): subsystem and its save game |
  | `Objectives/` | Level objectives |
  | `World/` | Endless map tiles, mineral asteroids and other level actors |
  | `UI/` | C++ parents of widgets |

  New classes go into the folder of their feature; a new feature gets a new folder (on both sides). Do not name a
  folder like an engine include prefix (`Framework/`, `Engine/`, `GameFramework/`, `Components/` …).
- Comments and names in English. File names without the `A`/`U` prefix (`ShipStatsComponent.h`).
- Our own C++ classes carry the project prefix `GDT` after Unreal's type prefix, without an underscore:
  `AGDTWaveTrigger`, `UGDTManualWidget`, file `GDTManualWidget.h`. Like this, a parent class in the Blueprint
  editor or a type in the code is never mistaken for an engine class. Asset names keep their asset prefix only
  (`WBP_Manual`, not `WBP_GDT_Manual`). When renaming an existing class, add a `+ClassRedirects` entry under
  `[CoreRedirects]` in `Config/DefaultEngine.ini`, otherwise its Blueprints lose their parent class.
- One subsystem or component per topic, named after the topic (`MetaProgressionSubsystem`, `ShipStatsComponent`).
- Blueprint subclasses of C++ classes keep the `BP_` / `WBP_` prefix and contain no logic beyond tuning and asset references.
- Events are named `On<What>Changed` / `On<Something>Happened`.

---

## 7. Migration status

Known places that do not follow this document yet, in planned order:

- [x] **Stats are spread over four places** → `UShipStatsComponent` on the player ship (health, shield incl. recharge, fire rate, damage, pickup range; level-up and permanent upgrades as modifiers). The standard enemy ship has its health in `AGDTEnemy`; turret and mine still use `BP_HealthComponent`.
- [x] **HUD is updated from outside** → `UPlayerHUDWidget` (parent of `WBP_HUD`) listens to `UShipStatsComponent` (health, shield) and `AShipPlayerState` (score, level, experience, upgrade list). `UpdatePlayerHUD` / `UpdateLevelHUD` are gone.
- [x] **Upgrades are hardcoded** → one `UUpgradeDefinition` per upgrade in `Core/Upgrades/`, listed in `DA_UpgradeCatalog` (set in Project Settings > Game > GDTSurvivor). Level-up choice, permanent shop, HUD list and ship stats all read the definitions; `EUpgradeType` and the byte/if-chains are gone.
- [x] **`state` slot was loaded and written by eight Blueprints** → `URunStateSubsystem` (slot `runstate`). Menus call it. (The campaign levels and their carried score/health are gone; only the endless mode is left.)
- [x] **Settings save was a Blueprint SaveGame loaded by `WBP_Settings` and the main menu level Blueprints** → `UUserSettingsSubsystem` (slot `usersettings`) applies volumes, anti-aliasing and gamma at startup and on every map; graphics stay in `UGameUserSettings`. `USettingsMenuWidget` (parent of `WBP_Settings`) only shows and forwards values. The settings menu is pushed onto `WBP_MainMenuStack`'s `MenuStack` and closes with `DeactivateWidget`.
- [ ] **Highscore save is a Blueprint SaveGame** (`HighscoreSave`) loaded by several widgets and the GameMode. → Highscore subsystem.
- [x] **GameMode creates widgets** → `AShipPlayerController` (parent of `BP_SpaceShipPC`) creates HUD and tutorial, shows the pause menu, queues the level-up selection on `AShipPlayerState.OnLevelUp`, and shows the result board at the end of a match. The GameMode only calls `ShowResultsForAllPlayers`. The weapon icon follows `APlayerSpaceShipPawn.OnWeaponChanged`.
- [x] **Objective HUD was created and updated by the GameMode; objective types were told apart by casts** → `AObjective` (parent of `BP_ObjectiveBase`; children only set data: counted event, can complete, texts), active objective in `AShipGameState`, `UObjectiveHUDWidget` (parent of `WBP_HUD_Objective`) listens to both. The GameMode reports `ReportObjectiveEvent(MineralCollected / EnemyDestroyed)`. Step-by-step: [Guides/AddingAnObjective.md](Guides/AddingAnObjective.md).
- [x] **The pawn decided the defeat** → `AShipGameModeBase` (parent of `BP_GameMode_Base`) listens to every player ship's `UShipStatsComponent.OnDeath` and calls `OnPlayerShipDestroyed` (Blueprint) one frame later.
- [x] **Input lived on the pawn** → interface input (pause, tutorial, player list) is `IMC_Interface` with `IA_Pause`, `IA_ToggleTutorial`, `IA_TogglePlayerList`, added and bound by `AShipPlayerController`, so it works without a ship. Ship controls stay on the pawn (`IMC_ControllerMapping`): `IA_Move` is a screen direction (WASD, arrows, left stick); the ship turns towards it and thrusts only along its nose. `IA_Boost` (held: Shift, B) multiplies the thrust and scales the thruster flames. It uses boost energy (on the pawn, `OnBoostEnergyChanged` → HUD bar `PROG_Boost`); when empty, boost is locked until the energy is full again. There is no fire button: the pawn fires its current weapon automatically, the weapon decides the direction (standard: straight ahead). *The player list widget itself is still owned by `BP_SpaceShipPC` (`OnTogglePlayerList`); it moves to C++ with the `PlayerArray` item.*
- [ ] **`GameState.ALL_PCs` stores PlayerControllers.** → use `PlayerArray`.
- [ ] **`GetPlayerPawn(0)` in gameplay code** (GameMode, components, pickups). → owner / instigator.
- [x] **Score lives in `BP_ScoreComponent` on the pawn** → `AShipPlayerState.AddScore`; pickups reward the overlapping player via `GetShipPlayerState(Actor)`.
- [x] Meta progression in a GameInstance subsystem with its own save slot.
- [ ] **Most classes have no `GDT` prefix yet** (`UShipStatsComponent`, `AShipPlayerController` …). New classes
  use it; the existing ones are renamed together in one step with `+ClassRedirects`. Done so far: `AGDTWaveTrigger`,
  `UGDTSurvivorSettings`, `UGDTManualWidget`, `UGDTInputMethodSwitcher`, `UGDTControlHintRow`.
