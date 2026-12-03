// Result board (WBP_ResultBoard) at the end of every run, over the stopped game. Today: "Result", stored minerals
// in total and per type (Astorium, Crystaline, Iconos), "Back to Ship".
(function () {
	const line = (name, color, count, value) =>
		`<div class="m"><i style="background:${color}"></i><span class="m-name">${name}</span><span class="m-count">× ${count}</span>
			<span class="m-value">◆ ${count * value}</span></div>`;

	GDTMockups.screen({
		id: "result-board",
		name: "Result board",
		html: `
			<div class="screen">
				${GDTMockups.gameScene}
				<div class="dim"></div>
				<div class="board">
					<div class="kicker">Run over</div>
					<h1 class="title">Results</h1>
					<div class="underline"></div>
					<div class="section">Delivered minerals</div>
					${line("Asteronium", "#5ec8ff", 14, 10)}
					${line("Crystaline", "#b88cff", 6, 25)}
					${line("Iconos", "#ffb547", 2, 60)}
					<div class="total"><span>Credits earned</span><span class="money">◆ 410</span></div>
					<button class="btn focused" data-desc="">Back to hangar</button>
				</div>
				<div class="footer">
					<span class="hint">${GDTMockups.key("Enter")}${GDTMockups.pad("A")} Continue</span>
				</div>
			</div>`,
		structure: `WBP_ResultBoard (UGDTMenuWidget)
└ CanvasPanel
  ├ BackgroundBlur + dark Image                      .dim
  └ Border card, centered (SizeBox 760)             .board
    └ VerticalBox
      ├ kicker "RUN OVER" / "RESULTS" / accent line
      ├ section "DELIVERED MINERALS"
      ├ VerticalBox MineralList: one row per delivered mineral type, created at runtime
      │   (color swatch + name from UMineralDefinition, count, count × value)     .m
      ├ line + total credits                         .total
      └ WBP_ButtonBase Back to hangar (Open Level Ship_Menu)
Replaces the fixed "Stored X" rows per mineral.`,
	});
})();
