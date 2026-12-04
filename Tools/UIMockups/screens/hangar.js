// Hangar (WBP_Hangar, UGDTHangarWidget) from the ship menu's "Hangar" button. Replaces the upgrade shop.
// Spec: Docs/Specs/2026-12-04-hangar-ui-design.md. Three lists: Shop (left), Equipped + ship selector (right),
// Storage (bottom).
(function () {
	const shop = (icon, name, level, price, desc, opts = {}) =>
		`<button class="entry shop${opts.focused ? " focused" : ""}${opts.poor ? " poor" : ""}" data-desc="${desc}${opts.poor ? " Not enough credits." : ""}">
			<span class="e-icon">${icon}</span><span class="e-name">${name}</span>
			<span class="e-level">${level ? "L" + level : ""}</span><span class="e-info">◆ ${price}</span>
		</button>`;
	const slot = (label, item, desc) =>
		`<button class="entry slot${item ? "" : " empty"}" data-desc="${desc}">
			<span class="e-label">${label}</span><span class="e-name">${item || "—"}</span>
		</button>`;
	const tile = (icon, name, level, count, desc) =>
		`<button class="tile" data-desc="${desc}">
			<span class="e-icon">${icon}</span><span class="e-name">${name}</span>
			<span class="e-level">L${level}</span>${count > 1 ? `<span class="e-count">×${count}</span>` : ""}
		</button>`;

	GDTMockups.screen({
		id: "hangar",
		name: "Hangar",
		html: `
			<div class="screen">
				<img class="scene" src="assets/main-menu-ship.png" alt="">
				<div class="backdrop"></div>
				<div class="head">
					<div class="kicker">Ship menu</div>
					<h1 class="title">Hangar</h1>
					<div class="wallet">Credits <span class="money">◆ 1 240</span></div>
				</div>
				<section class="column shop-list">
					<h2>Shop</h2>
					${shop("L", "Laser", 2, 400, "Fast straight shots. Select to buy.", { focused: true })}
					${shop("L", "Laser", 3, 1200, "Fast straight shots.", { poor: true })}
					${shop("S", "Scatter cannon", 1, 350, "Three shots in a fan. Select to buy.")}
					${shop("B", "Broadside", 1, 350, "Shoots 90° left and right. Select to buy.")}
					${shop("M", "Homing missile", 1, 500, "Secondary weapon: seeks the nearest enemy. Select to buy.")}
					${shop("◈", "Shield", 2, 400, "+25 max shield. Select to buy.")}
					${shop("▣", "Armor", 1, 300, "+25 max hull. Select to buy.")}
					${shop("»", "Engine", 1, 300, "More thrust and boost. Select to buy.")}
					${shop("⊕", "Magnet", 0, 300, "Module: picks up minerals from further away. Select to buy.")}
				</section>
				<section class="column equipped-list">
					<div class="ship-selector">
						<button class="arrow" data-desc="Previous ship.">◀</button>
						<span class="ship-name">Allrounder</span>
						<button class="arrow" data-desc="Next ship.">▶</button>
					</div>
					<button class="buy-ship" data-desc="Shown only for ships you don't own yet. Select to buy and fly it.">Buy Fighter ◆ 1 500</button>
					${slot("Primary weapon 1", "Laser L1", "Select to take the Laser off the ship.")}
					${slot("Primary weapon 2", "", "Empty. Fits: Primary weapon.")}
					${slot("Secondary weapon", "", "Empty. Fits: Secondary weapon.")}
					${slot("Shield", "Shield L1", "Select to take the Shield off the ship.")}
					${slot("Armor", "", "Empty. Fits: Armor.")}
					${slot("Engine", "", "Empty. Fits: Engine.")}
					${slot("Module", "", "Empty. Fits: Module.")}
				</section>
				<section class="storage">
					<h2>Storage</h2>
					<div class="tiles">
						${tile("L", "Laser", 1, 2, "Select to mount it on the ship. X / right click: sell for ◆ 100.")}
						${tile("M", "Homing missile", 1, 1, "Select to mount it on the ship. X / right click: sell for ◆ 500.")}
						${tile("▣", "Armor", 1, 1, "Select to mount it on the ship. X / right click: sell for ◆ 300.")}
						${tile("»", "Engine", 2, 1, "Select to mount it on the ship. X / right click: sell for ◆ 800.")}
					</div>
				</section>
				<div class="description"></div>
				<div class="footer">
					<span class="hint">${GDTMockups.key("Enter")}${GDTMockups.pad("A")} Select</span>
					<span class="hint">${GDTMockups.key("X")}${GDTMockups.pad("X")} Sell</span>
					<span class="hint">${GDTMockups.key("Q")}${GDTMockups.key("E")}${GDTMockups.pad("LB")}${GDTMockups.pad("RB")} Ship</span>
					<span class="hint">${GDTMockups.key("Esc")}${GDTMockups.pad("B")} Back</span>
				</div>
			</div>`,
		structure: `WBP_Hangar (UGDTHangarWidget)
└ CanvasPanel
  ├ Image shade over the Ship_Menu scene        .backdrop
  ├ VerticalBox head: kicker, title, MoneyText   .head / .wallet
  ├ VerticalBox left: TextBlock "SHOP" + UCommonListView ShopList (vertical)        .shop-list
  ├ VerticalBox right                                                                 .equipped-list
  │  ├ HorizontalBox: UGDTButton PreviousShipButton, TextBlock ShipNameText, UGDTButton NextShipButton
  │  ├ UGDTButton BuyShipButton (+ BuyShipText), collapsed for owned ships
  │  └ UCommonListView EquippedList (vertical)
  ├ VerticalBox bottom: TextBlock "STORAGE" + UCommonListView StorageList (horizontal)   .storage
  ├ DescriptionText
  └ hints (Select, Sell, Ship ◀▶, Back)
WBP_HangarEntry (UGDTHangarEntryWidget), EntryWidgetClass of all three lists
  Border (focus frame) → HorizontalBox: Image Icon, TextBlock NameText, TextBlock LevelText, TextBlock InfoText
  (price / ×count / slot label), DimOverlay (not affordable / not selectable)`,
	});
})();
