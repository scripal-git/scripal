// Copyright © 2025 Oliver Flick + Miroslaw Kuziemski
// License:  BSL 1.0

// Thin, safe layer over the Scripal Node.js wrapper for use by the MCP server.
// All calls are synchronous (FFI), so requests are naturally serialized.

"use strict";

const fs = require("fs");
const path = require("path");

const MAX_TEXT_BYTES = 50 * 1024 * 1024;   // refuse larger inline text / files for line mapping
const MAX_LINE_TEXT = 240;                 // truncate line context shown for file results
const MAX_DEBUG_LOG = 12000;               // truncate debug traces

const SKIP_DIRS = new Set([".git", ".hg", ".svn", "node_modules", "__pycache__", ".venv", "venv", ".idea", ".vscode"]);

let scripal = null;

class PatternError extends Error {
  constructor(message, detail, position) {
    super(message);
    this.name = "PatternError";
    this.detail = detail;
    this.position = position;
  }
}

class InputError extends Error {
  constructor(message) {
    super(message);
    this.name = "InputError";
  }
}

// ---------------------------------------------------------------------------
// initialization

function resolveLibPath() {
  if (process.env.SCRIPAL_LIB) return process.env.SCRIPAL_LIB;
  let pkgDir;
  try {
    pkgDir = path.dirname(require.resolve("scripal"));
  } catch {
    return "";
  }
  if (process.platform === "win32") {
    // the Windows wrapper expects the directory containing scripal.dll
    return fs.existsSync(path.join(pkgDir, "scripal.dll")) ? pkgDir : "";
  }
  const so = path.join(pkgDir, "libscripal.so");
  return fs.existsSync(so) ? so : "";
}

function init() {
  if (scripal) return scripal;
  const lib = require("scripal");
  lib.baseInit(resolveLibPath());
  // keep stdout clean: it carries the MCP protocol
  lib.logInit("buffer");
  lib.libInit(process.env.SCRIPAL_CONFIG || "", lib.ENC_UTF8);
  lib.logInit("buffer");
  lib.setEncoding(lib.ENC_UTF8);
  lib.config.fromJSON(JSON.stringify({
    debugCompile: false,
    debugRun: false,
    showCode: false,
    measureTime: false,
    logChannel: "buffer",
    positionType: lib.POS_UTF8,
  }));
  // The default word separators lack line breaks and tabs, so "end\nInvoice" would be one
  // word for similarity search. Add whitespace to whatever separators are configured.
  try {
    const cur = JSON.parse(lib.config.toJSONVal("separators")).separators || [];
    lib.config.fromJSON(JSON.stringify({ separators: [...new Set([...cur, "\n", "\r", "\t"])] }));
  } catch { /* keep library defaults */ }
  lib.clearLogBuf();
  scripal = lib;
  return lib;
}

function version() {
  return init().getVersion();
}

// ---------------------------------------------------------------------------
// file access policy

function allowedRoots() {
  const raw = process.env.SCRIPAL_MCP_ROOTS;
  if (!raw) return null;
  return raw.split(path.delimiter).filter(Boolean).map((r) => path.resolve(r));
}

function checkPath(p, kind) {
  if (typeof p !== "string" || p.trim() === "") throw new InputError(`${kind} path is empty`);
  const abs = path.resolve(p);
  const roots = allowedRoots();
  if (roots) {
    let real = abs;
    try { real = fs.realpathSync(abs); } catch { /* reported below */ }
    const inside = roots.some((r) => real === r || real.startsWith(r.endsWith(path.sep) ? r : r + path.sep));
    if (!inside) {
      throw new InputError(`${kind} '${abs}' is outside the allowed directories (SCRIPAL_MCP_ROOTS)`);
    }
  }
  let st;
  try { st = fs.statSync(abs); } catch { throw new InputError(`${kind} '${abs}' does not exist or is not readable`); }
  if (kind === "file" && !st.isFile()) throw new InputError(`'${abs}' is not a regular file`);
  if (kind === "directory" && !st.isDirectory()) throw new InputError(`'${abs}' is not a directory`);
  return { abs, size: st.size };
}

// ---------------------------------------------------------------------------
// position mapping: UTF-8 byte offsets -> line / column

