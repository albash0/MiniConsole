import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { test } from "node:test";
import { bundleFor, cleanPreset, encodePresets, readPresets, supportedGames, supportsSwitchback, supportedThemes } from "./presets.mjs";
import { bytesToHex, personalizeImage, PRESET_MARKER, sha256 } from "./image.mjs";
import { planFlash } from "./flash.mjs";

const expectedVersion = process.env.MINICONSOLE_TEST_VERSION ?? "v5.3.0";
const dist = new URL("./dist/", import.meta.url);
const catalog = JSON.parse(await readFile(new URL("firmware/catalog.json", dist), "utf8"));
const table = await readFile(new URL(catalog.partitions.path, dist));
const oldTable = new Uint8Array(4096).fill(0xff);
oldTable.set(table);
const bootChoice = (display) => ({title:"My console", display, games:["snes", "flip-7", "oregon-trail"], name:"Neo-4",
  sound:"off", music:"on", theme:"Rose"});

test("preset editing data round-trips and selects the right hardware build", async () => {
  const data = JSON.parse(await readFile(new URL("presets.json", dist), "utf8"));
  const presets = readPresets(data);
  assert.deepEqual(readPresets(JSON.parse(encodePresets(presets))), presets);
  assert.equal(bundleFor("tft", ["doom", "game-boy"]), "tft-full");
  assert.equal(bundleFor("oled", ["doom", "game-boy"]), "oled-full");
  assert.equal(bundleFor("tft", ["snake", "flip-7"]), "tft-full");
  assert.equal(bundleFor("tft", ["game-boy", "snake"]), "tft-full");
  assert.equal(bundleFor("tft", ["doom", "snake"]), "tft-full");
  assert.throws(() => cleanPreset({title:"Bad", games:["none"]}));
  const duplicate = {title:"Duplicate", games:["snake"]};
  assert.throws(() => readPresets({version:1, presets:[duplicate, duplicate]}), /different title/);
});

test("v5 selects the smallest compatible edition and retains v4 fallback", () => {
  for (const [games, key] of [[["snake"], "tft-arcade"], [["game-boy"], "tft-standard"],
                             [["snes"], "tft-full"], [["snes","game-boy"], "tft-full"]]) {
    assert.equal(bundleFor("tft", games, catalog.bundles), key);
    assert.equal(bundleFor("tft", games, catalog.archives["v4.9.4"]), "tft-full");
    assert.equal(bundleFor("oled", games, catalog.bundles), "oled-full");
    assert.equal(catalog.bundles[key].snes, key === "tft-full");
    assert.equal(catalog.bundles[key].gameBoy, key !== "tft-arcade");
  }
});

for (const [key, bundle] of Object.entries(catalog.bundles)) {
  test(key + " firmware digest and customization", async () => {
    const original = new Uint8Array(await readFile(new URL(bundle.app.path, dist)));
    const name = "Neo-4";
    assert.equal(original.length, bundle.app.bytes);
    assert.ok(original.length <= catalog.appCapacity);
    assert.equal(bytesToHex(await sha256(original)), bundle.app.sha256);
    const image = await personalizeImage(original, bootChoice(bundle.display), 0x12345678);
    assert.equal(image.length, original.length);
    const at = Buffer.from(image).indexOf(PRESET_MARKER) + PRESET_MARKER.length;
    const record = new DataView(image.buffer, at, 20);
    assert.equal(record.getUint32(0, true), 0x12345678);
    assert.equal(record.getUint16(4, true), (bundle.display === "tft" ? (1 << 5) | (1 << 15) : 0) | (1 << 10) | (1 << 11));
    assert.equal(record.getUint8(6), bundle.display === "tft" ? 239 : 107);
    assert.equal(new TextDecoder().decode(image.subarray(at + 8, at + 13)), name);
    assert.deepEqual(await sha256(image.subarray(0, -32)), image.subarray(-32));
    assert.notDeepEqual(original, image);
    await assert.rejects(() => personalizeImage(image, bootChoice(bundle.display)));
  });
}

test("updates use compatible layout and leave other partitions alone", async () => {
  const bundle = catalog.bundles["tft-full"];
  const load = (ref) => readFile(new URL(ref.path, dist)).then((bytes) => new Uint8Array(bytes));
  const loader = { readFlash: async () => oldTable, flashMd5sum: assert.fail };
  const update = await planFlash(loader, catalog, bundle, bootChoice("tft"), "update", assert.fail, load);
  assert.deepEqual(update.map(({address}) => address), [0x10000]);
  loader.readFlash = async () => new Uint8Array(4096).fill(0xff);
  await assert.rejects(() => planFlash(loader, catalog, bundle, bootChoice("tft"), "update", assert.fail, load), /blank/);
  const arcade = catalog.bundles["tft-full"];
  const fresh = await planFlash(loader, catalog, arcade, {...bootChoice("tft"), games:["flip-7"]}, "install", assert.fail, load);
  assert.deepEqual(fresh.map(({address}) => address), [0, 0x8000, 0xe000, 0x10000]);
  loader.readFlash = async () => new Uint8Array(4096);
  assert.equal(await planFlash(loader, catalog, arcade, bootChoice("tft"), "install", () => false, load), null);
});

test("v4.7 game IDs, retired-preset migration and wireless entries", () => {
  assert.equal(catalog.firmwareVersion, expectedVersion);
  assert.equal(Object.keys(catalog.bundles).length,4);
  assert.deepEqual(cleanPreset({title:"Old",games:["doom","crown"]}).games,["snes","partners"]);
  assert.throws(() => cleanPreset({title:"OLED",display:"oled",games:["snes","game-boy"]}));
  assert.ok(!catalog.doomAsset);
});

