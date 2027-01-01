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
      "scripal_check_pattern", "scripal_compare", "scripal_find_numbers", "scripal_find_similar",
      "scripal_match", "scripal_replace", "scripal_search_files", "scripal_split", "scripal_syntax_guide",
    ]);
    assert.ok(tools.every((t) => t.annotations && t.annotations.readOnlyHint));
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

  await client.close();
  fs.rmSync(tmp, { recursive: true, force: true });
  fs.rmSync(encDir, { recursive: true, force: true });
  console.log(`\n${passed} passed${process.exitCode ? ", some FAILED" : ""}`);
}

main().catch((e) => {
  console.error(e);
  process.exit(1);
});
