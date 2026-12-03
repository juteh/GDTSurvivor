// Multiplayer menu (WBP_MultiplayerMenu). Today: "Multiplayer", Create Session, Join Session, Back and a
// "connecting..." text. Opens Level_Endless as listen server or joins one.
GDTMockups.screen({
	id: "multiplayer",
	name: "Multiplayer",
	html: `
		<div class="screen">
			<img class="scene" src="assets/main-menu-ship.png" alt="">
			<div class="backdrop"></div>
			<div class="menu">
				<div class="kicker">GDT</div>
				<h1 class="title">Multiplayer</h1>
				<div class="underline"></div>
				<button class="btn focused" data-desc="Open a game in your network; friends join you.">Host game</button>
				<button class="btn" data-desc="Look for a game in your network and join it.">Join game</button>
				<div class="status"><span class="spinner"></span>Searching for games…</div>
				<nav class="extras">
					<button class="chip" data-desc="Back to the main menu.">Back</button>
				</nav>
			</div>
			<div class="description"></div>
			<div class="footer">${GDTMockups.hintsWith(GDTMockups.backHint())}</div>
		</div>`,
	structure: `WBP_MultiplayerMenu (UGDTMenuWidget)
└ CanvasPanel
  ├ Image left shade                           .backdrop
  ├ VerticalBox left                           .menu
  │ ├ kicker / title / accent line
  │ ├ 2 × WBP_ButtonBase (Style_Menu_Button)   .btn
  │ ├ HorizontalBox status (spinner Image + TextBlock), collapsed while idle   .status
  │ └ HorizontalBox extras: Back chip          .extras
  ├ DescriptionText                            .description
  └ hints                                      .footer`,
});
