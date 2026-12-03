// "Current, improved": the current look taken further. Continue becomes a card with the last run, the menu gets groups,
// small extras move into one row, the focused entry explains itself. All buildable in UMG,
// free assets only (Orbitron OFL, Xelu's CC0 prompts).
GDTMockups.design({
	screen: "main-menu",
	id: "improved",
	name: "2 · Current, improved",
	notes: "New in UMG: Continue card = WBP_ButtonBase variant with one extra TextBlock: pilot name (URunStateSubsystem), money and upgrade count (UMetaProgressionSubsystem); hidden when there is no run. Focus brackets = one 9-slice corner texture (Border). Description line = TextBlock the menu fills on button focus (small C++ addition: Description on UGDTButton).",
	vars: {
		"--bg": { value: "#000000", label: "Background" },
		"--shade": { value: "#000000eb", label: "Left shade" },
		"--text": { value: "#ffffff" },
		"--text-dim": { value: "#8e97a6", label: "Secondary text" },
		"--line": { value: "#ffffff1f", label: "Lines" },
		"--accent": { value: "#5ec8ff", label: "Accent" },
		"--warm": { value: "#ffb547", label: "Second accent" },
		"--card": { value: "#0e1620d9", label: "Card" },
		"--title-size": { value: "64px", min: 32, max: 120 },
		"--button-size": { value: "28px", min: 16, max: 48 },
		"--left": { value: "110px", label: "Left edge", min: 40, max: 300 },
		"--font": { value: "Orbitron", label: "Font" },
	},
	html: `
		<div class="screen">
			<img class="scene" src="assets/main-menu-ship.png" alt="">
			<div class="backdrop"></div>
			<div class="menu">
				<div class="kicker">GDT</div>
				<h1 class="title">SURVIVOR</h1>
				<div class="underline"></div>
				<button class="card focused" data-desc="Resume your run where you left it.">
					<span class="card-label">Continue</span>
					<span class="card-meta">Pilot <b>NOVA</b> <i>·</i> <span class="money">◆ 1 240 CR</span> <i>·</i> 3 upgrades</span>
				</button>
				<button class="btn" data-desc="Start a new run from sector 1. Your upgrades stay.">New Game</button>
				<div class="group-gap"></div>
				<button class="btn" data-desc="Fly together with friends.">Multiplayer</button>
				<button class="btn" data-desc="Best runs of all pilots.">Highscore</button>
				<button class="btn" data-desc="Graphics, sound and controls.">Settings</button>
				<nav class="extras">
					<button class="chip" data-desc="How to play.">Manual</button>
					<button class="chip" data-desc="The people behind GDT Survivor.">Credits</button>
					<button class="chip quit" data-desc="Back to the desktop.">Quit</button>
				</nav>
			</div>
			<div class="description"></div>
			<div class="footer">${GDTMockups.hints}<span class="version">v0.4 · Early Access</span></div>
		</div>`,
	structure: `WBP_MainMenu (UGDTMenuWidget)
└ CanvasPanel
  ├ Image (left shade gradient)                .backdrop
  ├ VerticalBox left                           .menu
  │ ├ TextBlock "GDT" (small, spaced)          .kicker
  │ ├ TextBlock "SURVIVOR"                     .title
  │ ├ Image (accent line)                      .underline
  │ ├ WBP_ContinueCard (UGDTButton)            .card     label; pilot (RunState), money + upgrade count
  │ │                                                    (MetaProgression)
  │ ├ WBP_ButtonBase  New Game                 .btn
  │ ├ Spacer                                   .group-gap
  │ ├ 3 × WBP_ButtonBase                       .btn
  │ └ HorizontalBox                            .extras   3 × WBP_ButtonBase (Style: chip)
  ├ TextBlock description of focused button    .description
  └ HorizontalBox hints + version              .footer   (CommonUI action widgets)
Navigation: vertical list, Left/Right inside the extras row; CommonUI handles keyboard, mouse and controller.`,
	css: `
		.screen { background: var(--bg); color: var(--text); font-family: var(--font); }
		.scene { right: 60px; filter: brightness(0.92); }
		.backdrop { position: absolute; inset: 0; background:
			linear-gradient(90deg, var(--shade) 0%, var(--shade) 34%, transparent 64%),
			linear-gradient(0deg, #000c 0%, transparent 22%); }
		.menu { position: absolute; left: var(--left); top: 110px; width: 620px; display: flex; flex-direction: column; align-items: flex-start; }
		.kicker { font-size: 18px; letter-spacing: 14px; color: var(--accent); font-weight: 700; }
		.title { margin: 4px 0 0; font-size: var(--title-size); font-weight: 900; letter-spacing: 6px; line-height: 1; }
		.underline { width: 100px; height: 4px; background: var(--accent); margin: 22px 0 44px; }
		button { all: unset; position: relative; cursor: pointer; box-sizing: border-box; }
		/* Focus: corner brackets + soft fill (one 9-slice texture in Unreal). */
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
		.card { width: 100%; padding: 22px 28px 20px; margin-bottom: 14px; background: var(--card);
			border-left: 4px solid var(--warm); display: grid; grid-template-columns: 1fr auto; row-gap: 10px; }
		.card.focused { background-color: var(--card); }
		.card-label { grid-column: 1 / -1; font-size: 40px; font-weight: 800; letter-spacing: 1px; }
		.card-meta { grid-column: 1 / -1; font-size: 17px; letter-spacing: 2px; color: var(--text-dim); }
		.card-meta i { color: var(--warm); font-style: normal; margin: 0 6px; }
		.card-meta b { color: var(--text); font-weight: 600; }
		.card-meta .money { color: var(--warm); font-weight: 700; }
		.btn { width: 100%; padding: 12px 28px; font-size: var(--button-size); font-weight: 600; letter-spacing: 1px; color: var(--text); opacity: 0.88; }
		.btn.focused { opacity: 1; }
		.group-gap { height: 22px; }
		.extras { display: flex; gap: 10px; margin: 34px 0 0 14px; padding-top: 22px; border-top: 1px solid var(--line); width: calc(100% - 14px); }
		.chip { padding: 10px 18px; font-size: 16px; letter-spacing: 2px; color: var(--text-dim); text-transform: uppercase; }
		.chip.focused { color: var(--text); }
		.chip.quit { margin-left: auto; }
		.chip.quit.focused { color: #ff6b5e; }
		.description { position: absolute; left: var(--left); bottom: 118px; width: 620px; padding-left: 28px; z-index: 2;
			font-size: 17px; letter-spacing: 1px; color: var(--text-dim); }
		.footer { display: flex; align-items: center; gap: 32px; position: absolute; left: var(--left); right: 70px; bottom: 50px;
			font-size: 17px; color: var(--text-dim); letter-spacing: 1px; }
		.footer .version { margin-left: auto; font-size: 13px; }`,
});
