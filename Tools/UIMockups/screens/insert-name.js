// Name input (WBP_InsertName) after "New Game", over the dimmed main menu. Today: "Insert player Name", an
// EditableText and "ok". The name goes to URunStateSubsystem.
GDTMockups.screen({
	id: "insert-name",
	name: "New pilot (name)",
	html: `
		<div class="screen">
			<img class="scene" src="assets/main-menu-ship.png" alt="">
			<div class="dim"></div>
			<div class="modal">
				<div class="kicker">New run</div>
				<h1 class="title">Pilot name</h1>
				<div class="underline"></div>
				<label class="field"><span class="typed">NOVA</span><span class="caret"></span></label>
				<div class="hint-line">Up to 12 letters. Shown on the hangar and in the highscore.</div>
				<div class="actions">
					<button class="btn" data-desc="">Back</button>
					<button class="btn focused primary" data-desc="">Start</button>
				</div>
			</div>
			<div class="footer">
				${GDTMockups.hintsWith(GDTMockups.backHint())}
			</div>
		</div>`,
	structure: `WBP_InsertName (UGDTMenuWidget)
└ CanvasPanel
  ├ BackgroundBlur + Image (dark)                .dim
  └ Border / SizeBox 760 (card brush, accent left edge)   .modal
    └ VerticalBox
      ├ TextBlock kicker / title / accent line    .kicker .title .underline
      ├ Border (input frame) → EditableText       .field   (focus = accent frame, caret)
      ├ TextBlock rule hint                        .hint-line
      └ HorizontalBox right aligned                .actions 2 × WBP_ButtonBase: Back = Close Menu,
                                                            Start = saves the name (RunState) + Open Level
Start stays disabled while the name is empty (UGDTUICondition).`,
});
