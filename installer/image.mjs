import { cleanPreset, supportedGames, supportedThemes, supportsNewArcade, supportsSwitchback, themes } from "./presets.mjs?v=firmware-v5-2";

export const PRESET_MARKER = new TextEncoder().encode("MCPRESETv1::DATA");
export const bytesToHex = (bytes) => Array.from(bytes, (v) => v.toString(16).padStart(2, "0")).join("");
export async function sha256(bytes) {
  return new Uint8Array(await crypto.subtle.digest("SHA-256", bytes));
}
export function equalBytes(a, b) {
  return a.length === b.length && a.every((value, i) => value === b[i]);
}

function imageSegments(data) {
  if (data.length < 24 || data[0] !== 0xe9 || data[23] !== 1) throw new Error("Unexpected ESP firmware image.");
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const segments = [];
  let end = 24;
  for (let index = 0; index < data[1]; index++) {
    if (end + 8 > data.length) throw new Error("Incomplete firmware segment header.");
    const length = view.getUint32(end + 4, true);
    const start = end + 8;
    end = start + length;
    if (end > data.length) throw new Error("Incomplete firmware segment.");
    segments.push({ start, end });
  }
  const digestAt = (end + 16) & ~15;
  if (digestAt + 32 !== data.length) throw new Error("Unsupported firmware footer.");
  return { segments, digestAt };
}

export async function personalizeImage(original, request, id = crypto.getRandomValues(new Uint32Array(1))[0] || 1, firmwareVersion) {
  const options = cleanPreset(request);
  const allowed = supportedGames(options.display, firmwareVersion);
  const selectedGames = allowed.reduce((bits, game) => bits | (options.games.includes(game.id) ? 1 << game.bit : 0), 0);
  if (!selectedGames) throw new Error("Select at least one game for this display.");
  // Distinguish an explicit Switchback choice from older stored game selections.
  let mask = selectedGames;
  if (options.display === "tft" && supportsSwitchback(firmwareVersion)) mask |= 1 << 15;

  const data = original.slice();
  const { segments, digestAt } = imageSegments(data);
  let presetAt = -1;
  for (const { start, end } of segments) {
    for (let i = start; i + PRESET_MARKER.length + 20 <= end; i++) {
      if (data[i] !== PRESET_MARKER[0] || !PRESET_MARKER.every((value, j) => value === data[i + j])) continue;
      if (presetAt !== -1) throw new Error("Duplicate firmware preset record.");
      presetAt = i + PRESET_MARKER.length;
    }
  }
  if (presetAt === -1 || !data.subarray(presetAt, presetAt + 20).every((byte) => byte === 0)) {
    throw new Error("Firmware preset slot is missing or already customized.");
  }
  let flags = 1;
  if (options.display === "tft" && supportsNewArcade(firmwareVersion)) flags |= 128;
  if (options.name) flags |= 2;
  const setTheme = options.display === "tft" && supportedThemes(firmwareVersion).includes(options.theme);
  if (setTheme) flags |= 4;
  if (options.sound !== "keep") flags |= 8 | (options.sound === "on" ? 16 : 0);
  if (options.music !== "keep") flags |= 32 | (options.music === "on" ? 64 : 0);
  const payload = new DataView(data.buffer, data.byteOffset + presetAt, 20);
  payload.setUint32(0, id, true);
  payload.setUint16(4, mask, true);
  payload.setUint8(6, flags);
  payload.setUint8(7, setTheme ? themes.indexOf(options.theme) : 0);
  data.set(new TextEncoder().encode(options.name), presetAt + 8);

  // ESP32-S3 checksum covers segment data. The digest covers the image through that checksum.
  let checksum = 0xef;
  for (const { start, end } of segments) {
    for (let i = start; i < end; i++) checksum ^= data[i];
  }
  data[digestAt - 1] = checksum;
  data.set(await sha256(data.subarray(0, digestAt)), digestAt);
  return data;
}
