// Pause menu (WBP_PauseMenu) over the running game. AShipPlayerController opens it on IA_Pause and pauses the game;
// the game stays visible behind it. The .game layer stands in for the level and the HUD (not part of the widget).
(function () {
	const { key, pad } = GDTMockups;

	// A quick stand-in for the game: stars, the ship in the middle, a few HUD pieces at the edges.
	const game = `
		<div class="game">
			<div class="stars"></div>
			<img class="ship" src="assets/main-menu-ship.png" alt="">
			<div class="hud-bars"><i class="hp"></i><i class="sh"></i></div>
			<div class="hud-timer">12:47</div>
			<div class="hud-objective">Deliver minerals · 34 / 50</div>
		</div>`;

	GDTMockups.screen({
		id: "pause-menu",
		name: "Pause menu",
		html: `
			<div class="screen">
				${game}
				<div class="blur"></div>
				<div class="backdrop"></div>
				<div class="menu">
					<div class="kicker">GDT</div>
					<h1 class="title">PAUSED</h1>
					<div class="underline"></div>
					<button class="btn focused" data-desc="Back into the fight.">Resume</button>
					<button class="btn" data-desc="Start this run again from the base. Progress of this run is lost.">Restart</button>
					<button class="btn" data-desc="Graphics and sound.">Settings</button>
					<nav class="extras">
						<button class="chip" data-desc="Controls and how to play.">Manual</button>
						<button class="chip quit" data-desc="Leave the run. Money earned so far is kept.">Main menu</button>
					</nav>
				</div>
				<div class="description"></div>
				<div class="footer">
					<span class="hint">${key("Arrow_Up")}${key("Arrow_Down")}${pad("Dpad")} Navigate</span>
					<span class="hint">${key("Enter")}${pad("A")} Select</span>
					<span class="hint">${key("Esc")}${pad("Menu")} Resume</span>
				</div>
			</div>`,
		structure: `WBP_PauseMenu (UGDTMenuWidget)
└ CanvasPanel
  ├ BackgroundBlur (whole screen, keeps the paused game visible)   .blur
  ├ Image (left shade gradient, as main menu / settings)          .backdrop
  ├ VerticalBox left                                              .menu
  │ ├ TextBlock "GDT" / "PAUSED" / accent line                     .kicker .title .underline
  │ ├ 3 × WBP_ButtonBase (Style_Menu_Button)                       .btn   Resume = Close Menu action,
  │ │                                                                     Restart = Open Level Level_Endless,
  │ │                                                                     Settings = Show Menu WBP_Settings
  │ └ HorizontalBox extras                                         .extras 2 × WBP_ButtonBase (Style_Menu_Chip / ChipQuit)
  │                                                                       Manual = Show Menu WBP_Manual,
  │                                                                       Main menu = Open Level Main_Menu
  ├ TextBlock DescriptionText                                     .description
  └ HorizontalBox hints                                           .footer
Click logic leaves the graph: the buttons get UI actions; closing unpauses through the player controller.`,
	});
})();
