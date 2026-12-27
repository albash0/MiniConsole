import { bundleFor, cleanPreset, encodePresets, incompatibleGames, newArcadeGames, readPresets, supportedGames, supportedThemes, supportsNewArcade, themes } from "./presets.mjs?v=firmware-v5-2";
import { personalizeImage } from "./image.mjs?v=firmware-v5-2";
import { checkedFile, flashConsole } from "./flash.mjs?v=firmware-v5-2";

const el = (id) => document.getElementById(id);
const ui = {
  presets: el("presets"), games: el("games"), summary: el("game-summary"),
  version: el("firmware-version"),
  name: el("console-name"), theme: el("theme"), sound: el("sound"), music: el("music"),
  display: el("summary-display"), build: el("summary-build"), size: el("summary-size"),
  flash: el("flash"), download: el("download"), feedback: el("feedback"), progress: el("progress"),
  save: el("save"), saveDialog: el("save-dialog"), title: el("preset-name"),
  manage: el("manage-dialog"), import: el("import-file"), saved: el("saved-list"),
};
const storageKey = "miniconsole-installer-presets-v1";
const diags = [];
let catalog, selectedVersion, defaults = [], custom = [], active = "", display = "tft", selected = [], busy = false;

function status(message, error = false) {
  ui.feedback.textContent = message;
  ui.feedback.classList.toggle("error", error);
}
function button(label, className, onClick) {
  const result = document.createElement("button");
  result.type = "button";
  result.className = className;
  result.textContent = label;
  result.addEventListener("click", onClick);
  return result;
}
function labelForDisplay(value) { return value === "tft" ? "1.14″ TFT" : "0.96″ OLED"; }
function selectedGames() { return supportedGames(display, selectedVersion).filter(({id}) => selected.includes(id)).map(({id}) => id); }
function config(title = "Custom setup") {
  return cleanPreset({ title, display, games: selectedGames(), name: ui.name.value,
    theme: display === "tft" && supportedThemes(selectedVersion).includes(ui.theme.value) ? ui.theme.value : "keep", sound: ui.sound.value, music: ui.music.value });
}
function availableBundle() {
  if (!catalog) return undefined;
  const builds = selectedVersion === catalog.firmwareVersion ? catalog.bundles : catalog.archives?.[selectedVersion];
  return builds?.[bundleFor(display, selectedGames(), builds)];
}
function updateSummary() {
  const bundle = availableBundle();
  const count = selectedGames().length;
  ui.display.textContent = labelForDisplay(display);
  ui.build.textContent = count ? (bundle ? `${selectedVersion} · ${bundle.title}` : "—") : "Select a game";
  ui.size.textContent = bundle && count ? (bundle.app.bytes / 1024).toFixed(0) + " KiB" : "—";
  const conflict = incompatibleGames(selectedGames());
  ui.summary.textContent = conflict ? "Choose SNES or the two new arcade games" : count + " selected";
  ui.flash.disabled = busy || !bundle || !count || !navigator.serial;
  ui.download.disabled = busy || !bundle || !count;
  ui.version.disabled = busy || !catalog;
  document.querySelector(".sections").inert = busy;
  document.querySelector(".screen-picker").inert = busy;
  document.querySelectorAll('[name="mode"]').forEach((input) => { input.disabled = busy; });
}
function renderGames() {
  ui.games.replaceChildren();
  for (const { id, label } of supportedGames(display, selectedVersion)) {
    const item = document.createElement("label");
    item.className = "game";
    const check = document.createElement("input");
    check.type = "checkbox";
    check.checked = selected.includes(id);
    check.addEventListener("change", () => {
      selected = check.checked ? [...selected, id] : selected.filter((key) => key !== id);
      if (check.checked && incompatibleGames(selected)) {
        selected = id === "snes" ? selected.filter(key => !newArcadeGames.includes(key)) : selected.filter(key => key !== "snes");
        renderGames();
      }
      updateSummary();
    });
    item.append(check, document.createTextNode(label));
    ui.games.append(item);
  }
}
function renderPresets() {
  ui.presets.replaceChildren();
  for (const [group, presets] of [["built-in", defaults], ["custom", custom]]) {
    presets.forEach((preset) => {
      if (group === "built-in" && preset.display && preset.display !== display) return;
      if (group === "built-in" && preset.theme !== "keep" && !supportedThemes(selectedVersion).includes(preset.theme)) return;
      const id = group + ":" + preset.title.toLowerCase();
      const card = button("", "preset", () => apply(preset, id));
      card.setAttribute("aria-pressed", String(id === active));
      const title = document.createElement("strong");
      title.textContent = preset.title;
      const detail = document.createElement("small");
      const presetDisplay = preset.display ?? display;
      const count = supportedGames(presetDisplay, selectedVersion).filter(({id}) => preset.games.includes(id)).length;
      detail.textContent = group === "custom" ? labelForDisplay(presetDisplay) + " · " + count + " games" : count + " games";
      card.append(title, detail);
      ui.presets.append(card);
    });
  }
}
function updateDisplay() {
  document.querySelectorAll("[data-display]").forEach((item) => {
    item.setAttribute("aria-pressed", String(item.dataset.display === display));
  });
  ui.theme.disabled = display === "oled";
  el("select-all").textContent = display === "tft" && supportsNewArcade(selectedVersion) ? "Select arcade library" : "Select all";
  const allowedThemes = supportedThemes(selectedVersion);
  for (const option of ui.theme.options) {
    option.hidden = option.disabled = option.value !== "keep" && !allowedThemes.includes(option.value);
  }
  if (ui.theme.selectedOptions[0]?.disabled) ui.theme.value = "keep";
  renderGames();
  renderPresets();
  updateSummary();
}
function apply(preset, id) {
  display = preset.display ?? display;
  active = id;
  selected = [...preset.games];
  ui.name.value = preset.name; ui.theme.value = preset.theme;
  ui.sound.value = preset.sound; ui.music.value = preset.music;
  updateDisplay();
}
function store(presets) {
  localStorage.setItem(storageKey, encodePresets(presets));
  custom = presets;
  renderPresets();
}
function savedPreset() {
  return custom.find(({title}) => "custom:" + title.toLowerCase() === active);
}
function download(data, name, type) {
  const url = URL.createObjectURL(new Blob([data], {type}));
  const link = document.createElement("a");
  link.href = url; link.download = name; link.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}
