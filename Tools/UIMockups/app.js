// Page logic: pick a screen and a design (optionally a second one to compare), tune the design's values by hand,
// show the build plan for Unreal. Tuned values are kept in the browser (localStorage) per screen and design.
(function () {
	const $ = (id) => document.getElementById(id);
	const WIDTH = 1920;
	const HEIGHT = 1080;
	const params = new URLSearchParams(location.search);

	// ---------- Values ----------

	const storageKey = (design) => `gdt-mockup:${design.screen}:${design.id}`;

	function defaults(design) {
		const values = {};
		for (const [name, spec] of Object.entries(design.vars || {})) {
			values[name] = typeof spec === "object" ? spec.value : spec;
		}
		return values;
	}

	function values(design) {
		let own = {};
		try {
			own = JSON.parse(localStorage.getItem(storageKey(design)) || "{}");
		} catch {
			// Broken entry: use the defaults.
		}
		return Object.assign(defaults(design), own);
	}

	function setValue(design, name, value) {
		const own = JSON.parse(localStorage.getItem(storageKey(design)) || "{}");
		own[name] = value;
		localStorage.setItem(storageKey(design), JSON.stringify(own));
		applyValues();
	}

	const isColor = (v) => /^#([0-9a-f]{6}|[0-9a-f]{8})$/i.test(v);
	const isSize = (v) => /^-?\d+(\.\d+)?px$/.test(v);

	// ---------- Stages ----------

	const stages = []; // { design, host, frame }

	function screenOf(id) {
		return GDTMockups.screens.find((s) => s.id === id);
	}

	function designsOf(screenId) {
		return GDTMockups.designs.filter((d) => d.screen === screenId);
	}

	function buildStage(design) {
		const frame = document.createElement("div");
		frame.className = "stage-frame";
		const label = document.createElement("div");
		label.className = "stage-label";
		label.textContent = design.name;
		const host = document.createElement("div");
		host.className = "stage";
		const root = host.attachShadow({ mode: "open" });
		root.innerHTML = `<style>
			:host { all: initial; display: block; }
			.screen { position: relative; width: ${WIDTH}px; height: ${HEIGHT}px; overflow: hidden; }
			/* Defaults a design may override: the 3D scene at the bottom right (as in the game), no footer. */
			.scene { position: absolute; right: 70px; bottom: 0; height: 880px; pointer-events: none; mix-blend-mode: lighten; }
			.footer { display: none; }
			.menu, .footer, .telemetry { z-index: 2; }
			/* Prompts follow the last used input (toolbar "Input"), as CommonUI does in the game. */
			.screen:not([data-input=pad]) .pad, .screen[data-input=pad] .kb { display: none !important; }
			.hint img { height: 34px; vertical-align: middle; margin-right: 2px; }
			${design.css || ""}
		</style>${design.html || screenOf(design.screen).html}`;
		// Decoration of the design (e.g. asteroids, frames) goes behind the menu, into the screen.
		const screenElement = root.querySelector(".screen");
		if (design.decor && screenElement) {
			screenElement.insertAdjacentHTML("afterbegin", design.decor);
		}
		if (screenElement) {
			screenElement.dataset.input = $("sel-input").value;
			// Hover moves the focus (one highlight for mouse, keyboard and controller), like UGDTButton should.
			root.addEventListener("mouseover", (event) => {
				const button = event.target.closest("button");
				if (button) setFocus(root, button);
			});
			// Option rows: clicking an arrow changes the value, like the arrow buttons of the row widget.
			root.addEventListener("click", (event) => {
				const arrow = event.target.closest(".arrow");
				if (arrow) changeValue(arrow.closest("button"), Number(arrow.dataset.dir));
			});
			root.querySelectorAll("[data-options], [data-min]").forEach(renderRow);
			updateDescription(root);
		}
		frame.append(label, host);
		$("stages").appendChild(frame);
		stages.push({ design, host, frame });
	}

	// The focused entry; a design may show its data-desc in a .description element.
	function setFocus(root, button) {
		root.querySelectorAll("button.focused").forEach((b) => b.classList.remove("focused"));
		button.classList.add("focused");
		updateDescription(root);
	}

	function updateDescription(root) {
		const target = root.querySelector(".description");
		const focused = root.querySelector("button.focused");
		if (target) target.textContent = (focused && focused.dataset.desc) || "";
	}

	// An option row shows its current choice (data-options + data-index) or value (data-min/max/step/value).
	function renderRow(row) {
		const value = row.querySelector(".value");
		if (row.dataset.options) {
			const options = row.dataset.options.split("|");
			const index = Number(row.dataset.index);
			value.textContent = options[index];
			row.querySelector(".pips").innerHTML = options.map((_, i) => `<i class="${i === index ? "on" : ""}"></i>`).join("");
		} else {
			const min = Number(row.dataset.min), max = Number(row.dataset.max), current = Number(row.dataset.value);
			const decimals = (row.dataset.step.split(".")[1] || "").length;
			value.textContent = current.toFixed(decimals) + (row.dataset.unit || "");
			const filled = Math.round(((current - min) / (max - min)) * 10);
			row.querySelector(".bar").innerHTML = Array.from({ length: 10 }, (_, i) => `<i class="${i < filled ? "on" : ""}"></i>`).join("");
		}
	}

	// Left/Right on an option row: next/previous choice (wraps around) or value step (stops at the ends).
	function changeValue(row, delta) {
		if (!row) return;
		if (row.dataset.options) {
			const count = row.dataset.options.split("|").length;
			row.dataset.index = (Number(row.dataset.index) + delta + count) % count;
		} else if (row.dataset.min) {
			const step = Number(row.dataset.step);
			const next = Number(row.dataset.value) + delta * step;
			row.dataset.value = Math.min(Number(row.dataset.max), Math.max(Number(row.dataset.min), Math.round(next / step) * step));
		} else {
			return;
		}
		renderRow(row);
	}

	// Up/Down (W/S) move the focus in the first stage; Left/Right (A/D) change a focused option row, else move the focus.
	document.addEventListener("keydown", (event) => {
		if (event.target.matches("input, select, textarea") || !stages.length) return;
		const vertical = { ArrowDown: 1, s: 1, ArrowUp: -1, w: -1 }[event.key];
		const horizontal = { ArrowRight: 1, d: 1, ArrowLeft: -1, a: -1 }[event.key];
		if (!vertical && !horizontal) return;
		event.preventDefault();
		const root = stages[0].host.shadowRoot;
		const buttons = [...root.querySelectorAll("button")];
		const focused = root.querySelector("button.focused");
		if (horizontal && focused && (focused.dataset.options || focused.dataset.min)) {
			changeValue(focused, horizontal);
			return;
		}
		const index = buttons.indexOf(focused);
		const delta = vertical || horizontal;
		setFocus(root, buttons[(index + delta + buttons.length) % buttons.length]);
	});

	function applyValues() {
		for (const stage of stages) {
			for (const [name, value] of Object.entries(values(stage.design))) {
				stage.host.style.setProperty(name, value);
			}
		}
	}

	function fitStages() {
		for (const stage of stages) {
			const available = stage.frame.clientWidth;
			const scale = Math.min(available / WIDTH, (stage.frame.clientHeight - 24) / HEIGHT);
			stage.host.style.transform = `scale(${scale})`;
			stage.host.style.width = `${WIDTH}px`;
			stage.host.style.height = `${HEIGHT}px`;
			stage.frame.style.setProperty("--scaled-height", `${HEIGHT * scale}px`);
		}
	}

	// ---------- Values panel ----------

	function colorEditor(design, name, value) {
		const wrapper = document.createElement("span");
		const picker = document.createElement("input");
		picker.type = "color";
		picker.value = value.slice(0, 7);
		const alpha = document.createElement("input");
		alpha.type = "range";
		alpha.min = 0;
		alpha.max = 255;
		alpha.value = value.length === 9 ? parseInt(value.slice(7), 16) : 255;
		alpha.title = "Opacity";
		const update = () => {
			const a = Number(alpha.value);
			setValue(design, name, picker.value + (a === 255 ? "" : a.toString(16).padStart(2, "0")));
		};
		picker.oninput = update;
		alpha.oninput = update;
		wrapper.append(picker, alpha);
		return wrapper;
	}

	function sizeEditor(design, name, value, spec) {
		const wrapper = document.createElement("span");
		const range = document.createElement("input");
		range.type = "range";
		range.min = spec.min ?? 0;
		range.max = spec.max ?? 200;
		range.step = spec.step ?? 1;
		const number = document.createElement("input");
		number.type = "number";
		number.step = spec.step ?? 1;
		range.value = number.value = parseFloat(value);
		range.oninput = () => { number.value = range.value; setValue(design, name, `${range.value}px`); };
		number.onchange = () => { range.value = number.value; setValue(design, name, `${number.value}px`); };
		wrapper.append(range, number);
		return wrapper;
	}

	function renderPanel(design) {
		$("panel-title").textContent = `Values: ${design.name}`;
		$("panel-notes").textContent = design.notes || "";
		const container = $("panel-values");
		container.innerHTML = "";
		const current = values(design);
		for (const [name, rawSpec] of Object.entries(design.vars || {})) {
			const spec = typeof rawSpec === "object" ? rawSpec : { value: rawSpec };
			const value = current[name];
			const row = document.createElement("div");
			row.className = "row";
			const label = document.createElement("label");
			label.textContent = spec.label || name.replace(/^--/, "").replace(/-/g, " ");
			label.title = name;
			let editor;
			if (isColor(value)) {
				editor = colorEditor(design, name, value);
			} else if (isSize(value)) {
				editor = sizeEditor(design, name, value, spec);
			} else {
				editor = document.createElement("input");
				editor.type = "text";
				editor.value = value;
				editor.onchange = () => setValue(design, name, editor.value);
			}
			row.append(label, editor);
			container.appendChild(row);
		}
	}

	// ---------- Build plan ----------

	// sRGB (0..255) → linear 0..1, the values Unreal's color picker shows as "Linear".
	const toLinear = (c) => {
		const s = c / 255;
		return s <= 0.04045 ? s / 12.92 : Math.pow((s + 0.055) / 1.055, 2.4);
	};

	function describeValue(value) {
		if (!isColor(value)) {
			return value;
		}
		const [r, g, b] = [1, 3, 5].map((i) => parseInt(value.slice(i, i + 2), 16));
		const a = value.length === 9 ? parseInt(value.slice(7), 16) / 255 : 1;
		const f = (n) => n.toFixed(3);
		return `${value.slice(0, 7).toUpperCase()}  opacity ${a.toFixed(2)}  →  Unreal linear (R=${f(toLinear(r))},G=${f(toLinear(g))},B=${f(toLinear(b))},A=${f(a)})`;
	}

	function buildPlan(design) {
		const screen = screenOf(design.screen);
		const lines = [
			`Screen: ${screen.name}`,
			`Design: ${design.name}`,
			design.notes ? `Notes:  ${design.notes}` : null,
			"",
			"Structure (UMG):",
			design.structure || screen.structure || "(not described)",
			"",
			`Values (sizes in px of a ${WIDTH}×${HEIGHT} screen = Slate units at DPI scale 1):`,
		].filter((line) => line !== null);
		for (const [name, value] of Object.entries(values(design))) {
			lines.push(`  ${name.padEnd(20)} ${describeValue(value)}`);
		}
		lines.push("", "CSS of the design (for details such as gradients and shadows):", design.css.trim());
		return lines.join("\n");
	}

	// ---------- Selection ----------

	function fillSelect(select, items, selected) {
		select.innerHTML = "";
		for (const item of items) {
			select.add(new Option(item.name, item.id));
		}
		if (selected && items.some((i) => i.id === selected)) {
			select.value = selected;
		}
	}

	function selectedDesign(select) {
		return designsOf($("sel-screen").value).find((d) => d.id === select.value);
	}

	function render() {
		const screenId = $("sel-screen").value;
		localStorage.setItem("gdt-mockup:screen", screenId);
		localStorage.setItem(`gdt-mockup:design:${screenId}`, $("sel-design").value);
		$("stages").innerHTML = "";
		stages.length = 0;
		const primary = selectedDesign($("sel-design"));
		if (!primary) {
			$("stages").innerHTML = `<p class="muted">No design for this screen yet.</p>`;
			return;
		}
		buildStage(primary);
		const comparing = $("chk-compare").checked && selectedDesign($("sel-compare"));
		$("stages").classList.toggle("compare", !!comparing);
		if (comparing) {
			buildStage(selectedDesign($("sel-compare")));
		}
		applyValues();
		fitStages();
		renderPanel(primary);
	}

	function onScreenChanged(preferredDesign, preferredCompare) {
		const screenId = $("sel-screen").value;
		const designs = designsOf(screenId);
		fillSelect($("sel-design"), designs, preferredDesign || localStorage.getItem(`gdt-mockup:design:${screenId}`));
		fillSelect($("sel-compare"), designs, preferredCompare || (designs[1] && designs[1].id));
		render();
	}

	$("sel-screen").onchange = () => onScreenChanged();
	$("sel-input").onchange = () => {
		localStorage.setItem("gdt-mockup:input", $("sel-input").value);
		for (const stage of stages) {
			stage.host.shadowRoot.querySelector(".screen").dataset.input = $("sel-input").value;
		}
	};
	$("sel-input").value = params.get("input") || localStorage.getItem("gdt-mockup:input") || "kb";
	$("sel-design").onchange = render;
	$("sel-compare").onchange = render;
	$("chk-compare").onchange = () => {
		$("sel-compare").disabled = !$("chk-compare").checked;
		render();
	};
	$("btn-reset").onclick = () => {
		const design = selectedDesign($("sel-design"));
		if (design && confirm(`Reset all values of "${design.name}" to the original?`)) {
			localStorage.removeItem(storageKey(design));
			render();
		}
	};
	$("btn-plan").onclick = () => {
		const design = selectedDesign($("sel-design"));
		if (!design) return;
		$("plan-text").textContent = buildPlan(design);
		$("dlg-plan").showModal();
	};
	$("btn-copy").onclick = () => navigator.clipboard.writeText($("plan-text").textContent);
	window.addEventListener("resize", fitStages);

	// URL parameters (?screen=main-menu&design=improved&compare=current) override the last choice.
	fillSelect($("sel-screen"), GDTMockups.screens, params.get("screen") || localStorage.getItem("gdt-mockup:screen"));
	if (params.get("compare")) {
		$("chk-compare").checked = true;
		$("sel-compare").disabled = false;
	}
	onScreenChanged(params.get("design"), params.get("compare"));
})();
