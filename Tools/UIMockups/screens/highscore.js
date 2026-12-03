// Highscore (WBP_HighscoreBoard) from the main menu. Today: "Highscore", a scroll box of WBP_HighscoreEntry, Back.
(function () {
	const entries = [["NOVA", 4820], ["ORION", 4410], ["VEGA", 3975], ["LYRA", 3120], ["KEPLER", 2890], ["RIGEL", 2310], ["NOVA", 1980], ["ATLAS", 1440]];
	const rows = entries.map(([name, score], i) =>
		`<div class="hs${i === 0 ? " first" : ""}${i === 0 || i === 6 ? " mine" : ""}"><span class="hs-rank">${String(i + 1).padStart(2, "0")}</span>
			<span class="hs-name">${name}</span><span class="hs-score">${score.toLocaleString("en").replace(",", " ")}</span></div>`).join("");

	GDTMockups.screen({
		id: "highscore",
		name: "Highscore",
		html: `
			<div class="screen">
				<img class="scene" src="assets/main-menu-ship.png" alt="">
				<div class="backdrop"></div>
				<div class="menu">
					<div class="kicker">GDT</div>
					<h1 class="title">Highscore</h1>
					<div class="underline"></div>
					<div class="hs head"><span class="hs-rank">#</span><span class="hs-name">Pilot</span><span class="hs-score">Score</span></div>
					<div class="list">${rows}</div>
					<nav class="extras"><button class="chip focused" data-desc="Back to the main menu.">Back</button></nav>
				</div>
				<div class="footer">
					<span class="hint">${GDTMockups.key("Arrow_Up")}${GDTMockups.key("Arrow_Down")}${GDTMockups.pad("Right_Stick")} Scroll</span>
					${GDTMockups.backHint()}
				</div>
			</div>`,
		structure: `WBP_HighscoreBoard (UGDTMenuWidget)
└ CanvasPanel
  ├ Image left shade                        .backdrop
  └ VerticalBox left                        .menu
    ├ kicker / title / accent line
    ├ HorizontalBox column heads            .hs.head
    ├ ScrollBox of WBP_HighscoreEntry       .list   rank, pilot, score; #1 in warm color,
    │                                               entries of the current pilot marked with the accent edge
    └ extras: Back chip`,
	});
})();
