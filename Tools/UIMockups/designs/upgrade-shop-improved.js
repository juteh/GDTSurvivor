// Shop as a list of rows: one row per upgrade, level as pips, cost at the right. Rows are buttons (Enter buys).
GDTMockups.design({
	screen: "upgrade-shop",
	id: "improved",
	name: "Current, improved",
	notes: "One row widget (UGDTButton) created per catalog entry: icon, name, pips, cost. Too expensive = cost in danger color; maxed = MAX in accent and no click. Description line shows what the upgrade does.",
	vars: GDTMockups.improvedVars({ "--row-size": { value: "22px", label: "Row text", min: 14, max: 36 } }),
	css: GDTMockups.improvedCss + `
		.menu { width: 820px; }
		.underline { margin-bottom: 24px; }
		.wallet { align-self: stretch; text-align: right; margin-bottom: 12px; padding-right: 28px; font-size: 15px;
			letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; }
		.wallet .money { font-size: 24px; letter-spacing: 1px; margin-left: 10px; }
		.up { align-self: stretch; display: grid; grid-template-columns: 40px 1fr 200px 110px; align-items: center; gap: 18px;
			padding: 10px 28px; font-size: var(--row-size); font-weight: 600; letter-spacing: 1px; opacity: 0.88; }
		.up.focused { opacity: 1; }
		.up-icon { width: 40px; height: 40px; display: grid; place-items: center; border: 1px solid var(--line); color: var(--accent); font-size: 18px; }
		.up-pips { display: flex; gap: 3px; }
		.up-pips i { flex: 1; height: 6px; background: var(--line); }
		.up-pips i.on { background: var(--accent); }
		.up-cost { text-align: right; color: var(--warm); font-weight: 700; }
		.up.poor .up-cost { color: var(--danger); }
		.up.maxed .up-cost { color: var(--accent); letter-spacing: 3px; }
		.extras { width: calc(820px - 14px); }`,
});
