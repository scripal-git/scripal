// End-to-end test: starts the MCP server over stdio and exercises every tool.
// Run: npm test   (set SCRIPAL_LIB to test against a locally built library)

"use strict";

const assert = require("node:assert/strict");
const fs = require("fs");
const os = require("os");
const path = require("path");
const { Client } = require("@modelcontextprotocol/sdk/client/index.js");
const { StdioClientTransport } = require("@modelcontextprotocol/sdk/client/stdio.js");

let passed = 0;
async function check(name, fn) {
  try {
    await fn();
    passed++;
    console.log(`ok   ${name}`);
  } catch (e) {
    console.log(`FAIL ${name}\n     ${e.message.split("\n").join("\n     ")}`);
    process.exitCode = 1;
  }
}

async function main() {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "scripal-mcp-"));
  fs.mkdirSync(path.join(tmp, "sub"));
  fs.mkdirSync(path.join(tmp, "node_modules"));
  fs.writeFileSync(path.join(tmp, "a.txt"), "Order 4711 shipped\nInvoice total 380 EUR, tax 72.2\n");
  fs.writeFileSync(path.join(tmp, "b.txt"), "Invoice total 1250 EUR\n");
  fs.writeFileSync(path.join(tmp, "sub", "c.md"), "nothing here\nbut 999 öäü 1400\n");
  fs.writeFileSync(path.join(tmp, "node_modules", "d.txt"), "500\n");
  fs.writeFileSync(path.join(tmp, "e.bin"), Buffer.from([0, 1, 2, 0x35, 0x30, 0x30, 0]));

  const transport = new StdioClientTransport({
    command: process.execPath,
    args: [path.join(__dirname, "..", "src", "index.js")],
    env: { ...process.env },
    stderr: "pipe",
  });
  const client = new Client({ name: "smoke-test", version: "0.0.0" });
  await client.connect(transport);

  const call = async (name, args) => {
    const r = await client.callTool({ name, arguments: args });
    const text = r.content[0].text;
    return { error: !!r.isError, text, data: r.isError ? null : JSON.parse(text) };
  };
  const texts = (d) => d.results.map((r) => r.text);

  await check("lists tools and instructions", async () => {
    const { tools } = await client.listTools();
    const names = tools.map((t) => t.name).sort();
    assert.deepEqual(names, [
      "scripal_check_pattern", "scripal_compare", "scripal_convert_file", "scripal_find_numbers", "scripal_find_similar",
      "scripal_match", "scripal_replace", "scripal_replace_file", "scripal_replace_files", "scripal_search_files",
      "scripal_split", "scripal_split_file", "scripal_syntax_guide",
    ]);
    const writes = ["scripal_convert_file", "scripal_replace_file", "scripal_replace_files", "scripal_split_file"];
    for (const t of tools) {
      const w = writes.includes(t.name);
      assert.equal(t.annotations.readOnlyHint, !w, t.name);
      assert.equal(t.annotations.destructiveHint, w, t.name);
    }
    assert.match(client.getInstructions(), /matchEnd find/);
  });

  await check("find_numbers: integer range 380..1400", async () => {
    const r = await call("scripal_find_numbers", { text: "Values: 12, 380, 999.5, 1400, 1401, 500 and -400.", min: 380, max: 1400, kind: "int" });
    assert.deepEqual(texts(r.data), ["380", "1400", "500"]);
    assert.equal(r.data.pattern, "matchEnd find( int[380,1400] ); loop");
  });

  await check("find_numbers: decimals and line/column", async () => {
    const r = await call("scripal_find_numbers", { text: "first line\nprice 7.5 and 12", min: 1.5, max: 8 });
    assert.deepEqual(r.data.results[0], { text: "7.5", line: 2, column: 7, bytes: [17, 19] });
  });

  await check("find_numbers: embedded hex", async () => {
    const r = await call("scripal_find_numbers", { text: "Look for 0x01e6 but not 0x12ffe.", min: "1", max: "ff00", kind: "hex", embedded: true });
    assert.equal(r.data.pattern, "matchEnd find( embedded hex[1,ff00] ); loop");
    assert.equal(texts(r.data)[0], "01e6");
  });

  await check("find_numbers: no bounds, negatives", async () => {
    const r = await call("scripal_find_numbers", { text: "a -42 b 7 c", kind: "int" });
    assert.deepEqual(texts(r.data), ["-42", "7"]);
  });

  await check("find_numbers: open upper bound keeps the lower bound", async () => {
    const r = await call("scripal_find_numbers", { text: "1850 2000 2000.5 123456789012", min: 1900 });
    assert.deepEqual(texts(r.data), ["2000", "2000.5", "123456789012"]);
    const i = await call("scripal_find_numbers", { text: "1850 2000 2000.5", min: 1900, kind: "int" });
    assert.deepEqual(texts(i.data), ["2000"]);
    const h = await call("scripal_find_numbers", { text: "0x1F 0x1FF", min: "ff", kind: "hex", embedded: true });
    assert.deepEqual(texts(h.data), ["1FF"]);
  });

  await check("find_numbers: locale", async () => {
    const de = await call("scripal_find_numbers", { text: "Summe 1.234,5 EUR, Liste 0,100,55", min: 50, max: 2000, locale: "de" });
    assert.deepEqual(texts(de.data), ["1.234,5", "100", "55"]);
    assert.ok(de.data.pattern.startsWith('% = { "locale": "de" }'));
    const fr = await call("scripal_find_numbers", { text: "total 1\u202f234,5 €", min: 1000, locale: "fr-FR" });
    assert.deepEqual(texts(fr.data), ["1\u202f234,5"]);
    const en = await call("scripal_find_numbers", { text: "1.234,5 and 1,234.5", min: 1000 });
    assert.deepEqual(texts(en.data), ["1,234.5"]);
    assert.ok((await call("scripal_find_numbers", { text: "1", locale: "xx" })).error);
    assert.ok((await call("scripal_find_numbers", { text: "1", locale: 'de" } x' })).error);
  });

  await check("find_similar: words at line starts (newline is a separator)", async () => {
    const r = await call("scripal_find_similar", { query: "invoce", text: "shipped\nInvoice total\r\nx\tInvoices", min_similarity: 0.7 });
    assert.deepEqual(texts(r.data), ["Invoice", "Invoices"]);
    assert.equal(r.data.results[0].line, 2);
  });

  await check("find_numbers: rejects bad input", async () => {
    assert.ok((await call("scripal_find_numbers", { text: "1", min: 5, max: 1 })).error);
    assert.ok((await call("scripal_find_numbers", { text: "1", min: "zz" })).error);
    assert.ok((await call("scripal_find_numbers", { min: 1 })).error);
    assert.ok((await call("scripal_find_numbers", { text: "1", file: "x" })).error);
  });

  // the same text as UTF-8 with BOM, UTF-16 LE/BE and UTF-32 LE/BE, each with its BOM
  const encDir = path.join(tmp, "..", path.basename(tmp) + "-enc");
  fs.mkdirSync(encDir);
  const encText = "Größe 500 und 450\nMaß 520 €\n";
  const utf16le = Buffer.from(encText, "utf16le");
  const utf32 = (be) => {
    const cps = [...encText].map((c) => c.codePointAt(0));
    const b = Buffer.alloc(cps.length * 4);
    cps.forEach((cp, i) => (be ? b.writeUInt32BE(cp, i * 4) : b.writeUInt32LE(cp, i * 4)));
    return b;
  };
  const encFiles = {
    "utf8bom.txt": Buffer.concat([Buffer.from([0xef, 0xbb, 0xbf]), Buffer.from(encText)]),
    "utf16le.txt": Buffer.concat([Buffer.from([0xff, 0xfe]), utf16le]),
    "utf16be.txt": Buffer.concat([Buffer.from([0xfe, 0xff]), Buffer.from(utf16le).swap16()]),
    "utf32le.txt": Buffer.concat([Buffer.from([0xff, 0xfe, 0, 0]), utf32(false)]),
    "utf32be.txt": Buffer.concat([Buffer.from([0, 0, 0xfe, 0xff]), utf32(true)]),
    // no BOM, not valid UTF-8: read as Windows-1252 (€ = 0x80)
    "windows1252.txt": Buffer.from(encText.replace("€", "\x80"), "latin1"),
  };
  for (const [name, buf] of Object.entries(encFiles)) fs.writeFileSync(path.join(encDir, name), buf);

  await check("match: files with BOM (UTF-8, UTF-16, UTF-32) and Windows-1252 give text, line and column", async () => {
    for (const name of Object.keys(encFiles)) {
      const r = await call("scripal_match", { pattern: "matchEnd find( any( int[400,600] 'Maß' ) ); loop", file: path.join(encDir, name) });
      assert.ok(!r.error, `${name}: ${r.text}`);
      assert.deepEqual(r.data.results.map((x) => [x.text, x.line, x.column]),
                       [["500", 1, 7], ["450", 1, 15], ["Maß", 2, 1], ["520", 2, 5]], name);
      assert.equal(r.data.results[0].line_text, "Größe 500 und 450", name);
      if (name === "windows1252.txt") assert.equal(r.data.encoding, "windows-1252");
    }
  });

  await check("search_files: finds UTF-16, UTF-32 and Windows-1252 files (not skipped as binary)", async () => {
    const r = await call("scripal_search_files", { directory: encDir, pattern: "matchEnd find( 'Maß' ); loop" });
    assert.equal(r.data.files_with_matches, 6, r.text);
    assert.equal(r.data.files_skipped, 0);
  });

  await check("find_numbers: bounds that JSON writes with an exponent (1e-7, 1e21)", async () => {
    const r = await call("scripal_find_numbers", { text: "0.00000005 0.5 7 5000000000000000000000", min: 1e-7, max: 1e21 });
    assert.ok(!r.error, r.text);
    assert.deepEqual(texts(r.data), ["0.5", "7"]);
  });

  await check("match: an attribute without operand is a pattern error", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( int ); loop", text: "7" });
    assert.ok(r.error && /attribute without operand/.test(r.text), r.text);
  });

  await check("match: file input with line_text and unicode columns", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( int[900,2000] ); loop", file: path.join(tmp, "sub", "c.md") });
    assert.deepEqual(texts(r.data), ["999", "1400"]);
    assert.equal(r.data.results[1].line, 2);
    assert.equal(r.data.results[1].column, 13);
    assert.equal(r.data.results[1].line_text, "but 999 öäü 1400");
  });

  await check("match: max_results caps output but total is complete", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( int[0,@] ); loop", text: "1 2 3 4 5", max_results: 2 });
    assert.equal(r.data.total, 5);
    assert.equal(r.data.results.length, 2);
  });

  await check("match: tags", async () => {
    const r = await call("scripal_match", { pattern: "tag 'digit'; matchEnd find( int[1,9] ); loop", text: "a 4 b 7" });
    assert.ok(r.data.results.every((x) => x.tag === "digit"), r.text);
  });

  await check("match: pattern error is reported with position", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( int[100,200 ); loop", text: "x" });
    assert.ok(r.error);
    assert.match(r.text, /end of range missing/);
    assert.match(r.text, /at byte 18/);
  });

  await check("match: debug trace, and debug is off again afterwards", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( int[300,5000] ); loop", text: "a 400 b", debug: true });
    assert.match(r.data.debug_trace, /start run/);
    const r2 = await call("scripal_match", { pattern: "matchEnd find( int[300,5000] ); loop", text: "a 400 b" });
    assert.equal(r2.data.debug_trace, undefined);
  });

  await check("match: missing file", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( 'x' ); loop", file: path.join(tmp, "nope.txt") });
    assert.ok(r.error);
    assert.match(r.text, /does not exist/);
  });

  await check("find_similar: ranked by similarity", async () => {
    const r = await call("scripal_find_similar", { query: "test", text: "Find words like test, tests, TEST and toast.", min_similarity: 0.5 });
    assert.deepEqual(texts(r.data).sort(), ["TEST", "test", "tests"]);
    assert.equal(r.data.results[0].similarity, 1);
  });

  await check("compare: texts and files", async () => {
    assert.equal((await call("scripal_compare", { a: "The quick brown fox", b: "The quick brown fox" })).data.similarity, 1);
    const s = (await call("scripal_compare", { a: "The quick brown fox", b: "The quick brown dog" })).data.similarity;
    assert.ok(s > 0.85 && s < 1, String(s));
    assert.equal((await call("scripal_compare", { a: "abcdef", b: "xyz" })).data.similarity, 0);
    const f = (await call("scripal_compare", { a_file: path.join(tmp, "a.txt"), b_file: path.join(tmp, "a.txt") })).data.similarity;
    assert.equal(f, 1);
    assert.ok((await call("scripal_compare", { a: "x" })).error);
  });

  await check("replace", async () => {
    const r = await call("scripal_replace", { pattern: "match find(bow 'a'); ifMatch matchEnd find(eow); loop;", text: "Find the words apple, ape plus award.", replacement: "___" });
    assert.equal(r.data.text, "Find the words ___, ___ plus ___.");
    const n = await call("scripal_replace", { pattern: "matchEnd find( 'zzz' ); loop", text: "unchanged", replacement: "x" });
    assert.equal(n.data.text, "unchanged");
  });

  await check("split", async () => {
    const r = await call("scripal_split", { pattern: "match find( any(' ' ',' '.') ); ifMatch end; loop", text: "a b,c." });
    assert.deepEqual(r.data.parts, ["a", "b", "c"]);
  });

  await check("search_files: pattern, includes first file, skips node_modules and binary", async () => {
    const r = await call("scripal_search_files", { directory: tmp, pattern: "matchEnd find( int[300,5000] ); loop" });
    const files = r.data.files.map((f) => path.relative(tmp, f.file)).sort();
    assert.deepEqual(files, ["a.txt", "b.txt", path.join("sub", "c.md")]);
    assert.equal(r.data.total, 5);
    const first = r.data.results.find((x) => x.text === "4711");
    assert.equal(first.line, 1);
    assert.equal(first.line_text, "Order 4711 shipped");
  });

  await check("search_files: extensions and non-recursive", async () => {
    const r = await call("scripal_search_files", { directory: tmp, pattern: "matchEnd find( int[300,5000] ); loop", extensions: "md" });
    assert.equal(r.data.files.length, 1);
    const r2 = await call("scripal_search_files", { directory: tmp, pattern: "matchEnd find( int[300,5000] ); loop", recursive: false, extensions: ".txt" });
    assert.equal(r2.data.files.length, 2);
  });

  await check("search_files: similar_to", async () => {
    const r = await call("scripal_search_files", { directory: tmp, similar_to: "invoce", min_similarity: 0.6 });
    assert.equal(r.data.files.length, 2, r.text);
    assert.ok(r.data.results.every((x) => x.text === "Invoice"));
  });

  await check("check_pattern", async () => {
    assert.deepEqual((await call("scripal_check_pattern", { pattern: "matchEnd find( int[1,5] ); loop" })).data, { valid: true });
    const bad = (await call("scripal_check_pattern", { pattern: "matchx find(1)" })).data;
    assert.equal(bad.valid, false);
    assert.equal(bad.error, "unknown identifier");
    const run = (await call("scripal_check_pattern", { pattern: "matchEnd find( int[1,5] ); loop", sample_text: "3 9" })).data;
    assert.deepEqual(texts(run), ["3"]);
    assert.match(run.debug_trace, /start run/);
  });

  await check("syntax guide: tool and resource", async () => {
    const r = await client.callTool({ name: "scripal_syntax_guide", arguments: {} });
    assert.match(r.content[0].text, /cheat sheet/);
    const res = await client.readResource({ uri: "scripal://syntax" });
    assert.match(res.contents[0].text, /Verified examples/);
  });

  // every example in the syntax guide must compile and do what it says
  const examples = [
    ["matchEnd find( int[100,200] ); loop", "50 100 150 200 201", ["100", "150", "200"]],
    ["matchEnd find( [1,200] ); loop", "0 7.5 200 300", ["7.5", "200"]],
    ["matchEnd find( int[-100,-10] ); loop", "a -42 b 42", ["-42"]],
    ["matchEnd find( embedded[0,9999] ); loop", "A17 and #45", ["17", "45"]],
    ["matchEnd find( embedded hex[1,ff00] ); loop", "0x01e6", ["01e6"]],
    ["matchEnd find( 'ATX-4-' int[103,206] ); loop", "ATX-4-102 ATX-4-150 ATX-4-207", ["ATX-4-150"]],
    // examples from the server instructions, tool descriptions and README (ATX- needs Scripal 1.0.7+)
    ["matchEnd find( 'ATX-' int[103,206] ); loop", "ATX-102 ATX-103 ATX-150 ATX-206 ATX-207", ["ATX-103", "ATX-150", "ATX-206"]],
    ["matchEnd find( int[380,1400] ); loop", "379 380 1400 1401 13800", ["380", "1400"]],
    ["matchEnd find( [1000,5000] ); loop", "999 1000 2500.5 5001", ["1000", "2500.5"]],
    ["matchEnd find( int[1000,9999] ); loop", "pin 1234 or 123", ["1234"]],
    ["matchEnd find( embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] '.' embedded[0,255] ); loop", "ip 192.168.1.20 and 300.1.1.1", ["192.168.1.20"]],
    ["matchEnd find( embedded[1900,2099] '.' embedded[1,12] '.' embedded[1,31] ); loop", "on 2020.07.14 and 1850.01.01", ["2020.07.14"]],
    ["tag 'digit'; matchEnd find( int[1,9] ); loop", "a 4 b 7", ["4", "7"]],
    ["matchEnd find( '(' repeat[3]( digit ) ') ' repeat[3]( digit ) '-' repeat[4]( digit ) ); loop", "call (555) 123-4567 now", ["(555) 123-4567"]],
    ["match find( bow 'a' ); ifMatch matchEnd find( eow ); loop", "apple and ape", ["apple", "and", "ape"]],
    ["matchEnd find( any( ~'city' ~'town' ) ); loop", "City or town", ["City", "town"]],
    ["matchEnd find( unless 'honey ' 'bee' ); loop", "honey bee, bumble bee", ["bee"]],
    ["< road = { any( ~'street' ~'avenue' ~'road' ) } >\nmatchEnd find( int[1,99999] blank word blank < road > ); loop", "at 1007 Mountain Drive and 12 Baker Street", ["12 Baker Street"]],
    ["% = { \"decimalPoint\": \",\", \"thousandsSep\": \".\" }\nmatchEnd find( [1,10] ); loop", "Preis 7,5 und 12", ["7,5"]],
    // attribute like (Scripal 1.0.12+)
    ["matchEnd find( like 'Rechnung' ); loop", "Rechnunq, Mahnung, RECHNUNGEN", ["Rechnunq", "RECHNUNGEN"]],
    ["matchEnd find( like 'Rechnung' blank 'Nr.' blank int[1000,99999] ); loop", "Rechnunq Nr. 4711, Mahnung Nr. 5, Rechnung Nr. 12345",
     ["Rechnunq Nr. 4711", "Rechnung Nr. 12345"]],
    ["matchEnd find( like[0.8,0.99] 'Rechnung' ); loop", "Rechnung Rechnunq", ["Rechnunq"]],
    ["matchEnd find( like 'New York' ); loop", "new  york, Newark", ["new  york"]],
    // built-in templates (Scripal 1.0.12+)
    ["matchEnd find( any( <email> <url> ) ); loop", "mail a@b.de or see https://x.org/p.", ["a@b.de", "https://x.org/p"]],
    ["matchEnd find( <email> ); loop", "john.doe+x@mail.example.com, bad@ or a@b", ["john.doe+x@mail.example.com"]],
    ["matchEnd find( <ipv4> ':' int[1,65535] ); loop", "10.0.0.1:8080 10.0.0.2:99999 1.2.3.4.5:80", ["10.0.0.1:8080"]],
    ["matchEnd find( <ip> ); loop", "a 10.0.0.1 b fe80::1 c std::vector", ["10.0.0.1", "fe80::1"]],
    ["matchEnd find( <isodate> ); loop", "2026-01-15, 2026-13-01", ["2026-01-15"]],
    // unless looks back only, escapes (Scripal 1.0.12+)
    ["matchEnd find( unless letter 'v' digit ); loop", "ver v1 xv2", ["v1"]],
    ["matchEnd find( 'isn\\'t' ); loop", "Pretty dull, isn't it?", ["isn't"]],
  ];
  await check("like: similarity in the tag", async () => {
    const r = await call("scripal_match", { pattern: "matchEnd find( like 'Rechnung' ); loop", text: "die Rechnunq" });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.results[0].tag, "similarity=0.88");
  });

  for (const [pattern, text, want] of examples) {
    await check(`guide example: ${pattern.split("\n").pop().slice(0, 60)}`, async () => {
      const r = await call("scripal_match", { pattern, text });
      assert.ok(!r.error, r.text);
      assert.deepEqual(texts(r.data), want);
    });
  }

  // ---------------------------------------------------------------------------
  // tools that change files
  const wDir = fs.mkdtempSync(path.join(os.tmpdir(), "scripal-mcp-write-"));
  const wf = (name, data) => { const f = path.join(wDir, name); fs.writeFileSync(f, data); return f; };
  const utf16 = (str) => Buffer.concat([Buffer.from([0xff, 0xfe]), Buffer.from(str, "utf16le")]);

  await check("replace_file: dry run writes nothing", async () => {
    const f = wf("dry.txt", "ATX-103 ATX-999\nATX-150\n");
    const r = await call("scripal_replace_file", { pattern: "matchEnd find( 'ATX-' int[100,199] ); loop", file: f, replacement: "ATX-OLD", dry_run: true });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.replacements, 2);
    assert.deepEqual(r.data.changes.map((c) => [c.line, c.column, c.old, c.new]), [[1, 1, "ATX-103", "ATX-OLD"], [2, 1, "ATX-150", "ATX-OLD"]]);
    assert.equal(r.data.written, null);
    assert.equal(fs.readFileSync(f, "utf8"), "ATX-103 ATX-999\nATX-150\n");
    assert.ok(!fs.existsSync(f + ".bak"));
  });

  await check("replace_file: in place with .bak, then .bak1", async () => {
    const f = wf("inplace.txt", "Price 12 and 250\n");
    const args = { pattern: "matchEnd find( int[1,99] ); loop", file: f, replacement: "#" };
    let r = await call("scripal_replace_file", args);
    assert.ok(!r.error, r.text);
    assert.equal(r.data.replacements, 1);
    assert.equal(fs.readFileSync(f, "utf8"), "Price # and 250\n");
    assert.equal(r.data.backup, f + ".bak");
    assert.equal(fs.readFileSync(f + ".bak", "utf8"), "Price 12 and 250\n");
    fs.writeFileSync(f, "Price 5\n");
    r = await call("scripal_replace_file", args);
    assert.equal(r.data.backup, f + ".bak1");
    assert.equal(fs.readFileSync(f + ".bak", "utf8"), "Price 12 and 250\n");
  });

  await check("replace_file: UTF-16 and Windows-1252 keep their encoding", async () => {
    const f16 = wf("u16.txt", utf16("Maß 12\r\nGröße 7\r\n"));
    let r = await call("scripal_replace_file", { pattern: "matchEnd find( int[1,99] ); loop", file: f16, replacement: "№", backup: false });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.encoding, "utf16l");
    assert.deepEqual(fs.readFileSync(f16), utf16("Maß №\r\nGröße №\r\n"));
    assert.ok(!fs.existsSync(f16 + ".bak"));
    const fw = wf("w1252.txt", Buffer.from("Maß 12 Größe\n", "latin1"));
    r = await call("scripal_replace_file", { pattern: "matchEnd find( 'Größe' ); loop", file: fw, replacement: "Höhe", backup: false });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.encoding, "win1252");
    assert.deepEqual(fs.readFileSync(fw), Buffer.from("Maß 12 Höhe\n", "latin1"));
    r = await call("scripal_replace_file", { pattern: "matchEnd find( int[1,99] ); loop", file: fw, replacement: "№" });
    assert.ok(r.error && /can't hold/.test(r.text), r.text);
    assert.deepEqual(fs.readFileSync(fw), Buffer.from("Maß 12 Höhe\n", "latin1"));
  });

  await check("replace_file: out, overwrite, no matches", async () => {
    const f = wf("src.txt", "a 1 b 2\n");
    const out = path.join(wDir, "out.txt");
    let r = await call("scripal_replace_file", { pattern: "matchEnd find( int[1,9] ); loop", file: f, replacement: "N", out });
    assert.ok(!r.error, r.text);
    assert.equal(fs.readFileSync(out, "utf8"), "a N b N\n");
    assert.equal(fs.readFileSync(f, "utf8"), "a 1 b 2\n");
    r = await call("scripal_replace_file", { pattern: "matchEnd find( int[1,9] ); loop", file: f, replacement: "M", out });
    assert.ok(r.error && /exists/.test(r.text), r.text);
    r = await call("scripal_replace_file", { pattern: "matchEnd find( int[1,9] ); loop", file: f, replacement: "M", out, overwrite: true });
    assert.equal(fs.readFileSync(out, "utf8"), "a M b M\n");
    r = await call("scripal_replace_file", { pattern: "matchEnd find( int[100,200] ); loop", file: f, replacement: "X" });
    assert.equal(r.data.replacements, 0);
    assert.equal(r.data.written, null);
  });

  await check("replace_files: dry run, then in place; backups are not changed again", async () => {
    const d = path.join(wDir, "many");
    fs.mkdirSync(path.join(d, "sub"), { recursive: true });
    fs.writeFileSync(path.join(d, "a.txt"), "id 150\n");
    fs.writeFileSync(path.join(d, "sub", "b.txt"), "id 160 and 170\n");
    fs.writeFileSync(path.join(d, "c.md"), "id 180\n");
    fs.writeFileSync(path.join(d, "d.bin"), Buffer.from([0, 0x31, 0x35, 0x30, 0]));
    const args = { pattern: "matchEnd find( int[100,199] ); loop", replacement: "N", directory: d, extensions: "txt" };
    let r = await call("scripal_replace_files", { ...args, dry_run: true });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.files_with_matches, 2);
    assert.equal(r.data.files_changed, 0);
    assert.equal(r.data.total_replacements, 3);
    assert.equal(fs.readFileSync(path.join(d, "a.txt"), "utf8"), "id 150\n");
    r = await call("scripal_replace_files", args);
    assert.equal(r.data.files_changed, 2);
    assert.equal(fs.readFileSync(path.join(d, "sub", "b.txt"), "utf8"), "id N and N\n");
    assert.equal(fs.readFileSync(path.join(d, "c.md"), "utf8"), "id 180\n");
    r = await call("scripal_replace_files", { ...args, extensions: undefined });
    assert.deepEqual(r.data.files.map((x) => path.basename(x.file)), ["c.md"]);
    assert.equal(fs.readFileSync(path.join(d, "a.txt.bak"), "utf8"), "id 150\n");
  });

  await check("split_file: parts one per line", async () => {
    const f = wf("list.csv", "red,green;blue\n");
    let r = await call("scripal_split_file", { pattern: "match find( any( ',' ';' ) ); ifMatch end; loop", file: f, dry_run: true });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.separators, 2);
    assert.deepEqual(r.data.preview, ["red", "green", "blue\n"]);
    r = await call("scripal_split_file", { pattern: "match find( any( ',' ';' ) ); ifMatch end; loop", file: f });
    assert.ok(!r.error, r.text);
    const nl = process.platform === "win32" ? "\r\n" : "\n";
    assert.equal(fs.readFileSync(f, "utf8"), `red${nl}green${nl}blue\n`);
    assert.equal(fs.readFileSync(f + ".bak", "utf8"), "red,green;blue\n");
  });

  await check("convert_file: Windows-1252 -> UTF-8 -> UTF-16 with BOM", async () => {
    const f = wf("conv.txt", Buffer.from("Maß Größe\n", "latin1"));
    let r = await call("scripal_convert_file", { file: f, to_encoding: "utf-8" });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.from, "win1252");
    assert.equal(r.data.lossless, true);
    assert.equal(fs.readFileSync(f, "utf8"), "Maß Größe\n");
    assert.deepEqual(fs.readFileSync(f + ".bak"), Buffer.from("Maß Größe\n", "latin1"));
    r = await call("scripal_convert_file", { file: f, to_encoding: "utf-16le", backup: false });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.bom, true);
    assert.deepEqual(fs.readFileSync(f), utf16("Maß Größe\n"));
    // and back, the BOM of the source is not kept as a character
    const out = path.join(wDir, "conv8.txt");
    r = await call("scripal_convert_file", { file: f, to_encoding: "utf8", out });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.from, "utf16l");
    assert.deepEqual(fs.readFileSync(out), Buffer.from("Maß Größe\n", "utf8"));
  });

  await check("convert_file: a lossy conversion is refused unless allowed", async () => {
    const f = wf("euro.txt", "Preis 5 €\nZeile 2 ✓\n");
    let r = await call("scripal_convert_file", { file: f, to_encoding: "iso-8859-1", dry_run: true });
    assert.ok(!r.error, r.text);
    assert.equal(r.data.lossless, false);
    assert.deepEqual(r.data.first_loss, { line: 1, column: 9, character: "€" });
    r = await call("scripal_convert_file", { file: f, to_encoding: "iso-8859-1" });
    assert.ok(r.error && /allow_loss/.test(r.text), r.text);
    assert.equal(fs.readFileSync(f, "utf8"), "Preis 5 €\nZeile 2 ✓\n");
    r = await call("scripal_convert_file", { file: f, to_encoding: "windows-1252" });
    assert.ok(r.error && /✓/.test(r.text), r.text);
    r = await call("scripal_convert_file", { file: f, to_encoding: "windows-1252", allow_loss: true, backup: false });
    assert.ok(!r.error, r.text);
    assert.equal(fs.readFileSync(f)[8], 0x80);
    r = await call("scripal_convert_file", { file: f, to_encoding: "klingon" });
    assert.ok(r.error && /unknown encoding/.test(r.text), r.text);
  });

  await client.close();

  await check("SCRIPAL_MCP_ROOTS: no writing outside the roots", async () => {
    const inside = path.join(wDir, "roots");
    fs.mkdirSync(inside);
    fs.writeFileSync(path.join(inside, "in.txt"), "n 5\n");
    const outside = wf("outside.txt", "n 5\n");
    const t2 = new StdioClientTransport({
      command: process.execPath,
      args: [path.join(__dirname, "..", "src", "index.js")],
      env: { ...process.env, SCRIPAL_MCP_ROOTS: inside },
      stderr: "pipe",
    });
    const c2 = new Client({ name: "smoke-test-roots", version: "0.0.0" });
    await c2.connect(t2);
    try {
      const rep = async (args) => {
        const r = await c2.callTool({ name: "scripal_replace_file", arguments: { pattern: "matchEnd find( int[1,9] ); loop", replacement: "N", ...args } });
        return { error: !!r.isError, text: r.content[0].text };
      };
      let r = await rep({ file: outside });
      assert.ok(r.error && /outside the allowed/.test(r.text), r.text);
      r = await rep({ file: path.join(inside, "in.txt"), out: path.join(wDir, "escaped.txt") });
      assert.ok(r.error && /outside the allowed/.test(r.text), r.text);
      assert.ok(!fs.existsSync(path.join(wDir, "escaped.txt")));
      r = await rep({ file: path.join(inside, "in.txt") });
      assert.ok(!r.error, r.text);
      assert.equal(fs.readFileSync(path.join(inside, "in.txt"), "utf8"), "n N\n");
      assert.equal(fs.readFileSync(outside, "utf8"), "n 5\n");
    } finally {
      await c2.close();
    }
  });
  // no temporary files left behind
  const leftovers = [];
  const scan = (d) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) {
    if (e.isDirectory()) scan(path.join(d, e.name)); else if (/\.scripal-\d+-\d+\.tmp$/.test(e.name)) leftovers.push(e.name); } };
  scan(wDir);
  await check("no temporary files left", async () => assert.deepEqual(leftovers, []));
  fs.rmSync(wDir, { recursive: true, force: true });

  fs.rmSync(tmp, { recursive: true, force: true });
  fs.rmSync(encDir, { recursive: true, force: true });
  console.log(`\n${passed} passed${process.exitCode ? ", some FAILED" : ""}`);
}

main().catch((e) => {
  console.error(e);
  process.exit(1);
});
