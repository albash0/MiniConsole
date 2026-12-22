export const games = [
  ["snake", "Snake"], ["tetris", "Tetris / Block Battle"], ["breakout", "Breakout"],
  ["invaders", "Invaders"], ["sokoban", "Sokoban"], ["doom", "Doom"],
  ["motorways", "Micro Motorways"], ["partners", "Pocket Partners"],
  ["game-boy", "Game Boy / Color"], ["crown", "Pocket Crown"],
].map(([id, label], bit) => ({ id, label, bit }));

export const themes = ["Cyan", "Amber", "Violet", "Mint", "Mono", "Light",
  "Rose", "Lavender", "Sage", "Sky", "Peach"];
export const supportedGames = (display) => games.filter(({id}) => display === "tft" || id !== "game-boy");

export function bundleFor(display, selected) {
  const doom = selected.includes("doom");
  const gb = display === "tft" && selected.includes("game-boy");
  return display + "-" + (doom && (gb || display === "oled") ? "full" : doom ? "doom" : gb ? "gameboy" : "arcade");
}

export function cleanPreset(value) {
  const validDisplay = [undefined, "tft", "oled"].includes(value?.display);
  const name = typeof value?.name === "string" ? value.name.trim() : "";
  const title = typeof value?.title === "string" ? value.title.trim() : "";
  if (!title || title.length > 40 || !validDisplay || !Array.isArray(value?.games) ||
      !value.games.length || value.games.some((id) => !games.some((game) => game.id === id)) ||
      (value.display === "oled" && !value.games.some((id) => id !== "game-boy")) ||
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
