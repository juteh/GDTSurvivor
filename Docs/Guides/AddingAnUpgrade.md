# Adding an Upgrade

How to add a new upgrade that players can pick on level-up. Background:
[Architecture.md, section 5](../Architecture.md#5-upgrades-and-stats-target-model). Permanent progress is
bought as equipment in the hangar, not as upgrades: see [AddingEquipment.md](AddingEquipment.md).

There are three cases:

- **A – the upgrade changes an existing ship stat** (health, shield, fire rate, crit …): assets only, no code.
- **B – the upgrade improves one kind of weapon** (more lasers, wider scatter …): assets only, no code.
- **C – the upgrade needs a new kind of value** (e.g. move speed): small C++ change first, then case A.

---

## A – New upgrade for an existing stat (no code)

### 1. Create the asset

1. Content Browser → `Content/GDTSurvivor/Core/Upgrades/`
2. Right-click → **Miscellaneous → Data Asset** → pick **`UpgradeDefinition`**.
3. Name it `DA_Upgrade_<Name>`, e.g. `DA_Upgrade_CritDamage`.

Tip: duplicating an existing `DA_Upgrade_*` (Ctrl+D) is faster, but **always change the `UpgradeId`** afterwards.

### 2. Fill in the fields

| Field | What to enter |
|---|---|
| **Upgrade Id** | Unique, stable name, e.g. `CritDamage`. **Never change it** once released. |
| **Display Name** | Short text on the level-up card and in the HUD list, e.g. `Overcharge`. |
| **Description** | Info line on the level-up card, e.g. `Critical hits deal 25 % more damage.` (English). |
| **Icon** | Shown on the level-up card. |
| **Effects** | One entry per stat the upgrade changes, applied **once per stack** (see below). |
| **Max Level Up Stacks** | How often it can be picked per run. Maxed upgrades are no longer offered. |
| **Required Item Family** | Leave at `None` for a stat upgrade (case B uses it). |

#### How effects are calculated

Each stat is calculated as

```
value = (base + sum of all Additive) * product of all Multiplier
```

over all stacks of all sources (level-ups and mounted equipment together), then clamped to a minimum.

- **Additive** for flat bonuses: `MaxHealth` with Additive `5` → +5 health per stack.
- **Multiplier** for percentages. Multipliers **compound**: Multiplier `0.9` on
  `FireIntervalMultiplier` gives 0.9, 0.81, 0.73, … — i.e. "10 % faster" per stack.
- Leave the unused one at its neutral value (Additive `0`, Multiplier `1`).

| Stat | Base | Meaning | Typical effect |
|---|---|---|---|
| `MaxHealth` | from the ship | Maximum health (min. 1) | Additive +5 |
| `MaxShield` | from the ship | Maximum shield | Additive +5 |
| `ShieldRegenDelay` | 3 s | Pause after a hit before the shield recharges | Multiplier 0.9 |
| `ShieldRegenInterval` | 0.1 s | Seconds per recharged shield point (min. 0.05) — lower is faster | Multiplier 0.9 |
| `FireIntervalMultiplier` | 1 | Multiplier on every weapon's time between shots (min. 0.05) — lower is faster | Multiplier 0.9 |
| `DamageBonus` | 0 | Flat damage added to every player projectile | Additive +1 |
| `PickupRangeMultiplier` | 1 | Multiplier on the pickup radius of XP shards and minerals | Multiplier 1.1 |
| `CritChance` | 0.05 | Chance (0..1) that a projectile is critical | Additive +0.05 |
| `CritDamageMultiplier` | 1.5 | Damage factor of a critical hit (min. 1) | Additive +0.25 |
| `Thrust` | from the ship | Acceleration along the nose | Multiplier 1.1 |
| `MaxTurnSpeed` | from the ship | Fastest turn rate (°/s) | Multiplier 1.1 |
| `MaxBoostEnergy` | from the ship | Boost tank size | Additive +20 |

"From the ship" values come from the ship definition's *Base Values* (see [AddingAShip.md](AddingAShip.md)).
The other bases are on the `ShipStats` component of `BP_PlayerSpaceShipPawn` (section *Stats | Base*).

### 3. Add it to the catalog

Open `Content/GDTSurvivor/Core/Upgrades/DA_UpgradeCatalog` and add the new asset to **Upgrades**.
Without this step the upgrade exists but is never offered.

### 4. Validate

Right-click `DA_UpgradeCatalog` → **Asset Actions → Validate Assets**. It reports empty entries and
missing or duplicate `UpgradeId`s.

### 5. Test

Play until the level-up selection appears (it offers up to 3 random upgrades that are not maxed and fit the
mounted equipment). Pick it and check the HUD upgrade list and the effect.

---

## B – Upgrade for one kind of weapon (no code)

Same as case A, plus:

| Field | What to enter |
|---|---|
| **Required Item Family** | The `ItemFamily` of the weapons it improves, e.g. `Laser`, `Scatter`, `Broadside`, `Missile`. The upgrade is **only offered while such a weapon is mounted**. |
| **Weapon Effects** | One entry per weapon value, applied once per stack to every mounted weapon of that family. |

| Weapon stat | Meaning | Example |
|---|---|---|
| `ProjectileCount` | Shots per salvo (per side for a broadside; 1..16) | Additive +1 |
| `SpreadAngle` | Total fan angle in degrees | Additive +10 |
| `Damage` | Damage per shot | Multiplier 1.2 |
| `FireInterval` | Seconds between salvos (min. 0.05) | Multiplier 0.9 |

Give a projectile upgrade some `SpreadAngle` too, otherwise the extra shots fly exactly on top of each other.
**Effects** (ship stats) still work on a weapon upgrade, but they then only count while the weapon is mounted.

---

## C – Upgrade for a new kind of value (C++)

Example: a `MoveSpeedMultiplier` stat.

1. **Add the stat** in `Source/GDTSurvivor/Public/Ship/ShipStatsComponent.h`, enum `EShipStat`, **before `Count`**,
   with a one-line comment that says what it means and whether lower or higher is better.
2. **Give it a base value** in `UShipStatsComponent::GetBaseValue` (`ShipStatsComponent.cpp`).
   If it differs per ship, add it to `FGDTShipBaseValues` (`Equipment/GDTEquipmentTypes.h`) instead.
3. **Optional minimum** in `UShipStatsComponent::GetMinValue`, if stacked multipliers could make it zero or negative.
4. **Use it** where the value matters: `ShipStats->GetStat(EShipStat::MoveSpeedMultiplier)`.
   If something must react when it changes (e.g. a widget), listen to `UShipStatsComponent::OnStatChanged`
   instead of polling.
5. **Full build** (enum changes need a full build + editor restart, Live Coding is not enough).
6. Continue with **case A** and pick the new stat in the asset's *Effects*.
7. Add the stat to the table in this guide.

Do **not** add upgrade-specific code anywhere else (no `if (Upgrade == …)` branches). Everything an upgrade
does must be expressible as effects on stats or weapons; see [Architecture.md, rule 9](../Architecture.md#3-communication-rules).

---

## Where things live

| What | Where |
|---|---|
| Upgrade assets and catalog | `Content/GDTSurvivor/Core/Upgrades/` |
| Which catalog is used | Project Settings → Game → GDTSurvivor → *Upgrade Catalog* (`Config/DefaultGame.ini`) |
| Asset class | `UUpgradeDefinition` (`Source/GDTSurvivor/Public/Upgrades/UpgradeDefinition.h`) |
| Stats and their calculation | `UShipStatsComponent` (`ShipStatsComponent.h/.cpp`) |
| Weapon values and patterns | `UGDTWeaponDefinition::GetValues`, `GetShotYaws` |
| Chosen level-ups in a run, offered options | `AShipPlayerState` (`GetUpgradeStacks`, `GetLevelUpOptions`) |
| Level-up selection | `ULevelUpSelectionWidget` → `WBP_LevelUpSelection` |
