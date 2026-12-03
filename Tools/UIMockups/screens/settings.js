// Settings (WBP_Settings) over the menu level. Every setting is a row the player changes with Left/Right
// (keyboard, D-pad, stick) or by clicking its arrows: choice rows (data-options) and value rows (data-min/max/step).
(function () {
	const { key, pad } = GDTMockups;
	const choice = (label, options, index, desc, focused) =>
		`<button class="row${focused ? " focused" : ""}" data-options="${options}" data-index="${index}" data-desc="${desc}">
			<span class="label">${label}</span>
			<span class="selector"><span class="arrow" data-dir="-1">‹</span><span class="value"></span><span class="arrow" data-dir="1">›</span></span>
			<span class="pips"></span>
		</button>`;
	const range = (label, min, max, step, value, unit, desc) =>
		`<button class="row" data-min="${min}" data-max="${max}" data-step="${step}" data-value="${value}" data-unit="${unit}" data-desc="${desc}">
			<span class="label">${label}</span>
			<span class="selector"><span class="arrow" data-dir="-1">‹</span><span class="value"></span><span class="arrow" data-dir="1">›</span></span>
			<span class="bar"></span>
		</button>`;

	GDTMockups.screen({
		id: "settings",
		name: "Settings",
		html: `
			<div class="screen">
				<img class="scene" src="assets/main-menu-ship.png" alt="">
				<div class="backdrop"></div>
				<div class="menu">
					<div class="kicker">GDT</div>
					<h1 class="title">SETTINGS</h1>
					<div class="underline"></div>
					<div class="section">Graphics</div>
					${choice("Resolution", "1280 x 720|1600 x 900|1920 x 1080|2560 x 1440", 2, "Size of the picture in pixels.")}
					${choice("Window mode", "Fullscreen|Windowed Fullscreen|Windowed", 0, "Fullscreen, borderless window or a normal window.", true)}
					${choice("VSync", "On|Off", 0, "Removes tearing; can add a little input delay.")}
					${choice("Quality", "Low|Medium|High|Ultra", 2, "Detail of effects, shadows and textures.")}
					${choice("Anti-aliasing", "Off|FXAA|TAA|TSR", 3, "Smooths jagged edges. TSR looks best, Off is fastest.")}
					${range("Gamma", 1.7, 2.7, 0.1, 2.2, "", "Brightness of dark areas.")}
					<div class="section">Audio</div>
					${range("Music", 0, 100, 10, 70, "%", "Volume of the music.")}
					${range("Effects", 0, 100, 10, 80, "%", "Volume of shots, hits and pickups.")}
					<nav class="extras"><button class="chip" data-desc="Back to the main menu. Settings are saved.">Back</button></nav>
				</div>
				<div class="description"></div>
				<div class="footer">
					<span class="hint">${key("Arrow_Up")}${key("Arrow_Down")}${pad("Dpad")} Navigate</span>
					<span class="hint">${key("Arrow_Left")}${key("Arrow_Right")}${pad("Dpad_Left")}${pad("Dpad_Right")} Change</span>
					<span class="hint">${key("Esc")}${pad("B")} Back</span>
				</div>
			</div>`,
		structure: `WBP_Settings (USettingsMenuWidget)
└ CanvasPanel
  ├ Image (left shade gradient)                  .backdrop
  ├ VerticalBox left                             .menu
  │ ├ TextBlock "GDT" / "SETTINGS" / accent line  .kicker .title .underline (as main menu)
  │ ├ TextBlock section header                   .section
  │ ├ 5 × WBP_OptionRow (choice)                 .row[data-options]  replaces the ComboBoxStrings
  │ ├ 1 × WBP_OptionRow (range)                  .row[data-min]      replaces Slider_Gamma
  │ ├ TextBlock section header                   .section
  │ ├ 2 × WBP_OptionRow (range)                  .row[data-min]      replaces Slider_Music / Slider_Audio
  │ └ WBP_ButtonBase Back (Style: chip)          .chip
  ├ TextBlock DescriptionText                    .description (UGDTMenuWidget, from the row's Description)
  └ HorizontalBox hints                          .footer
WBP_OptionRow (new C++ parent, e.g. UGDTOptionRow : UGDTButton)
  Label, ‹ Button, ValueText, › Button, Pips (HorizontalBox of Images) or Bar (segmented Images), FocusFrame.
  Left/Right while focused change the value (handled in the row, so they do not move the focus);
  the arrows also work with the mouse. Broadcasts OnValueChanged(Index or Value) to USettingsMenuWidget.`,
	});
})();
