// Name input as a card in the "Current, improved" look.
GDTMockups.design({
	screen: "insert-name",
	id: "improved",
	name: "Current, improved",
	notes: "Card = Border with Style_Menu_Card brush. Input frame = Border around the EditableText, accent while it has focus. Start needs a small condition (name not empty).",
	vars: GDTMockups.improvedVars({ "--title-size": { value: "48px", min: 28, max: 90 } }),
	css: GDTMockups.improvedCss + `
		.field { align-self: stretch; display: flex; align-items: center; padding: 18px 22px; margin-bottom: 14px;
			border: 2px solid var(--accent); background: #ffffff08; font-size: 34px; font-weight: 700; letter-spacing: 6px; }
		.caret { width: 3px; height: 36px; margin-left: 6px; background: var(--accent); animation: blink 1s steps(1) infinite; }
		@keyframes blink { 50% { opacity: 0; } }
		.hint-line { font-size: 15px; letter-spacing: 1px; color: var(--text-dim); margin-bottom: 36px; }`,
});
