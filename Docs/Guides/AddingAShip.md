# Adding a Ship

How to add a new player ship that can be bought in the hangar. Background:
[Architecture.md, section 5c](../Architecture.md#5c-ships-and-equipment-target-model).

A ship is a Data Asset (base values, slots, look) and optionally its own mesh. No code.

**Placeholder without own mesh:** leave **Mesh** empty. The ship then uses the pawn Blueprint's model
(`spaceship1`), resized by **Mesh Scale** and tinted with **Material Overrides** (slot index → material; slots
1–4 are the light grey hull parts, e.g. `MI_Ship_Green` / `MI_Ship_Red` in `Meshes/SpaceShip/`; slot 0 carries the
damage flash, leave it). Weapons then sit at the mesh center and are not visible. Fighter and Cruiser work like
this for now. Skip step 1.

---

## 1. Model the mesh

Conventions (the game shows the mesh unrotated at **Mesh Scale**):

- Nose towards **+X**, up **+Z**, 1 Blender meter = 100 Unreal units. The starter ship is about 120 uu long.
- One socket per weapon slot: an empty named `SOCKET_Hardpoint_Primary_0`, `SOCKET_Hardpoint_Secondary_0` …
  (Unreal strips the `SOCKET_` prefix). Weapon mounts attach there, pointing along the socket's +X.
- Material slots `Hull`, `Accent`, `Glow` → use `MI_Ship_Hull/Accent/Glow` in `Meshes/Ships/`.
- Keep the weapon sockets **inside** the ship's collision box (`BoxCollisionComponent`, 120 × 120) or close to
  it; projectiles ignore their own ship, so a muzzle inside the box is fine.

Placeholders: add the ship to `SHIPS` in `Tools/blender_ship_placeholder_generator.py` and run
`blender -b --python Tools/blender_ship_placeholder_generator.py`. Output: `Tools/model_output/SM_Ship_<Name>.fbx`.

Import into `Content/GDTSurvivor/Meshes/Ships/` (Combine Meshes on, default scale). Open the static mesh and
check the **Socket Manager** lists every hardpoint.

## 2. Create the ship definition

1. `Content/GDTSurvivor/Core/Equipment/Ships/` → right-click → **Miscellaneous → Data Asset** →
   **`GDTShipDefinition`**, name `DA_Ship_<Name>`.
2. Fill in:

| Field | What to enter |
|---|---|
| **Ship Id** | Unique, stable name, e.g. `Fighter`. Saved in the hangar save. **Never change it.** |
| **Display Name, Description, Icon** | Shown in the hangar. |
| **Price** | Money to buy it. |
| **Mesh** | The imported `SM_Ship_<Name>`, or empty for the Blueprint model. |
| **Mesh Scale** | Size factor (relative to the Blueprint model, or the scale of the own mesh). |
| **Material Overrides** | Material slot index → material, e.g. a tint. |
| **Base Values** | Max health, max shield, thrust, max turn speed, max boost energy. Equipment and level-ups add on top. |
| **Slots** | One entry per slot: **Slot Type** and, for weapons, the **Socket Name** (`Hardpoint_Primary_0`). Other slots (Shield, Armor, Engine, Module) need no socket. |

Rules: at least one `PrimaryWeapon` slot (a run needs a weapon). The slot **order** is saved with the loadouts:
append new slots at the end, never reorder or remove slots of a released ship.

## 3. Add it to the catalog

Open `Content/GDTSurvivor/Core/Equipment/DA_EquipmentCatalog` → **Ships** → add it.
Right-click the catalog → **Asset Actions → Validate Assets** (duplicate ids, weapons in non-weapon slots,
missing starter ship). The automation test `GDTSurvivor.Equipment.Catalog.ProjectAsset` checks it too.

## 4. Test

In PIE (any map), console:

```
gdt.Hangar.AddMoney 5000
gdt.Hangar.Buy <ShipId>
gdt.Hangar.Activate <ShipId>
gdt.Hangar.Mount 0 Laser_1
gdt.Hangar.Dump
```

Then play `Level_Endless`: the new mesh, its mounts and its base values (HUD bars) must show.

---

## Where things live

| What | Where |
|---|---|
| Ship meshes | `Content/GDTSurvivor/Meshes/Ships/` |
| Ship definitions | `Content/GDTSurvivor/Core/Equipment/Ships/` |
| Asset class | `UGDTShipDefinition` (`Source/GDTSurvivor/Public/Equipment/GDTShipDefinition.h`) |
| Applying it in the level | `APlayerSpaceShipPawn::ApplyLoadout` |
