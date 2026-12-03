// Main menu (WBP_MainMenu) over the menu level: title with an underline, the list of menu buttons, and the 3D scene
// behind it (the ship, taken from a screenshot of the game; it is the level, not part of the widget).
GDTMockups.screen({
	id: "main-menu",
	name: "Main menu",
	html: `
		<div class="screen">
			<img class="scene" src="assets/main-menu-ship.png" alt="">
			<div class="backdrop"></div>
			<div class="menu">
				<h1 class="title">GDT Survivor</h1>
				<div class="underline"></div>
				<nav class="buttons">
					<button class="btn primary">New Game</button>
					<button class="btn primary focused">Continue</button>
					<button class="btn">Start Multiplayer</button>
					<button class="btn">Highscore</button>
					<button class="btn">Settings</button>
					<button class="btn secondary">Manual</button>
					<button class="btn secondary">Credits</button>
					<button class="btn quit">Quit</button>
				</nav>
			</div>
			<div class="footer">
				${GDTMockups.hints}
				<span class="version">v0.4 · Early Access</span>
			</div>
		</div>`,
	structure: `WBP_MainMenu (UGDTMenuWidget)
└ CanvasPanel
  ├ Image / Border (gradient, frames)     .backdrop   (the ship .scene is the 3D level, not the widget)
  ├ CanvasPanel_LEFT                      .menu
  │ ├ TextBlock (title)                   .title
  │ ├ Image (underline)                   .underline
  │ └ VerticalBox                         .buttons
  │   └ 8 × WBP_ButtonBase                .btn  (.primary / .secondary / .quit = button Style variants,
  │                                              .focused = hovered/focused state of the style)
  └ HorizontalBox (control hints, version) .footer   (new; hints can use CommonUI action widgets)`,
});
