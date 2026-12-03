// The main menu as it is now (screenshot 2026-12-03): black, white Orbitron font, plain text buttons with
// uneven indentation, the white ship on the right.
GDTMockups.design({
	screen: "main-menu",
	id: "current",
	name: "1 · Current",
	notes: "As in the game today. Weak points: uneven indentation, every entry equally loud, no visible focus, long underline without purpose, no control hints.",
	vars: {
		"--bg": { value: "#000000", label: "Background" },
		"--text": { value: "#ffffff" },
		"--title-size": { value: "84px", min: 40, max: 140 },
		"--button-size": { value: "46px", min: 20, max: 72 },
		"--button-gap": { value: "34px", min: 0, max: 60 },
		"--font": { value: "Orbitron", label: "Font" },
	},
	css: `
		.screen { background: var(--bg); font-family: var(--font); color: var(--text); }
		.menu { position: absolute; left: 70px; top: 120px; }
		.title { margin: 0; font-size: var(--title-size); font-weight: 700; line-height: 1.1; }
		.underline { width: 760px; height: 3px; background: var(--text); margin: 0 0 70px; }
		.buttons { display: flex; flex-direction: column; gap: var(--button-gap); }
		.btn { all: unset; font-size: var(--button-size); font-weight: 600; line-height: 1; }
		.btn:nth-child(1), .btn:nth-child(2), .btn:nth-child(6), .btn:nth-child(7) { margin-left: 36px; }
		.btn:nth-child(8) { margin-left: 50px; }`,
});
