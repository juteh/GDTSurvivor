// Hangar (WBP_SpaceshipMenu, UGDTSpaceshipMenuWidget) on Ship_Menu, after Continue. Today: "Pilot: XXXX",
// Start, Upgrades, Back.
GDTMockups.screen({
	id: "spaceship-menu",
	name: "Hangar (ship menu)",
	html: `
		<div class="screen">
			<img class="scene" src="assets/main-menu-ship.png" alt="">
			<div class="backdrop"></div>
			<div class="menu">
				<div class="kicker">Hangar</div>
				<h1 class="title">NOVA</h1>
				<div class="underline"></div>
				<div class="stats card">
					<div><em>Credits</em><span class="money">◆ 1 240</span></div>
					<div><em>Upgrades</em><span>7 / 60</span></div>
					<div><em>Best run</em><span>12:47</span></div>
				</div>
				<button class="btn focused" data-desc="Fly out. Collect minerals and bring them back to the base.">Launch</button>
				<button class="btn" data-desc="Spend credits on permanent upgrades for your ship.">Upgrades</button>
				<nav class="extras">
					<button class="chip" data-desc="Back to the main menu.">Main menu</button>
				</nav>
			</div>
			<div class="description"></div>
			<div class="footer">${GDTMockups.hintsWith(GDTMockups.backHint())}</div>
		</div>`,
	structure: `WBP_SpaceshipMenu (UGDTSpaceshipMenuWidget)
└ CanvasPanel
  ├ Image left shade                               .backdrop   (the ship is the 3D scene of Ship_Menu)
  └ VerticalBox left                               .menu
    ├ kicker "HANGAR" / TextBlock pilot name (RunState) / accent line     replaces "Pilot: XXXX"
    ├ Border card: 3 × (label + value)             .stats  credits + upgrade levels (MetaProgression),
    │                                                       best run optional (Highscore subsystem, later)
    ├ 2 × WBP_ButtonBase: Launch = Open Level Level_Endless, Upgrades = Show Menu shop
    └ extras: Main menu chip (Open Level Main_Menu)
  DescriptionText, hints`,
});
