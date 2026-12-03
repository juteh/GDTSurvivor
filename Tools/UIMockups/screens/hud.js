// In-game HUD (WBP_HUD, UPlayerHUDWidget) with WBP_Timer, WBP_HUD_Objective and WBP_UpgradeEntry. Today: weapon
// ring + health/shield bars top left, intensity + objective top right, upgrade list, XP bar, compass, timer.
// Values are examples. The player list (Tab) is drawn open on the right.
GDTMockups.screen({
	id: "hud",
	name: "HUD (in game)",
	html: `
		<div class="screen">
			${GDTMockups.gameScene}
			<div class="tl">
				<div class="weapon"><span>⟡</span></div>
				<div class="bars">
					<div class="bar hp"><b style="width:72%"></b><span>72 / 100</span></div>
					<div class="bar sh"><b style="width:40%"></b><span>20 / 50</span></div>
				</div>
			</div>
			<div class="timer"><em>Time left</em>07:13</div>
			<div class="tr">
				<div class="obj-label">Objective</div>
				<div class="obj">Deliver minerals</div>
				<div class="obj-progress"><b style="width:68%"></b></div>
				<div class="obj-count">34 / 50</div>
				<div class="intensity"><em>Intensity</em><span class="pips"><i class="on"></i><i class="on"></i><i class="on"></i><i></i><i></i></span></div>
			</div>
			<div class="upgrades">
				<div class="up"><span>Fire rate</span><i>×3</i></div>
				<div class="up"><span>Hull</span><i>×1</i></div>
				<div class="up"><span>Magnet</span><i>×2</i></div>
			</div>
			<div class="compass"><span class="ring"></span><span class="arrow min"></span><span class="arrow base"></span></div>
			<div class="xp"><span class="lvl">LV 7</span><span class="xp-bar"><b style="width:55%"></b></span><span class="xp-num">55 / 100</span></div>
			<div class="players">
				<div class="pl-title">Players</div>
				<div class="pl me"><span>NOVA</span><span>4 820</span></div>
				<div class="pl"><span>ORION</span><span>3 110</span></div>
			</div>
		</div>`,
	structure: `WBP_HUD (UPlayerHUDWidget), corners of the screen:
├ top left: HUDRing + weapon icon, 2 × SegmentedBar (health, shield) with value text     .tl
├ top center: WBP_Timer (label + time)                                                .timer
├ top right: WBP_HUD_Objective (label, text, progress bar, count) + intensity pips    .tr
├ left: VerticalBox_UpgradeEntries of WBP_UpgradeEntry (name + stack count)           .upgrades
├ bottom center: level + experience SegmentedBar + numbers                            .xp
├ bottom right: compass (ring + mineral / base arrows)                                .compass
└ WBP_PlayerStatsList (toggled with Tab), right edge                                  .players`,
});