function renderSaved() {
  ui.saved.replaceChildren();
  for (const preset of custom) {
    const item = document.createElement("div");
    item.className = "saved-item";
    const title = document.createElement("span");
    title.textContent = preset.title;
    item.append(title,
      button("Load", "quiet", () => { apply(preset, "custom:" + preset.title.toLowerCase()); ui.manage.close(); }),
      button("Remove", "quiet", () => {
        try {
          store(custom.filter((other) => other !== preset));
          if (savedPreset() === undefined && active.startsWith("custom:")) { active = ""; renderPresets(); }
          renderSaved();
        } catch { el("manage-error").textContent = "This browser could not update local storage."; }
      }));
    ui.saved.append(item);
  }
  if (!custom.length) ui.saved.textContent = "Your saved presets will appear here.";
  el("export").disabled = !custom.length;
}
function confirmReplace() {
  const dialog = el("replace-dialog");
  return new Promise((resolve) => {
    dialog.returnValue = "cancel";
    dialog.addEventListener("close", () => resolve(dialog.returnValue === "replace"), {once: true});
    dialog.showModal();
  });
}
function showSave() {
  if (!selectedGames().length) { status("Select at least one game before saving.", true); return; }
  const saved = savedPreset();
  el("save-error").textContent = "";
  ui.title.value = saved?.title ?? "";
  ui.saveDialog.showModal();
  ui.title.select();
}

