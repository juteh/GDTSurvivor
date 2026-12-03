// Highscore as a clean table in the menu column.
GDTMockups.design({
	screen: "highscore",
	id: "improved",
	name: "Current, improved",
	notes: "WBP_HighscoreEntry restyled: rank (dim, fixed width), name, score right aligned, line under each row. First place warm, own pilot's entries with the accent edge (name compared with RunState).",
	vars: GDTMockups.improvedVars(),
	css: GDTMockups.improvedCss + `
		.underline { margin-bottom: 28px; }
		.hs { align-self: stretch; display: grid; grid-template-columns: 60px 1fr 160px; align-items: center; padding: 12px 28px;
			border-bottom: 1px solid var(--line); border-left: 3px solid transparent; font-size: 22px; font-weight: 600; letter-spacing: 1px; }
		.hs.head { border-bottom-color: transparent; font-size: 13px; letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; padding-bottom: 4px; }
		.list { align-self: stretch; max-height: 500px; overflow: hidden; }
		.hs-rank { color: var(--text-dim); }
		.hs-score { text-align: right; font-weight: 700; }
		.hs.first .hs-rank, .hs.first .hs-score { color: var(--warm); }
		.hs.mine { border-left-color: var(--accent); background: linear-gradient(90deg, #5ec8ff1a, transparent 60%); }`,
});
