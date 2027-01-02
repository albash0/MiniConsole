export const games = [
  ["snake", "Snake", 0], ["tetris", "Tetris / Block Battle", 1], ["breakout", "Breakout", 2],
  ["invaders", "Invaders", 3], ["sokoban", "Sokoban", 4], ["snes", "SNES", 5],
  ["motorways", "Micro Motorways", 6], ["partners", "Pocket Partners (2–4 consoles)", 7],
  ["game-boy", "Game Boy / Color", 8], ["flip-7", "Flip 7", 10], ["oregon-trail", "Oregon Trail", 11],
  ["switchback-sprint", "Switchback Sprint (2–5 consoles)", 12],
  ["fuse-yard", "Fuse Yard (solo or 2–5 consoles)", 13], ["redline-relay", "Redline Relay", 14],
].map(([id, label, bit]) => ({ id, label, bit }));

export const themes = ["Cyan", "Amber", "Violet", "Mint", "Mono", "Light",
  "Rose", "Lavender", "Sage", "Sky", "Peach", "Evergreen"];
export const newArcadeGames = ["fuse-yard", "redline-relay"];
export const incompatibleGames = selected => selected.includes("snes") && newArcadeGames.some(id => selected.includes(id));
const tftOnly = new Set(["game-boy", "snes", "switchback-sprint", ...newArcadeGames]);
function versionAtLeast(version, minimum) {
  if (!version) return true;
  const match = /^v(\d+)[.](\d+)(?:[.](\d+))?(?:-beta)?$/.exec(version);
  if (!match) return false;
  const actual = [Number(match[1]), Number(match[2]), Number(match[3] ?? 0)];
  for (let i = 0; i < minimum.length; i++) {
    const digit = actual[i] ?? 0;
    if (digit !== minimum[i]) return digit > minimum[i];
  }
  return true;
}

export const supportsSwitchback = (version) => versionAtLeast(version, [4, 8, 2]);
export const supportsNewArcade = (version) => versionAtLeast(version, [5, 2, 0]);
export const supportedThemes = (version) => versionAtLeast(version, [4, 7, 1])
  ? themes : themes.filter((theme) => theme !== "Evergreen");
export const supportedGames = (display, version) => games.filter(({id}) =>
  (display === "tft" || !tftOnly.has(id)) &&
  (id !== "switchback-sprint" || supportsSwitchback(version)) &&
  (!newArcadeGames.includes(id) || supportsNewArcade(version)));

export function bundleFor(display, selected, builds) {
  if (display === "tft" && incompatibleGames(selected)) return undefined;
  if (display === "tft" && !selected.includes("snes") && !selected.includes("doom")) {
    const variant = selected.includes("game-boy") ? "tft-standard" : "tft-arcade";
    if (builds?.[variant]) return variant;
  }
  return display + "-full";
}

export function cleanPreset(value) {
  // Existing saved/exported presets survive the retired Doom and Crown IDs.
  if (Array.isArray(value?.games)) value = {...value, games: [...new Set(value.games.map(
    id => id === "doom" ? "snes" : id === "crown" ? "partners" : id))]};
  const validDisplay = [undefined, "tft", "oled"].includes(value?.display);
  const name = typeof value?.name === "string" ? value.name.trim() : "";
  const title = typeof value?.title === "string" ? value.title.trim() : "";
  if (!title || title.length > 40 || !validDisplay || !Array.isArray(value?.games) ||
      !value.games.length || value.games.some((id) => !games.some((game) => game.id === id)) ||
      (value.display === "oled" && !value.games.some((id) => !tftOnly.has(id))) ||
      !/^[a-zA-Z0-9 _-]{0,10}$/.test(name)) {
    throw new Error("Each preset needs a title, at least one supported game, and a valid console name.");
  }
  function audio(key) {
    if (value[key] !== undefined && !["keep", "on", "off"].includes(value[key])) {
      throw new Error("Sound and music must use keep, on, or off.");
    }
    return value[key] ?? "keep";
  }
  const theme = value.theme ?? "keep";
  if (theme !== "keep" && !themes.includes(theme)) throw new Error("Unknown theme in preset.");
  return {
    title, ...(value.display ? { display: value.display } : {}),
    games: games.filter(({id}) => value.games.includes(id)).map(({id}) => id),
    name, theme, sound: audio("sound"), music: audio("music"),
  };
}

export function readPresets(data) {
  if (data?.version !== 1 || !Array.isArray(data.presets) || data.presets.length > 100) {
    throw new Error("Choose a MiniConsole presets JSON file with up to 100 presets.");
  }
  const result = data.presets.map(cleanPreset);
  if (new Set(result.map(({title}) => title.toLowerCase())).size !== result.length) {
    throw new Error("Use a different title for each preset.");
  }
  return result;
}

export const encodePresets = (presets) => JSON.stringify({ version: 1, presets }, null, 2) + "\n";
