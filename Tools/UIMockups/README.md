# UI Mockups

Design drafts for game screens as plain HTML/CSS. Open `index.html` in a browser (no build, no server).
Nothing is imported into Unreal: a chosen design is rebuilt there by hand, using **Build plan** (UMG structure,
colors as hex and Unreal linear values, sizes in Slate units).

- **Screen**: the structure of a menu (`screens/*.js`, taken from a screenshot of the game).
- **Design**: one look of a screen (`designs/*.js`). *Compare with* shows a second design next to it.
- **Input**: shows the control prompts for keyboard/mouse or controller. Mouse hover and arrow keys move the focus.
- Only free assets: fonts Orbitron (SIL OFL), prompts from `Content/GDTSurvivor/CommonUI/Images` (Xelu's prompts, CC0).
- **Values**: the design's CSS variables (colors, sizes, font). Changes are kept in the browser per design;
  *Reset values* goes back to the original.
- Add a design: copy a file in `designs/`, change `id`, `name`, `vars`, `css`, and add a `<script>` line to `index.html`.
- `improved.js`: shared values, base styles and a game stand-in of the "Current, improved" look; designs of that look
  use `GDTMockups.improvedVars()`, `improvedCss` and `gameScene` / `gameCss` instead of copying them.
- `index.html?screen=main-menu&design=improved&compare=current` opens a given choice (e.g. for screenshots).
