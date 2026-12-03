// Warning (WBP_Warning) when "New Game" would replace a saved run. Today: "Warning", "Delete old game state?",
// cancel / ok.
GDTMockups.screen({
	id: "warning",
	name: "Warning (new game)",
	html: `
		<div class="screen">
			<img class="scene" src="assets/main-menu-ship.png" alt="">
			<div class="dim"></div>
			<div class="modal danger">
				<div class="kicker">Warning</div>
				<h1 class="title">Start a new run?</h1>
				<div class="underline"></div>
				<div class="text">The run of pilot <b>NOVA</b> will be replaced.<br>Money and bought upgrades stay.</div>
				<div class="actions">
					<button class="btn focused">Cancel</button>
					<button class="btn danger">New run</button>
				</div>
			</div>
			<div class="footer">${GDTMockups.hintsWith(GDTMockups.backHint("Cancel"))}</div>
		</div>`,
	structure: `WBP_Warning (UGDTMenuWidget, pushed on the overlay layer)
└ CanvasPanel
  ├ BackgroundBlur + Image (dark)               .dim
  └ Border card (warm/danger left edge)         .modal.danger
    └ VerticalBox: kicker, title, accent line, TextBlock (pilot name from RunState), HorizontalBox
      2 × WBP_ButtonBase: Cancel = Close Menu (start focus), New run = New Game (confirmed); style variant "danger"
      (red text on focus, like ChipQuit).`,
});
