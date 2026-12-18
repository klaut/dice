// Exercise the fast scan with a listed Twine24 and a locally picked Dice.
// From Dice: node tests/dice_installer.mjs <twine24 repo> <v20 pack> [older SDKs...]
// All files are local. No device, network calls or installer writes.
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

const [twineDir, previous, ...older] = process.argv.slice(2);
assert(twineDir && previous, "Pass the Twine24 directory and Dice v20 file.");
const sdk = resolve(process.env.OPEN_FIELD || "vendor/open-field");
const tool = (file) => import(pathToFileURL(resolve(sdk, "builder", file)));
const C = await tool("catalog.mjs");
const P = await tool("packs-live.mjs");
const R = await tool("room.mjs");
const os = "1.7.3";
const bytes = (...parts) => new Uint8Array(readFileSync(resolve(...parts)));
const json = (...parts) => JSON.parse(readFileSync(resolve(...parts), "utf8"));
const hash = (data) => createHash("sha256").update(data).digest("hex");
function baseAt(dir) {
  const meta = json(dir, "builder/base-pack.json");
  const data = bytes(dir, "builder/base.pack");
  assert.equal(hash(data), meta.sha256);
  assert.equal(C.packFacts(data).version, meta.version);
  assert.equal(data.length, meta.bytes);
  return { ...meta, size: meta.bytes, data };
}
const base = baseAt(sdk);
const facts = C.packFacts(base.data);
const entries = {
  ...json(sdk, "catalog/listing.json"),
  packs: ["base", "twine24"].map((id) => json(sdk, "catalog/packs", id + ".json")),
};
const followed = await C.resolveFollowed(entries, os, async (url) => {
  const name = new URL(url).pathname.split("/main/").pop();
  assert.match(name, /^(twine24\.pack|changes\.json)$/);
  return new Response(bytes(twineDir, name));
});
assert.deepEqual(followed.problems, []);
const listing = C.readListing(followed.data, os);
const known = C.knownVersions(followed.data, os);
const twine = bytes(twineDir, "twine24.pack");
const old = bytes(previous);
const dice = bytes("build/dice.pack");
const picked = await C.checkPickedFile(dice, os, facts.offersLevel);
assert.ok([15, 16, 17, 18].includes(C.packFacts(twine).version));
assert.ok([17, 18, 19, 20].includes(C.packFacts(old).version));
assert.equal(picked.version, 21);
const feet = new Map();
function entry(data) {
  const f = C.packFacts(data);
  feet.set(hash(data), R.footOf(data));
  return { name: f.name + ".pack", isPack: true, size: data.length,
    headerRead: true, packName: f.name, version: f.version, osId: f.osId };
}
entry(dice);
entry(base.data);
for (const dir of [...older, sdk]) {
  const prior = baseAt(dir);
  const hello = { baseVersion: prior.version, release: prior.release, osId: facts.osId };
  for (const installed of [old, dice]) {
    const contents = [prior.data, installed, twine];
    const list = { entries: contents.map(entry) };
    const scan = P.fingerprintPlan({ list, listing, base, hello, headers: true });
    assert.deepEqual(scan.read.map((e) => e.name), ["dice.pack"]);
    const hashes = scan.read.map((e) => ({ name: e.name, size: e.size, sha256: hash(installed) }));
    const files = P.unitFiles(list, hashes, scan.assumed);
    assert.equal(files[2].shaAssumed, true);
    assert.equal(files[2].sha256, hash(twine));
    assert.deepEqual(P.pickedToRead(files, [picked]), []);
    const rows = P.readRows({ listing, base, unit: { hello, files }, known });
    for (const update of prior.version === base.version ? [false] : [false, true]) {
      const choices = P.initialChoices(rows);
      if (update) choices.updates.add(P.BASE);
      const { plan, problems } = P.resolve(rows, choices, listing, base,
        [{ ...picked, data: dice, from: "dice.pack" }]);
      assert.deepEqual(problems, []);
      assert.deepEqual(plan.remove, []);
      const expected = [];
      if (update) expected.push("base.pack");
      if (installed === old) expected.push("dice.pack");
      assert.deepEqual(plan.send.map((f) => f.name).sort(), expected);
      // The fast scan can omit the previous base's hash. Use the actual files for placement.
      const before = list.entries.map((f, i) => ({ file: f.name, sha256: hash(contents[i]) }));
      const after = R.afterChange(before, plan);
      const room = R.placeSet(R.withFacts(after, feet), R.roomOf(hello));
      assert.deepEqual(room.unknown, []);
      assert.equal(room.placed.length, 3);
      for (const data of [update ? base.data : prior.data, dice, twine]) {
        const f = C.packFacts(data);
        assert.equal(room.placed.find((p) => p.pack === f.name).version, f.version);
        assert.equal(after.find((p) => p.file === f.name + ".pack").sha256, hash(data));
      }
      console.log(prior.release, "Dice", C.packFacts(installed).version, "send",
        expected.join(" + ") || "nothing", "Twine24 v"+C.packFacts(twine).version+" kept");
    }
  }
}
