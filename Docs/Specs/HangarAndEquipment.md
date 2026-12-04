# Spec: Hangar, ships and equipment

Status: agreed design (2026-12-04). Replaces the permanent upgrade shop.

## Goals

- Meta progression in the style of Freelancer: buy ships, buy equipment, mount it, **see** the difference on the ship.
- The loadout shapes the run: it decides which weapons fire and which level-ups are offered.
- Death no longer ends a run; it costs cargo and payout.

## 1. Meta: the hangar

### Ships
- Each ship is a `UGDTShipDefinition` (Data Asset): `ShipId`, name, icon, price, mesh, base values
  (hull, shield, thrust, turn rate, boost energy) and a slot layout.
- One pawn class for all ships (`APlayerSpaceShipPawn`); the look comes from the definition.
- Ships differ only by base values and slot layout. No size classes, no ship abilities (later, via GAS).
- Phase 1: 3 ships — light fighter, all-rounder (starter), heavy cruiser. Placeholder meshes from a Blender
  script, with sockets `Hardpoint_Primary_0..n`, `Hardpoint_Secondary_0..n`.

### Slots
| Slot type | Count per ship | Visible |
|---|---|---|
| Primary weapon | 1–3 | yes, mount mesh at its hardpoint socket |
| Secondary weapon | 0–2 | yes, mount mesh at its hardpoint socket |
| Shield | 1 | no |
| Armor | 1 | no |
| Engine | 1 | no (later: thruster look) |
| Module | 0–2 | no |

Every item fits every slot of its type (no size classes in phase 1).

### Items
- Each item is a definition asset with `ItemId`, name, icon, price, slot type and level. Every level is its own
  asset ("Laser Level 1/2/3"). Modules exist only in Level 1 in phase 1.
- Weapons: `UGDTWeaponDefinition` — projectile class, fire interval, damage, projectile count, spread, direction
  relative to the ship, mount mesh. The pattern lives in the weapon; the hardpoint only gives the position.
  - Primary: Laser (straight), Scatter Cannon (3 in a fan), Broadside (90° left and right).
  - Secondary: Homing Missile (today's homing missile).
- Shield, armor, engine and modules carry stat effects (`FUpgradeEffect`), applied as modifiers with source
  `Equipment` through `UShipStatsComponent::SetModifiersForSource`. Armor = hull only (no damage reduction).
- Modules in phase 1: Magnet (pickup range), Targeting Computer (crit), Shield Regenerator.

### Ownership, shop, save
- Storage: item id → count (an item can be bought several times). A mounted item is taken from the storage count.
- Several owned ships, each with its own slot assignment; one ship is active for the next run.
- Everything is buyable from the start, limited only by price (later: unlocks by achievements).
- Selling refunds 100 % (configurable in `UGDTSurvivorSettings`).
- Starter set (all-rounder, Laser L1, Shield L1) cannot be sold. A run starts only with at least one weapon.
- Starting prices (data, tuned after play testing): starting money 300, Level 2 ~400, Level 3 ~1200,
  fighter 1500, cruiser 3000.
- Save: slot `metaprogression`, owner `UMetaProgressionSubsystem`: money, storage, ships with their slots,
  active ship, save version. Old saves are discarded.

### Hangar UI (Ship_Menu)
- The real ship actor stands in the Ship_Menu level, top-down camera.
- Slot cards around the ship (weapons near their hardpoint, the other slots at the corners), each with a line
  to its part. Selecting a slot opens the shop filtered to fitting items; a ships tab buys and selects ships.
- Drafted first in `Tools/UIMockups`.

## 2. Run

### Weapons
- All mounted weapons fire automatically and at the same time, each from its hardpoint.
- Weapon switching (`CurrentWeapon` int, `IA_Switch_Left/Right`, `OnWeaponChanged`) is removed.
- HUD: one icon per mounted weapon with level pips.
- No new weapons during a run; empty hardpoints stay empty.

### Level-ups
- `UUpgradeDefinition` is for level-ups only (`bSellAsPermanent`, `MaxPermanentLevel`, `PermanentCost` go away).
- General level-ups (damage, fire rate, crit …) affect all weapons.
- Weapon-bound level-ups (e.g. "Laser: +1 projectile") change only that weapon's pattern; each mounted weapon
  keeps its own modifiers.
- An upgrade can require an item (`RequiredItem`); it is offered only if that item is mounted.
- Later: threshold upgrades / evolutions ("Shield ≥ 5 → extra shield").

### New stats
- Crit chance (base 5 %), crit damage (base 150 %). Rolled per projectile on the server; a crit has its own hit
  effect (particle + sound).
- Thrust, turn rate, boost energy (driven by the engine).

### Death and respawn
- Death does not end the run. Respawn at the base after 3 s, then 2 s invulnerable (blinking). Health, shield
  and boost are full. Level-ups stay (PlayerState).
- The carried cargo drops as a wreck at the death position and can be collected again. All wrecks stay until
  the run ends and are marked in the HUD.
- Every death: −10 % payout (stacking, floor 0 %). All values configurable.

### End of run and payout
- The run ends with the existing time limit.
- Only delivered minerals count; cargo still on the ship is lost.
- Payout = delivered mineral value × (1 − death malus), credited via `UMetaProgressionSubsystem::AddMoney`.
  Payout multipliers come later.

### Multiplayer
- The PlayerController sends ship id and slot assignment to the server (Server RPC) at spawn.
- The server only checks plausibility (ids exist, items fit the slots), then spawns the ship and mounts the parts.

## 3. Later
Threshold upgrades / evolutions, unlocks by achievements, slot size classes, ship abilities (GAS), a second
currency, payout multipliers, damage reduction on armor.

## 4. Documentation
- `Architecture.md`: new section "Ships and equipment"; update sections 4 (save slots), 5 (upgrades) and 7
  (weapon int, permanent shop, defeat on death).
- New guides: `Guides/AddingAShip.md`, `Guides/AddingEquipment.md`. Update `Guides/AddingAnUpgrade.md`.