test("Evergreen installer preset retains its firmware theme ID", async () => {
  const preset = cleanPreset({title:"Evergreen",display:"tft",games:["snake"],theme:"Evergreen"});
  const bundle=catalog.bundles["tft-full"];
  const bytes=new Uint8Array(await readFile(new URL(bundle.app.path,dist)));
  const image=await personalizeImage(bytes,preset,123);
  const at=Buffer.from(image).indexOf(PRESET_MARKER)+PRESET_MARKER.length;
  assert.equal(image[at+7],11);
  assert.equal(image[at+6]&4,4);
});


test("Switchback Sprint is selectable on TFT only", async () => {
  assert.ok(supportedGames("tft").some(({id}) => id === "switchback-sprint"));
  assert.ok(!supportedGames("oled").some(({id}) => id === "switchback-sprint"));
  const catalogPresets = readPresets(JSON.parse(await readFile(new URL("presets.json", dist), "utf8")));
  assert.ok(catalogPresets.find(p => p.title === "Play together").games.includes("switchback-sprint"));
  const original = new Uint8Array(await readFile(new URL(catalog.bundles["tft-full"].app.path, dist)));
  const image = await personalizeImage(original, {...bootChoice("tft"), games:["switchback-sprint"]}, 42);
  const at = Buffer.from(image).indexOf(PRESET_MARKER) + PRESET_MARKER.length;
  assert.equal(new DataView(image.buffer, at).getUint16(4, true), (1 << 15) | (1 << 12));
});


test("archived versions prepare the selected TFT or OLED image for update and first install", async () => {
  const archivedVersions = ["v5.1.0", "v5.0.0", "v4.9.4", "v4.9.3", "v4.8.8", "v4.8.2", "v4.8", "v4.7.2", "v4.7.1", "v4.7"];
  if (expectedVersion === "v5.3.0" || expectedVersion === "v5.3.0-beta") archivedVersions.unshift("v5.2.0");
  assert.deepEqual(Object.keys(catalog.archives), archivedVersions);
  const load = (ref) => readFile(new URL(ref.path, dist)).then((bytes) => new Uint8Array(bytes));
  for (const [version, builds] of Object.entries(catalog.archives)) {
    assert.deepEqual(Object.keys(builds), version.startsWith("v5.")
      ? ["tft-full", "tft-standard", "tft-arcade", "oled-full"] : ["tft-full", "oled-full"]);
    for (const bundle of Object.values(builds)) {
      assert.equal(bundle.firmwareVersion, version);
      assert.ok(bundle.app.path.startsWith("firmware/" + version + "/"));
      const original = await load(bundle.app);
      assert.equal(bytesToHex(await sha256(original)), bundle.app.sha256);
      assert.ok(Buffer.from(original).includes(Buffer.from(version + "\0")));
      const choice = {...bootChoice(bundle.display),
        games:["flip-7", "switchback-sprint"], theme:"Evergreen"};
      const update = await planFlash({readFlash: async () => oldTable}, catalog, bundle, choice,
        "update", assert.fail, load);
      assert.deepEqual(update.map(({address}) => address), [0x10000]);
      const app = update[0].data;
      assert.ok(Buffer.from(app).includes(Buffer.from(version + "\0")));
      const offset = Buffer.from(app).indexOf(PRESET_MARKER) + PRESET_MARKER.length;
      const preset = new DataView(app.buffer, offset, 20);
      const supportsRace = bundle.display === "tft" && supportsSwitchback(version);
      assert.equal(preset.getUint16(4, true), (1 << 10) | (supportsRace ? (1 << 15) | (1 << 12) : 0));
      assert.equal(Boolean(preset.getUint8(6) & 4), bundle.display === "tft" && version !== "v4.7");
      const fresh = await planFlash({readFlash: async () => new Uint8Array(4096).fill(0xff)},
        catalog, bundle, choice, "install", assert.fail, load);
      assert.deepEqual(fresh.map(({address}) => address), [0, 0x8000, 0xe000, 0x10000]);
      assert.equal(bytesToHex(await sha256(fresh[0].data)), bundle.bootloader.sha256);
    }
  }
  assert.ok(!supportedGames("tft","v4.8").some(({id}) => id === "switchback-sprint"));
  assert.ok(!supportedThemes("v4.7").includes("Evergreen"));
  assert.ok(supportedThemes("v4.7.1").includes("Evergreen"));
});

test("new TFT games are selectable without SNES or changes to older installers", async () => {
  const games = ["fuse-yard", "redline-relay"];
  assert.equal(bundleFor("tft", games, catalog.bundles), "tft-arcade");
  assert.equal(bundleFor("tft", [...games, "game-boy"], catalog.bundles), "tft-standard");
  assert.equal(bundleFor("tft", [...games, "snes"], catalog.bundles), undefined);
  for (const id of games) {
    assert.ok(!supportedGames("tft", "v5.1.0").some(game => game.id === id));
    assert.ok(supportedGames("tft", "v5.2.0-beta").some(game => game.id === id));
    assert.ok(!supportedGames("oled").some(game => game.id === id));
  }
  const original = new Uint8Array(await readFile(new URL(catalog.bundles["tft-arcade"].app.path, dist)));
  const image = await personalizeImage(original, {...bootChoice("tft"), games}, 42);
  const at = Buffer.from(image).indexOf(PRESET_MARKER) + PRESET_MARKER.length;
  assert.equal(new DataView(image.buffer, at).getUint16(4,true), (1<<15) | (1<<14) | (1<<13));
  assert.equal(image[at+6]&128,128);
});
