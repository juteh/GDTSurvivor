// Manual (WBP_Manual, UGDTManualWidget): 4 pages in a switcher (Controls, Collect minerals, Bring back minerals,
// Intensity), Prev / page number / Next. Pages show WBP_ControlHintRows (label + key or pad prompts).
// Key prompts here are placeholders; in the game they come from the input mappings.
(function () {
	const { key, pad } = GDTMockups;
	const row = (label, keys, pads) =>
		`<div class="ctl"><span class="ctl-label">${label}</span><span class="ctl-keys">${keys.map(key).join("")}${pads.map(pad).join("")}</span></div>`;

	GDTMockups.screen({
		id: "manual",
		name: "Manual",
		html: `
			<div class="screen">
				<img class="scene" src="assets/main-menu-ship.png" alt="">
				<div class="backdrop"></div>
				<div class="menu">
					<div class="kicker">Manual</div>
					<h1 class="title">Controls</h1>
					<div class="underline"></div>
					<nav class="tabs">
						<span class="tab on">1 Controls</span><span class="tab">2 Mine</span><span class="tab">3 Deliver</span><span class="tab">4 Intensity</span>
					</nav>
					<div class="page">
						${row("Move", ["W", "A", "S", "D"], ["Left_Stick"])}
						${row("Shoot", ["Mouse_Left"], ["RT"])}
						${row("Switch weapon", ["Q", "E"], ["LB", "RB"])}
						${row("Player list", ["Tab"], ["View"])}
						${row("Pause", ["Esc"], ["Menu"])}
					</div>
					<div class="pager">
						<button class="chip" data-desc="">‹ Prev</button>
						<span class="dots"><i class="on"></i><i></i><i></i><i></i></span>
						<button class="chip focused" data-desc="">Next ›</button>
					</div>
				</div>
				<div class="footer">
					<span class="hint">${key("Arrow_Left")}${key("Arrow_Right")}${pad("LB")}${pad("RB")} Page</span>
					${GDTMockups.backHint()}
				</div>
			</div>`,
		structure: `WBP_Manual (UGDTManualWidget)
└ CanvasPanel
  ├ Image left shade                           .backdrop
  └ VerticalBox left                           .menu
    ├ kicker "MANUAL" / TextBlock page title / accent line   (title follows the page)
    ├ HorizontalBox page tabs (TextBlocks, accent = current)  .tabs
    ├ WidgetSwitcher PageSwitcher              .page   pages keep their WBP_ControlHintRows / text,
    │                                                  rows restyled: label left, prompts right, line under each
    └ HorizontalBox pager: Prev chip, dots (Images), Next chip   .pager (replaces "Prev 1/4 Next")
Left/Right (and LB/RB) turn pages.`,
	});
})();