class LineMap {
  constructor(buf) {
    this.buf = buf;
    // a UTF-8 BOM is part of the byte offsets but not a character of line 1
    const bom = buf.length >= 3 && buf[0] === 0xef && buf[1] === 0xbb && buf[2] === 0xbf;
    this.starts = [bom ? 3 : 0];
    for (let i = 0; i < buf.length; i++) if (buf[i] === 0x0a) this.starts.push(i + 1);
  }

  lineIndex(bytePos) {
    let lo = 0, hi = this.starts.length - 1;
    while (lo < hi) {
      const mid = (lo + hi + 1) >> 1;
      if (this.starts[mid] <= bytePos) lo = mid; else hi = mid - 1;
    }
    return lo;
  }

  locate(bytePos) {
    if (bytePos < 0 || bytePos > this.buf.length) return null;
    const li = this.lineIndex(bytePos);
    const column = [...this.buf.subarray(this.starts[li], bytePos).toString("utf8")].length + 1;
    return { line: li + 1, column, lineIndex: li };
  }

  lineText(li) {
    const start = this.starts[li];
    let end = li + 1 < this.starts.length ? this.starts[li + 1] - 1 : this.buf.length;
    if (end > start && this.buf[end - 1] === 0x0d) end--;
    let s = this.buf.subarray(start, end).toString("utf8").trim();
    if (s.length > MAX_LINE_TEXT) s = s.slice(0, MAX_LINE_TEXT) + "…";
    return s;
  }
}

function lineMapForFile(abs, size) {
  if (size > MAX_TEXT_BYTES) return null;
  try { return new LineMap(fs.readFileSync(abs)); } catch { return null; }
}

// UTF-16/32 BOM at the start of a file -> encoding name, else null
function unicodeBOM(buf) {
  if (buf.length >= 4 && buf[0] === 0x00 && buf[1] === 0x00 && buf[2] === 0xfe && buf[3] === 0xff) return "utf-32be";
  if (buf.length >= 4 && buf[0] === 0xff && buf[1] === 0xfe && buf[2] === 0x00 && buf[3] === 0x00) return "utf-32le";
  if (buf.length >= 2 && buf[0] === 0xfe && buf[1] === 0xff) return "utf-16be";
  if (buf.length >= 2 && buf[0] === 0xff && buf[1] === 0xfe) return "utf-16le";
  return null;
}

function decodeUnicode(buf, enc) {
  if (enc === "utf-16le") return buf.subarray(2).toString("utf16le");
  if (enc === "utf-16be") return Buffer.from(buf.subarray(2)).swap16().toString("utf16le");
  const be = enc === "utf-32be";
  let out = "";
  for (let i = 4; i + 4 <= buf.length; i += 4) {
    const cp = be ? buf.readUInt32BE(i) : buf.readUInt32LE(i);
    out += cp <= 0x10ffff && (cp < 0xd800 || cp > 0xdfff) ? String.fromCodePoint(cp) : "\ufffd";
  }
  if (buf.length % 4 !== 0) out += "\ufffd";
  return out;
}

// not valid UTF-8 (Latin-1, Windows-1252 ...)?
function notUTF8(buf) {
  try { new TextDecoder("utf-8", { fatal: true }).decode(buf); return false; } catch { return true; }
}

// Windows-1252, as the library reads such files (a superset of the printable Latin-1 characters)
function decodeWindows1252(buf) {
  try { return new TextDecoder("windows-1252").decode(buf); } catch { return buf.toString("latin1"); }
}

// Match a file. UTF-16/32 files (BOM) and files that are not valid UTF-8 (read as Windows-1252, like
// the library does) are decoded here and matched as text: the library would return no UTF-8 positions
// for them, so line numbers would be lost. For those files the byte ranges refer to the decoded text
// in UTF-8, reported as 'encoding'.
function matchFileWith(obj, abs, size) {
  let enc = null, buf = null;
  if (size <= MAX_TEXT_BYTES) {
    try {
      buf = fs.readFileSync(abs);
      enc = unicodeBOM(buf);
      if (!enc && notUTF8(buf)) enc = "windows-1252";
    } catch { /* let matchFile report it */ }
  }
  if (!enc) {
    const found = obj.matchFile(abs, init().ENC_DEFAULT);
    return { found, encoding: null, lineMap: () => (buf ? new LineMap(buf) : lineMapForFile(abs, size)) };
  }
  const text = enc === "windows-1252" ? decodeWindows1252(buf) : decodeUnicode(buf, enc);
  const found = obj.match(text);
  return { found, encoding: enc, lineMap: () => new LineMap(Buffer.from(text, "utf8")) };
}

