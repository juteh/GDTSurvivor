// Pause menu in the look of "Current, improved" (main menu, settings): same title block, focus brackets, chips and
// description line. The game stays visible, blurred and darkened, so the player keeps the situation in view.
GDTMockups.design({
	screen: "pause-menu",
	id: "improved",
	name: "Current, improved",
	notes: "Reuses everything from the main menu (styles, FocusFrame, Description, chips). Buttons get UI actions instead of graph logic; Resume = Close Menu, the controller unpauses.",
	vars: {
		"--blur": { value: "6px", label: "Blur", min: 0, max: 20 },
		"--dim": { value: "#00000080", label: "Game darkening" },
		"--shade": { value: "#000000e0", label: "Left shade" },
		"--text": { value: "#ffffff" },
		"--text-dim": { value: "#8e97a6", label: "Secondary text" },
		"--line": { value: "#ffffff1f", label: "Lines" },
		"--accent": { value: "#5ec8ff", label: "Accent" },
		"--warm": { value: "#ffb547", label: "Second accent" },
		"--title-size": { value: "64px", min: 32, max: 120 },
		"--button-size": { value: "28px", min: 16, max: 48 },
		"--left": { value: "110px", label: "Left edge", min: 40, max: 300 },
		"--font": { value: "Orbitron", label: "Font" },
	},
	css: `
		.screen { background: #05070c; color: var(--text); font-family: var(--font); }
		/* Stand-in for the game. */
		.game { position: absolute; inset: 0; }
		.stars { position: absolute; inset: 0; background:
			radial-gradient(1.5px 1.5px at 12% 18%, #fff9, transparent), radial-gradient(1px 1px at 33% 72%, #fff8, transparent),
			radial-gradient(1.5px 1.5px at 58% 26%, #fffa, transparent), radial-gradient(1px 1px at 77% 64%, #fff7, transparent),
			radial-gradient(1px 1px at 88% 14%, #fff9, transparent), radial-gradient(1.5px 1.5px at 46% 88%, #fff8, transparent),
			radial-gradient(1px 1px at 22% 46%, #fff6, transparent), radial-gradient(1px 1px at 66% 48%, #fff7, transparent),
			radial-gradient(ellipse at 70% 40%, #1b2a4a55, transparent 60%), #05070c;
			background-size: 260px 260px, 310px 310px, 370px 370px, 290px 290px, 330px 330px, 410px 410px, 230px 230px, 350px 350px, 100% 100%, 100% 100%; }
		.ship { position: absolute; left: 50%; top: 50%; height: 360px; transform: translate(-50%, -50%) rotate(-20deg); mix-blend-mode: lighten; }
		.hud-bars { position: absolute; left: 40px; top: 36px; display: flex; flex-direction: column; gap: 6px; }
		.hud-bars i { display: block; width: 280px; height: 10px; background: #ff5a5a; }
		.hud-bars i.sh { width: 200px; background: #5ec8ff; }
		.hud-timer { position: absolute; left: 50%; top: 30px; transform: translateX(-50%); font-size: 34px; font-weight: 700; }
		.hud-objective { position: absolute; right: 40px; top: 40px; font-size: 18px; color: #c9d1dd; }
		.blur { position: absolute; inset: 0; backdrop-filter: blur(var(--blur)); background: var(--dim); }
		.backdrop { position: absolute; inset: 0; background:
			linear-gradient(90deg, var(--shade) 0%, var(--shade) 30%, transparent 62%),
			linear-gradient(0deg, #000c 0%, transparent 22%); }
		/* Menu: same as the main menu. */
		.menu { position: absolute; left: var(--left); top: 110px; width: 620px; display: flex; flex-direction: column; align-items: flex-start; }
		.kicker { font-size: 18px; letter-spacing: 14px; color: var(--accent); font-weight: 700; }
		.title { margin: 4px 0 0; font-size: var(--title-size); font-weight: 900; letter-spacing: 6px; line-height: 1; }
		.underline { width: 100px; height: 4px; background: var(--accent); margin: 22px 0 44px; }
			text-transform: uppercase; margin-right: 8px; }
		button { all: unset; position: relative; cursor: pointer; box-sizing: border-box; }
		button.focused { background:
			linear-gradient(var(--accent), var(--accent)) left top / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) left top / 2px 18px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right top / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right top / 2px 18px no-repeat,
			linear-gradient(var(--accent), var(--accent)) left bottom / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) left bottom / 2px 18px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right bottom / 18px 2px no-repeat,
			linear-gradient(var(--accent), var(--accent)) right bottom / 2px 18px no-repeat,
			linear-gradient(90deg, #5ec8ff2e, #5ec8ff08); }
		.btn { width: 100%; padding: 12px 28px; font-size: var(--button-size); font-weight: 600; letter-spacing: 1px; opacity: 0.88; }
		.btn.focused { opacity: 1; }
		.extras { display: flex; gap: 10px; margin: 34px 0 0 14px; padding-top: 22px; border-top: 1px solid var(--line); width: calc(100% - 14px); }
		.chip { padding: 10px 18px; font-size: 16px; letter-spacing: 2px; color: var(--text-dim); text-transform: uppercase; }
		.chip.focused { color: var(--text); }
		.chip.quit { margin-left: auto; }
		.chip.quit.focused { color: #ff6b5e; }
		.description { position: absolute; left: var(--left); bottom: 118px; width: 620px; padding-left: 28px; z-index: 2;
			font-size: 17px; letter-spacing: 1px; color: var(--text-dim); }
		.footer { display: flex; align-items: center; gap: 32px; position: absolute; left: var(--left); right: 70px; bottom: 50px;
			font-size: 17px; color: var(--text-dim); letter-spacing: 1px; }`,
});
