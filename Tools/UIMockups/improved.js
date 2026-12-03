// Shared parts of the "Current, improved" look (main menu, settings, pause menu), for the designs of the other
// screens: values, base styles and a stand-in for the running game. Matches what is built in Unreal:
// Style_Menu_Button / Chip / ChipQuit, TextStyle_Menu_*, FocusFrame (corner brackets), DescriptionText.
(function () {
	const { key, pad } = GDTMockups;

	// Fresh values for one design; extra values are merged in.
	GDTMockups.improvedVars = (extra) => Object.assign({
		"--bg": { value: "#000000", label: "Background" },
		"--shade": { value: "#000000eb", label: "Left shade" },
		"--text": { value: "#ffffff" },
		"--text-dim": { value: "#8e97a6", label: "Secondary text" },
		"--line": { value: "#ffffff1f", label: "Lines" },
		"--accent": { value: "#5ec8ff", label: "Accent" },
		"--warm": { value: "#ffb547", label: "Second accent" },
		"--danger": { value: "#ff6b5e", label: "Danger" },
		"--card": { value: "#0e1620d9", label: "Card" },
		"--title-size": { value: "64px", min: 32, max: 120 },
		"--button-size": { value: "28px", min: 16, max: 48 },
		"--left": { value: "110px", label: "Left edge", min: 40, max: 300 },
		"--font": { value: "Orbitron", label: "Font" },
	}, extra || {});

	const bracket = (x, y) =>
		`linear-gradient(var(--accent), var(--accent)) ${x} ${y} / 18px 2px no-repeat,
		 linear-gradient(var(--accent), var(--accent)) ${x} ${y} / 2px 18px no-repeat`;

	GDTMockups.improvedCss = `
		.screen { background: var(--bg); color: var(--text); font-family: var(--font); }
		.scene { right: 60px; filter: brightness(0.6); }
		.backdrop { position: absolute; inset: 0; background:
			linear-gradient(90deg, var(--shade) 0%, var(--shade) 34%, transparent 64%),
			linear-gradient(0deg, #000c 0%, transparent 22%); }
		.dim { position: absolute; inset: 0; background: #000000b0; backdrop-filter: blur(6px); }
		.menu { position: absolute; left: var(--left); top: 110px; width: 620px; display: flex; flex-direction: column; align-items: flex-start; }
		.kicker { font-size: 18px; letter-spacing: 14px; color: var(--accent); font-weight: 700; text-transform: uppercase; }
		.title { margin: 4px 0 0; font-size: var(--title-size); font-weight: 900; letter-spacing: 6px; line-height: 1; text-transform: uppercase; }
		.underline { width: 100px; height: 4px; background: var(--accent); margin: 22px 0 44px; }
		.section { margin: 14px 0 6px 28px; font-size: 13px; letter-spacing: 5px; color: var(--text-dim); text-transform: uppercase; }
		.money { color: var(--warm); font-weight: 700; }
		button { all: unset; position: relative; cursor: pointer; box-sizing: border-box; }
		/* Focus: corner brackets + soft fill (FocusFrame in Unreal). */
		button.focused { background: ${bracket("left", "top")}, ${bracket("right", "top")}, ${bracket("left", "bottom")},
			${bracket("right", "bottom")}, linear-gradient(90deg, #5ec8ff2e, #5ec8ff08); }
		button:disabled, button.disabled { opacity: 0.35; }
		.btn { width: 100%; padding: 12px 28px; font-size: var(--button-size); font-weight: 600; letter-spacing: 1px; opacity: 0.88; }
		.btn.focused { opacity: 1; }
		.btn.danger.focused { color: var(--danger); }
		.extras { display: flex; gap: 10px; margin: 34px 0 0 14px; padding-top: 22px; border-top: 1px solid var(--line); width: calc(100% - 14px); }
		.chip { padding: 10px 18px; font-size: 16px; letter-spacing: 2px; color: var(--text-dim); text-transform: uppercase; }
		.chip.focused { color: var(--text); }
		.chip.quit { margin-left: auto; }
		.chip.quit.focused { color: var(--danger); }
		.card { background: var(--card); border-left: 4px solid var(--warm); }
		.description { position: absolute; left: var(--left); bottom: 118px; width: 620px; padding-left: 28px; z-index: 2;
			font-size: 17px; letter-spacing: 1px; color: var(--text-dim); }
		.footer { display: flex; align-items: center; gap: 32px; position: absolute; left: var(--left); right: 70px; bottom: 50px;
			font-size: 17px; color: var(--text-dim); letter-spacing: 1px; }
		/* Centered dialog over a dimmed screen (WBP_InsertName, WBP_Warning). */
		.modal { position: absolute; left: 50%; top: 50%; transform: translate(-50%, -50%); width: 760px; padding: 52px 60px 44px;
			z-index: 2; background: var(--card); border-left: 4px solid var(--accent); display: flex; flex-direction: column; align-items: flex-start; }
		.modal .underline { margin: 18px 0 28px; }
		.modal .text { font-size: 20px; line-height: 1.6; letter-spacing: 1px; color: #c9d1dd; margin-bottom: 34px; }
		.modal .actions { display: flex; gap: 12px; align-self: stretch; justify-content: flex-end; }
		.modal .actions .btn { width: auto; font-size: 22px; padding: 12px 26px; }`;

	// Stand-in for the running game behind in-game screens (not part of the widgets).
	GDTMockups.gameScene = `
		<div class="game">
			<div class="stars"></div>
			<img class="ship" src="assets/main-menu-ship.png" alt="">
		</div>`;

	GDTMockups.gameCss = `
		.game { position: absolute; inset: 0; background: #05070c; }
		.stars { position: absolute; inset: 0; background:
			radial-gradient(1.5px 1.5px at 12% 18%, #fff9, transparent), radial-gradient(1px 1px at 33% 72%, #fff8, transparent),
			radial-gradient(1.5px 1.5px at 58% 26%, #fffa, transparent), radial-gradient(1px 1px at 77% 64%, #fff7, transparent),
			radial-gradient(1px 1px at 88% 14%, #fff9, transparent), radial-gradient(1.5px 1.5px at 46% 88%, #fff8, transparent),
			radial-gradient(ellipse at 70% 40%, #1b2a4a55, transparent 60%);
			background-size: 260px 260px, 310px 310px, 370px 370px, 290px 290px, 330px 330px, 410px 410px, 100% 100%; }
		.ship { position: absolute; left: 50%; top: 50%; height: 320px; transform: translate(-50%, -50%) rotate(-20deg); mix-blend-mode: lighten; }`;

	// Menu hints with a custom last entry (e.g. "Esc Resume").
	GDTMockups.hintsWith = (...extra) => `
		<span class="hint">${key("Arrow_Up")}${key("Arrow_Down")}${pad("Dpad")} Navigate</span>
		<span class="hint">${key("Enter")}${pad("A")} Select</span>
		${extra.join("")}`;
	GDTMockups.backHint = (label) => `<span class="hint">${key("Esc")}${pad("B")} ${label || "Back"}</span>`;
})();
