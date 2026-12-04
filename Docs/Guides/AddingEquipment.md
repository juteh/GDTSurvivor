# Adding Equipment

How to add a new item (weapon, shield, armor, engine, module) that can be bought in the hangar and mounted on a
ship. Background: [Architecture.md, section 5c](../Architecture.md#5c-ships-and-equipment-target-model).

There are two kinds:

- **A – a weapon** (`GDTWeaponDefinition`): fires projectiles from a mount on the ship.
- **B – any other item** (`GDTItemDefinition`): changes ship stats while mounted.

---

## Common fields

| Field | What to enter |
|---|---|
| **Item Id** | Unique, stable name, e.g. `Laser_2`. Saved in the hangar save. **Never change it.** |
| **Item Family** | The group level-ups refer to, e.g. `Laser`. All levels of one item share it. |
| **Display Name, Description, Icon** | Shown in the hangar; weapons also show the icon in the HUD weapon row. |
| **Level** | 1, 2 or 3 (shown as `L1` … in the HUD). |
| **Price** | Money to buy one copy. Selling refunds *Sell Refund Fraction* (project settings) of it. |
| **Slot Type** | Which ship slot it fits. |
| **Effects** | Ship stat changes while mounted (same as upgrade effects, see [AddingAnUpgrade.md](AddingAnUpgrade.md#how-effects-are-calculated)). Level 1 items often have none. |

## A – Weapon

1. `Content/GDTSurvivor/Core/Equipment/Weapons/` → **Data Asset** → **`GDTWeaponDefinition`**, name
   `DA_Weapon_<Family>_<Level>`.
2. Common fields as above; **Slot Type** `PrimaryWeapon` or `SecondaryWeapon`.
3. Weapon fields:

| Field | What to enter |
|---|---|
| **Projectile Class** | `BP_Projectile`, `BP_Projectile_Homing_Missile` or a new child of `AProjectileBase`. |
| **Fire Interval** | Seconds between salvos. |
| **Damage** | Damage per shot (Level 2 ≈ ×1.4, Level 3 ≈ ×1.9 of Level 1). |
| **Projectile Count** | Shots per salvo (per side for `Sides`). |
| **Spread Angle** | Total fan angle in degrees, spread evenly. |
| **Direction** | `Forward` (nose) or `Sides` (left and right). |
| **Homing** | Missiles: picks the closest enemy as target. |
| **Mount Mesh** | Mesh on the ship (`Meshes/Ships/Mounts/SM_Mount_*`), with a `Muzzle` socket where shots start. |
| **Fire Sound** | Played on every salvo. |

New mount meshes: add them to `MOUNTS` in `Tools/blender_ship_placeholder_generator.py` (socket `Muzzle`).

## B – Shield, armor, engine, module

1. `Content/GDTSurvivor/Core/Equipment/Items/` → **Data Asset** → **`GDTItemDefinition`**, name
   `DA_<Family>_<Level>` or `DA_Module_<Name>`.
2. Common fields; the whole job is done by **Effects**, e.g. a shield: `MaxShield` +40, `ShieldRegenInterval` ×0.8.

## Add it to the catalog

`Content/GDTSurvivor/Core/Equipment/DA_EquipmentCatalog` → **Items** → add it. Validate the catalog
(right-click → **Asset Actions → Validate Assets**). Items in **Starter Items** are given to every new hangar and
their starter copies can never be sold. Every catalog item shows up in the hangar shop by itself, in catalog order
(Ship_Menu → **Hangar**); no widget work is needed.

Level-ups for a new weapon family: [AddingAnUpgrade.md, case B](AddingAnUpgrade.md#b--upgrade-for-one-kind-of-weapon-no-code).

## Test

Play `Ship_Menu` → **Hangar**: buy the item in the shop (left), select it in the storage (bottom) to mount it on the
shown ship (right). Or in the PIE console: `gdt.Hangar.AddMoney 1000`, `gdt.Hangar.Buy <ItemId>`, `gdt.Hangar.Mount <SlotIndex> <ItemId>`,
`gdt.Hangar.Dump`. Then play `Level_Endless`: the mount appears at its socket and fires its pattern, the HUD
weapon row shows it, stat items change the HUD bars.

---

## Where things live

| What | Where |
|---|---|
| Definitions | `Content/GDTSurvivor/Core/Equipment/Weapons/`, `.../Items/` |
| Catalog | `Content/GDTSurvivor/Core/Equipment/DA_EquipmentCatalog` (Project Settings → Game → GDTSurvivor → *Equipment Catalog*) |
| Classes | `UGDTItemDefinition`, `UGDTWeaponDefinition` (`Source/GDTSurvivor/Public/Equipment/`) |
| Hangar rules and save | `FGDTHangarState` (`Progression/GDTHangarState.h`), `UMetaProgressionSubsystem` |
| Hangar screen | `UGDTHangarWidget`, `UGDTHangarEntryWidget` (`UI/`), `Content/GDTSurvivor/Core/Menu/Hangar/` |
| Firing | `UGDTWeaponMountComponent` (`Ship/`) |
