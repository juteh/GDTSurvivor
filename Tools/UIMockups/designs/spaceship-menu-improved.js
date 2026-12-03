// Hangar: the pilot's name is the title, a small card shows what the player owns.
GDTMockups.design({
	screen: "spaceship-menu",
	id: "improved",
	name: "Current, improved",
	notes: "Stats card reuses the Continue card's look (card brush, warm left edge, TextStyle_Menu_CardMeta / CardMoney). \"Best run\" needs the highscore subsystem; leave it out until then.",
	vars: GDTMockups.improvedVars(),
	css: GDTMockups.improvedCss + `
		.scene { filter: brightness(0.92); }
		.stats { align-self: stretch; display: flex; gap: 40px; padding: 18px 28px; margin-bottom: 22px; }
		.stats div { display: flex; flex-direction: column; gap: 6px; font-size: 24px; font-weight: 700; letter-spacing: 1px; }
		.stats em { font-style: normal; font-size: 13px; font-weight: 500; letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; }`,
});
