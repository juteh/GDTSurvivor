# Death, Respawn, Cargo Wreck and Payout Implementation Plan (Plan 2 of 3)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Death no longer ends a run: the ship respawns at the base after 3 s with 2 s of blinking invulnerability, its cargo drops as a wreck that anyone can collect again, every death costs 10 % of the payout, and at the end of the run the payout is credited to the hangar money.

**Architecture:** The GameMode (server) owns the death rules: `AShipGameModeBase::HandleShipDeath` counts the death on the `AShipPlayerState`, spawns an `AGDTCargoWreck` with the cargo taken from the player state and schedules `RestartPlayer`. `AShipGameModeBase::FinishRun` ends the run once, computes each player's payout with the pure function `GDTComputeRunPayout` and sends it to the owning client (`ClientShowResults(Payout)`), which credits it through `UMetaProgressionSubsystem::AddMoney`. Invulnerability is a replicated flag on `UShipStatsComponent`; the pawn blinks while it is set. The HUD points to the nearest wreck with a radar arrow, like the existing asteroid/dropzone arrows.

**Tech Stack:** Unreal Engine 5.8 C++, UE Automation Tests (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`), unreal-mcp for Blueprint/asset edits and PIE checks.

**Spec:** `Docs/Specs/HangarAndEquipment.md` (section 2: "Death and respawn", "End of run and payout")

**Depends on:** Plan 1 (`Docs/Plans/2026-12-04-equipment-core.md`) — loadout on the PlayerState, `UShipStatsComponent::SetBaseValues`, `GetCurrentForNewMaximum`, `UMetaProgressionSubsystem::AddMoney`.

## Global Constraints

- Follow `Docs/Architecture.md`: calls down, events up; the GameMode decides (the pawn only reports `OnDeath`); widgets update themselves; no `GetPlayerPawn(0)` / `GetPlayerController(0)`; C++ first, Blueprints only thin.
- New C++ classes use the `GDT` prefix; headers in `Public/<Feature>/`, sources in `Private/<Feature>/`.
- English for code, comments and docs.
- **No git commits, pushes or branches** (user rule). Each task ends by reporting a proposed commit message; the user commits.
- **No file deletion** without the user's confirmation; obsolete assets go on a deletion list.
- Spec values (all configurable, as `EditDefaultsOnly` on `AShipGameModeBase`, tuned in `BP_GameMode_Base`): respawn delay **3 s**, invulnerability **2 s**, payout malus **10 % per death**, stacking, floor **0 %**.
- Health, shield and boost are full after a respawn; level-ups stay (PlayerState).
- Only delivered minerals count; cargo still on the ship at the end is lost.
- Payout = delivered mineral value × (1 − death malus), rounded down, credited via `UMetaProgressionSubsystem::AddMoney`.

## Build and test commands

- Build (editor closed; Live Coding only for body-only `.cpp` changes):
  `"C:/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" GDTSurvivorEditor Win64 Development -Project="C:/projects/gdtsurvivor/gdtsurvivor/GDTSurvivor.uproject" -WaitMutex`
  Expected: `Result: Succeeded`.
- Tests:
  `"C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "C:/projects/gdtsurvivor/gdtsurvivor/GDTSurvivor.uproject" -ExecCmds="Automation RunTests GDTSurvivor.<Filter>;Quit" -unattended -nullrhi -nosplash -nosound -stdout`
  Expected: `Test Completed. Result={Success}` for each test, `**** TEST COMPLETE. EXIT CODE: 0 ****`.
- PIE checks: `Level_Endless`, via unreal-mcp (`StartPIE`, `find_actors`, `get_properties`). Damage in PIE: let an enemy hit the ship, or `ApplyDamage` through a console/cheat if one exists; otherwise ask the user to play the step.

## Review Focus

1. **The run ends while a player waits for the respawn** → no ship appears behind the result board, and the payout is still credited exactly once. PIE check in Task 4.
2. **`FinishRun` is reached twice** (timer end and another path in the same match) → results and payout happen once. Guard + PIE check in Task 4.
3. **A player dies with no cargo** → no (empty) wreck appears, the death still counts. Test in Task 2, PIE check in Task 3.
4. **Two ships touch the same wreck in the same frame** → the cargo is given to one of them only. Guard in Task 3.
5. **A player leaves during the respawn delay** → the timer finds no controller and does nothing (no crash, no orphan ship). Guard in Task 3.

## File Structure

| File | Responsibility |
|---|---|
| `Public/Game/GDTRunPayout.h`, `Private/Game/GDTRunPayout.cpp` | Pure payout formula. |
| `Public/World/GDTCargoWreck.h`, `Private/World/GDTCargoWreck.cpp` | Replicated wreck actor holding dropped cargo; gives it to the first player ship that touches it. |
| `Game/ShipGameModeBase.h/.cpp` | Death rules, respawn timers, `FinishRun`. |
| `Game/ShipPlayerState.h/.cpp` | Death count, take/add carried cargo. |
| `Game/ShipPlayerController.h/.cpp` | `ClientShowResults(Payout)` credits the payout once and remembers it for the board. |
| `Ship/ShipStatsComponent.h/.cpp` | Invulnerability flag; `SetBaseValues` fills only once. |
| `Ship/PlayerSpaceShipPawn.h/.cpp` | `StartSpawnProtection`, blinking, wreck radar arrow. |
| `UI/PlayerHUDWidget.h/.cpp` | Wreck arrow (`WreckArrow`). |
| `UI/GDTResultBoardWidget.h/.cpp` | Deaths and payout lines. |
| `Tests/GDTDeathAndPayoutTest.cpp` | Automation tests of Tasks 1–2. |

---

### Task 1: Invulnerability and a single refill in the stats component

Fixes the deferred Plan 1 minor "SetBaseValues fully heals (even a dead ship) on every server ApplyLoadout" — a respawn creates a new pawn, so a later loadout apply must not heal.

**Files:**
- Modify: `Source/GDTSurvivor/Public/Ship/ShipStatsComponent.h`, `Private/Ship/ShipStatsComponent.cpp`
- Create: `Source/GDTSurvivor/Private/Tests/GDTDeathAndPayoutTest.cpp`

**Interfaces:**
- Consumes: `UShipStatsComponent::SetBaseValues(const FGDTShipBaseValues&)`, `GetCurrentForNewMaximum` (Plan 1).
- Produces:
  - `void UShipStatsComponent::SetInvulnerable(bool bInInvulnerable)` (server), `bool IsInvulnerable() const`.
  - `FOnShipInvulnerabilityChanged OnInvulnerabilityChanged` — `DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipInvulnerabilityChanged, bool, bInvulnerable)`, broadcast on the server and in `OnRep_Invulnerable` on clients.
  - `SetBaseValues` fills health and shield only on its first call; later calls keep the current values (raised maximum adds the increase, lowered one clamps — `GetCurrentForNewMaximum`, which `RecalculateStat` already does).

- [ ] **Step 1: Write the failing tests** in `GDTDeathAndPayoutTest.cpp`. The component is made with `NewObject<UShipStatsComponent>(GetTransientPackage())`, without a world (Step 3 makes the timer code world-safe). `Values`: `MaxHealth = 100`, `MaxShield = 50`.

```cpp
// GDTSurvivor.Ship.Stats.RefillOnlyOnce
Stats->SetBaseValues(Values);                 // 100 / 50
Stats->ApplyIncomingDamage(80.f);             // shield 0, health 70
Stats->SetBaseValues(Values);                 // e.g. ServerSetLoadout arrives late
TestEqual(TEXT("No refill on a second call"), Stats->GetHealth(), 70.f);
TestEqual(TEXT("No shield refill"), Stats->GetShield(), 0.f);

// GDTSurvivor.Ship.Stats.Invulnerable
Stats->SetBaseValues(Values);
Stats->SetInvulnerable(true);
TestFalse(TEXT("No death while invulnerable"), Stats->ApplyIncomingDamage(1000.f));
TestEqual(TEXT("Health untouched"), Stats->GetHealth(), 100.f);
TestEqual(TEXT("Shield untouched"), Stats->GetShield(), 50.f);
Stats->SetInvulnerable(false);
TestTrue(TEXT("Damage counts again"), Stats->ApplyIncomingDamage(1000.f));
```

- [ ] **Step 2: Build and run** `GDTSurvivor.Ship.Stats`.
  Expected: compile errors for `SetInvulnerable` (RED).

- [ ] **Step 3: Implement**
  - `bool bInvulnerable` (`ReplicatedUsing = OnRep_Invulnerable`), `SetInvulnerable`, `IsInvulnerable`, `OnInvulnerabilityChanged`; `ApplyIncomingDamage` returns `false` without changes while invulnerable.
  - `bool bBaseValuesApplied` (not replicated, server): `SetBaseValues` fills health/shield only when it was `false`, then sets it `true`.
  - `StartShieldRecharge` and the death branch return early when `GetWorld()` is null (world-free tests; in game there is always a world).

- [ ] **Step 4: Run** `GDTSurvivor.` (whole suite). Expected: all pass, exit code 0.

- [ ] **Step 5: Report** proposed commit `201: Ship stats: invulnerability flag, refill only on the first base values`.

---

### Task 2: Payout formula and cargo transfer on the player state

**Files:**
- Create: `Source/GDTSurvivor/Public/Game/GDTRunPayout.h`, `Private/Game/GDTRunPayout.cpp`
- Modify: `Public/Game/ShipPlayerState.h`, `Private/Game/ShipPlayerState.cpp`
- Test: `Private/Tests/GDTDeathAndPayoutTest.cpp`

**Interfaces:**
- Produces:
  - `GDTSURVIVOR_API int32 GDTComputeRunPayout(int32 DeliveredValue, int32 Deaths, float MalusPerDeath)` — `floor(DeliveredValue × max(0, 1 − Deaths × MalusPerDeath))`, never negative.
  - `static void AShipPlayerState::AddMineralCounts(TArray<FMineralCount>& Into, const TArray<FMineralCount>& From)` — merges by mineral (moves today's file-local `AddMineralCount` behind it).
  - Server: `TArray<FMineralCount> AShipPlayerState::TakeCarriedMinerals()` (returns and clears, broadcasts `OnMineralsChanged`), `void AddCarriedMinerals(const TArray<FMineralCount>& Minerals)` (merges, broadcasts).
  - Server: `void AShipPlayerState::AddDeath()`; `int32 GetDeaths() const`; `int32 Deaths` replicated (`OnRep_Deaths` → `OnDeathsChanged`, `DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipDeathsChanged, int32, Deaths)`).

- [ ] **Step 1: Write the failing tests**

```cpp
// GDTSurvivor.Run.Payout
TestEqual(TEXT("No deaths"), GDTComputeRunPayout(1000, 0, 0.1f), 1000);
TestEqual(TEXT("One death"), GDTComputeRunPayout(1000, 1, 0.1f), 900);
TestEqual(TEXT("Three deaths stack"), GDTComputeRunPayout(1000, 3, 0.1f), 700);
TestEqual(TEXT("Rounded down"), GDTComputeRunPayout(999, 1, 0.1f), 899);
TestEqual(TEXT("Floor at 0 %"), GDTComputeRunPayout(1000, 10, 0.1f), 0);
TestEqual(TEXT("Never negative"), GDTComputeRunPayout(1000, 12, 0.1f), 0);
TestEqual(TEXT("Nothing delivered"), GDTComputeRunPayout(0, 2, 0.1f), 0);

// GDTSurvivor.Run.MergeMinerals (two transient UMineralDefinition objects A, B)
TArray<FMineralCount> Into = { {A, 2} };
AShipPlayerState::AddMineralCounts(Into, { {A, 3}, {B, 1} });
TestEqual(TEXT("Two kinds"), Into.Num(), 2);
TestEqual(TEXT("A merged"), Into[0].Count, 5);
TestEqual(TEXT("B added"), Into[1].Count, 1);
AShipPlayerState::AddMineralCounts(Into, {});
TestEqual(TEXT("Empty cargo changes nothing"), Into.Num(), 2);
```

(Build `FMineralCount` entries field by field if it has no aggregate constructor.)

- [ ] **Step 2: Build.** Expected: compile errors for the missing functions (RED).
- [ ] **Step 3: Implement** the formula and the player state functions above; `CollectMineral` and `DeliverMinerals` use `AddMineralCounts`.
- [ ] **Step 4: Run** `GDTSurvivor.` Expected: all pass.
- [ ] **Step 5: Report** proposed commit `201: Run payout formula, death count and cargo transfer on the player state`.

---

### Task 3: Death rules: cargo wreck and respawn

**Files:**
- Create: `Source/GDTSurvivor/Public/World/GDTCargoWreck.h`, `Private/World/GDTCargoWreck.cpp`
- Modify: `Public/Game/ShipGameModeBase.h`, `Private/Game/ShipGameModeBase.cpp`
- Asset: new `BP_CargoWreck` (`Content/GDTSurvivor/Core/Wreck/`, parent `AGDTCargoWreck`, mesh `SM_Wreck_Stern` with `MI_Wreck_*`); `BP_GameMode_Base` (wreck class, delete the old death chain)

**Interfaces:**
- Consumes: Task 2 `AddDeath`, `TakeCarriedMinerals`, `AddCarriedMinerals`.
- Produces:
  - `AGDTCargoWreck` (replicated actor, tag `wreck`): `void SetCargo(const TArray<FMineralCount>& InCargo)` (server, before `FinishSpawning`), `const TArray<FMineralCount>& GetCargo() const`. Root `USphereComponent` (radius 150, overlaps `PhysicsBody` — the player ship's channel), `UStaticMeshComponent` (no collision). On overlap with an `APlayerSpaceShipPawn` on the server: `bCollected` guard → that ship's `AShipPlayerState::AddCarriedMinerals(Cargo)` → `Destroy()`.
  - `AShipGameModeBase`: `EditDefaultsOnly` `TSubclassOf<AGDTCargoWreck> CargoWreckClass`, `float RespawnDelay = 3.f`, `float RespawnInvulnerability = 2.f`, `float PayoutMalusPerDeath = 0.1f` (ClampMin 0).
  - `HandleShipDeath` (server, inside the killing hit): `AddDeath`; if `TakeCarriedMinerals()` is not empty, spawn `CargoWreckClass` at the ship location (Z of the ship, yaw random) with that cargo; start a respawn timer for the controller (`TWeakObjectPtr<AController>`, one `FTimerHandle` per controller in `TMap<TWeakObjectPtr<AController>, FTimerHandle> RespawnTimers`).
  - Respawn timer: if the controller is gone or `bRunEnded` → nothing; else `RestartPlayer(Controller)` (the PlayerStart in `Level_Endless` is the base). Spawn protection is added in Task 5.
  - `bool bRunEnded` (private, set by `FinishRun` in Task 4; declared here so the timer can check it).
  - `OnPlayerShipDestroyed` (BlueprintImplementableEvent) is **removed**: delete its event node chain in `BP_GameMode_Base` (`EventOnPlayerShipDestroyed` → `OnLoseConditionMet`, `UnregisterPlayer`, `CheckWinCondition`) **before** removing it from C++; delete the now unused `OnLoseConditionMet` event. `UnregisterPlayer` stays (logout uses it).

- [ ] **Step 1: Blueprint first** — via unreal-mcp `find_nodes`/`delete_node` remove the `EventOnPlayerShipDestroyed` chain and `OnLoseConditionMet` from `BP_GameMode_Base`, compile (check `LogBlueprint`), save.
  Expected: compiles without errors; `read_graph_dsl` no longer shows either event.
- [ ] **Step 2: Implement** `AGDTCargoWreck` and the GameMode changes above; build.
  Expected: `Result: Succeeded`.
- [ ] **Step 3: Create `BP_CargoWreck`** (parent `AGDTCargoWreck`, mesh `SM_Wreck_Stern`, materials `MI_Wreck_Hull/Accent/Glow`) and set `CargoWreckClass` on `BP_GameMode_Base`; compile and save both.
- [ ] **Step 4: PIE check** in `Level_Endless`, single player:
  1. Collect at least one mineral, let the ship die → within 1 s a `BP_CargoWreck_C` exists at the death position with the cargo (`get_properties` on it), the player state has `Deaths = 1` and no carried minerals; no result board.
  2. After 3 s a new `BP_PlayerSpaceShipPawn_C` exists at the PlayerStart (base), possessed, full health/shield/boost, same mesh and mounts, level-up stacks unchanged.
  3. Fly into the wreck → the wreck is gone, the cargo is carried again.
  4. Die with no cargo → no new wreck, `Deaths = 2`.
  If the ship cannot be killed through tools, ask the user to play steps 1–4 and report.
- [ ] **Step 5: Run** `GDTSurvivor.` Expected: all pass. **Report** proposed commit `201: Death drops a cargo wreck and respawns the ship at the base`.

---

### Task 4: End of run: FinishRun and payout

**Files:**
- Modify: `Game/ShipGameModeBase.h/.cpp`, `Game/ShipPlayerController.h/.cpp`, `UI/GDTResultBoardWidget.h/.cpp`
- Asset: `BP_GameMode_Base` (`TimerFinished` / `InCaseOfLoose` call `FinishRun`), `WBP_ResultBoard` (two text lines)

**Interfaces:**
- Consumes: Task 2 `GDTComputeRunPayout`, `GetDeaths`, `GetDeliveredMineralValue`; Task 3 `bRunEnded`, `RespawnTimers`, `PayoutMalusPerDeath`.
- Produces:
  - `UFUNCTION(BlueprintCallable) void AShipGameModeBase::FinishRun()` (server): returns at once if `bRunEnded`; sets it, clears all respawn timers, and for every `AShipPlayerController` calls `ClientShowResults(Payout, MalusPercent)` with `Payout = GDTComputeRunPayout(PlayerState->GetDeliveredMineralValue(), PlayerState->GetDeaths(), PayoutMalusPerDeath)` and `MalusPercent = FMath::RoundToInt(FMath::Min(1.f, Deaths × PayoutMalusPerDeath) × 100)`.
  - `AShipPlayerController::ClientShowResults(int32 Payout, int32 MalusPercent)` (Client RPC, replaces the parameterless one): on the first call only (`bRunPaidOut`), `UMetaProgressionSubsystem::AddMoney(Payout)`; stores both; then shows the board as today. `int32 GetRunPayout() const`, `int32 GetRunMalusPercent() const`.
  - `AShipPlayerController::ShowResultsForAllPlayers` is removed (its BP callers switch to `FinishRun`).
  - `UGDTResultBoardWidget`: `BindWidgetOptional` `DeathsText` (format `"{0} deaths: −{1} %"`, hidden when 0 deaths) and `PayoutText` (format `"Payout {0} CR"`), read from the owning `AShipPlayerController` (`GetRunPayout`, `GetRunMalusPercent`) and `AShipPlayerState::GetDeaths()`.

- [ ] **Step 1: Blueprint first** — in `BP_GameMode_Base`, replace the two `ShowResultsForAllPlayers` calls (`TimerFinished`, `InCaseOfLoose`) with `FinishRun`; compile, save. (Before the C++ change the node does not exist: do the C++ part of Step 2 first if needed, then this step, then remove `ShowResultsForAllPlayers`.)
- [ ] **Step 2: Implement** the interfaces above; build; add `DeathsText`/`PayoutText` (CommonTextBlock, same style as `TotalText`) to `WBP_ResultBoard` under the total via UMGToolSet; compile, save.
- [ ] **Step 3: PIE check** (single player; shorten the match timer in `BP_ObjectiveHandler` for the test and restore it after):
  1. Deliver minerals worth V, die once, let the timer end → board shows V, "1 deaths: −10 %", payout floor(0.9 V); `gdt.Hangar.Dump`/money read from the subsystem shows +floor(0.9 V) exactly once.
  2. Die so the run ends during the 3 s respawn delay → no ship appears after the board is shown; money credited once.
- [ ] **Step 4: Run** `GDTSurvivor.` Expected: all pass. **Report** proposed commit `201: Run ends with a payout into the hangar money`.

---

### Task 5: Spawn protection and the wreck marker

**Files:**
- Modify: `Ship/PlayerSpaceShipPawn.h/.cpp`, `Game/ShipGameModeBase.cpp`, `UI/PlayerHUDWidget.h/.cpp`
- Asset: `WBP_HUD` (a `WreckArrow` image next to the existing radar arrows, texture `T_CompassArrow`, tinted like the cargo glow)

**Interfaces:**
- Consumes: Task 1 `SetInvulnerable`, `OnInvulnerabilityChanged`; Task 3 wreck tag `wreck`.
- Produces:
  - `void APlayerSpaceShipPawn::StartSpawnProtection(float Seconds)` (server): `ShipStats->SetInvulnerable(true)`, timer clears it after `Seconds`. The GameMode respawn timer (Task 3) calls it right after `RestartPlayer` with `RespawnInvulnerability`; the first spawn of a run gets none.
  - Blinking on every machine while invulnerable: the pawn listens to `OnInvulnerabilityChanged`; a looping timer (`BlinkInterval = 0.1f`, EditDefaultsOnly) toggles `SpaceshipMesh` and every weapon mount visibility; visible again when it ends.
  - `void APlayerSpaceShipPawn::UpdateWreckArrow(UWidget* WreckArrow) const`: hidden when no actor with tag `wreck` exists; else placed with `PlaceRadarArrow(…, GetRadarScreenDirection(nearest wreck))` (no distance limit — wrecks stay all run).
  - `UPlayerHUDWidget`: `BindWidgetOptional UWidget* WreckArrow`; `NativeTick` calls the current ship's `UpdateWreckArrow`.

- [ ] **Step 1: Implement**, build, add `WreckArrow` to `WBP_HUD` (variable, inside the radar ring like the dropzone arrow), compile, save.
- [ ] **Step 2: PIE check:** after a respawn the ship blinks for 2 s and takes no damage from enemy shots or rams during that time; after a death with cargo the HUD arrow points at the wreck and disappears once it is collected.
- [ ] **Step 3: Run** `GDTSurvivor.` Expected: all pass. **Report** proposed commit `201: Spawn protection with blinking, HUD arrow to the nearest cargo wreck`.

---

### Task 6: Documentation

**Files:**
- Modify: `Docs/Architecture.md` — section 2 GameMode row (death rules, `FinishRun`); section 4 runtime table: "Deaths of the run → PlayerState", "Respawn timers → GameMode", "Payout of the run → computed by the GameMode, credited by the owning PlayerController into `UMetaProgressionSubsystem`"; section 5c: death/respawn/wreck/payout paragraph; section 7: mark "The pawn decided the defeat" updated (death no longer ends the run), add `AGDTCargoWreck` to the `World/` row.
- Modify: `Docs/Specs/HangarAndEquipment.md` only if an implementation ruling changed a spec value (record it there).

- [ ] **Step 1: Write the documentation**; every class name matches the code from Tasks 1–5.
- [ ] **Step 2: Report** proposed commit `201: Document death, respawn, cargo wreck and payout`.