// ---------------------------------------------------------------------------
// core execution

function compile(kind, source, dist = 0) {
  const lib = init();
  lib.clearErr();
  try {
    return new lib.TFScripal(kind, source, dist);
  } catch (e) {
    const detail = (e && e.message ? e.message : String(e)).trim();
    const short = lib.getErrMsg() || detail;
    const pos = lib.getErrPos();
    lib.clearErr();
    lib.clearLogBuf();
    throw new PatternError(short, detail, pos >= 0 ? pos : undefined);
  }
}

function runtimeError(e) {
  const lib = init();
  const msg = (e && e.message ? e.message : String(e)).trim();
  lib.clearErr();
  lib.clearLogBuf();
  return new InputError(msg);
}

function withObject(kind, source, dist, fn) {
  const obj = compile(kind, source, dist);
  try {
    return fn(obj);
  } catch (e) {
    if (e instanceof PatternError || e instanceof InputError) throw e;
    throw runtimeError(e);
  } finally {
    obj.__del__();
  }
}

function collect(obj, { lineMap, maxResults, withRating, withLineText, fileName }) {
  const r = obj.results;
  const total = r.text.length;
  const limit = Math.min(total, maxResults);
  const out = [];
  for (let i = 0; i < limit; i++) {
    const [b, e] = r.positions[i];
    const item = { text: r.text[i] };
    if (fileName) item.file = fileName;
    const anchor = b >= 0 ? b : e;
    if (lineMap && anchor >= 0) {
      const loc = lineMap.locate(anchor);
      if (loc) {
        item.line = loc.line;
        item.column = loc.column;
        if (withLineText) item.line_text = lineMap.lineText(loc.lineIndex);
      }
    }
    item.bytes = [b, e];
    if (r.tags[i]) item.tag = r.tags[i];
    if (withRating && r.ratings[i] !== undefined) item.similarity = round(r.ratings[i]);
    out.push(item);
  }
  return { total, results: out };
}

function round(x) {
  return Math.round(x * 10000) / 10000;
}

function textBuffer(text) {
  const buf = Buffer.from(text, "utf8");
  if (buf.length > MAX_TEXT_BYTES) throw new InputError(`text is larger than ${MAX_TEXT_BYTES} bytes`);
  return buf;
}

// Run a compiled object against inline text or a file.
function runOn(obj, { text, file, maxResults, withRating }) {
  if (file !== undefined) {
    const { abs, size } = checkPath(file, "file");
    const m = matchFileWith(obj, abs, size);
    const res = collect(obj, { lineMap: m.lineMap(), maxResults, withRating, withLineText: true });
    if (m.encoding) res.encoding = m.encoding;
    return res;
  }
  const buf = textBuffer(text);
  obj.match(text);
  return collect(obj, { lineMap: new LineMap(buf), maxResults, withRating, withLineText: false });
}

function takeDebugLog() {
  const lib = init();
  let log = lib.getLogBuf();
  lib.clearLogBuf();
  if (log.length > MAX_DEBUG_LOG) log = log.slice(0, MAX_DEBUG_LOG) + "\n… (trace truncated)";
  return log.trim();
}

function setDebug(on) {
  init().config.fromJSON(JSON.stringify({ debugRun: !!on, debugCompile: false }));
}

// ---------------------------------------------------------------------------
// public operations

function match({ pattern, text, file, maxResults = 100, debug = false }) {
  init().clearLogBuf();
  if (debug) setDebug(true);
  try {
    return withObject("source", pattern, 0, (obj) => {
      const res = runOn(obj, { text, file, maxResults, withRating: false });
      if (debug) res.debug_trace = takeDebugLog();
      return res;
    });
  } finally {
    if (debug) setDebug(false);
    init().clearLogBuf();
  }
}

function checkPattern(pattern) {
  try {
    withObject("source", pattern, 0, () => null);
    return { valid: true };
  } catch (e) {
    if (e instanceof PatternError) {
      return { valid: false, error: e.message, detail: e.detail, position: e.position };
    }
    throw e;
  }
}

