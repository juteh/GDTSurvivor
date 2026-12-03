// Warning as a card; red instead of blue marks the destructive choice.
GDTMockups.design({
	screen: "warning",
	id: "improved",
	name: "Current, improved",
	notes: "Same card as the name input, left edge and kicker in the danger color. Cancel has the start focus, so a quick Enter does not delete anything. New: button style Style_Menu_ButtonDanger (red text when focused).",
	vars: GDTMockups.improvedVars({ "--title-size": { value: "44px", min: 28, max: 90 } }),
	css: GDTMockups.improvedCss + `
		.modal.danger { border-left-color: var(--danger); }
		.modal.danger .kicker { color: var(--danger); }
		.modal.danger .underline { background: var(--danger); }
		.modal .text b { color: var(--text); }`,
});
