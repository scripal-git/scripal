// Checks the JavaScript wrapper (wrapper/js/scripal.js, koffi) against a built Scripal library.
// Used by .github/workflows/windows-build.yml, also runs on Linux.
//
// usage: node --expose-gc .github/scripts/js-check.js <library>
//   Windows: folder containing scripal.dll, Linux: path of libscripal.so

"use strict";
const assert = require("node:assert/strict");
const fs = require("fs");
const path = require("path");

const root = path.resolve(__dirname, "..", "..");
const scripal = require(path.join(root, "wrapper", "js", "scripal.js"));
const lib = process.argv[2] || "";

let failed = 0;
function check(name, fn) {
  try {
    fn();
    console.log(`ok   ${name}`);
  } catch (e) {
    failed++;
    console.log(`FAIL ${name}: ${e && e.message ? e.message : e}`);
  }
}

scripal.baseInit(lib);
scripal.libInit("", scripal.ENC_UTF8);

function run(kind, source, text, dist = 0) {
  const obj = new scripal.TFScripal(kind, source, dist);
  try {
    obj.match(text);
    return { text: obj.results.text, positions: obj.results.positions, ratings: obj.results.ratings,
             json: obj.getResultJSON() };
  } finally {
    obj.__del__();
  }
}

check("version matches inc/definitions.hpp", () => {
  const def = fs.readFileSync(path.join(root, "inc", "definitions.hpp"), "utf8");
  const want = def.match(/VERSION\s+=\s+"([0-9.]+)"/)[1];
  assert.equal(scripal.getVersion(), want);
});

check("number range with prefix and byte positions (UTF-8)", () => {
  const r = run("source", "matchEnd find( 'ATX-' int[103,206] ); loop", "Größe ATX-103 ATX-999 ATX-206");
  assert.deepEqual(r.text, ["ATX-103", "ATX-206"]);
  assert.deepEqual(r.positions, [[8, 14], [24, 30]]);
});

check("numbers in a range", () => {
  const r = run("source", "matchEnd find( int[380,1400] ); loop", "a 379 b 380 c 1400 d 1401 e -500 f 999");
  assert.deepEqual(r.text, ["380", "1400", "999"]);
});

check("fuzzy search with ratings", () => {
  const r = run("nearest", "acknowledgement", "we got an acknowledgment and an aknowledgement", 0.6);
  assert.deepEqual(r.text, ["acknowledgment", "aknowledgement"]);
  for (const x of r.ratings) assert.ok(x > 0.6 && x < 1, `rating ${x}`);
});

check("getResultJSON", () => {
  const r = run("source", "matchEnd find( int[1,9] ); loop", "1 x 2");
  const j = JSON.parse(r.json);
  assert.deepEqual(j.results.map((x) => x.result), ["1", "2"]);
});

check("pattern error is thrown with position marker", () => {
  assert.throws(() => new scripal.TFScripal("source", "matchEnd find( int[1,"), /->>>/);
  scripal.clearErr();
});

check("config and templates as JSON", () => {
  assert.ok(JSON.parse(scripal.config.toJSON()));
  assert.ok(JSON.parse(scripal.templates.toJSON()));
});

check("replaceFile, splitFile and fileConvert keep the file's encoding", () => {
  const os = require("os");
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "scripal-js-"));
  try {
    const src = path.join(dir, "in.txt");
    // UTF-16LE with BOM
    fs.writeFileSync(src, Buffer.concat([Buffer.from([0xff, 0xfe]), Buffer.from("Größe 12, 7\n", "utf16le")]));
    const obj = new scripal.TFScripal("source", "matchEnd find( int[1,99] ); loop", 0);
    try {
      assert.equal(obj.replaceFile(src, path.join(dir, "rep.txt"), "#", scripal.ENC_UTF16L), true);
      assert.equal(fs.readFileSync(path.join(dir, "rep.txt")).subarray(2).toString("utf16le"), "Größe #, #\n");
      assert.equal(obj.splitFile(src, path.join(dir, "split.txt"), scripal.ENC_UTF16L), true);
    } finally {
      obj.__del__();
    }
    // UTF-16LE -> Windows-1252, the BOM is not written
    assert.equal(scripal.fileConvert(src, path.join(dir, "w.txt"), scripal.ENC_UTF16L, scripal.ENC_WIN1252), true);
    assert.deepEqual([...fs.readFileSync(path.join(dir, "w.txt"))], [...Buffer.from("Gr\xf6\xdfe 12, 7\n", "latin1")]);
    assert.throws(() => scripal.fileConvert(src, src, scripal.ENC_UTF16L, scripal.ENC_UTF8), /must differ/);
    scripal.clearErr();
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});

check("no memory growth over repeated calls with many hits", () => {
  // the old ffi-napi wrapper grew by over 100 MB per call here; the allocator warms up in the first calls
  let text = "";
  for (let i = 0; i < 20000; i++) text += `value ${380 + (i % 1000)} ms, `;
  const rss = () => { if (global.gc) global.gc(); return process.memoryUsage().rss / 1e6; };
  for (let k = 0; k < 10; k++) run("source", "matchEnd find( int[380,1400] ); loop", text);
  const before = rss();
  let hits = 0;
  for (let k = 0; k < 30; k++) hits = run("source", "matchEnd find( int[380,1400] ); loop", text).text.length;
  const growth = rss() - before;
  console.log(`     ${hits} hits per call, 30 calls after warm-up, memory growth ${growth.toFixed(1)} MB`);
  assert.equal(hits, 20000);
  assert.ok(growth < 40, `memory grew by ${growth.toFixed(1)} MB`);
});

console.log(failed ? `\n${failed} check(s) failed` : "\nall JS wrapper checks passed");
process.exit(failed ? 1 : 0);