for (const theme of themes) ui.theme.add(new Option(theme, theme));
document.querySelectorAll("[data-display]").forEach((item) => {
  item.addEventListener("click", () => {
    if (display === item.dataset.display) return;
    display = item.dataset.display;
    updateDisplay();
  });
});
ui.version.addEventListener("change", () => {
  selectedVersion = ui.version.value;
  updateDisplay();
});
el("select-all").addEventListener("click", () => {
  selected = supportedGames(display, selectedVersion).map(({id}) => id);
  if (incompatibleGames(selected)) selected = selected.filter(id => id !== "snes");
  renderGames(); updateSummary();
});
el("save").addEventListener("click", showSave);
el("save-form").addEventListener("submit", (event) => {
  event.preventDefault();
  try {
    const next = config(ui.title.value);
    const prior = savedPreset();
    const existing = custom.find(({title}) => title.toLowerCase() === next.title.toLowerCase());
    if (existing && existing !== prior) throw new Error("That name is already in use. Load that preset to change it.");
    if (existing === prior && prior) store(custom.map((item) => item === prior ? next : item));
    else {
      if (custom.length >= 100) throw new Error("You can save up to 100 presets in the browser.");
      store([...custom, next]);
    }
    apply(next, "custom:" + next.title.toLowerCase());
    ui.saveDialog.close();
    status("Preset saved in this browser.");
  } catch (error) { el("save-error").textContent = error.message; }
});
el("manage").addEventListener("click", () => {
  el("manage-error").textContent = ""; renderSaved(); ui.manage.showModal();
});
document.querySelectorAll("[data-close]").forEach((item) => {
  item.addEventListener("click", () => el(item.dataset.close).close());
});
el("export").addEventListener("click", () => download(encodePresets(custom), "miniconsole-presets.json", "application/json"));
el("import").addEventListener("click", () => ui.import.click());
ui.import.addEventListener("change", async () => {
  try {
    const file = ui.import.files[0];
    if (!file) return;
    if (file.size > 100000) throw new Error("That file is too large for a preset collection.");
    const incoming = readPresets(JSON.parse(await file.text()));
    const combined = new Map(custom.map((p) => [p.title.toLowerCase(), p]));
    for (const preset of incoming) {
      let result = preset;
      for (let i = 2; combined.has(result.title.toLowerCase()); ++i)
        result = {...preset, title: preset.title.slice(0, 34) + " (" + i + ")"};
      combined.set(result.title.toLowerCase(), result);
    }
    if (combined.size > 100) throw new Error("You can save up to 100 presets in the browser.");
    store([...combined.values()]);
    el("manage-error").textContent = "";
    renderSaved();
  } catch (error) { el("manage-error").textContent = "Import failed. " + error.message; }
  finally { ui.import.value = ""; }
});
ui.download.addEventListener("click", async () => {
  try {
    const choice = config();
    const bundle = availableBundle();
    const image = await personalizeImage(await checkedFile(bundle.app), choice, undefined, bundle.firmwareVersion);
    download(image, "miniconsole-" + bundle.firmwareVersion + "-" + bundle.app.path.split("/").at(-2) + ".bin", "application/octet-stream");
    status("App image downloaded.");
  } catch (error) { status(error.message, true); }
});
ui.flash.addEventListener("click", async () => {
  try {
    const choice = config(), bundle = availableBundle();
    const mode = document.querySelector('[name="mode"]:checked').value;
    busy = true; updateSummary();
    ui.progress.hidden = false; ui.progress.value = 0;
    status(await flashConsole({ catalog, bundle, preset: choice, mode, confirmLayout: confirmReplace,
      status, progress: (value) => { ui.progress.value = value; } }));
  } catch (error) {
    const cancelled = error.name === "NotFoundError";
    status(cancelled ? "USB selection cancelled." : error.message, !cancelled);
    ui.progress.hidden = true;
  } finally { busy = false; updateSummary(); }
});

try {
  if (localStorage.getItem(storageKey)) custom = readPresets(JSON.parse(localStorage.getItem(storageKey)));
} catch { diags.push("Saved presets could not be read."); }
const response = await fetch("presets.json", {cache:"no-cache"}).catch(() => null);
try { if (response?.ok) defaults = readPresets(await response.json()); }
catch { diags.push("The preset catalog could not be read."); }
if (!defaults.length) {
  defaults = [cleanPreset({title:"Arcade library", games:supportedGames("tft").map(({id}) => id).filter(id => id !== "snes")})];
}
apply(defaults[0], "built-in:" + defaults[0].title.toLowerCase());
try {
  const response = await fetch("firmware/catalog.json", {cache:"no-cache"});
  if (!response.ok) throw new Error("Firmware build files are unavailable.");
  const data = await response.json();
  if (data.version !== 1) throw new Error("Unsupported firmware catalog.");
  catalog = data;
  selectedVersion = catalog.firmwareVersion;
  ui.version.replaceChildren(new Option(selectedVersion + " (latest)", selectedVersion));
  for (const version of Object.keys(catalog.archives ?? {})) ui.version.add(new Option(version, version));
  updateDisplay();
  if (!navigator.serial) diags.push("Use desktop Chrome or Edge to flash over USB.");
} catch (error) { diags.push(error.message); }
updateSummary();
status(diags.join(" ") || "Connect a console with a USB data cable.", !catalog);
