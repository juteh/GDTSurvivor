// Multiplayer in the main menu's look; the connection state gets its own line with a spinner.
GDTMockups.design({
	screen: "multiplayer",
	id: "improved",
	name: "Current, improved",
	notes: "Same layout as the main menu. Status line replaces \"connecting...\": spinner = Image rotated by a looping widget animation; shows searching / connecting / error text.",
	vars: GDTMockups.improvedVars(),
	css: GDTMockups.improvedCss + `
		.status { display: flex; align-items: center; gap: 14px; margin: 26px 0 0 28px; font-size: 17px; letter-spacing: 1px; color: var(--text-dim); }
		.spinner { width: 18px; height: 18px; border: 2px solid var(--line); border-top-color: var(--accent); border-radius: 50%;
			animation: spin 0.9s linear infinite; }
		@keyframes spin { to { transform: rotate(360deg); } }`,
});
