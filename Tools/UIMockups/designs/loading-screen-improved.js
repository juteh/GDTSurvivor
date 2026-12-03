// Loading screen: black, title bottom left, running segments bottom right, one tip.
GDTMockups.design({
	screen: "loading-screen",
	id: "improved",
	name: "Current, improved",
	notes: "Segments = 8 Images with one looping widget animation. Tip list as a TArray<FText> on the widget (picked at construct).",
	vars: GDTMockups.improvedVars({ "--title-size": { value: "72px", min: 32, max: 120 } }),
	css: GDTMockups.improvedCss + `
		.kicker { position: absolute; left: var(--left); bottom: 200px; }
		.title { position: absolute; left: var(--left); bottom: 120px; margin: 0; }
		.tip { position: absolute; left: var(--left); bottom: 60px; font-size: 17px; letter-spacing: 1px; color: var(--text-dim); }
		.tip-label { color: var(--accent); letter-spacing: 4px; text-transform: uppercase; margin-right: 14px; font-size: 13px; }
		.loading { position: absolute; right: 90px; bottom: 64px; display: flex; align-items: center; gap: 18px;
			font-size: 14px; letter-spacing: 6px; color: var(--text-dim); text-transform: uppercase; }
		.bar { display: flex; gap: 4px; }
		.bar i { width: 18px; height: 5px; background: var(--line); animation: run 1.2s linear infinite; }
		${Array.from({ length: 8 }, (_, i) => `.bar i:nth-child(${i + 1}) { animation-delay: ${(i * 0.15).toFixed(2)}s; }`).join("\n\t\t")}
		@keyframes run { 0%, 30% { background: var(--accent); } 31%, 100% { background: var(--line); } }`,
});