function findSimilar({ query, text, file, minSimilarity = 0.7, maxResults = 100 }) {
  return withObject("nearest", query, minSimilarity, (obj) => {
    const res = runOn(obj, { text, file, maxResults: Number.MAX_SAFE_INTEGER, withRating: true });
    // best matches first, then cap
    res.results.sort((a, b) => (b.similarity ?? 0) - (a.similarity ?? 0));
    res.results = res.results.slice(0, maxResults);
    return res;
  });
}

function compare({ a, b }) {
  return withObject("block", a, 0, (obj) => {
    obj.match(b);
    const rating = obj.results.ratings[0];
    return { similarity: rating === undefined ? 0 : round(rating) };
  });
}

function replace({ pattern, text, replacement }) {
  textBuffer(text);
  return withObject("source", pattern, 0, (obj) => {
    const changed = obj.replace(text, replacement);
    const out = obj.results.text[0];
    return { changed, text: changed && out !== undefined ? out : text };
  });
}

function split({ pattern, text, maxResults = 1000 }) {
  textBuffer(text);
  return withObject("source", pattern, 0, (obj) => {
    obj.split(text);
    const parts = obj.results.text;
    return { total: parts.length, parts: parts.slice(0, maxResults) };
  });
}

function* walk(dir, recursive, extensions) {
  let entries;
  try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
  entries.sort((x, y) => x.name.localeCompare(y.name));
  for (const ent of entries) {
    const full = path.join(dir, ent.name);
    if (ent.isDirectory()) {
      if (recursive && !SKIP_DIRS.has(ent.name)) yield* walk(full, recursive, extensions);
    } else if (ent.isFile()) {
      if (!extensions || extensions.has(path.extname(ent.name).slice(1).toLowerCase())) yield full;
    }
  }
}

// NUL bytes in the first block and no UTF-16/32 BOM -> treat as binary and skip
function isProbablyBinary(f) {
  let fd;
  try {
    fd = fs.openSync(f, "r");
    const buf = Buffer.alloc(8192);
    const n = fs.readSync(fd, buf, 0, buf.length, 0);
    if (unicodeBOM(buf.subarray(0, n))) return false;
    return buf.subarray(0, n).includes(0);
  } catch {
    return true;
  } finally {
    if (fd !== undefined) fs.closeSync(fd);
  }
}

function parseExtensions(ext) {
  if (!ext) return null;
  const list = (Array.isArray(ext) ? ext : String(ext).split(","))
    .map((e) => e.trim().replace(/^\*?\./, "").toLowerCase())
    .filter((e) => e && e !== "*");
  return list.length ? new Set(list) : null;
}

function searchFiles({ pattern, similarTo, minSimilarity = 0.7, directory, extensions, recursive = true,
                       maxFiles = 2000, maxFileBytes = 10 * 1024 * 1024, maxResults = 200 }) {
  const { abs } = checkPath(directory, "directory");
  const kind = pattern !== undefined ? "source" : "nearest";
  const source = pattern !== undefined ? pattern : similarTo;
  const dist = pattern !== undefined ? 0 : minSimilarity;
  const lib = init();

  return withObject(kind, source, dist, (obj) => {
    const results = [];
    const files = [];
    let scanned = 0, skipped = 0, total = 0, truncatedScan = false;
    for (const f of walk(abs, recursive, parseExtensions(extensions))) {
      if (scanned >= maxFiles) { truncatedScan = true; break; }
      let st;
      try { st = fs.statSync(f); } catch { skipped++; continue; }
      if (st.size > maxFileBytes || isProbablyBinary(f)) { skipped++; continue; }
      scanned++;
      let m;
      try {
        lib.clearErr();
        m = matchFileWith(obj, f, st.size);
        if (!m.found) continue;
      } catch {
        lib.clearErr();
        skipped++;
        continue;
      }
      const room = Math.max(0, maxResults - results.length);
      const res = collect(obj, {
        lineMap: room > 0 ? m.lineMap() : null,
        maxResults: room, withRating: kind === "nearest", withLineText: true, fileName: f,
      });
      if (res.total === 0) continue;
      total += res.total;
      files.push(m.encoding ? { file: f, matches: res.total, encoding: m.encoding } : { file: f, matches: res.total });
      results.push(...res.results);
    }
    lib.clearLogBuf();
    return {
      files_scanned: scanned,
      files_skipped: skipped,
      scan_truncated: truncatedScan,
      files_with_matches: files.length,
      total,
      files,
      results,
    };
  });
}

