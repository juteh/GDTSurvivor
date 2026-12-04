# Design: Hangar screen (Plan 3)

Status: draft for approval (2026-12-04). Builder check done; its questions are answered below. Builds on [HangarAndEquipment.md](HangarAndEquipment.md); where the two
differ, this document wins (the spec's "slot cards around the ship with lines to the hardpoints" is dropped).

## Intent

The player needs a screen to spend the run payout: buy ships and items, put items into the active ship's slots,
choose the ship for the next run. All rules already exist and are tested (`UMetaProgressionSubsystem` wrapping
`FGDTHangarState`); today they are only reachable through the console (`gdt.Hangar.*`). The old upgrade shop
(`WBP_UpgradeSelection`) has no data any more, which is what the player currently sees behind "Upgrades".

The user wants it **simple for a start**: three lists, nothing fancy. Looking good comes later.

## Goals

- One screen, three lists (user's layout):
  - **left, vertical: Shop**, everything that can be bought (items).
  - **right, vertical: Equipped**, the slots of the shown ship and what is in them.
  - **bottom, horizontal: Storage**, owned items that are not mounted, with their count.
- **Ship selector** above the right list: `◀ Allrounder ▶` pages through all ships of the catalog (user's choice B).
- Works with mouse, keyboard and controller through the same focus highlight as every other menu; the focused
  entry's description shows at the bottom.

## Non-goals

- No 3D ship preview changes, no lines to hardpoints, no visible weapons (ships use the Blueprint mesh for now).
- No stat comparison ("+10 shield vs. current"), no filters or sorting, no tabs.
- No new hangar rules. Everything goes through the existing `UMetaProgressionSubsystem` calls.
- No selling of ships (`SellShip` exists, but the user wants it simple for a start; follow-up). *Builder's call.*

## Anti-goals

- Hangar rules in the widget (prices, "can I sell this", slot checks): the widget only asks the subsystem.
- Lists placed by hand in the designer: entries are created from data at runtime.
- A screen that can't be finished with a controller.

## Layout

```
┌──────────────────────────────────────────────────────────────────┐
│ HANGAR                                          Credits  ◆ 1 240 │
│ ┌ SHOP ──────────────┐                  ┌ ◀  ALLROUNDER  ▶ ─────┐ │
│ │ [i] Laser L2  ◆ 400│                  │ (owned / ◆ 1500 Buy)  │ │
│ │ [i] Scatter L1 ◆350│   ship of the    │ Primary 1:  Laser L1  │ │
│ │ [i] Shield L2 ◆ 400│   Ship_Menu      │ Primary 2:  –         │ │
│ │ [i] Magnet    ◆ 300│   scene          │ Secondary:  –         │ │
│ │ …  (scrolls)       │                  │ Shield:     Shield L1 │ │
│ └────────────────────┘                  │ Armor / Engine / Mod… │ │
│                                         └───────────────────────┘ │
│ ┌ STORAGE ─────────────────────────────────────────────────────┐ │
│ │ [Laser L1 ×2] [Missile L1] [Armor L1] …   (scrolls sideways) │ │
│ └──────────────────────────────────────────────────────────────┘ │
│ <description of the focused entry>                  [A] Select [X] Sell [B] Back │
└──────────────────────────────────────────────────────────────────┘
```

## Behaviour

| Where | Action (Select = click / A / Enter) | Result |
|---|---|---|
| Shop entry | Select | `BuyItem` → item appears in Storage, credits go down. Entries the player cannot afford are shown dimmed and do nothing. |
| Storage entry | Select | Mount into the shown ship: first **empty** slot of the item's slot type; if all of them are full, the **first** slot of that type is swapped (its item goes back to Storage). Only if the shown ship is owned. |
| Storage entry | Sell (right click / X) | `SellItem` (refund from settings). Not sellable (starter copies, see `GetSellableCount`) → nothing happens, the description says why. |
| Equipped slot (filled) | Select | `UnmountItem` → item back to Storage. |
| Equipped slot (empty) | Select | Nothing (the description says which item types fit). |
| Ship selector ◀ ▶ | Left / Right (keys, D-pad, arrow buttons) | Shows the previous / next ship of the catalog. An **owned** ship becomes the active ship (`SetActiveShip`) right away. |
| Ship selector, not owned | Select on the "Buy ◆ price" line | `BuyShip`, then it becomes active. Not affordable → dimmed. Its slots are listed, but empty and not selectable. |
| Anywhere | Back (Esc / B) | Closes the hangar, back to the ship menu. |

- After every change the subsystem broadcasts `OnMetaProgressionChanged`; the widget then refreshes all three
  lists and the credits (rule 3 of the architecture: widgets update themselves). The focus stays on the same list
  and, if possible, the same index.
- Every entry shows icon, name and the level ("L2"); Shop entries show the price, Storage entries the count (×2).
- Descriptions: item `Description`, plus a line for the state ("Not enough credits", "Starter item: cannot be
  sold", "Fits: Primary weapon").

## Ship menu changes

- The "Upgrades" button of `WBP_SpaceshipMenu` becomes **Hangar** and opens the new screen (same Show Menu action,
  new widget class).
- "Launch" stays in the ship menu. Its enabled condition becomes a new `UGDTUICondition` "can launch" = the
  current *Has Run* **and** `CanStartRun` (no weapon mounted → dimmed). The condition is checked again when the
  ship menu becomes active again (back from the hangar), not only in `NativeConstruct`. A dimmed Launch needs no
  focusable "why" state; the hangar's Equipped list already shows the empty weapon slots. *Builder's call.*
- The old `WBP_UpgradeSelection` / `UUpgradeSelectionWidget` are no longer reachable. Removing them is listed for
  the user, not done by the builder.

## Approaches considered

1. **C++ widget, rows created at runtime** (one `UGDTButton`-based row widget per entry, like the level-up cards).
   Matches every other list in the project; trivial focus handling. Not chosen.
2. **CommonUI `UCommonListView`** with UObject entry items and an entry widget (`IUserObjectListEntry`).
   Virtualized and built for long lists; new pattern in the project, focus across three lists needs care.
   **Chosen by the user.**
3. Blueprint only. Breaks "C++ first" and is hard to test. Dropped.

## How (decided)

- **List views:** three `UCommonListView`s (`ShopList`, `EquippedList` vertical, `StorageList` horizontal) bound
  in a C++ parent `UGDTHangarWidget : UGDTMenuWidget`, Blueprint `WBP_Hangar`.
- **Entry data:** one small UObject per row, `UGDTHangarEntry` (kind: Shop item / Storage item / Slot; item
  definition, slot index, count, price, affordable/sellable flags, display texts). The widget builds the entry
  arrays from the subsystem and catalog; the entry widget (`UGDTHangarEntryWidget`, `IUserObjectListEntry`,
  Blueprint `WBP_HangarEntry`) only shows them.
- **What the widget may decide:** which slot an item goes into (first empty, else first of its type) is a pure
  function, testable without UI, next to the other hangar rules (e.g. `FGDTHangarState::FindSlotForItem`).
- **Look:** existing menu style (Orbitron, `Style_ButtonBase`, focus frame, description line). Drafted first as a
  mockup in `Tools/UIMockups` (screen `hangar`, design `hangar-improved`), shown to the user before building in UMG.

## Left to the builder

- Exact entry-widget layout, spacing and sizes (follow the mockup and the existing menu style).
- How focus moves between the three lists and the selector (Left/Right between columns, Down from the right list
  to Storage is a reasonable default), as long as every element is reachable with a controller.
- The CommonUI details: entry spacing, scroll behaviour, how selection is routed (`OnItemClicked` /
  `OnItemSelectionChanged`).

## Order of work

1. Mockup in `Tools/UIMockups` (screen `hangar`, design `hangar-improved`), shown to the user. **Stop for the
   user's OK on the look.**
2. C++: `FindSlotForItem` (only picks the slot index; `MountItem` already swaps), entry building, tests.
3. UMG: `WBP_Hangar`, `WBP_HangarEntry`, ship-menu button and Launch condition.

## Testing

- Automation tests for the pure parts: building the entry lists from a hangar state (counts, affordable,
  sellable, slot texts), `FindSlotForItem`.
- A flow test opening `Ship_Menu` → hangar is optional; the user checks the look and controller navigation in play.
