// Settings in the look of "Current, improved" (main menu): same title block, focus brackets and description line.
// Dropdowns and sliders are replaced by rows that change with Left/Right; dots show how many options there are,
// a segmented bar shows volumes. Free assets only (Orbitron OFL, Xelu's CC0 prompts).
GDTMockups.design({
	screen: "settings",
	id: "improved",
	name: "Current, improved",
	notes: "New in UMG: one row widget (UGDTOptionRow : UGDTButton) for choices and values. Left/Right change the value while the row has focus; ‹ › are small buttons for the mouse. Pips and bar segments = Images (accent when active, dim otherwise). Rows reuse FocusFrame, Description and the menu styles from the main menu.",
	vars: {
		"--bg": { value: "#000000", label: "Background" },
		"--shade": { value: "#000000eb", label: "Left shade" },
		"--text": { value: "#ffffff" },
		"--text-dim": { value: "#8e97a6", label: "Secondary text" },
		"--line": { value: "#ffffff1f", label: "Lines" },
		"--accent": { value: "#5ec8ff", label: "Accent" },
		"--title-size": { value: "64px", min: 32, max: 120 },
		"--row-size": { value: "24px", label: "Row text", min: 14, max: 40 },
		"--value-width": { value: "300px", label: "Value width", min: 160, max: 420 },
		"--left": { value: "110px", label: "Left edge", min: 40, max: 300 },
		"--font": { value: "Orbitron", label: "Font" },
	},
	css: `
		.screen { background: var(--bg); color: var(--text); font-family: var(--font); }
		.scene { right: 60px; filter: brightness(0.6); }
		.backdrop { position: absolute; inset: 0; background:
			linear-gradient(90deg, var(--shade) 0%, var(--shade) 50%, transparent 78%),
			linear-gradient(0deg, #000c 0%, transparent 22%); }
		.menu { position: absolute; left: var(--left); top: 70px; width: 900px; display: flex; flex-direction: column; }
		.kicker { font-size: 18px; letter-spacing: 14px; color: var(--accent); font-weight: 700; }
		.title { margin: 4px 0 0; font-size: var(--title-size); font-weight: 900; letter-spacing: 6px; line-height: 1; }
		.underline { width: 100px; height: 4px; background: var(--accent); margin: 20px 0 14px; }
		.section { margin: 14px 0 2px 28px; font-size: 13px; letter-spacing: 5px; color: var(--text-dim); text-transform: uppercase; }
		button { all: unset; position: relative; cursor: pointer; box-sizing: border-box; }
		button.focused { background:
			linear-gradient(var(--accent), var(--accent)) left top / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) left top / 2px 18px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right top / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right top / 2px 18px no-repeat,
			linear-gradient(var(--accent), var(--accent)) left bottom / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) left bottom / 2px 18px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right bottom / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right bottom / 2px 18px no-repeat,
			linear-gradient(90deg, #5ec8ff2e, #5ec8ff08); }
		.row { display: grid; grid-template-columns: 1fr var(--value-width); grid-template-rows: auto 8px; column-gap: 24px; row-gap: 6px;
			align-items: center; padding: 8px 28px; font-size: var(--row-size); font-weight: 600; letter-spacing: 1px; opacity: 0.88; }
		.row.focused { opacity: 1; }
		.label { grid-row: 1 / 3; }
		.selector { display: flex; align-items: center; justify-content: space-between; }
		.value { flex: 1; text-align: center; font-weight: 700; }
		.arrow { width: 32px; text-align: center; font-size: 30px; line-height: 1; color: var(--text-dim); }
		.row.focused .arrow { color: var(--accent); }
		.arrow:hover { color: var(--text); }
		.pips, .bar { display: flex; justify-content: center; gap: 6px; padding: 0 32px; }
		.pips i { width: 8px; height: 4px; background: var(--line); }
		.pips i.on { background: var(--accent); width: 22px; }
		.bar { gap: 3px; }
		.bar i { flex: 1; height: 6px; background: var(--line); }
		.bar i.on { background: var(--accent); }
		.extras { display: flex; margin: 18px 0 0 14px; padding-top: 12px; border-top: 1px solid var(--line); }
		.chip { padding: 10px 18px; font-size: 16px; letter-spacing: 2px; color: var(--text-dim); text-transform: uppercase; }
		.chip.focused { color: var(--text); }
		.description { position: absolute; left: var(--left); bottom: 118px; width: 900px; padding-left: 28px; z-index: 2;
			font-size: 17px; letter-spacing: 1px; color: var(--text-dim); }
		.footer { display: flex; align-items: center; gap: 32px; position: absolute; left: var(--left); right: 70px; bottom: 50px;
			font-size: 17px; color: var(--text-dim); letter-spacing: 1px; }`,
});