// a finite JS number as decimal digits without exponent: 1e21 -> "1000000000000000000000", 1e-7 -> "0.0000001"
function plainNumber(v) {
  if (!Number.isFinite(v)) throw new InputError(`'${v}' is not a valid number`);
  const s = String(v);
  if (!/e/i.test(s)) return s;
  const [mant, expPart] = s.toLowerCase().split("e");
  const exp = Number(expPart);
  const neg = mant.startsWith("-");
  const [intPart, frac = ""] = mant.replace("-", "").split(".");
  const digits = intPart + frac;
  const point = intPart.length + exp;      // position of the decimal point in digits
  let out;
  if (point <= 0) out = "0." + "0".repeat(-point) + digits;
  else if (point >= digits.length) out = digits + "0".repeat(point - digits.length);
  else out = digits.slice(0, point) + "." + digits.slice(point);
  out = out.replace(/^0+(?=\d)/, "");
  return (neg ? "-" : "") + out;
}

// Build a pattern that finds numbers without the caller knowing Scripal syntax.
// is the loaded library at least version aMin ("1.0.11")?
function libraryAtLeast(aMin) {
  const have = String(version()).split(".").map(Number);
  const need = aMin.split(".").map(Number);
  for (let i = 0; i < need.length; i++) {
    if ((have[i] || 0) !== need[i]) return (have[i] || 0) > need[i];
  }
  return true;
}

function numberPattern({ min, max, kind = "any", embedded = false, locale }) {
  const fmt = (v) => {
    if (v === undefined || v === null || v === "") return undefined;
    // JSON numbers like 1e21 or 1e-7 stringify with an exponent, Scripal needs plain digits
    const s = typeof v === "number" ? plainNumber(v) : String(v).trim();
    const ok = kind === "hex" ? /^-?[0-9a-fA-F]+$/ : kind === "oct" ? /^-?[0-7]+$/ : kind === "bin" ? /^-?[01]+$/ : /^-?\d+(\.\d+)?$/;
    if (!ok.test(s)) throw new InputError(`'${s}' is not a valid ${kind === "any" ? "decimal" : kind} number`);
    if (kind === "int" && s.includes(".")) throw new InputError(`'${s}' is not an integer`);
    return s;
  };
  const lo = fmt(min);
  const hi = fmt(max);
  if (lo !== undefined && hi !== undefined && kind !== "hex" && Number(lo) > Number(hi)) {
    throw new InputError(`min (${lo}) is greater than max (${hi})`);
  }
  const attrs = [];
  if (embedded) attrs.push("embedded");
  if (kind !== "any") attrs.push(kind);
  // Open ends are replaced by large finite bounds: @ as the start of a number range is negative
  // infinity only since library 1.0.10 (0 before), and 1.0.5 ignored the lower bound of [x,@].
  const BIG = { any: "1e300", int: "9007199254740991", hex: "1fffffffffffff", oct: "377777777777777777", bin: "1".repeat(53) }[kind];
  const lower = lo !== undefined ? lo : (kind === "any" || kind === "int" ? "-" + BIG : "0");
  const range = `[${lower},${hi !== undefined ? hi : BIG}]`;
  const pattern = `matchEnd find( ${attrs.join(" ")}${range} ); loop`;
  if (locale === undefined || locale === null || locale === "") return pattern;
  // number format of the text: inline configuration, the library resets it after the run
  const loc = String(locale).trim();
  if (!/^[A-Za-z]{1,8}([_-][A-Za-z0-9]{1,8})*(\.[A-Za-z0-9-]+)?(@[A-Za-z0-9]+)?$/.test(loc)) {
    throw new InputError(`'${loc}' is not a locale, use a language like 'de' or 'de-CH'`);
  }
  // older libraries ignore the key and would read the numbers in the default format
  if (!libraryAtLeast("1.0.11")) {
    throw new InputError(`locale needs Scripal library 1.0.11 or newer, this is ${version()}`);
  }
  return `% = { "locale": "${loc}" }\n${pattern}`;
}

module.exports = {
  MAX_TEXT_BYTES,
  init,
  version,
  match,
  checkPattern,
  findSimilar,
  compare,
  replace,
  split,
  searchFiles,
  numberPattern,
  PatternError,
  InputError,
  checkPath,
};
