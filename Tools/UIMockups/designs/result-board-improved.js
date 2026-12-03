// Result board as one card: minerals as a small table, the earned credits as the result.
GDTMockups.design({
	screen: "result-board",
	id: "improved",
	name: "Current, improved",
	notes: "Rows come from PlayerState.GetDeliveredMinerals (count) and the mineral definition (name, value, color). Total = GetDeliveredMineralValue. Mineral color is a new field on UMineralDefinition (or a swatch texture).",
	vars: GDTMockups.improvedVars({ "--title-size": { value: "56px", min: 32, max: 100 } }),
	css: GDTMockups.improvedCss + GDTMockups.gameCss + `
		.board { position: absolute; left: 50%; top: 50%; transform: translate(-50%, -52%); width: 760px; z-index: 2;
			padding: 52px 60px 44px; background: var(--card); border-left: 4px solid var(--accent); display: flex; flex-direction: column; }
		.underline { margin: 22px 0 26px; }
		.section { margin-left: 0; }
		.m { display: grid; grid-template-columns: 14px 1fr 90px 120px; align-items: center; gap: 18px; padding: 12px 0;
			border-bottom: 1px solid var(--line); font-size: 22px; font-weight: 600; letter-spacing: 1px; }
		.m i { width: 14px; height: 14px; transform: rotate(45deg); }
		.m-count { color: var(--text-dim); text-align: right; }
		.m-value { text-align: right; color: var(--warm); font-weight: 700; }
		.total { display: flex; justify-content: space-between; align-items: baseline; margin: 22px 0 34px; font-size: 15px;
			letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; }
		.total .money { font-size: 38px; letter-spacing: 1px; }
		.board .btn { width: auto; align-self: flex-end; }
		.footer { left: 0; right: 0; justify-content: center; }`,
});
