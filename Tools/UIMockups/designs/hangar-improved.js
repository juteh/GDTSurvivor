// Hangar in the "Current, improved" look: Shop left, Equipped right, Storage along the bottom; the ship stays
// visible in the middle.
GDTMockups.design({
	screen: "hangar",
	id: "improved",
	name: "Current, improved",
	notes: "All three lists use one entry widget (WBP_HangarEntry) on dark cards; the focus brackets are the menu's. Not affordable / not selectable = dimmed (DimOverlay), price in danger color. Storage tiles show ×count only above 1.",
	vars: GDTMockups.improvedVars({
		"--column-width": { value: "480px", label: "Column width", min: 340, max: 620 },
		"--entry-size": { value: "19px", label: "Entry text", min: 14, max: 28 },
	}),
	css: GDTMockups.improvedCss + `
		.backdrop { background: linear-gradient(90deg, var(--shade) 0%, transparent 38%, transparent 62%, var(--shade) 100%),
			linear-gradient(0deg, var(--shade) 0%, transparent 40%); }
		.head { position: absolute; left: var(--left); right: 70px; top: 48px; display: flex; align-items: baseline; gap: 28px; }
		.head .title { font-size: 54px; }
		.head .kicker { font-size: 15px; letter-spacing: 10px; }
		.wallet { margin-left: auto; font-size: 15px; letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; }
		.wallet .money { font-size: 26px; letter-spacing: 1px; margin-left: 10px; }
		h2 { margin: 0 0 10px 14px; font-size: 13px; font-weight: 500; letter-spacing: 5px; color: var(--text-dim); text-transform: uppercase; }
		.column { position: absolute; top: 150px; width: var(--column-width); display: flex; flex-direction: column; gap: 4px; }
		.shop-list { left: var(--left); }
		.equipped-list { right: 70px; }
		.entry { display: grid; align-items: center; gap: 14px; padding: 8px 16px; background: var(--card);
			font-size: var(--entry-size); font-weight: 600; letter-spacing: 1px; opacity: 0.9; text-align: left; }
		.entry.focused, .tile.focused { opacity: 1; }
		.entry.shop { grid-template-columns: 34px 1fr 40px 90px; }
		.entry.slot { grid-template-columns: 230px 1fr; }
		.equipped-list .entry, .ship-selector { background: color-mix(in srgb, var(--card) 70%, var(--bg)); }
		.e-label { white-space: nowrap; }
		.e-icon { width: 34px; height: 34px; display: grid; place-items: center; border: 1px solid var(--line); color: var(--accent); font-size: 16px; }
		.e-level { color: var(--accent); font-size: 15px; }
		.e-info { text-align: right; color: var(--warm); font-weight: 700; }
		.entry.poor { opacity: 0.55; }
		.entry.poor .e-info { color: var(--danger); }
		.e-label { font-size: 13px; letter-spacing: 3px; color: var(--text-dim); text-transform: uppercase; }
		.slot.empty .e-name { color: var(--text-dim); }
		.ship-selector { display: flex; align-items: center; justify-content: space-between; margin-bottom: 6px; padding: 6px 8px;
			background: var(--card); border-left: 4px solid var(--warm); }
		.ship-name { font-size: 24px; font-weight: 900; letter-spacing: 6px; text-transform: uppercase; }
		.arrow { padding: 6px 14px; font-size: 20px; color: var(--accent); }
		.buy-ship { margin-bottom: 8px; padding: 10px 16px; font-size: 17px; font-weight: 700; letter-spacing: 2px; color: var(--warm);
			border: 1px dashed var(--warm); text-transform: uppercase; }
		.storage { position: absolute; left: var(--left); right: 70px; bottom: 150px; }
		.tiles { display: flex; gap: 8px; }
		.tile { position: relative; width: 150px; padding: 12px 10px; background: var(--card); display: flex; flex-direction: column;
			align-items: center; gap: 6px; font-size: 16px; font-weight: 600; opacity: 0.9; }
		.tile .e-count { position: absolute; top: 6px; right: 10px; color: var(--warm); font-weight: 700; }
		.description { bottom: 104px; width: auto; right: 70px; }`,
});
