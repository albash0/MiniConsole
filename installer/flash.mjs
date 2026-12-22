import { bytesToHex, equalBytes, personalizeImage, sha256 } from "./image.mjs";

const PARTITIONS = 0x8000, APP = 0x10000, DOOM = 0x1e0000;
const browserLibrary = "https://unpkg.com/esptool-js@0.7.1/bundle.js";
const flashHashLibrary = "https://unpkg.com/hash-wasm@4.12.0/dist/index.esm.js";

export async function checkedFile(entry) {
  const response = await fetch(entry.path);
  if (!response.ok) throw new Error("Could not download " + (entry.label || entry.path) + ".");
  const data = new Uint8Array(await response.arrayBuffer());
  if (data.length !== entry.bytes || bytesToHex(await sha256(data)) !== entry.sha256)
    throw new Error((entry.label || "Firmware file") + " failed its integrity check.");
  return data;
}

export async function planFlash(loader, catalog, bundle, preset, mode, confirmLayout, readFile = checkedFile) {
  const table = await readFile(catalog.partitions);
  const oldTable = await loader.readFlash(PARTITIONS, 4096);
  if (oldTable.length !== 4096) throw new Error("The console returned an incomplete partition table.");
  const compatible = equalBytes(table, oldTable.subarray(0, table.length));
  const blank = oldTable.every((byte) => byte === 0xff);
  if (mode === "update" && !compatible)
    throw new Error(blank ? "This board is blank. Select First-time install." :
      "This board uses a different flash layout. Select First-time install to review replacing it.");
  if (!compatible && !blank && !(await confirmLayout())) return null;

  const app = await personalizeImage(await readFile(bundle.app), preset);
  if (app.length > catalog.appCapacity) throw new Error("Application image exceeds the MiniConsole flash partition.");
  const files = [];
  if (mode === "install") {
    files.push({ address: 0, data: await readFile(bundle.bootloader) },
      { address: PARTITIONS, data: table }, { address: 0xe000, data: await readFile(catalog.bootApp) });
  }
  files.push({ address: APP, data: app });
  if (bundle.doom) {
    // Leave existing verified shareware bytes in place when updating.
    const current = mode === "update" && compatible ?
      await loader.flashMd5sum(DOOM, catalog.doomAsset.bytes) : "";
    if (current?.toLowerCase() !== catalog.doomAsset.md5) {
      const data = await readFile(catalog.doomAsset);
      files.push({ address: DOOM, data });
    }
  }
  return files;
}

export async function flashConsole({ catalog, bundle, preset, mode, confirmLayout, progress, status }) {
  if (!navigator.serial) throw new Error("Open this installer in desktop Chrome or Edge to connect over USB.");
  const port = await navigator.serial.requestPort();
  status("Connecting to the ESP32-S3…");
  const [{ ESPLoader, Transport }, { createMD5 }] = await Promise.all([
    import(browserLibrary), import(flashHashLibrary),
  ]);
  const flashHash = await createMD5();
  const transport = new Transport(port);
  try {
    // At the ROM rate USB-Serial/JTAG can keep the same port open through setup.
    const loader = new ESPLoader({ transport, baudrate: 115200, romBaudrate: 115200 });
    await loader.main();
    if (loader.chip.CHIP_NAME !== "ESP32-S3") throw new Error("This installer expects an ESP32-S3 console.");
    status("Checking the console and preparing firmware…");
    const files = await planFlash(loader, catalog, bundle, preset, mode, confirmLayout);
    if (files === null) { await loader.after().catch(() => {}); return "Installation cancelled."; }
    const total = files.reduce((size, file) => size + file.data.length, 0);
    status("Writing and verifying firmware. Leave the console connected.");
    await loader.writeFlash({
      fileArray: files, flashSize: "keep", flashMode: "keep", flashFreq: "keep",
      eraseAll: false, compress: true,
      calculateMD5Hash: (data) => flashHash.init().update(data).digest(),
      reportProgress(index, written, fileTotal) {
        const offset = files.slice(0, index).reduce((size, file) => size + file.data.length, 0);
        progress(Math.floor(99 * (offset + files[index].data.length * written / fileTotal) / total));
      },
    });
    progress(100);
    try { await loader.after("hard_reset"); }
    catch { return "Firmware verified. Tap RESET on the console to start it."; }
    return "Firmware verified. The console is restarting.";
  } finally {
    await transport.disconnect().catch(() => {});
  }
}
