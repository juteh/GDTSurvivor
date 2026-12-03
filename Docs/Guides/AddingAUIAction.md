# Menu Buttons and UI Actions

How menu buttons get their behaviour, and how to add a new kind of action. Background:
[Architecture.md, section 2 (Menus)](../Architecture.md#menus-and-ui-actions) and `Source/GDTSurvivor/Public/UI/`.

A menu button (`WBP_ButtonBase`, C++ parent `UGDTButton`) has no click logic in any graph. Each button instance
carries a **Click Action** and optionally an **Enabled Condition**, both picked from a dropdown in the widget
designer. The action runs through the menu that contains the button (`UGDTMenuWidget`).

---

## A – Give a button an existing action (no code)

1. Open the menu (e.g. `WBP_MainMenu`), select the button in the hierarchy.
2. Details → section *Action*:

   | Field | What to enter |
   |---|---|
   | **Click Action** | One of the actions below, then its fields. |
   | **Play Close Animation** (inside the action) | On: the menu plays its open animation backwards first and runs the action after its **Close Delay**. |
   | **Enabled Condition** | Empty = always enabled. `Has Run` = only while a run is saved. |

3. Compile and save. Do **not** add an `OnClicked` event for that button in the graph.

| Action | Does | Fields |
|---|---|---|
| **Open Level** | Opens a map. | Level, Game Input Only (for maps you fly in) |
| **Show Menu** | Pushes a menu onto the current screen's stack (settings, manual). | Menu Class, Layer (Menu / Overlay) |
| **Switch Screen** | Replaces the whole screen (e.g. ship menu → upgrade shop). | Screen Class |
| **Close Menu** | Closes the menu, the one below it comes back. | – |
| **Quit Game** | Quits. | – |
| **New Game** | Starts a run and opens Start Level; if a run is saved, the screen asks first (`ShowNewGameWarning`). | Start Level |

## B – Set up a new menu

1. Parent class of the menu: `UGDTMenuWidget` (or a C++ child of it if the menu shows data).
2. Class Defaults, section *Menu*:

   | Field | What to enter |
   |---|---|
   | **Open Animation Name** | Name of a widget animation, played when the menu opens. |
   | **Close Animation Speed**, **Close Delay** | Used by actions with *Play Close Animation*. |
   | **Start Focus Widget Name** | Button that gets keyboard/gamepad focus. If it is disabled, the first enabled button gets it. |

3. A whole screen (holding stacks) uses `UGDTMenuRootWidget` as parent: name its stacks `MenuStack` and
   `WarningStack` (or change the names in Class Defaults) and set **Initial Menu**.

## C – Add a new kind of action (C++)

1. Add a subclass of `UGDTUIAction` to `Source/GDTSurvivor/Public/UI/Actions/GDTUIActions.h` with
   `UCLASS(DisplayName = "…")`, its settings as `UPROPERTY(EditAnywhere, Category = "Action")`, and override
   `Execute(UGDTMenuWidget& Menu)` in `GDTUIActions.cpp`.
2. Keep game rules out of the action: it calls the owner of the value (a subsystem, the player controller).
3. Full build (new class: close the editor, build, restart). The action now shows up in every button's dropdown.

A new **condition** works the same way: subclass `UGDTUICondition` in `GDTUICondition.h` and override `IsMet`.
