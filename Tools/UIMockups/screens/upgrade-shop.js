// Upgrade shop (WBP_UpgradeSelection, UUpgradeSelectionWidget) from the hangar. Today: six fixed rows
// "Buy | Firerate 0/10 Cost: 100", "Money: 1000", Reset Upgrades, Back.
(function () {
	const row = (name, level, max, cost, desc, opts = {}) =>
		`<button class="up${opts.focused ? " focused" : ""}${opts.poor ? " poor" : ""}${level === max ? " maxed" : ""}" data-desc="${desc}">
			<span class="up-icon">${name[0]}</span>
			<span class="up-name">${name}</span>
			<span class="up-pips">${Array.from({ length: max }, (_, i) => `<i class="${i < level ? "on" : ""}"></i>`).join("")}</span>
			<span class="up-cost">${level === max ? "MAX" : `◆ ${cost}`}</span>
		</button>`;

	GDTMockups.screen({
		id: "upgrade-shop",
		name: "Upgrade shop",
		html: `
			<div class="screen">
				<img class="scene" src="assets/main-menu-ship.png" alt="">
				<div class="backdrop"></div>
				<div class="menu">
					<div class="kicker">Hangar</div>
					<h1 class="title">Upgrades</h1>
					<div class="underline"></div>
					<div class="wallet">Credits <span class="money">◆ 1 240</span></div>
					${row("Fire rate", 3, 10, 150, "+5 % shots per second per level.", { focused: true })}
					${row("Hull", 5, 10, 220, "+10 max health per level.")}
					${row("Shield", 2, 10, 120, "+10 max shield per level.")}
					${row("Shield recharge", 0, 10, 100, "Shield comes back faster.")}
					${row("Damage", 10, 10, 0, "Every shot hits harder.")}
					${row("Magnet", 1, 10, 1800, "Pick up minerals from further away.", { poor: true })}
					<nav class="extras">
						<button class="chip" data-desc="Back to the hangar.">Back</button>
						<button class="chip quit" data-desc="Sell all upgrades and get the credits back.">Reset upgrades</button>
					</nav>
				</div>
				<div class="description"></div>
				<div class="footer">${GDTMockups.hintsWith(GDTMockups.backHint())}</div>
			</div>`,
		structure: `WBP_UpgradeSelection (UUpgradeSelectionWidget)
└ CanvasPanel
  ├ Image left shade                         .backdrop
  └ VerticalBox left                         .menu
    ├ kicker / title / accent line
    ├ HorizontalBox wallet: label + money (MetaProgression)       .wallet
    ├ VerticalBox UpgradeList, filled at runtime from DA_UpgradeCatalog:
    │   one WBP_ShopUpgradeRow (UGDTButton) per upgrade             .up
    │     icon (definition icon), name, level pips (SegmentedBar / Images), cost or MAX;
    │     click = buy; disabled look when too expensive (.poor) or maxed
    └ extras: Back chip, Reset upgrades chip (danger)
  DescriptionText = the upgrade's description, hints
Replaces the six fixed rows in the designer (open item in Architecture.md).`,
	});
})();
