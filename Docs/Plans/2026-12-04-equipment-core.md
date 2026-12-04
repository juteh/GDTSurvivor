# Equipment Core Implementation Plan (Plan 1 of 3)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ships and equipment as data, owned in a saved hangar state, sent to the server and applied to the player ship: all mounted weapons fire from visible hardpoints, equipment changes stats, crit exists, level-ups depend on the mounted items.

**Architecture:** Definitions are Data Assets in a new `Equipment/` feature folder, listed in `DA_EquipmentCatalog`. The hangar rules (buy, sell, mount, validate) are a plain `USTRUCT` (`FGDTHangarState`) so they are unit-testable; `UMetaProgressionSubsystem` owns one, saves it and broadcasts. The chosen loadout travels PlayerController → Server RPC → `AShipPlayerState` (replicated, survives the pawn) → `APlayerSpaceShipPawn` applies mesh, base values, `UGDTWeaponMountComponent`s and `Equipment` stat modifiers.

**Tech Stack:** Unreal Engine 5.8 C++, UE Automation Tests (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`), Blender (Python) for placeholder meshes, unreal-mcp for assets/Blueprints.

**Spec:** `Docs/Specs/HangarAndEquipment.md`

**Follow-up plans:** Plan 2 — death, respawn, cargo wreck, payout. Plan 3 — hangar UI in Ship_Menu (mockup first). Plan 2 does not depend on this plan; Plan 3 uses the subsystem API from Task 3.

## Global Constraints

- Follow `Docs/Architecture.md`: calls down, events up; only subsystems touch SaveGames; no `GetPlayerPawn(0)`; C++ first, Blueprints only thin.
- New C++ classes use the `GDT` prefix (`UGDTShipDefinition`, file `GDTShipDefinition.h`); headers in `Public/<Feature>/`, sources in `Private/<Feature>/`.
- English for code, comments and docs.
- **No git commits, pushes or branches** (user rule). Each task ends by reporting a proposed commit message; the user commits.
- **No file deletion** without the user's confirmation. Assets that become obsolete go on a deletion list for the user.
- Item levels are named "Level 1/2/3" (never "Mk").
- Starting values: starting money 300, Level 2 ~400, Level 3 ~1200, fighter 1500, cruiser 3000; crit chance 5 %, crit damage 150 %; sell refund 100 % (configurable).
- Old `metaprogression` saves are discarded (version check), no migration.

## Build and test commands

- Build (editor must be closed, or use Live Coding for body-only changes):
  `"C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" GDTSurvivorEditor Win64 Development -Project="C:/projects/gdtsurvivor/gdtsurvivor/GDTSurvivor.uproject" -WaitMutex`
  Expected: `Result: Succeeded`.
- Tests:
  `"C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "C:/projects/gdtsurvivor/gdtsurvivor/GDTSurvivor.uproject" -ExecCmds="Automation RunTests GDTSurvivor.<Filter>;Quit" -unattended -nullrhi -nosplash -nosound -stdout`
  Expected: `Test Completed. Result={Success}` for each test, `**** TEST COMPLETE. EXIT CODE: 0 ****`.

## Review Focus

1. **A saved item or ship id no longer exists in the catalog** (asset renamed/removed) → loading keeps working; the unknown id is ignored, its slot counts as empty. Test in Task 2.
2. **A client sends a loadout the server's catalog rejects** (unknown id, wrong slot type, wrong slot count) → the server uses the starter loadout instead, never an empty ship. Test in Task 5.
3. **The active ship is sold** → its items go back to storage and the starter ship becomes active. Test in Task 2.
4. **Weapon modifiers push values out of range** (projectile count ≤ 0 or huge, negative spread, fire interval → 0) → clamped: count 1..16, spread ≥ 0, interval ≥ 0.05 s. Test in Task 4.
5. **Every bound level-up is filtered out or maxed** → `GetLevelUpOptions` returns fewer (or zero) options without crashing; the selection shows what is left. Test in Task 6.

---

### Task 1: Definitions, catalog and test setup

**Files:**
- Create: `Source/GDTSurvivor/Public/Equipment/GDTEquipmentTypes.h` (enums + small structs)
- Create: `Source/GDTSurvivor/Public/Equipment/GDTItemDefinition.h`, `Private/Equipment/GDTItemDefinition.cpp`
- Create: `Source/GDTSurvivor/Public/Equipment/GDTWeaponDefinition.h`, `Private/Equipment/GDTWeaponDefinition.cpp`
- Create: `Source/GDTSurvivor/Public/Equipment/GDTShipDefinition.h`, `Private/Equipment/GDTShipDefinition.cpp`
- Create: `Source/GDTSurvivor/Public/Equipment/GDTEquipmentCatalog.h`, `Private/Equipment/GDTEquipmentCatalog.cpp`
- Modify: `Source/GDTSurvivor/Public/Game/GDTSurvivorSettings.h` (add `EquipmentCatalog`, `SellRefundFraction`)
- Test: `Source/GDTSurvivor/Private/Tests/GDTEquipmentCatalogTest.cpp`

**Interfaces:**
- Produces:
  - `enum class EGDTSlotType : uint8 { PrimaryWeapon, SecondaryWeapon, Shield, Armor, Engine, Module }`
  - `enum class EGDTFireDirection : uint8 { Forward, Sides }`
  - `struct FGDTShipSlot { EGDTSlotType SlotType; FName SocketName; }`
  - `struct FGDTShipBaseValues { float MaxHealth = 100; float MaxShield = 100; float Thrust = 1700; float MaxTurnSpeed = 300; float MaxBoostEnergy = 100; }`
  - `UGDTItemDefinition : UPrimaryDataAsset` — `FName ItemId`, `FName ItemFamily` (same for all levels, e.g. `Laser`), `FText DisplayName`, `FText Description`, `UTexture2D* Icon`, `int32 Level = 1`, `int32 Price`, `EGDTSlotType SlotType`, `TArray<FUpgradeEffect> Effects` (stat effects applied once while mounted), `bool IsWeapon() const`.
  - `UGDTWeaponDefinition : UGDTItemDefinition` — `TSubclassOf<AProjectileBase> ProjectileClass`, `float FireInterval = 0.2f`, `float Damage = 10.f`, `int32 ProjectileCount = 1`, `float SpreadAngle = 0.f`, `EGDTFireDirection Direction`, `bool bHoming`, `UStaticMesh* MountMesh`, `USoundBase* FireSound`. Constructor sets `SlotType = PrimaryWeapon`.
  - `UGDTShipDefinition : UPrimaryDataAsset` — `FName ShipId`, `FText DisplayName`, `FText Description`, `UTexture2D* Icon`, `int32 Price`, `UStaticMesh* Mesh`, `FGDTShipBaseValues BaseValues`, `TArray<FGDTShipSlot> Slots`.
  - `UGDTEquipmentCatalog : UPrimaryDataAsset` — `TArray<UGDTItemDefinition*> Items`, `TArray<UGDTShipDefinition*> Ships`, `UGDTShipDefinition* StarterShip`, `TArray<UGDTItemDefinition*> StarterItems`, `int32 StartingMoney = 300`; `const UGDTItemDefinition* FindItem(FName ItemId) const`, `const UGDTShipDefinition* FindShip(FName ShipId) const`, `static const UGDTEquipmentCatalog* Get()` (loads from settings like `UUpgradeCatalog::Get`), `IsDataValid` reports duplicate ids, a starter ship not in `Ships`, and weapons in non-weapon slot types.
  - `UGDTSurvivorSettings`: `TSoftObjectPtr<UGDTEquipmentCatalog> EquipmentCatalog` (category "Equipment"), `float SellRefundFraction = 1.f` (ClampMin 0, ClampMax 1).

- [ ] **Step 1: Write the failing tests** in `GDTEquipmentCatalogTest.cpp` (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`, flags `EditorContext | EngineFilter`, names under `GDTSurvivor.Equipment.Catalog.`). Build definitions with `NewObject<>(GetTransientPackage())`.
  - `FindItem`: catalog with items `Laser1`, `Shield1` → `FindItem("Laser1") == Laser`, `FindItem("Nope") == nullptr`.
  - `FindShip`: ships `Allrounder`, `Fighter` → `FindShip("Fighter") == Fighter`, unknown → `nullptr`.
  - `DuplicateIds`: two items with `ItemId = "Laser1"` → `IsDataValid` returns `EDataValidationResult::Invalid` (editor only, wrap in `#if WITH_EDITOR`).
- [ ] **Step 2: Build; expect a compile error** (types do not exist).
- [ ] **Step 3: Implement the types, definitions, catalog and settings fields listed above.**
- [ ] **Step 4: Build and run** `GDTSurvivor.Equipment.Catalog` → all PASS.
- [ ] **Step 5: Report the proposed commit** `201: Equipment definitions (items, weapons, ships) and equipment catalog`.

---

### Task 2: Hangar rules (`FGDTHangarState`)

**Files:**
- Create: `Source/GDTSurvivor/Public/Progression/GDTHangarState.h`, `Private/Progression/GDTHangarState.cpp`
- Test: `Source/GDTSurvivor/Private/Tests/GDTHangarStateTest.cpp`

**Interfaces:**
- Consumes: Task 1 types and `UGDTEquipmentCatalog`.
- Produces:
  - `USTRUCT FGDTShipLoadout { UPROPERTY(SaveGame) FName ShipId; UPROPERTY(SaveGame) TArray<FName> SlotItems; }` — `SlotItems[i]` belongs to `ShipDefinition->Slots[i]`, `NAME_None` = empty.
  - `USTRUCT FGDTHangarState` (all fields `UPROPERTY(SaveGame)`): `int32 Money`, `TMap<FName, int32> OwnedItems` (all owned copies, mounted ones included), `TArray<FGDTShipLoadout> Ships`, `FName ActiveShipId`.
  - `static FGDTHangarState MakeNew(const UGDTEquipmentCatalog& Catalog)` — money = `StartingMoney`, owns the starter ship and starter items, each starter item mounted in the first free slot of its type, starter ship active.
  - `int32 GetOwnedCount(FName ItemId) const`, `int32 GetMountedCount(FName ItemId) const`, `int32 GetFreeCount(FName ItemId) const`
  - `int32 GetSellableCount(const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog) const` = `min(free, owned − number of this item in StarterItems)`, never below 0.
  - `bool BuyItem(const UGDTItemDefinition& Item)`, `bool SellItem(const UGDTItemDefinition& Item, float RefundFraction, const UGDTEquipmentCatalog& Catalog)`
  - `bool BuyShip(const UGDTShipDefinition& Ship)` (false if owned or too expensive; new ship has empty slots), `bool SellShip(const UGDTShipDefinition& Ship, float RefundFraction, const UGDTEquipmentCatalog& Catalog)` (false for the starter ship; mounted items stay owned; if it was active, the starter ship becomes active).
  - `bool MountItem(FName ShipId, int32 SlotIndex, const UGDTItemDefinition& Item, const UGDTEquipmentCatalog& Catalog)` (needs a free copy and a matching slot type; an item already in the slot is unmounted first), `bool UnmountItem(FName ShipId, int32 SlotIndex)`
  - `bool SetActiveShip(FName ShipId)`, `const FGDTShipLoadout* GetActiveLoadout() const`
  - `bool CanStartRun(const UGDTEquipmentCatalog& Catalog) const` — the active ship has at least one mounted weapon.
  - `static bool IsValidLoadout(const FGDTShipLoadout& Loadout, const UGDTEquipmentCatalog& Catalog)` — ship exists, `SlotItems.Num() == Slots.Num()`, every non-empty id exists and matches its slot type. No ownership check (spec).
  - `void RemoveUnknownIds(const UGDTEquipmentCatalog& Catalog)` — drops unknown items from `OwnedItems`, empties slots with unknown items, removes unknown ships, falls back to the starter ship if the active one is gone.
  - Refunds are `FMath::FloorToInt(Price * RefundFraction)`.

- [ ] **Step 1: Write the failing tests** (`GDTSurvivor.Hangar.`), with a test catalog: starter ship `Allrounder` (slots: Primary, Primary, Shield), ship `Fighter` (Primary, Engine, price 1500), items `Laser1` (Primary, 100), `Shield1` (Shield, 100), `Engine1` (Engine, 400); starter items `Laser1`, `Shield1`; starting money 300.
  - `MakeNew`: money 300; owned `Laser1`=1, `Shield1`=1; active `Allrounder` with `SlotItems == {Laser1, None, Shield1}`; `CanStartRun` true.
  - `BuyItem`: buy `Laser1` → money 200, owned 2, free 1; buying `Engine1` with 200 money → false, money unchanged.
  - `SellStarterItemRefused`: `GetSellableCount(Laser1)` = 0 with only the starter copy; after buying one more = 1; selling it refunds 100 at fraction 1.0 and 50 at 0.5.
  - `MountRequiresFreeCopy`: mounting `Laser1` into slot 1 without a second copy → false; after `BuyItem` → true.
  - `MountWrongSlotType`: `Shield1` into slot 0 (Primary) → false.
  - `SellActiveShip`: give money 2000, buy `Fighter`, mount a bought `Engine1`, set active, sell `Fighter` → money 2000−1500−400+1500 = 1600, active = `Allrounder`, `Engine1` free count 1.
  - `SellStarterShipRefused`: `SellShip(Allrounder)` → false.
  - `CanStartRunWithoutWeapon`: unmount slot 0 → `CanStartRun` false.
  - `IsValidLoadout`: valid starter loadout → true; unknown item → false; `Shield1` in a Primary slot → false; wrong `SlotItems.Num()` → false.
  - `RemoveUnknownIds` (Review Focus 1): state with owned `Ghost`=1 and slot 1 = `Ghost` → afterwards `Ghost` not owned, slot 1 = `NAME_None`, `Laser1` untouched.
- [ ] **Step 2: Build; expect a compile error.**
- [ ] **Step 3: Implement `FGDTHangarState`** with the signatures above.
- [ ] **Step 4: Build and run** `GDTSurvivor.Hangar` → all PASS.
- [ ] **Step 5: Report the proposed commit** `201: Hangar rules: buy, sell, mount and validate loadouts`.

---

### Task 3: Meta progression owns the hangar (save v2), old permanent upgrades removed

**Files:**
- Modify: `Source/GDTSurvivor/Public/Progression/MetaProgressionSaveGame.h` — replace `Money`, `SpentMoney`, `UpgradeLevelsById` with `int32 Version` and `FGDTHangarState Hangar`.
- Modify: `Source/GDTSurvivor/Public/Progression/MetaProgressionSubsystem.h`, `Private/Progression/MetaProgressionSubsystem.cpp`
- Modify: `Private/UI/GDTContinueCard.cpp:67` (show the active ship's name instead of the bought upgrade levels), `Private/UI/GDTSpaceshipMenuWidget.cpp:26` (same), `Private/UI/UpgradeSelectionWidget.cpp` (remove the permanent shop logic; the widget lists nothing until Plan 3 replaces it)
- Modify: `Private/Ship/ShipStatsComponent.cpp` — remove `ApplyPermanentUpgrades` and `PermanentSource`.

**Interfaces:**
- Consumes: Task 2.
- Produces (`UMetaProgressionSubsystem`, all `BlueprintCallable`/`BlueprintPure` with `UGDTItemDefinition*` / `UGDTShipDefinition*` parameters so Plan 3's widgets can call them): `GetMoney`, `AddMoney(int32)`, `GetOwnedCount`, `GetFreeCount`, `GetSellableCount`, `CanBuyItem`, `BuyItem`, `SellItem`, `OwnsShip`, `CanBuyShip`, `BuyShip`, `SellShip`, `MountItem(ShipId, SlotIndex, Item)`, `UnmountItem(ShipId, SlotIndex)`, `SetActiveShip`, `GetActiveShip() -> const UGDTShipDefinition*`, `GetLoadout(ShipId) -> FGDTShipLoadout`, `GetActiveLoadout() -> FGDTShipLoadout`, `CanStartRun()`. Every change saves immediately and broadcasts `OnMetaProgressionChanged`. Refund fraction from `UGDTSurvivorSettings::SellRefundFraction`.
- `static constexpr int32 CurrentSaveVersion = 2;` — a loaded save with another version is replaced by `FGDTHangarState::MakeNew`; after loading, `RemoveUnknownIds` runs.
- Console commands for testing before the hangar UI exists (`FAutoConsoleCommandWithWorldAndArgs` in the .cpp): `gdt.Hangar.AddMoney <n>`, `gdt.Hangar.Buy <ItemId|ShipId>`, `gdt.Hangar.Mount <SlotIndex> <ItemId>` (active ship), `gdt.Hangar.Activate <ShipId>`, `gdt.Hangar.Dump` (logs money, owned items, loadouts).
- Removed API: `GetUpgradeLevel`, `GetBoughtUpgradeLevels`, `CanBuyUpgrade`, `BuyUpgrade`, `ResetUpgrades`, `StartingMoney` constant.

- [ ] **Step 1: Change save game and subsystem** as listed; delete the removed API and fix its callers listed under Files.
- [ ] **Step 2: Build** → `Result: Succeeded`; run all tests `GDTSurvivor.` → PASS.
- [ ] **Step 3: Manual check in PIE (Main_Menu):** `gdt.Hangar.Dump` logs money 300, the starter ship and its two items; `gdt.Hangar.AddMoney 500`, restart PIE, `Dump` shows 800 (saved).
- [ ] **Step 4: Report the proposed commit** `201: Meta progression stores the hangar (save version 2); permanent upgrades removed`, and list Blueprints that referenced the removed functions (search with unreal-mcp; expected: `WBP_SpaceshipMenu`/shop widgets) for the user.

---

### Task 4: Stats, crit and weapon mounts

**Files:**
- Modify: `Source/GDTSurvivor/Public/Ship/ShipStatsComponent.h`, `Private/Ship/ShipStatsComponent.cpp`
- Create: `Source/GDTSurvivor/Public/Combat/GDTDamageRoll.h`, `Private/Combat/GDTDamageRoll.cpp`
- Modify: `Source/GDTSurvivor/Public/Combat/ProjectileBase.h` (add `bIsCritical`)
- Create: `Source/GDTSurvivor/Public/Ship/GDTWeaponMountComponent.h`, `Private/Ship/GDTWeaponMountComponent.cpp`
- Modify: `Source/GDTSurvivor/Public/Equipment/GDTWeaponDefinition.h` (+ .cpp) — shot pattern
- Test: `Source/GDTSurvivor/Private/Tests/GDTWeaponPatternTest.cpp`, `Private/Tests/GDTDamageRollTest.cpp`

**Interfaces:**
- Produces:
  - `EShipStat` gains (before `Count`): `CritChance` (base 0.05, min 0), `CritDamageMultiplier` (base 1.5, min 1), `Thrust`, `MaxTurnSpeed`, `MaxBoostEnergy` (bases from the ship definition, min 1).
  - `UShipStatsComponent::SetBaseValues(const FGDTShipBaseValues& Values)` (server; recalculates all stats; health/shield are refilled to the new maximum), `static const FName EquipmentSource` (`"Equipment"`).
  - `struct FGDTDamageRoll { float Damage; bool bCritical; }`, `FGDTDamageRoll GDTRollDamage(float BaseDamage, float CritChance, float CritMultiplier, float Roll01)` — crit if `Roll01 < CritChance`.
  - `AProjectileBase::bIsCritical` (`BlueprintReadOnly`, replicated) — the Blueprint picks the crit hit effect from it.
  - `enum class EGDTWeaponStat : uint8 { ProjectileCount, SpreadAngle, Damage, FireInterval }`; `struct FGDTWeaponEffect { EGDTWeaponStat Stat; float Additive = 0; float Multiplier = 1; }`.
  - `struct FGDTWeaponValues { int32 ProjectileCount; float SpreadAngle; float Damage; float FireInterval; }`; `FGDTWeaponValues UGDTWeaponDefinition::GetValues(const TArray<FGDTWeaponEffect>& Effects) const` — `(base + ΣAdditive) × ΠMultiplier`, then clamp count to 1..16 (rounded), spread ≥ 0, interval ≥ 0.05.
  - `static void UGDTWeaponDefinition::GetShotYaws(EGDTFireDirection Direction, int32 Count, float Spread, TArray<float>& OutYaws)` — Forward: `Count` yaws spread evenly over `[-Spread/2, +Spread/2]` (one shot = 0). Sides: the same fan around +90 and around −90. Result sorted ascending.
  - `UGDTWeaponMountComponent : UStaticMeshComponent` — `void Setup(const UGDTWeaponDefinition* Weapon)` (sets the mount mesh), `void SetWeaponEffects(const TArray<FGDTWeaponEffect>& Effects)`, `void TickFire(float DeltaTime, const UShipStatsComponent& Stats)` (server: cooldown = `FireInterval × FireIntervalMultiplier`; spawns one projectile per yaw at the socket `Muzzle` if the mount mesh has it, else at the component; damage = `GDTRollDamage(Values.Damage + DamageBonus, CritChance, CritDamageMultiplier, FMath::FRand())`; sets `OriginType = PLAYER`, `OriginPlayerController` from the owning pawn's controller, `bIsCritical`; homing weapons call `APlayerSpaceShipPawn::SetClosestActorForHomingMissile`), `const UGDTWeaponDefinition* GetWeapon() const`.

- [ ] **Step 1: Write the failing tests.**
  - `GDTSurvivor.Weapon.Pattern`: `GetShotYaws(Forward, 1, 30)` → `{0}`; `(Forward, 3, 30)` → `{-15, 0, 15}`; `(Sides, 1, 0)` → `{-90, 90}`; `(Sides, 2, 10)` → `{-95, -85, 85, 95}`.
  - `GDTSurvivor.Weapon.Values` (Review Focus 4): base count 1 with effect `ProjectileCount Additive -5` → 1; `Additive +40` → 16; `SpreadAngle Additive -50` on base 0 → 0; `FireInterval Multiplier 0.001` on base 0.2 → 0.05; `Damage Multiplier 1.5` on base 10 → 15.
  - `GDTSurvivor.Combat.DamageRoll`: `(10, 0.05, 1.5, 0.04)` → 15, crit; `(10, 0.05, 1.5, 0.05)` → 10, no crit; `(10, 0, 2, 0)` → 10, no crit.
- [ ] **Step 2: Build; expect a compile error.**
- [ ] **Step 3: Implement** stats, damage roll, weapon values/pattern and `UGDTWeaponMountComponent` as above.
- [ ] **Step 4: Build and run** `GDTSurvivor.Weapon` and `GDTSurvivor.Combat` → PASS.
- [ ] **Step 5: Report the proposed commit** `201: Crit, engine stats and weapon mounts with shot patterns`.

---

### Task 5: Loadout to the server and onto the ship

**Files:**
- Modify: `Source/GDTSurvivor/Public/Game/ShipPlayerState.h`, `Private/Game/ShipPlayerState.cpp`
- Modify: `Source/GDTSurvivor/Public/Game/ShipPlayerController.h`, `Private/Game/ShipPlayerController.cpp`
- Modify: `Source/GDTSurvivor/Public/Ship/PlayerSpaceShipPawn.h`, `Private/Ship/PlayerSpaceShipPawn.cpp`
- Test: `Source/GDTSurvivor/Private/Tests/GDTLoadoutTest.cpp`

**Interfaces:**
- Consumes: Tasks 2–4.
- Produces:
  - `AShipPlayerState`: `UPROPERTY(ReplicatedUsing = OnRep_Loadout) FGDTShipLoadout Loadout`; `void SetLoadout(const FGDTShipLoadout& NewLoadout)` (server; an invalid loadout is replaced by the starter loadout of `FGDTHangarState::MakeNew`); `const FGDTShipLoadout& GetLoadout() const`; `const UGDTShipDefinition* GetShipDefinition() const`; `void GetMountedItems(TArray<const UGDTItemDefinition*>& Out) const`; event `FOnShipLoadoutChanged OnLoadoutChanged`.
  - `static FGDTShipLoadout AShipPlayerState::SanitizeLoadout(const FGDTShipLoadout& Loadout, const UGDTEquipmentCatalog& Catalog)` — returns the loadout if `IsValidLoadout`, else the starter loadout (pure, tested).
  - `AShipPlayerController`: `UFUNCTION(Server, Reliable) void ServerSetLoadout(const FGDTShipLoadout& Loadout)`; on the owning client in `BeginPlay`, it sends `UMetaProgressionSubsystem::GetActiveLoadout()`. Before the RPC arrives, the server uses the starter loadout (the player state starts with it), so the ship never spawns empty.
  - `APlayerSpaceShipPawn`: listens to `OnLoadoutChanged` (in `OnPlayerStateChanged`, like `HandleUpgradesChanged`) and calls `ApplyLoadout()` on every machine: sets `SpaceshipMesh` from the ship definition, rebuilds one `UGDTWeaponMountComponent` per mounted weapon attached to the slot's socket; on the server additionally `ShipStats->SetBaseValues` and `SetModifiersForSource(EquipmentSource, …)` from the mounted items' `Effects`. Movement reads `Thrust`, `MaxTurnSpeed`, `MaxBoostEnergy` from `ShipStats` instead of the member defaults. `TickAutoFire` calls `TickFire` on every mount.
  - Event `FOnShipWeaponsChanged OnWeaponsChanged` (no parameters), broadcast after the mounts were rebuilt; `void GetWeaponMounts(TArray<UGDTWeaponMountComponent*>& Out) const`.
  - Removed: `CurrentWeapon`, `NotifyWeaponChanged`, `OnWeaponChanged`, `FOnWeaponChanged`, `WeaponSwitchSound`, `ProjectileActorClass`, `HomingMissileActorClass`, `FireRateStandardProjectile`, `FireRateHomingMissile`, `FireProjectile`, `ProjectileSpawnPoint` (the weapons fire from their mounts).

- [ ] **Step 1: Write the failing test** `GDTSurvivor.Loadout.Sanitize` (Review Focus 2), reusing the catalog setup from Task 2: valid loadout → unchanged; loadout with unknown ship → starter loadout `{Allrounder: Laser1, None, Shield1}`; `Shield1` in a primary slot → starter loadout.
- [ ] **Step 2: Build; expect a compile error.**
- [ ] **Step 3: Implement** player state, controller RPC and pawn changes as above. Fix `UPlayerHUDWidget`'s `OnWeaponChanged` binding by removing it (the weapon row comes in Task 7).
- [ ] **Step 4: Build and run** `GDTSurvivor.` → all PASS.
- [ ] **Step 5: Report the proposed commit** `201: Loadout replicated through the player state and applied to the ship; weapon switching removed`. Blueprint follow-up for Task 8: `BP_PlayerSpaceShipPawn` graph (switch input events, `SwitchWeapon`, `SetClosestActorForHomingMissile` stays).

---

### Task 6: Level-ups for the mounted equipment

**Files:**
- Modify: `Source/GDTSurvivor/Public/Upgrades/UpgradeDefinition.h`, `Private/Upgrades/UpgradeDefinition.cpp`
- Modify: `Private/Game/ShipPlayerState.cpp` (`GetLevelUpOptions`)
- Modify: `Private/Ship/PlayerSpaceShipPawn.cpp` (`HandleUpgradesChanged`)
- Test: `Source/GDTSurvivor/Private/Tests/GDTLevelUpOptionsTest.cpp`

**Interfaces:**
- Consumes: Task 4 (`FGDTWeaponEffect`), Task 5 (`GetMountedItems`, `GetWeaponMounts`).
- Produces:
  - `UUpgradeDefinition`: remove `bSellAsPermanent`, `MaxPermanentLevel`, `PermanentCost` (and `bOfferAsLevelUp` — every upgrade is a level-up now); add `FName RequiredItemFamily` (`NAME_None` = always offered; else only if a mounted item has this `ItemFamily`) and `TArray<FGDTWeaponEffect> WeaponEffects` (applied per stack to the mounts whose weapon has `RequiredItemFamily`).
  - `static bool UUpgradeDefinition::IsAvailableFor(const UUpgradeDefinition& Upgrade, const TArray<const UGDTItemDefinition*>& MountedItems)`.
  - `GetLevelUpOptions(Count)` keeps upgrades below `MaxLevelUpStacks` **and** `IsAvailableFor` the player state's mounted items.
  - `HandleUpgradesChanged` additionally collects the weapon effects of all stacks per family and calls `SetWeaponEffects` on each mount (also after `ApplyLoadout`, so a respawn keeps them).

- [ ] **Step 1: Write the failing tests** `GDTSurvivor.LevelUp.Availability` (Review Focus 5): upgrade without family + mounted `{Laser1}` → available; family `Laser` + `{Laser1 (family Laser)}` → available; family `Scatter` + `{Laser1}` → not available; family `Laser` + no mounted items → not available.
- [ ] **Step 2: Build; expect a compile error.**
- [ ] **Step 3: Implement** as above; `UpgradeSelectionWidget`/`LevelUpSelectionWidget` must cope with fewer than 3 options (check: no crash and no empty cards for 0–2 options).
- [ ] **Step 4: Build and run** `GDTSurvivor.` → PASS.
- [ ] **Step 5: Report the proposed commit** `201: Level-ups depend on the mounted equipment; weapon-bound level-ups`.

---

### Task 7: HUD weapon row

**Files:**
- Modify: `Source/GDTSurvivor/Public/UI/PlayerHUDWidget.h`, `Private/UI/PlayerHUDWidget.cpp`
- Create: `Source/GDTSurvivor/Public/UI/GDTWeaponIconWidget.h`, `Private/UI/GDTWeaponIconWidget.cpp`
- Asset: `WBP_WeaponIcon` (child of `UGDTWeaponIconWidget`: `Image Icon`, `UGDTUpgradeButton`-style level pips or a `TextBlock LevelText`), `WBP_HUD` gets a `HorizontalBox WeaponRow` (`BindWidgetOptional`) instead of the single weapon icon.

**Interfaces:**
- Consumes: Task 5 (`OnWeaponsChanged`, `GetWeaponMounts`).
- Produces: `UGDTWeaponIconWidget::SetWeapon(const UGDTWeaponDefinition* Weapon)` (icon + level pips = `Level`); `UPlayerHUDWidget` property `TSubclassOf<UGDTWeaponIconWidget> WeaponIconClass`, rebuilds `WeaponRow` on `OnWeaponsChanged` (subscribe/unsubscribe like the other ship events).

- [ ] **Step 1: Implement** the widget class and the HUD rebuild.
- [ ] **Step 2: Build** → Succeeded. Create `WBP_WeaponIcon` and change `WBP_HUD` with unreal-mcp (UMGToolSet); remove the old weapon icon and its switch binding.
- [ ] **Step 3: Manual check in PIE (Level_Endless):** with the starter loadout one Laser icon shows "Level 1"; `gdt.Hangar.Buy Laser1` + `gdt.Hangar.Mount 1 Laser1` in the menu, start a run → two icons, the ship fires from two mounts.
- [ ] **Step 4: Report the proposed commit** `201: HUD shows every mounted weapon`.

---

### Task 8: Content — placeholder meshes, data assets, Blueprints

**Files:**
- Create: `Tools/blender_ship_placeholder_generator.py` (same style as `Tools/blender_wreck_generator.py`): 3 ships as simple low-poly hulls with sockets (Blender empties named `SOCKET_Hardpoint_Primary_0` …, exported as FBX sockets), plus one mount mesh per weapon type with a `SOCKET_Muzzle`. Output to `Tools/model_output/`.
- Assets (unreal-mcp), in `Content/GDTSurvivor/Core/Equipment/` and `Content/GDTSurvivor/Meshes/Ships/`, `Meshes/WeaponMounts/`:

| Ship | Price | Hull / Shield | Thrust / Turn / Boost | Slots |
|---|---|---|---|---|
| `DA_Ship_Allrounder` (starter) | 0 | 100 / 100 | 1700 / 300 / 100 | 2 Primary, 1 Secondary, Shield, Armor, Engine, 1 Module |
| `DA_Ship_Fighter` | 1500 | 70 / 80 | 2100 / 380 / 130 | 3 Primary, Shield, Armor, Engine, 1 Module |
| `DA_Ship_Cruiser` | 3000 | 180 / 150 | 1300 / 200 / 80 | 2 Primary, 2 Secondary, Shield, Armor, Engine, 2 Modules |

  - Weapons, Level 1/2/3 each (`DA_Weapon_Laser_1` …), prices 100 / 400 / 1200, damage ×1 / ×1.4 / ×1.9 of Level 1:
    - Laser: Forward, 1 shot, interval 0.2, `BP_Projectile`
    - Scatter Cannon: Forward, 3 shots, spread 30°, interval 0.45, `BP_Projectile`
    - Broadside: Sides, 1 shot per side, interval 0.35, `BP_Projectile`
    - Homing Missile (Secondary): Forward, 1 shot, interval 0.7, `bHoming`, `BP_Projectile_Homing_Missile`
    - Level 1 damage = the current `BP_Projectile` / missile default damage.
  - Shield 1/2/3: MaxShield +0 / +40 / +100, regen interval ×1 / ×0.8 / ×0.6. Armor 1/2/3: MaxHealth +0 / +40 / +100. Engine 1/2/3: Thrust ×1 / ×1.15 / ×1.3, MaxTurnSpeed ×1 / ×1.1 / ×1.2, MaxBoostEnergy +0 / +25 / +50. Same prices as weapons.
  - Modules (Level 1, price 400): Magnet (PickupRangeMultiplier ×1.5), Targeting Computer (CritChance +0.10), Shield Regenerator (ShieldRegenDelay ×0.6).
  - Catalog `DA_EquipmentCatalog`: all of the above, starter ship Allrounder, starter items Laser 1 + Shield 1, starting money 300; set in Project Settings > Game > GDTSurvivor.
  - Level-ups (new, in `DA_UpgradeCatalog`): Laser +1 projectile (family Laser, max 3), Scatter +2 projectiles +10° spread (Scatter, max 3), Broadside +1 shot per side (Broadside, max 3), Missile +1 missile (Missile, max 2), Crit chance +5 % (no family, max 5), Crit damage +25 % (no family, max 5), plus the existing six.
  - `BP_Projectile`, `BP_Projectile_Homing_Missile`: a different hit effect and sound when `bIsCritical`.
  - `BP_PlayerSpaceShipPawn`: remove the weapon switch graph and the `IA_Switch_Left/Right` bindings. Deletion list for the user: `IA_Switch_Left`, `IA_Switch_Right` (if unused elsewhere), old weapon icon textures if unused.

- [ ] **Step 1: Write and run the Blender script**; check the FBX files have the sockets (import into Unreal, the static mesh editor lists them).
- [ ] **Step 2: Create the data assets and catalog** with unreal-mcp; Unreal's data validation on `DA_EquipmentCatalog` passes (no duplicate ids).
- [ ] **Step 3: Blueprint changes** as listed; compile all Blueprints without errors.
- [ ] **Step 4: Play test (PIE, Level_Endless):** starter ship fires the laser from its mount; `gdt.Hangar.AddMoney 5000`, buy and mount Fighter + Scatter Cannon 1 + Broadside 1, start → three mounts fire their patterns, the level-up offers Scatter/Broadside upgrades but no Missile upgrades; crits show the crit effect. Listen server with 2 players: both ships look right on both machines.
- [ ] **Step 5: Report the proposed commit** `201: Placeholder ships and weapon mounts, equipment data and weapon level-ups` and the deletion list.

---

### Task 9: Documentation

**Files:**
- Modify: `Docs/Architecture.md` — new section "5c. Ships and equipment (target model)" (definitions, catalog, hangar state in `UMetaProgressionSubsystem`, loadout path PC → Server RPC → PlayerState → pawn, weapon mounts); section 4: save slot `metaprogression` contents, runtime row "Ship and loadout of the run → PlayerState"; section 5: no permanent upgrades, `RequiredItemFamily`, weapon effects; section 7: the weapon int and the permanent shop are done; `Equipment/` in the folder table.
- Create: `Docs/Guides/AddingAShip.md`, `Docs/Guides/AddingEquipment.md`; modify `Docs/Guides/AddingAnUpgrade.md` (no permanent fields, families, weapon effects).

- [ ] **Step 1: Write the documentation** as listed; every class name in it matches the code from Tasks 1–8.
- [ ] **Step 2: Report the proposed commit** `201: Document ships, equipment and weapon level-ups`.
