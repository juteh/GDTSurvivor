// Level-up choice (WBP_LevelUpSelection, ULevelUpSelectionWidget) in the running game, which is paused. Today:
// "Level Up!", accent line, 3 buttons "Upgrade 1..3", Skip.
(function () {
	const card = (name, stack, max, effect, focused) =>
		`<button class="choice${focused ? " focused" : ""}" data-desc="">
			<span class="c-icon">${name[0]}</span>
			<span class="c-name">${name}</span>
			<span class="c-effect">${effect}</span>
			<span class="c-pips">${Array.from({ length: max }, (_, i) => `<i class="${i < stack ? "on" : i === stack ? "new" : ""}"></i>`).join("")}</span>
		</button>`;

	GDTMockups.screen({
		id: "level-up",
		name: "Level up",
		html: `
			<div class="screen">
				${GDTMockups.gameScene}
				<div class="dim"></div>
				<div class="center">
					<div class="kicker">Level up</div>
					<h1 class="title">Level 7</h1>
					<div class="underline"></div>
					<div class="choices">
						${card("Fire rate", 2, 5, "+5 % shots per second", true)}
						${card("Magnet", 0, 5, "+20 % pickup range")}
						${card("Hull", 3, 5, "+10 max health")}
					</div>
					<button class="chip skip" data-desc="">Skip</button>
				</div>
				<div class="footer">
					<span class="hint">${GDTMockups.key("Arrow_Left")}${GDTMockups.key("Arrow_Right")}${GDTMockups.pad("Dpad")} Choose</span>
					<span class="hint">${GDTMockups.key("Enter")}${GDTMockups.pad("A")} Take</span>
				</div>
			</div>`,
		structure: `WBP_LevelUpSelection (ULevelUpSelectionWidget)
└ CanvasPanel
  ├ BackgroundBlur + dark Image                  .dim
  └ VerticalBox centered                          .center
    ├ kicker "LEVEL UP" / TextBlock "LEVEL n" (PlayerState) / accent line
    ├ HorizontalBox: 3 × WBP_LevelUpCard (UGDTButton)   .choice
    │   icon, name, effect text (from UUpgradeDefinition), stack pips with the new stack marked
    └ Skip chip
Navigation Left/Right between the cards.`,
	});
})();
