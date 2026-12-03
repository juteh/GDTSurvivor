# GDTSurvivor
An isometric spaceship shooter. Shoot down enemies, dodge asteroids, collect resources and upgrade yourself!

Developed by Martin Weier, Leon Adam and Lam Trinh

Developed with Unreal Engine 5.8

Version:  5.8.2-56702186+++UE5+Release-5.8

Plattform: Windows 11


Tools:
- Git https://git-scm.com/downloads
- Git Large File Storage https://git-lfs.com/
- For developing with IDE use Rider https://www.jetbrains.com/de-de/rider/ 

## Architecture

Responsibilities, communication rules and what is stored where: [Docs/Architecture.md](Docs/Architecture.md)

Guides:
- [Adding an upgrade](Docs/Guides/AddingAnUpgrade.md)
- [Adding an objective](Docs/Guides/AddingAnObjective.md)
- [Adding a tile](Docs/Guides/AddingATile.md)
- [Minerals and tile asteroids](Docs/Guides/MineralsAndTileAsteroids.md)
- [Menu buttons and UI actions](Docs/Guides/AddingAUIAction.md)

## Project Structure
 
 ```
 GDTSurvivor/
 ├── Source/                              # C++ source code
 │   └── GDTSurvivor/                     # Game module (Public = headers, Private = sources,
 │       │                                #   same feature folders in both)
 │       ├── Game/                        # GameMode, GameState, PlayerController, PlayerState, settings
 │       ├── Ship/                        # Player ship pawn and its stats component
 │       ├── Combat/                      # Projectiles
 │       ├── Enemies/                     # Enemy behaviour, wave trigger
 │       ├── Upgrades/                    # Upgrade definitions and catalog
 │       ├── Minerals/                    # Mineral definitions, zones (catalog)
 │       ├── Progression/                 # Meta progression and campaign run (subsystems + saves)
 │       ├── Objectives/                  # Level objectives
 │       ├── World/                       # Endless map tiles, mineral asteroids
 │       ├── UI/                          # C++ parents of the HUD and menu widgets
 │       └── GDTSurvivor.Build.cs         # Build configuration
 │
 ├── Content/GDTSurvivor/                 # Unreal assets
 │   ├── Maps/                            # Levels & menu maps
 │   │   ├── Main_Menu.umap
 │   │   ├── Level_Singleplayer1/2/3.umap
 │   │   └── FinishGameHighscoreBoard_Menu.umap
 │   │
 │   ├── Core/                            # Gameplay logic (Blueprints)
 │   │   ├── GameLogic/                   # GameMode, GameState, Objectives
 │   │   ├── Enemy/                       # Enemies (Turret, Mine, SpaceShip)
 │   │   ├── AI/                          # Behavior Trees (Patrol, Chase, Fire)
 │   │   ├── Projectile/                  # Projectiles (Standard, Homing, Turret)
 │   │   ├── Asteroids/                   # Asteroids & Spawner
 │   │   ├── Minerals/                    # Minerals & Resources
 │   │   ├── Spaceship/                   # Player spaceship Blueprints
 │   │   ├── Collectables/                # Collectible items (HealthPack)
 │   │   ├── Utility/                     # Components (Health, Shield, Score)
 │   │   └── Menu/                        # UI-System
 │   │       ├── MainMenu/
 │   │       ├── HUD/
 │   │       ├── PauseMenu/
 │   │       ├── Settings/
 │   │       ├── LevelSelection/
 │   │       ├── Victory/ & Lose/
 │   │       ├── HighscoreBoard/
 │   │       └── FinishGame/
 │   │
 │   ├── Meshes/                          # 3D models
 │   ├── Materials/                       # Materials
 │   ├── Effects/                         # Particle effects (Niagara)
 │   ├── Audio/                           # Music & sound effects
 │   ├── Skyboxes/                        # Background skyboxes
 │   ├── UI/                              # UI assets (Fonts, Icons, Cursor)
 │   ├── Controller/                      # Input mappings
 │   ├── GameInstances/                   # Global GameInstance
 │   └── SaveGame/                        # Save system (State, Highscore, Settings)
 │
 ├── Config/                              # Engine configuration
 ├── Binaries/                            # Compiled binaries
 └── GDTSurvivor.uproject                 # Unreal project file
 ```
