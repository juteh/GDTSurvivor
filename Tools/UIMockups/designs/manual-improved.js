// Manual in the menu look: page tabs on top, control rows like the settings rows, dots for the page.
GDTMockups.design({
	screen: "manual",
	id: "improved",
	name: "Current, improved",
	notes: "Control rows = WBP_ControlHintRow with the menu text styles and a 1 px line under each. Page dots like the option-row pips. Text pages (mine, deliver, intensity) use TextStyle_Menu_Description at 20 px in the same column.",
	vars: GDTMockups.improvedVars({ "--page-width": { value: "760px", label: "Page width", min: 500, max: 1000 } }),
	css: GDTMockups.improvedCss + `
		.menu { width: var(--page-width); }
		.underline { margin-bottom: 28px; }
		.tabs { display: flex; gap: 26px; margin: 0 0 18px 28px; font-size: 14px; letter-spacing: 4px; text-transform: uppercase; color: var(--text-dim); }
		.tab.on { color: var(--accent); }
		.page { align-self: stretch; display: flex; flex-direction: column; }
		.ctl { display: flex; align-items: center; justify-content: space-between; padding: 14px 28px; border-bottom: 1px solid var(--line);
			font-size: 22px; font-weight: 600; letter-spacing: 1px; }
		.ctl-keys { display: flex; gap: 4px; }
		.ctl-keys img { height: 46px; }
		.screen:not([data-input=pad]) .ctl .pad, .screen[data-input=pad] .ctl .kb { display: none; }
		.pager { align-self: stretch; display: flex; align-items: center; justify-content: space-between; margin: 30px 0 0 14px; }
		.dots { display: flex; gap: 6px; }
		.dots i { width: 8px; height: 4px; background: var(--line); }
		.dots i.on { width: 22px; background: var(--accent); }`,
});
