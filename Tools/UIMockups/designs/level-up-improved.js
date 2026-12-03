// Level-up as three cards in the middle of the screen, the game paused and dimmed behind.
GDTMockups.design({
	screen: "level-up",
	id: "improved",
	name: "Current, improved",
	notes: "Cards = UGDTButton with a card style (card brush, warm top edge), focus brackets as everywhere. The pip of the stack you would get blinks in the warm color. Needs effect text on UUpgradeDefinition (or built from stat + value).",
	vars: GDTMockups.improvedVars({ "--card-width": { value: "340px", label: "Card width", min: 240, max: 480 } }),
	css: GDTMockups.improvedCss + GDTMockups.gameCss + `
		.center { position: absolute; left: 50%; top: 150px; transform: translateX(-50%); z-index: 2;
			display: flex; flex-direction: column; align-items: center; text-align: center; }
		.underline { margin: 22px 0 50px; }
		.choices { display: flex; gap: 28px; }
		.choice { width: var(--card-width); padding: 34px 28px 28px; display: flex; flex-direction: column; align-items: center; gap: 14px;
			background: var(--card); border-top: 4px solid var(--warm); opacity: 0.85; }
		.choice.focused { opacity: 1; background-color: var(--card); }
		.c-icon { width: 84px; height: 84px; display: grid; place-items: center; border: 1px solid var(--line); color: var(--accent); font-size: 40px; font-weight: 800; }
		.c-name { font-size: 26px; font-weight: 800; letter-spacing: 1px; }
		.c-effect { font-size: 16px; letter-spacing: 1px; color: var(--text-dim); min-height: 40px; }
		.c-pips { display: flex; gap: 4px; }
		.c-pips i { width: 22px; height: 5px; background: var(--line); }
		.c-pips i.on { background: var(--accent); }
		.c-pips i.new { background: var(--warm); animation: blink 1s steps(1) infinite; }
		@keyframes blink { 50% { opacity: 0.3; } }
		.skip { margin-top: 36px; }
		.footer { justify-content: center; left: 0; right: 0; }`,
});
