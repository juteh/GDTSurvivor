// Registry of screens (structure, e.g. the main menu) and designs (look of one screen).
// A new design is one file in designs/ that calls GDTMockups.design({...}), plus a <script> line in index.html.
var GDTMockups = (function () {
	const screens = [];
	const designs = [];

	// Input prompts of the project (Content/GDTSurvivor/CommonUI/Images: Xelu's free controller & key prompts, CC0).
	const IMAGES = "../../Content/GDTSurvivor/CommonUI/Images/";
	const key = (name) => `<img class="kb" src="${IMAGES}Keyboard%20%26%20Mouse/Dark/${name}_Key_Dark.png" alt="${name}">`;
	const pad = (name) => `<img class="pad" src="${IMAGES}Xbox%20Series/XboxSeriesX_${name}.png" alt="${name}">`;

	// Control hints that follow the last used input (keyboard/mouse or controller), like CommonUI action widgets.
	const hints = `
		<span class="hint">${key("Arrow_Up")}${key("Arrow_Down")}${pad("Dpad")} Navigate</span>
		<span class="hint">${key("Enter")}${pad("A")} Select</span>
		<span class="hint">${key("Esc")}${pad("B")} Back</span>`;

	return {
		screens,
		designs,
		key,
		pad,
		hints,

		/**
		 * screen({ id, name, html, structure })
		 * html: the screen's elements with class names the designs style. structure: how it maps to UMG widgets
		 * (shown in the build plan).
		 */
		screen(definition) {
			screens.push(definition);
		},

		/**
		 * design({ screen, id, name, notes, vars, css, html? })
		 * vars: CSS variable → { value, label?, min?, max?, step? } or just the value. Colors are "#rrggbb" or
		 * "#rrggbbaa", sizes "12px", everything else free text (e.g. a font). They appear in the values panel.
		 * css: the design's styles, using var(--name). html: optional own markup instead of the screen's.
		 * decor: optional extra markup put at the start of .screen (behind the menu), e.g. asteroids.
		 * structure: optional UMG structure for the build plan, when the design changes the screen's markup.
		 */
		design(definition) {
			designs.push(definition);
		},
	};
})();
