// HUD in the menu look: thin bars, small spaced labels, accent for own values, warm for goals. No big panels, so
// the game stays readable.
GDTMockups.design({
	screen: "hud",
	id: "improved",
	name: "Current, improved",
	notes: "Mostly restyling of the existing widgets: TextStyle_Menu_* for labels, SegmentedBar colors from the menu palette. Intensity as pips instead of a number (same as option-row pips). Objective gets a progress bar. Player list as a slim panel instead of the blurred box.",
	vars: GDTMockups.improvedVars({
		"--health": { value: "#ff5a5a", label: "Health" },
		"--shield": { value: "#5ec8ff", label: "Shield" },
		"--edge": { value: "40px", label: "Screen edge", min: 16, max: 100 },
	}),
	css: GDTMockups.improvedCss + GDTMockups.gameCss + `
		.screen em { font-style: normal; display: block; font-size: 12px; letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; }
		.tl { position: absolute; left: var(--edge); top: var(--edge); display: flex; gap: 16px; align-items: center; }
		.weapon { width: 72px; height: 72px; border-radius: 50%; border: 3px solid var(--accent); display: grid; place-items: center;
			font-size: 30px; color: var(--accent); background: #0008; }
		.bars { display: flex; flex-direction: column; gap: 8px; }
		.bar { position: relative; width: 320px; height: 18px; background: #ffffff14; }
		.bar b { position: absolute; inset: 0 auto 0 0; background: repeating-linear-gradient(90deg, var(--c) 0 28px, transparent 28px 31px); }
		.bar.hp { --c: var(--health); }
		.bar.sh { --c: var(--shield); width: 240px; height: 12px; }
		.bar span { position: absolute; right: 6px; top: 50%; transform: translateY(-50%); font-size: 12px; font-weight: 700; text-shadow: 0 1px 2px #000; }
		.bar.sh span { font-size: 10px; }
		.timer { position: absolute; left: 50%; top: var(--edge); transform: translateX(-50%); text-align: center;
			font-size: 40px; font-weight: 800; letter-spacing: 3px; }
		.tr { position: absolute; right: var(--edge); top: var(--edge); width: 320px; text-align: right; display: flex; flex-direction: column; align-items: flex-end; gap: 6px; }
		.obj-label { font-size: 12px; letter-spacing: 4px; color: var(--warm); text-transform: uppercase; }
		.obj { font-size: 20px; font-weight: 700; letter-spacing: 1px; }
		.obj-progress { width: 100%; height: 4px; background: #ffffff1f; }
		.obj-progress b { display: block; height: 100%; background: var(--warm); margin-left: auto; }
		.obj-count { font-size: 14px; color: var(--text-dim); }
		.intensity { margin-top: 16px; display: flex; flex-direction: column; align-items: flex-end; gap: 6px; }
		.pips { display: flex; gap: 4px; }
		.pips i { width: 16px; height: 5px; background: var(--line); }
		.pips i.on { background: var(--danger); }
		.upgrades { position: absolute; left: var(--edge); top: 170px; display: flex; flex-direction: column; gap: 6px; }
		.up { display: flex; gap: 12px; align-items: baseline; padding: 4px 12px; border-left: 2px solid var(--accent); background: #0006;
			font-size: 14px; font-weight: 600; letter-spacing: 1px; }
		.up i { font-style: normal; color: var(--accent); }
		.xp { position: absolute; left: 50%; bottom: var(--edge); transform: translateX(-50%); display: flex; align-items: center; gap: 14px; }
		.lvl { font-size: 18px; font-weight: 800; color: var(--accent); letter-spacing: 2px; }
		.xp-bar { width: 640px; height: 6px; background: #ffffff1f; }
		.xp-bar b { display: block; height: 100%; background: var(--accent); }
		.xp-num { font-size: 13px; color: var(--text-dim); width: 90px; }
		.compass { position: absolute; right: var(--edge); bottom: var(--edge); width: 110px; height: 110px; }
		.ring { position: absolute; inset: 0; border-radius: 50%; border: 2px solid var(--line); }
		.arrow { position: absolute; left: 50%; top: 50%; width: 0; height: 0; border: 9px solid transparent; transform-origin: 50% 50%; }
		.arrow.min { border-bottom: 18px solid var(--danger); transform: translate(-50%, -50%) rotate(40deg) translateY(-44px); }
		.arrow.base { border-bottom: 18px solid var(--accent); transform: translate(-50%, -50%) rotate(-120deg) translateY(-44px); }
		.players { position: absolute; right: var(--edge); top: 260px; width: 300px; padding: 16px 20px; background: var(--card);
			border-left: 3px solid var(--accent); }
		.pl-title { font-size: 12px; letter-spacing: 4px; color: var(--text-dim); text-transform: uppercase; margin-bottom: 8px; }
		.pl { display: flex; justify-content: space-between; padding: 6px 0; border-bottom: 1px solid var(--line); font-size: 16px; font-weight: 600; }
		.pl.me { color: var(--accent); }`,
});
